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
use crate::components::RecordingPanel;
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
struct Movement {
  x: Signal<i8>,
  y: Signal<i8>,
}

impl Movement {
  fn new() -> Self {
    Self {
      x: Signal::new(0),
      y: Signal::new(0),
    }
  }
  /// Body of an 'xy' command; the timestamp is added by `SocketAction::SendTimed`.
  fn to_body(self) -> String {
    format!("{};{}", self.x.peek(), self.y.peek())
  }
  fn reset(mut self) -> () {
    self.x.set(0);
    self.y.set(0);
  }
}

#[derive(Clone, PartialEq, Copy)]
struct BoardMetadata {
  ms: Signal<u64>,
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
  left_m: Signal<f32>,
  right_m: Signal<f32>,
  left_m_per_s: Signal<f32>,
  right_m_per_s: Signal<f32>,
  imu_rad_per_s: Signal<f32>,
  filtered_heading_rad: Signal<f32>,
}

impl BoardMetadata {
  fn new() -> Self {
    Self {
      ms: Signal::new(0_u64),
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
      left_m: Signal::new(0_f32),
      right_m: Signal::new(0_f32),
      left_m_per_s: Signal::new(0_f32),
      right_m_per_s: Signal::new(0_f32),
      imu_rad_per_s: Signal::new(0_f32),
      filtered_heading_rad: Signal::new(0_f32),
    }
  }
}

#[derive(Clone, PartialEq, Copy)]
struct AppContext {
  board_metadata: BoardMetadata,
  movement_metadata: Movement,
  enabled: Signal<bool>,
  estopped: Signal<bool>,
  phase: Signal<Phase>,
  connection_status: Signal<ConnectionStatus>,
  settings_open: Signal<bool>,
  restart_open: Signal<bool>,
  recording_open: Signal<bool>,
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
  let recording_open = use_signal(|| false);
  let movement_metadata = use_hook(Movement::new);
  let board_metadata = use_hook(BoardMetadata::new);

  let ws = use_board_websocket(board_metadata, connection, enabled);

  use_context_provider(|| AppContext {
    board_metadata: board_metadata,
    movement_metadata: movement_metadata,
    enabled: enabled,
    estopped: estopped,
    phase: phase,
    connection_status: connection,
    settings_open: settings_open,
    restart_open: restart_open,
    recording_open: recording_open,
  });

  // E-stop
  let e_stop = use_coroutine(move |mut rx: UnboundedReceiver<()>| async move {
    while let Some(()) = rx.next().await {
      if enabled() {
        estopped.set(true);
        movement_metadata.reset();
      }
      // if phase() == Phase::Auto {
      //   phase.set(Phase::Idle);
      // }
      enabled.set(false);
    }
  });

  // Movement (WASD). Opposite keys on the same axis cancel out.
  let movement = use_coroutine(move |mut rx: UnboundedReceiver<(Key, bool)>| async move {
    let Movement { mut x, mut y } = movement_metadata;
    let (mut w, mut a, mut s, mut d) = (false, false, false, false);
    while let Some((key, pressed)) = rx.next().await {
      match key {
        Key::KeyW => w = pressed,
        Key::KeyA => a = pressed,
        Key::KeyS => s = pressed,
        Key::KeyD => d = pressed,
        _ => continue,
      }
      x.set(d as i8 - a as i8);
      y.set(w as i8 - s as i8);
    }
  });

  // Controls
  use_hook(move || {
    let estop_tx = e_stop.tx();
    let move_tx = movement.tx();
    std::thread::spawn(move || {
      let result = listen(move |event: REvent| {
        let (key, pressed) = match event.event_type {
          EventType::KeyPress(k) => (k, true),
          EventType::KeyRelease(k) => (k, false),
          _ => return,
        };
        match key {
          Key::Space if pressed => {
            let _ = estop_tx.unbounded_send(());
          }
          Key::KeyW | Key::KeyA | Key::KeyS | Key::KeyD => {
            let _ = move_tx.unbounded_send((key, pressed));
          }
          _ => {}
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
      const MOVE_KEYS = ["KeyW", "KeyA", "KeyS", "KeyD"];
      const isTyping = (t) =>
        t && (t.tagName === "INPUT" || t.tagName === "TEXTAREA" || t.isContentEditable);
      window.addEventListener("keydown", (e) => {
        if (e.repeat) return;
        if (e.code === "Space") {
          if (!isTyping(e.target)) e.preventDefault();
          dioxus.send([e.code, true]);
        } else if (MOVE_KEYS.includes(e.code) && !isTyping(e.target)) {
          dioxus.send([e.code, true]);
        }
      });
      window.addEventListener("keyup", (e) => {
        if (MOVE_KEYS.includes(e.code)) dioxus.send([e.code, false]);
      });
      window.addEventListener("blur", () => {
        for (const code of MOVE_KEYS) dioxus.send([code, false]);
      });
      "#,
    );
    while let Ok((code, pressed)) = keys.recv::<(String, bool)>().await {
      let key = match code.as_str() {
        "Space" => {
          e_stop.send(());
          continue;
        }
        "KeyW" => Key::KeyW,
        "KeyA" => Key::KeyA,
        "KeyS" => Key::KeyS,
        "KeyD" => Key::KeyD,
        _ => continue,
      };
      movement.send((key, pressed));
    }
  });

  use_resource(move || async move {
    loop {
      if connection() != ConnectionStatus::Connected {
        // sleep(Duration::from_millis(UPDATE_INT_MS)).await;
        break;
      }

      // movement_metadata.x.id();
      // movement_metadata.y.id();
      ws.send(SocketAction::SendTimed {
        tag: "xy",
        body: movement_metadata.to_body(),
      });

      sleep(Duration::from_millis(UPDATE_INT_MS)).await;
    }
  });

  // use_effect(move || {
  //   (movement_metadata.x)();
  //   (movement_metadata.y)();
  //   println!("Movement: {:?}", movement_metadata.to_body());
  // });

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
          class: "absolute top-0 left-0 w-full h-full bg-black/50 backdrop-blur-xs flex flex-col justify-center items-center p-5 z-15",
          SettingsPanel{}
        }
      }

      // Restart
      if restart_open() == true {
        div {
          class: "absolute top-0 left-0 w-full h-full bg-black/50 backdrop-blur-xs flex flex-col justify-center items-center p-5 z-20",
          RestartPanel{}
        }
      }

      if recording_open() == true {
        div {
          class: "absolute top-0 left-0 w-full h-full bg-black/50 backdrop-blur-xs flex flex-col justify-center items-center p-5 z-10",
          RecordingPanel{}
        }
      }
    }
  }
}
