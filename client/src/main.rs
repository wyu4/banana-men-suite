use dioxus::prelude::*;

static TAILWIND: Asset = asset!("/assets/tailwind.css");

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
}

fn main() {
  dioxus::launch(App);
}

#[component]
fn App() -> Element {
  use_context_provider(|| AppContext {
    network_config: Signal::new(NetworkConfig::new()),
  });
  rsx! {
    Stylesheet {
      href: TAILWIND
    },
    div {
      class: "bg-base w-screen h-screen grid gap-5 p-5 grid-cols-2 grid-rows-2",
      NetworkManager{}
    }
  }
}

#[component]
fn NetworkManager() -> Element {
  let config = use_context::<AppContext>().network_config;
  rsx! {
    div {
      class: "relative flex flex-col p-5 gap-5",
      p {
        "IP set to: [{config.read().ip}]"
      }
    }
  }
}
