use dioxus::prelude::*;
use futures_util::SinkExt;

use crate::components::network_manager::{use_board_websocket_handler, SocketAction};
use crate::Phase;
use crate::{AppContext, ConnectionStatus};

#[component]
pub fn ControlPanel(#[props(default)] class: String) -> Element {
  let context = use_context::<AppContext>();
  let mut enabled = context.enabled;
  let mut estopped = context.estopped;
  let mut phase = context.phase;
  let connection_state = context.connection_status;

  let mut swap_phase = move |p: Phase| {
    if enabled() {
      return;
    };
    phase.set(p);
  };

  let border_class = if estopped() { "border border-warn" } else { "" };

  let ws = use_board_websocket_handler();
  use_resource(move || async move {
    if connection_state() != ConnectionStatus::Connected {
      // println!("Not sending ctrls due to connection missing.");
      return;
    }

    let mut ws_sender = ws.tx();
    let str_phase = match phase.peek().clone() {
      Phase::Auto => "auto",
      Phase::Idle => "idle",
      Phase::Teleop => "teleop",
    };
    let str_enabled = if enabled() { "1" } else { "0" };

    let body = format!("{};{}", str_enabled, str_phase);

    println!("Sending [robotstate;<ts>;{body}] to board.");
    let _ = ws_sender
      .send(SocketAction::SendTimed {
        tag: "robotstate",
        body,
      })
      .await;
  });

  use_effect(move || {
    let _ = connection_state();
    enabled.set(false);
  });

  rsx! {
    div {
      class: "widget relative flex flex-col justify-center items-center p-5 gap-2.5 select-none {border_class} {class}",
      div {
        class: "relative grid grid-cols-2 grid-rows-1 rounded-xl gap-2.5",
        EnableButton { text: "Enable", class: "text-enabled", focused: enabled(), onclick: move || {
          estopped.set(false);
          enabled.set(true);
        }, enabled: connection_state() == ConnectionStatus::Connected },
        EnableButton { text: "Disable", class: "text-disabled", focused: !enabled(), onclick: move || enabled.set(false), enabled: true }
      },
      div {
        class: "relative self-stretch flex flex-col justify-start items-center divide-y divide-line rounded-xl border border-line overflow-clip",
        PhaseButton { text: "Idle", focused: phase() == Phase::Idle, onclick: move || swap_phase(Phase::Idle)}
        PhaseButton { text: "Teleoperated", focused: phase() == Phase::Teleop, onclick: move || swap_phase(Phase::Teleop)}
        PhaseButton { text: "Autonomous", focused: phase() == Phase::Auto, onclick: move || swap_phase(Phase::Auto)}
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
  enabled: bool,
) -> Element {
  let opacity_class = if focused {
    "opacity-50 bg-base"
  } else {
    "opacity-100 bg-panel"
  };
  rsx! {
    span {
      class: "relative flex rounded-xl border border-line {class} overflow-clip",
      button {
        class: "flex-1 self-stretch cursor-pointer text-xl p-2.5 font-bold {opacity_class}",
        onclick: move |_| {
          if enabled {
            onclick.call(());
          }
        },

        {text},
      }
    }
  }
}

#[component]
fn PhaseButton(
  #[props(default)] class: String,
  text: String,
  focused: bool,
  onclick: EventHandler,
) -> Element {
  let opacity_class = if focused {
    "opacity-50 bg-base"
  } else {
    "opacity-60 bg-panel"
  };
  rsx! {
    button {
      class: "cursor-pointer self-stretch text-sm p-2.5 {opacity_class} {class}",
      onclick: move |_| onclick.call(()),
      {text},
    }
  }
}
