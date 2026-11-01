use dioxus::prelude::*;

use crate::AppContext;

#[component]
pub fn NetworkManager() -> Element {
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
