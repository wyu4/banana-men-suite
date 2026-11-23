use dioxus::{desktop::tao::window::CursorIcon::Move, prelude::*};
use dioxus_icons::lucide::Trash2;

use crate::AppContext;

#[component]
pub fn ConsolePanel(#[props(default)] class: String) -> Element {
  let context = use_context::<AppContext>();
  let board_metadata = context.board_metadata;
  let movement_metadata = context.movement_metadata;
  let mut logs = board_metadata.logs;

  let move_x = movement_metadata.x;
  let move_y = movement_metadata.y;

  rsx! {
    div {
      class: "widget relative rounded-xl self-stretch flex-1 flex flex-col justify-center items-center p-2.5 gap-2.5 overflow-clip contain-size {class}",
      div {
        class: "relative self-stretch flex flex-row justify-between items-center",
        MovementDisplay {x: move_x(), y: move_y()}
        button {
            class: "aspect-square cursor-pointer",
            onclick: move |_| {
              logs.write().clear();
            },
            Trash2{ size: 20, stroke_width: 2 }
          }
      }
      div {
        class: "console rounded-xl bg-black/50 self-stretch flex-1 overflow-x-clip overflow-y-auto flex flex-col-reverse px-2.5 py-1.25",
        div {
          class: "self-stretch shrink-0 mb-auto flex flex-col justify-start items-center",
          {
            logs().iter().map(|log| rsx!{ ConsoleEntry { timestamp: log.timestamp.clone(), message: log.message.clone() }})
          }
        }
      }
    }
  }
}

#[component]
fn ConsoleEntry(timestamp: String, message: String) -> Element {
  rsx! {
    div {
      class: "relative self-stretch flex flex-row justify-start items-start gap-2.5 flex-nowrap font-mono text-xs",
      h2 {
        class: "text-txt-muted select-none",
        "[{timestamp}]"
      }
      p {
        "{message}"
      }
    }
  }
}

#[component]
fn MovementDisplay(x: i8, y: i8) -> Element {
  rsx! {
    div {
      class: "relative aspect-square self-stretch grid grid-cols-3 grid-rows-3",
      MovementCell{
        class: "col-2 row-1",
        active: y == 1
      }
      MovementCell{
        class: "col-2 row-3",
        active: y == -1
      }
      MovementCell{
        class: "col-1 row-2",
        active: x == -1
      }
      MovementCell{
        class: "col-3 row-2",
        active: x == 1
      }
    }
  }
}

#[component]
fn MovementCell(active: bool, #[props(default)] class: String) -> Element {
  let color = if active {
    "var(--color-ok)"
  } else {
    "var(--color-base)"
  };
  rsx! {
    div {
      class: "relative h-2 aspect-square {class}",
      background_color: color
    }
  }
}
