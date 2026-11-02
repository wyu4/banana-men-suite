use dioxus::prelude::*;

use crate::AppContext;

#[component]
pub fn CameraPanel(#[props(default)] class: String) -> Element {
  rsx! {
    div {
      class: "relative widget {class}"
    }
  }
}
