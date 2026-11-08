use core::fmt;
use std::time::Duration;

#[cfg(feature = "desktop")]
use dioxus::desktop::wry::dpi::PhysicalPosition;
#[cfg(feature = "desktop")]
use dioxus::desktop::wry::dpi::PhysicalSize;
#[cfg(feature = "desktop")]
use dioxus::desktop::DesktopContext;
use dioxus::prelude::*;
use futures_util::stream::StreamExt;

mod components;
use components::ControlPanel;
use rdev::listen;
use rdev::Event as REvent;
use rdev::EventType;
use rdev::Key;
use tokio::time::sleep;

use crate::components::BoardPanel;
use crate::components::CameraPanel;
use crate::components::ConsolePanel;
use crate::components::RestartPanel;
use crate::components::SettingsPanel;
use crate::components::{use_board_websocket, SocketAction};

static TAILWIND: Asset = asset!("/assets/tailwind.css");
static INTER: Asset = asset!("/assets/fonts/InterVariable.woff2");
const UPDATE_INT_MS: u64 = 50;

#[derive(Clone, PartialEq, Copy)]
enum Phase {
  Teleop,
  Auto,
  Idle,
}

#[derive(Clone, PartialEq, Copy)]
enum ConnectionStatus {
  Connected,
  Connecting,
  Disconnected,
  Retrying,
  Failed,
}

impl fmt::Display for ConnectionStatus {
  fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
    match self {
      ConnectionStatus::Connected => write!(f, "Connected"),
      ConnectionStatus::Connecting => write!(f, "Connecting..."),
      ConnectionStatus::Disconnected => write!(f, "Disconnected"),
      ConnectionStatus::Retrying => write!(f, "Retrying..."),
      ConnectionStatus::Failed => write!(f, "Failed"),
    }
  }
}

#[derive(Clone, PartialEq)]
struct Log {
  timestamp: String,
  message: String,
}

#[derive(Clone, PartialEq, Copy)]
struct BoardMetadata {
  ip: Signal<String>,
  port: Signal<String>,
  stream_port: Signal<String>,
  stream_interval_ms: Signal<u16>,
  psram_free: Signal<u64>,
  psram_total: Signal<u64>,
  heap_free: Signal<u64>,
  heap_total: Signal<u64>,
  flash_free: Signal<u64>,
  flash_total: Signal<u64>,
  temperature: Signal<f32>,
  voltage: Signal<f32>,
  max_voltage: Signal<f32>,
  logs: Signal<Vec<Log>>,
}

impl BoardMetadata {
  fn new() -> Self {
    Self {
      ip: Signal::new(String::from("10.0.0.2")),
      port: Signal::new(String::from("80")),
      stream_port: Signal::new(String::from("unknown")),
      stream_interval_ms: Signal::new(0),
      psram_free: Signal::new(1),
      psram_total: Signal::new(1),
      heap_free: Signal::new(1),
      heap_total: Signal::new(1),
      flash_free: Signal::new(1),
      flash_total: Signal::new(1),
      temperature: Signal::new(0_f32),
      voltage: Signal::new(0_f32),
      max_voltage: Signal::new(12.6_f32),
      logs: Signal::new(Vec::<Log>::new()),
    }
  }
}

#[derive(Clone, PartialEq, Copy)]
struct AppContext {
  board_metadata: BoardMetadata,
  enabled: Signal<bool>,
  estopped: Signal<bool>,
  phase: Signal<Phase>,
  connection_status: Signal<ConnectionStatus>,
  settings_open: Signal<bool>,
  restart_open: Signal<bool>,
}

#[cfg(feature = "desktop")]
const WINDOW_SCREEN_FRACTION: f32 = 0.70;

fn main() {
  dioxus::launch(App);
}

#[cfg(feature = "desktop")]
fn fit_window_to_monitor(window: &DesktopContext) {
  let Some(monitor) = window.current_monitor() else {
    return;
  };
  let screen = monitor.size();
  let origin = monitor.position();

  let size = PhysicalSize::new(
    (screen.width as f32 * WINDOW_SCREEN_FRACTION) as u32,
    (screen.height as f32 * WINDOW_SCREEN_FRACTION) as u32,
  );

  window.set_inner_size(size);
  window.set_min_inner_size(Some(size));
  window.set_outer_position(PhysicalPosition::new(
    origin.x + (screen.width.saturating_sub(size.width) / 2) as i32,
    origin.y + (screen.height.saturating_sub(size.height) / 2) as i32,
  ));
}

#[component]
fn App() -> Element {
  #[cfg(feature = "desktop")]
  {
    let window = dioxus::desktop::use_window();
    use_hook(move || fit_window_to_monitor(&window));
  }

  let mut enabled = use_signal(|| false);
  let mut estopped = use_signal(|| false);
  let mut phase = use_signal(|| Phase::Idle);
  let connection = use_signal(|| ConnectionStatus::Connecting);
  let settings_open = use_signal(|| false);
  let restart_open = use_signal(|| false);
  let board_metadata = use_hook(BoardMetadata::new);

  use_context_provider(|| AppContext {
    board_metadata: board_metadata,
    enabled: enabled,
    estopped: estopped,
    phase: phase,
    connection_status: connection,
    settings_open: settings_open,
    restart_open: restart_open,
  });

  // E-stop
  let e_stop = use_coroutine(move |mut rx: UnboundedReceiver<()>| async move {
    while let Some(()) = rx.next().await {
      if enabled() {
        estopped.set(true);
      }
      if phase() == Phase::Auto {
        phase.set(Phase::Idle);
      }
      enabled.set(false);
    }
  });
  use_hook(move || {
    let sender = e_stop.tx();
    std::thread::spawn(move || {
      let result = listen(move |event: REvent| {
        if let EventType::KeyPress(Key::Space) = event.event_type {
          let _ = sender.unbounded_send(());
        }
      });
      if let Err(e) = result {
        eprintln!("Error globally listening to keystrokes: {:?}", e);
      }
    });
  });
  // Windows fix
  #[cfg(windows)]
  use_future(move || async move {
    let mut keys = document::eval(
      r#"
      window.addEventListener("keydown", (e) => {
        if (e.code !== "Space" || e.repeat) return;
        const t = e.target;
        const typing = t && (t.tagName === "INPUT" || t.tagName === "TEXTAREA" || t.isContentEditable);
        if (!typing) e.preventDefault();
        dioxus.send(null);
      });
      "#,
    );
    while keys.recv::<()>().await.is_ok() {
      e_stop.send(());
    }
  });

  let ws = use_board_websocket(board_metadata, connection);

  use_resource(move || async move {
    loop {
      if connection() != ConnectionStatus::Connected {
        break;
      }

      let _ = ws.send(SocketAction::Send("ping".to_string()));

      sleep(Duration::from_millis(UPDATE_INT_MS)).await;
    }
  });

  // // Test the voltage animation
  // let t = use_timeout(Duration::from_secs(2), move |_| {
  //   board_metadata.voltage.set(11.3);
  // });

  // use_hook(move || {
  //   t.action(());
  // });

  rsx! {
    // Set font
    Stylesheet {
      href: TAILWIND
    },
    document::Style {
      "@font-face {{ font-family: 'Inter'; font-style: normal; font-weight: 100 900; font-display: swap; src: url('{INTER}') format('woff2'); }}"
    },

    div {
      class: "relative flex-1 w-screen h-screen bg-base flex flex-col justify-end items-center gap-5 p-5 overflow-clip",
      div {
        class: "relative flex flex-row justify-center items-center flex-1 self-stretch gap-5",
        // Top left
        div {
          class: "relative flex-2 self-stretch flex flex-col justify-start items-center",
          CameraPanel { class: "self-stretch flex-1" }
        }

        // Top right
        div {
          class: "relative flex-1 flex flex-col justify-start items-center self-stretch",
          BoardPanel { class: "self-stretch flex-1"}
        }
      }

      // Bottom
      div {
        class: "relative self-stretch col-start-1 col-span-2 row-start-2 row-span-1 flex flex-row justify-center items-center gap-5 overflow-clip",
        ControlPanel { }
        ConsolePanel { }
      }

      // Settings
      if settings_open() == true {
        div {
          class: "absolute w-full h-full bg-black/50 backdrop-blur-xs flex flex-col justify-center items-center p-5 z-10",
          SettingsPanel{}
        }
      }

      // Restart
      if restart_open() == true {
        div {
          class: "absolute w-full h-full bg-black/50 backdrop-blur-xs flex flex-col justify-center items-center p-5 z-10",
          RestartPanel{}
        }
      }
    }
  }
}
