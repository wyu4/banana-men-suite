use dioxus::prelude::*;

mod components;
use components::ControlPanel;
use components::NetworkManager;

static TAILWIND: Asset = asset!("/assets/tailwind.css");
static INTER: Asset = asset!("/assets/fonts/InterVariable.woff2");

#[derive(Clone, PartialEq)]
struct NetworkConfig {
  ip: String,
  port: u16,
}

impl NetworkConfig {
  fn new() -> NetworkConfig {
    NetworkConfig {
      ip: String::from("10.0.0.2"),
      port: 80,
    }
  }
}

#[derive(Clone, PartialEq, Copy)]
struct AppContext {
  network_config: Signal<NetworkConfig>,
  enabled: Signal<bool>,
}

fn main() {
  dioxus::launch(App);
}

#[component]
fn App() -> Element {
  let network_config = use_signal(|| NetworkConfig::new());
  use_context_provider(|| AppContext {
    network_config: network_config,
    enabled: Signal::new(false),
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
      class: "relative w-screen h-screen bg-base flex flex-col justify-start items-center",
      div {
        class: "relative flex-1 self-stretch flex flex-col justify-end items-center gap-5 p-5",
        div {
          class: "relative grid grid-cols-2 grid-rows-1 flex-1 self-stretch",
          // Top left
          div {
            class: "relative col-start-1 col-span-1",

          }

          // Top right
          div {
            class: "relative col-start-2 col-span-1"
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
}
