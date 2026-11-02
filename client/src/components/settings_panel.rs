use dioxus::prelude::*;
use dioxus_icons::lucide::X;

use crate::AppContext;

#[component]
pub fn SettingsPanel(#[props(default)] class: String) -> Element {
  let context = use_context::<AppContext>();
  let metadata = context.board_metadata;

  let mut settings_open = context.settings_open;
  let mut ip = metadata.ip;
  let mut port = metadata.port;

  rsx! {
    div {
      class: "relative widget bg-panel {class}",
      div {
        class: "relative self-stretch gap-1.25 pt-2.5 px-5 pb-1.25 flex flex-col justify-start items-center divide-y divide-line",
        div {
          class: "relative self-stretch pb-2.5 grid grid-rows-1 grid-cols-3",
          h2 {
            class: "col-start-2 text-center font-bold text-md select-none",
            "Settings"
          }
          div {
            class: "col-start-3 flex flex-row-reverse justify-start items-center",
            button {
              class: "aspect-square cursor-pointer",
              onclick: move |_| settings_open.set(false),
              X { size: 20, stroke_width: 2 }
            }
          }
        }
        TableEntry {label: "IP Address", text: ip, placeholder: "x.x.x.x"}
        TableEntry {label: "Primary Port", text: port, placeholder: "..."}
      }
    }
  }
}

#[component]
fn TableEntry(label: String, mut text: Signal<String>, placeholder: String) -> Element {
  rsx! {
    div {
      class: "flex flex-row justify-start items-start text-md gap-2.5 pb-1.25 self-stretch text-txt-muted",
      h1 {
        class: "select-none",
        "{label}:"
      },
      input {
        class: "px-2.5 font-mono bg-black/20 resize-none border border-line ring-0 focus:ring-1 focus:outline-0 focus:ring-txt rounded-sm",
        placeholder: placeholder,
        initial_value: text(),
        oninput: move |v| text.set(v.value())
      }
    }
  }
}
