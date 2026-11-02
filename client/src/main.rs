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
use components::NetworkManager;
use rdev::listen;
use rdev::Event as REvent;
use rdev::EventType;
use rdev::Key;

use crate::components::BoardPanel;

static TAILWIND: Asset = asset!("/assets/tailwind.css");
static INTER: Asset = asset!("/assets/fonts/InterVariable.woff2");

#[derive(Clone, PartialEq)]
enum Phase {
  Teleop,
  Auto,
  Idle,
}

#[derive(Clone, PartialEq)]
struct BoardMetadata {
  ip: Signal<String>,
  port: Signal<u16>,
}

impl BoardMetadata {
  fn new() -> Self {
    Self {
      ip: Signal::new(String::from("10.0.0.2")),
      port: Signal::new(80),
    }
  }
}

#[derive(Clone, PartialEq)]
struct AppContext {
  board_metadata: BoardMetadata,
  enabled: Signal<bool>,
  estopped: Signal<bool>,
  phase: Signal<Phase>,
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

  use_context_provider(|| AppContext {
    board_metadata: BoardMetadata::new(),
    enabled: enabled,
    estopped: estopped,
    phase: phase,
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
        class: "relative flex flex-row justify-center items-center flex-1 self-stretch",
        // Top left
        div {
          class: "relative flex-2",
        }

        // Top right
        div {
          class: "relative flex-1 flex flex-col justify-start items-center self-stretch",
          BoardPanel { class: "self-stretch flex-1"}
        }
      }

      // Bottom
      div {
        class: "relative self-stretch col-start-1 col-span-2 row-start-2 row-span-1 flex flex-row justify-center items-center gap-5",
        ControlPanel { class: "self-stretch" }
        div {
          class: "widget relative rounded-xl self-stretch flex-1"
        }
      }
    }
  }
}
