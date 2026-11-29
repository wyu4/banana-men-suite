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

const RECV_TIMEOUT_MS: u64 = 2000;
const CONNECT_TIMEOUT_MS: u64 = 5000;
const RETRY_TIMEOUT_MS: u64 = 2000;
const MAX_LOGS: usize = 300;
const DISABLE_NAGLE_ALGORITHM: bool = true;

type Socket = WebSocketStream<MaybeTlsStream<TcpStream>>;
pub enum SocketAction {
  Connect(String),
  Send(String),
  Disconnect(),
}

enum SocketEvent {
  Incoming(Option<Result<Message, tokio_tungstenite::tungstenite::Error>>),
  Action(Option<SocketAction>),
  Retry(),
}

pub fn use_board_websocket(
  mut metadata: BoardMetadata,
  mut connection: Signal<ConnectionStatus>,
) -> Coroutine<SocketAction> {
  let ws = use_coroutine(
    move |mut receiver: UnboundedReceiver<SocketAction>| async move {
      let mut last_recv = Instant::now();
      let mut socket: Option<Socket> = None;
      let mut ws_url: Option<String> = None;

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
            handle_message(&mut metadata, text.as_str());
          }
          SocketEvent::Incoming(Some(Ok(Message::Close(_)))) | SocketEvent::Incoming(None) => {
            last_recv = Instant::now();
            println!("Socket closed by board");
            socket = None;
            connection.set(ConnectionStatus::Disconnected);
          }
          SocketEvent::Incoming(Some(Err(e))) => {
            eprintln!("socket error: {e}");
            if socket.is_some() {
              let _ = socket.unwrap().close(None).await;
            }
            socket = None;
            connection.set(ConnectionStatus::Failed);
          }
          SocketEvent::Incoming(Some(Ok(_))) => {}
          SocketEvent::Action(Some(SocketAction::Connect(url))) => {
            if let Some(mut old) = socket.take() {
              let _ = old.close(None).await;
            }

            connection.set(ConnectionStatus::Connecting);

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

fn handle_message(metadata: &mut BoardMetadata, text: &str) {
  println!("Received websocket message: \"{text}\"");
  if text.starts_with("meta") {
    deserialize_metadata(metadata, text);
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
 * 16 - IMU deg/s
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
        12 => metadata.left_deg.set(pfield!(v)),
        13 => metadata.right_deg.set(pfield!(v)),
        14 => metadata.left_deg_per_s.set(pfield!(v)),
        15 => metadata.right_deg_per_s.set(pfield!(v)),
        16 => metadata.imu_deg_per_s.set(pfield!(v)),
        _ => {}
      });
    }
    None => return,
  }
}
