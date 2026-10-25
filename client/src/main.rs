use dioxus::prelude::*;

static TAILWIND: Asset = asset!("/assets/tailwind.css");

#[derive(Clone)]
struct NetworkConfig {
  ip: String,
  port: u16,
}

impl NetworkConfig {
  fn create_default() -> NetworkConfig {
    NetworkConfig {
      ip: String::from("10.0.0.2"),
      port: 80,
    }
  }
}

fn main() {
  dioxus::launch(App);
}

#[component]
fn App() -> Element {
  use_context_provider(|| NetworkConfig::create_default());
  rsx! {
   Stylesheet {
     href: TAILWIND
   },
   div {
     class: "bg-base w-screen h-screen",
     NetworkManager{}
   }
  }
}

#[component]
fn NetworkManager() -> Element {
  let config = use_context::<NetworkConfig>();
  rsx! {
    div {
      class: "relative flex flex-col p-5 gap-5",
      p {
        "IP set to: [{config.ip}]"
      }
    }
  }
}
