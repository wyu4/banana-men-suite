use std::os::raw::c_void;

use dioxus::prelude::*;

use crate::AppContext;

#[component]
pub fn ControlPanel(#[props(default)] class: String) -> Element {
  let mut enabled = use_context::<AppContext>().enabled;
  rsx! {
    div {
      class: "widget relative flex flex-col justify-center items-center p-2.5 gap-2.5 {class}",
      div {
        class: "relative grid grid-cols-2 grid-rows-1 gap-2.5",
        EnableButton { text: "Enable", class: "text-enabled", focused: enabled(), onclick: move || enabled.set(true) },
        EnableButton { text: "Disable", class: "text-disabled", focused: !enabled(), onclick: move || enabled.set(false) }
      }
    }
  }
}

#[component]
fn EnableButton(
  #[props(default)] class: String,
  text: String,
  focused: bool,
  onclick: EventHandler,
) -> Element {
  let opacity_class = if focused { "opacity-50" } else { "opacity-100" };
  rsx! {
    button {
      class: "cursor-pointer text-xl rounded-xl p-2.5 font-bold bg-panel {opacity_class} {class}",
      onclick: move |_| onclick.call(()),
      {text},
    }
  }
}
