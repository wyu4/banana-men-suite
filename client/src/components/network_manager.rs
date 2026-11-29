use std::collections::VecDeque;
use std::io;
use std::io::ErrorKind::TimedOut;
use std::time::Duration;

use dioxus::prelude::*;
use futures_util::future::pending;
use futures_util::join;
use futures_util::pin_mut;
use futures_util::select;
use futures_util::FutureExt;
use futures_util::SinkExt;
use futures_util::StreamExt;
use tokio::net::TcpStream;
use tokio::time::sleep;
use tokio::time::timeout;
use tokio::time::timeout_at;
use tokio::time::Instant;
use tokio_tungstenite::connect_async;
use tokio_tungstenite::connect_async_with_config;
use tokio_tungstenite::tungstenite::Error;
use tokio_tungstenite::tungstenite::Message;
use tokio_tungstenite::MaybeTlsStream;
use tokio_tungstenite::WebSocketStream;

use crate::BoardMetadata;
use crate::ConnectionStatus;
use crate::Log;

const RECV_TIMEOUT_MS: u64 = 1000;
const CONNECT_TIMEOUT_MS: u64 = 5000;
const RETRY_TIMEOUT_MS: u64 = 2000;
const MAX_LOGS: usize = 300;
const DISABLE_NAGLE_ALGORITHM: bool = true;
/// How long a 'meta' sample stays in the clock-sync window. Long enough to catch a
/// low-latency packet, short enough to follow crystal drift.
const CLOCK_SYNC_WINDOW_MS: u64 = 5000;

type Socket = WebSocketStream<MaybeTlsStream<TcpStream>>;
pub enum SocketAction {
  Connect(String),
  Send(String),
  /// Sends `<tag>;<estimated board ms>;<body>`, stamped at the moment it goes out.
  /// Dropped if the board clock hasn't been synced yet (no 'meta' received on this connection).
  SendTimed {
    tag: &'static str,
    body: String,
  },
  Disconnect(),
}

/// Estimates the board's `millis()` from the timestamps in its 'meta' packets.
///
/// Each sample gives `offset = board_ms - local_ms`, which is the true offset minus that
/// packet's one-way latency. Taking the largest offset in a recent window picks the
/// fastest packet, so the estimate never runs ahead of the board and lags it by roughly
/// the minimum downlink latency. The board then sees `command age ≈ uplink + min downlink`.
struct BoardClock {
  epoch: Instant,
  samples: VecDeque<(Instant, i64)>,
  last_board_ms: Option<u64>,
}

impl BoardClock {
  fn new() -> Self {
    Self {
      epoch: Instant::now(),
      samples: VecDeque::new(),
      last_board_ms: None,
    }
  }

  fn reset(&mut self) {
    self.samples.clear();
    self.last_board_ms = None;
  }

  fn local_ms(&self, at: Instant) -> i64 {
    at.duration_since(self.epoch).as_millis() as i64
  }

  fn observe(&mut self, board_ms: u64) {
    let now = Instant::now();
    // Board millis() went backwards: it rebooted (or wrapped), old samples are meaningless.
    if self.last_board_ms.is_some_and(|last| board_ms < last) {
      self.samples.clear();
    }
    self.last_board_ms = Some(board_ms);

    let window = Duration::from_millis(CLOCK_SYNC_WINDOW_MS);
    while self
      .samples
      .front()
      .is_some_and(|(t, _)| now.duration_since(*t) > window)
    {
      self.samples.pop_front();
    }
    self
      .samples
      .push_back((now, board_ms as i64 - self.local_ms(now)));
  }

  /// Board time right now, truncated to 32 bits to match the ESP32's `millis()`.
  fn board_now(&self) -> Option<u32> {
    let offset = self.samples.iter().map(|(_, o)| *o).max()?;
    let estimate = self.local_ms(Instant::now()) + offset;
    Some(estimate.max(0) as u64 as u32)
  }
}

enum SocketEvent {
  Incoming(Option<Result<Message, tokio_tungstenite::tungstenite::Error>>),
  Action(Option<SocketAction>),
  Retry(),
}

pub fn use_board_websocket(
  mut metadata: BoardMetadata,
  mut connection: Signal<ConnectionStatus>,
  mut enabled: Signal<bool>,
) -> Coroutine<SocketAction> {
  let ws = use_coroutine(
    move |mut receiver: UnboundedReceiver<SocketAction>| async move {
      let mut last_recv = Instant::now();
      let mut socket: Option<Socket> = None;
      let mut ws_url: Option<String> = None;
      let mut clock = BoardClock::new();

      loop {
        let event = {
          let should_retry = socket.is_none() && ws_url.is_some();

          let incoming = async {
            if socket.is_none() {
              pending().await
            }
            match socket.as_mut() {
              Some(s) => {
                let deadline = last_recv + Duration::from_millis(RECV_TIMEOUT_MS);
                match timeout_at(deadline, s.next()).await {
                  Ok(m) => m,
                  Err(_) => Some(Err(Error::Io(io::Error::new(
                    TimedOut,
                    "No message from board.",
                  )))),
                }
              }
              None => pending().await,
            }
          }
          .fuse();

          let action = receiver.next().fuse();
          let retry = async {
            if should_retry {
              sleep(Duration::from_millis(RETRY_TIMEOUT_MS)).await;
            } else {
              pending::<()>().await;
            }
          }
          .fuse();
          pin_mut!(incoming, action, retry);
          select! {
            m = incoming => SocketEvent::Incoming(m),
            c = action => SocketEvent::Action(c),
            _ = retry => SocketEvent::Retry()
          }
        };

        match event {
          SocketEvent::Incoming(Some(Ok(Message::Text(text)))) => {
            last_recv = Instant::now();
            if let Some(board_ms) = parse_meta_millis(text.as_str()) {
              clock.observe(board_ms);
            }
            handle_message(&mut metadata, &mut enabled, text.as_str());
          }
          SocketEvent::Incoming(Some(Ok(Message::Close(_)))) | SocketEvent::Incoming(None) => {
            last_recv = Instant::now();
            println!("Socket closed by board");
            socket = None;
            clock.reset();
            connection.set(ConnectionStatus::Disconnected);
          }
          SocketEvent::Incoming(Some(Err(e))) => {
            eprintln!("socket error: {e}");
            if socket.is_some() {
              let _ = socket.unwrap().close(None).await;
            }
            socket = None;
            clock.reset();
            connection.set(ConnectionStatus::Failed);
          }
          SocketEvent::Incoming(Some(Ok(_))) => {}
          SocketEvent::Action(Some(SocketAction::Connect(url))) => {
            if let Some(mut old) = socket.take() {
              let _ = old.close(None).await;
            }

            connection.set(ConnectionStatus::Connecting);
            clock.reset();

            let attempt = attempt_connection(url.as_str());
            let timer = sleep(Duration::from_secs(1));
            (socket, _) = join!(attempt, timer);

            if socket.is_some() {
              connection.set(ConnectionStatus::Connected);
              last_recv = Instant::now();
            } else {
              connection.set(ConnectionStatus::Failed);
            }

            ws_url = Some(url);
          }

          SocketEvent::Action(Some(SocketAction::Send(content))) => {
            if let Some(s) = socket.as_mut() {
              if let Err(e) = s.send(Message::text(content)).await {
                eprintln!("Failed to send text through websocket: {e}");
                if socket.is_some() {
                  let _ = socket.unwrap().close(None).await;
                }
                socket = None;
                connection.set(ConnectionStatus::Failed);
              }
            }
          }
          SocketEvent::Action(Some(SocketAction::SendTimed { tag, body })) => {
            let Some(s) = socket.as_mut() else { continue };
            let Some(board_ms) = clock.board_now() else {
              eprintln!("Dropping '{tag}' command: board clock not synced yet.");
              // Don't leave the UI showing "Enabled" for an enable that never went out.
              if tag == "robotstate" && *enabled.peek() {
                enabled.set(false);
              }
              continue;
            };
            if let Err(e) = s
              .send(Message::text(format!("{tag};{board_ms};{body}")))
              .await
            {
              eprintln!("Failed to send text through websocket: {e}");
              let _ = socket.take().unwrap().close(None).await;
              clock.reset();
              connection.set(ConnectionStatus::Failed);
            }
          }
          SocketEvent::Action(None) => break,
          SocketEvent::Action(Some(SocketAction::Disconnect())) => {
            println!("Disconnect triggered on desktop side.");
            if let Some(mut old) = socket.take() {
              let _ = old.close(None).await;
              connection.set(ConnectionStatus::Disconnected);
              socket = None;
            }
          }
          SocketEvent::Retry() => {
            if ws_url.is_none() {
              continue;
            };

            connection.set(ConnectionStatus::Retrying);
            clock.reset();

            let url_clone = ws_url.as_deref().unwrap();

            let attempt = attempt_connection(&url_clone);
            let timer = sleep(Duration::from_secs(1));
            (socket, _) = join!(attempt, timer);

            if socket.is_some() {
              connection.set(ConnectionStatus::Connected);
              last_recv = Instant::now();
            } else {
              connection.set(ConnectionStatus::Failed);
            }
          }
        }
      }
    },
  );

  use_effect(move || {
    ws.send(SocketAction::Connect(format!(
      "ws://{}:{}/socket",
      (metadata.ip)(),
      (metadata.port)()
    )));
  });

  return ws;
}

pub fn use_board_websocket_handler() -> Coroutine<SocketAction> {
  return use_coroutine_handle::<SocketAction>();
}

async fn attempt_connection(url: &str) -> Option<Socket> {
  match timeout(
    Duration::from_millis(CONNECT_TIMEOUT_MS),
    connect_async_with_config(url, None, DISABLE_NAGLE_ALGORITHM),
  )
  .await
  {
    Ok(res) => match res {
      Ok((s, _)) => {
        println!("Connected to {url}.");
        return Some(s);
      }
      Err(e) => {
        eprintln!("Could not connect to websocket {url}: {e}");
        return None;
      }
    },
    Err(e) => {
      eprintln!("Timed out while connecting to websocket {url}: {e}");
      return None;
    }
  }
}

/// The board's millis() is the first field of a 'meta' packet.
fn parse_meta_millis(text: &str) -> Option<u64> {
  text.strip_prefix("meta;")?.split(';').next()?.parse().ok()
}

fn handle_message(metadata: &mut BoardMetadata, enabled: &mut Signal<bool>, text: &str) {
  println!("Received websocket message: \"{text}\"");
  if text.starts_with("meta") {
    deserialize_metadata(metadata, text);
  } else if let Some(reason) = text.strip_prefix("disable;") {
    // Board force-disabled itself (e.g. command latency); mirror it in the UI.
    eprintln!("Board force-disabled: {reason}");
    if *enabled.peek() {
      enabled.set(false);
    }
  } else if let Some(payload) = text.strip_prefix("msg;") {
    deserialize_message_payload(metadata, payload);
  }
}

macro_rules! pfield {
  ($slice:ident) => {
    $slice.parse().unwrap_or_default()
  };
}

fn deserialize_message_payload(metadata: &mut BoardMetadata, payload: &str) {
  if let Some((timestamp, message)) = payload.split_once(";") {
    let mut v = metadata.logs.write();
    while v.len() > MAX_LOGS {
      v.remove(0);
    }
    v.push(Log {
      timestamp: timestamp.to_string(),
      message: message.to_string(),
    });
  } else {
    eprintln!("Received message \"{}\" is not valid.", payload);
  }
}

/**
 * Numbers/Strings seperated by colons
 *
 * (stripped index) - Type
 *
 * 0 - Millis
 *
 * 1 - Stream Port
 *
 * 2 - Stream Interval
 *
 * 3 - free psram
 *
 * 4 - total psram
 *
 * 5 - free heap
 *
 * 6 - total heap
 *
 * 7 - free flash
 *
 * 8 - total flash
 *
 * 9 - internal temp
 *
 * 10 - voltage
 *
 * 11 - max voltage
 *
 * 12 - Left degrees
 *
 * 13 - Right degrees
 *
 * 14 - Left deg/s
 *
 * 15 - Right deg/s
 *
 * 16 - IMU rad/s
 *
 * 17 - Filtered heading rad
 */
fn deserialize_metadata(metadata: &mut BoardMetadata, text: &str) {
  match text.strip_prefix("meta;") {
    Some(value) => {
      value.split(";").enumerate().for_each(|(i, v)| match i {
        0 => metadata.ms.set(pfield!(v)),
        1 => metadata.stream_port.set(String::from(v)),
        2 => metadata.stream_interval_ms.set(pfield!(v)),
        3 => metadata.psram_free.set(pfield!(v)),
        4 => metadata.psram_total.set(pfield!(v)),
        5 => metadata.heap_free.set(pfield!(v)),
        6 => metadata.heap_total.set(pfield!(v)),
        7 => metadata.flash_free.set(pfield!(v)),
        8 => metadata.flash_total.set(pfield!(v)),
        9 => metadata.temperature.set(pfield!(v)),
        10 => metadata.voltage.set(pfield!(v)),
        11 => metadata.max_voltage.set(pfield!(v)),
        12 => metadata.left_m.set(pfield!(v)),
        13 => metadata.right_m.set(pfield!(v)),
        14 => metadata.left_m_per_s.set(pfield!(v)),
        15 => metadata.right_m_per_s.set(pfield!(v)),
        16 => metadata.imu_rad_per_s.set(pfield!(v)),
        17 => metadata.filtered_heading_rad.set(pfield!(v)),
        _ => {}
      });
    }
    None => return,
  }
}
