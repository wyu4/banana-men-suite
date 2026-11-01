use dioxus::prelude::*;

use crate::AppContext;

#[component]
pub fn NetworkManager() -> Element {
  let config = use_context::<AppContext>().board_metadata;
  rsx! {
    div {
      class: "relative flex flex-col p-5 gap-5",
      p {
        "IP set to: [{config.ip.read()}]"
      }
    }
  }
}
