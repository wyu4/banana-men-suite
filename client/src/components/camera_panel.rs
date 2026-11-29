use std::time::Duration;

use base64::{engine::general_purpose::STANDARD, Engine};
use dioxus::{prelude::*, Ok};
use futures_util::{join, StreamExt};
use tokio::time::{self, sleep};

use crate::{AppContext, ConnectionStatus};

const REFRESH_INTERVAL_MS: u64 = 5000;
const TIMEOUT_INTERVAL_MS: u64 = 3000;

#[derive(Clone, PartialEq, Copy)]
enum StreamState {
  Connecting,
  Connected,
  StreamUnavailable,
}

#[component]
pub fn CameraPanel(#[props(default)] class: String) -> Element {
  let context = use_context::<AppContext>();
  let metadata = context.board_metadata;
  let connection = context.connection_status;
  let mut stream_state = use_signal(|| StreamState::StreamUnavailable);
  let frame_src = use_signal::<Option<String>>(|| None);
  let stream_url =
    use_memo(move || format!("http://{}:{}", (metadata.ip)(), (metadata.stream_port)()));

  use_resource(move || async move {
    // return;
    if connection() != ConnectionStatus::Connected {
      stream_state.set(StreamState::StreamUnavailable);
      return;
    }
    let url = stream_url();
    let client = reqwest::Client::new();
    loop {
      stream_state.set(StreamState::Connecting);
      let read = read_stream(&client, &url, stream_state, frame_src);
      let timer = sleep(Duration::from_secs(1));
      let _ = join!(read, timer);
      stream_state.set(StreamState::StreamUnavailable);
      sleep(Duration::from_millis(REFRESH_INTERVAL_MS)).await;
    }
  });

  rsx! {
    div {
      class: "relative widget flex flex-col justify-center items-center p-2.5 gap-2.5 {class}",
      div {
        class: "relative self-stretch bg-black flex-1 flex flex-col justify-center items-center rounded-md overflow-clip",
        if let Some(src) = frame_src() {
          img { class: "h-full w-auto rotate-180", draggable: false, src, alt: "Stream" }
        }
      }
      div {
        class: "relative self-stretch",
        StreamIndicator {state: stream_state()}
      }
    }
  }
}

#[component]
fn StreamIndicator(state: StreamState) -> Element {
  let text = match state {
    StreamState::Connected => "Connected",
    StreamState::Connecting => "Connecting...",
    StreamState::StreamUnavailable => "Stream Unavailable",
  };

  let bg: &str = match state {
    StreamState::Connected => "var(--color-enabled)",
    StreamState::Connecting => "var(--color-warn)",
    StreamState::StreamUnavailable => "var(--color-disabled)",
  };

  rsx! {
    div {
      class: "relative flex flex-row justify-center items-center gap-2.5 text-xs select-none",
      span {
        class: "relative aspect-square h-3 rounded-full",
        background_color: bg
      }
      p {
        {text}
      }
    }
  }
}

async fn read_stream(
  client: &reqwest::Client,
  url: &str,
  mut state: Signal<StreamState>,
  mut frame: Signal<Option<String>>,
) -> Result<()> {
  let res = time::timeout(
    Duration::from_millis(TIMEOUT_INTERVAL_MS),
    client.get(url).send(),
  )
  .await??
  .error_for_status()?;

  let mut body = res.bytes_stream();
  let mut buffer = Vec::<u8>::new();
  let mut has_frame = false;

  while let Some(chunk) =
    time::timeout(Duration::from_millis(TIMEOUT_INTERVAL_MS), body.next()).await?
  {
    buffer.extend_from_slice(&chunk?);
    while let Some(start) = find_marker(&buffer, 0xD8, 0) {
      let Some(end) = find_marker(&buffer, 0xD9, start + 2) else {
        buffer.drain(..start);
        break;
      };

      let jpeg_slice = &buffer[start..end + 2];
      frame.set(Some(format!(
        "data:image/jpeg;base64,{}",
        STANDARD.encode(jpeg_slice)
      )));

      if !has_frame {
        state.set(StreamState::Connected);
      }
      has_frame = true;

      buffer.drain(..end + 2);
    }
  }

  return Ok(());
}

fn find_marker(buffer: &[u8], marker: u8, from: usize) -> Option<usize> {
  buffer
    .get(from..)?
    .windows(2)
    .position(|w| w == [0xFF, marker])
    .map(|i| i + from)
}
