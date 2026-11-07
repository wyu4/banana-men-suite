use dioxus::prelude::*;
use dioxus_icons::lucide::{Check, X};
use futures_util::{FutureExt, SinkExt};

use crate::{
  components::{network_manager::use_board_websocket_handler, SocketAction},
  AppContext,
};

#[component]
pub fn RestartPanel(#[props(default)] class: String) -> Element {
  let context = use_context::<AppContext>();

  let mut restart_open = context.restart_open;

  let ws = use_board_websocket_handler();
  let trigger_restart = async move || {
    let mut sender = ws.tx();
    let _ = sender.send(SocketAction::Send("restart".into())).await;
    let _ = sender.send(SocketAction::Disconnect()).await;
  };

  rsx! {
    div {
      class: "relative widget bg-panel {class}",
      div {
        class: "relative self-stretch gap-2.5 py-2.5 px-5 flex flex-col justify-start items-center",
        div {
          class: "relative self-stretch grid grid-rows-1 grid-cols-3",
          h2 {
            class: "col-start-2 text-center font-bold text-md select-none",
            "Restart Confirmation"
          }
          div {
            class: "col-start-3 flex flex-row-reverse justify-start items-center",
            button {
              class: "aspect-square cursor-pointer",
              onclick: move |_| restart_open.set(false),
              X { size: 20, stroke_width: 2 }
            }
          }
        }
        p {
          "Are you sure you want to restart Banana Bot?"
        }
        div {
          class: "flex flex-row self-stretch justify-center items-center gap-5 text-xl",
          button {
            class: "aspect-square cursor-pointer",
            onclick: move |_| restart_open.set(false),
            X { size: 30, stroke_width: 2 }
          }
          button {
            class: "aspect-square cursor-pointer",
            onclick: move |_| async move {
              restart_open.set(false);
              trigger_restart().await;
            },
            Check { size: 30, stroke_width: 2 }
          }
        }
      }
    }
  }
}
