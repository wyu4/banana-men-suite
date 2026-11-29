use csv::Writer;
use dioxus::prelude::*;
use dioxus_icons::lucide::{Disc, SaveAll, SquarePause, Trash, X};

use crate::{
  components::{sensor_graph::SensorGraph, ControlPanel},
  AppContext, BoardMetadata, ConnectionStatus,
};

const MAX_RENDERED_ENTRIES: usize = 10000;

fn format_duration_ms(duration_ms: u64) -> String {
  let hours = duration_ms / 3_600_000;
  let minutes = (duration_ms % 3_600_000) / 60_000;
  let seconds = (duration_ms % 60_000) / 1_000;
  let millis = duration_ms % 1_000;
  format!("{:02}:{:02}:{:02}.{:03}", hours, minutes, seconds, millis)
}

fn write_data(file_path: &str, entries: Vec<SensorEntry>) {
  let mut wtr = Writer::from_path(file_path).unwrap();

  // Write header and data rows
  let _ = wtr.write_record(&["Seconds", "left_v", "right_v", "imu_v", "heading_rad", "voltage"]);
  entries.iter().for_each(|entry: &SensorEntry| {
    let _ = wtr.write_record(&[
      (entry.t_ms as f64 / 1000_f64).to_string(),
      entry.left_velocity.to_string(),
      entry.right_velocity.to_string(),
      entry.imu_rad_per_s.to_string(),
      entry.heading_rad.to_string(),
      entry.voltage.to_string(),
    ]);
  });

  // Important: flush to save buffered data
  let _ = wtr.flush();

  println!("Saved to {:?}", file_path);
}

#[derive(Clone, PartialEq)]
pub(crate) struct SensorEntry {
  pub t_ms: u64,
  pub left_velocity: f32,
  pub right_velocity: f32,
  pub imu_rad_per_s: f32,
  pub heading_rad: f32,
  pub voltage: f32,
}

impl SensorEntry {
  fn new(
    t_ms: u64,
    left_velocity: f32,
    right_velocity: f32,
    imu_rad_per_s: f32,
    heading_rad: f32,
    voltage: f32,
  ) -> Self {
    Self {
      t_ms: t_ms,
      left_velocity: left_velocity,
      right_velocity: right_velocity,
      imu_rad_per_s: imu_rad_per_s,
      heading_rad: heading_rad,
      voltage: voltage,
    }
  }
}

#[component]
pub fn RecordingPanel(#[props(default)] class: String) -> Element {
  let context: AppContext = use_context::<AppContext>();
  let meta: BoardMetadata = context.board_metadata;

  let connection_status: Signal<ConnectionStatus> = context.connection_status;
  let mut recording_open: Signal<bool> = context.recording_open;

  let mut entries: Signal<Vec<SensorEntry>> = use_signal::<Vec<SensorEntry>>(|| vec![]);
  let mut recording: Signal<bool> = use_signal(|| false);

  let border_class = if recording() {
    "border border-error"
  } else {
    ""
  };

  use_effect(move || {
    if connection_status() != ConnectionStatus::Connected {
      recording.set(false);
    }
  });

  use_effect(move || {
    let ms = (meta.ms)();

    if !*recording.peek() || ms <= 0 {
      return;
    }

    let mut writer = entries.write();

    writer.push(SensorEntry::new(
      ms,
      *meta.left_m_per_s.peek(),
      *meta.right_m_per_s.peek(),
      *meta.imu_rad_per_s.peek(),
      *meta.filtered_heading_rad.peek(),
      *meta.voltage.peek(),
    ));
    // println!("Logged!")
  });

  rsx! {
    div {
      class: "bg-panel widget self-stretch flex-1 min-h-0 flex flex-col justify-center items-center p-2.5 gap-2.5 {class}",
      div {
        class: "self-stretch flex flex-row-reverse justify-start items-center",
        button {
          class: "aspect-square cursor-pointer",
          onclick: move |_| {
            recording.set(false);
            recording_open.set(false);
          },
          X { size: 20, stroke_width: 2 }
        }
      }
      div {
        class: "flex flex-row self-stretch flex-1 min-h-0 justify-center items-center gap-2.5",
         div {
          class: "bg-base widget p-2.5 flex-1 self-stretch flex flex-col min-h-0 {border_class}",
          div {
            class: "recording flex-1 min-h-0 overflow-y-auto overflow-x-clip tabular-nums",
            div {
              class: "select-none grid grid-cols-6 text-center font-bold text-xs divide-txt-muted/50 divide-x sticky top-0 bg-base",
              p {
                "Timestamp"
              }
              p {
                "Left (m/s)"
              }
              p {
                "Right (m/s)"
              }
              p {
                "IMU (rad/s)"
              }
              p {
                "Heading (rad)"
              }
              p {
                "Voltage (V)"
              }
            }
            {
              entries.read().iter().rev().take(MAX_RENDERED_ENTRIES).enumerate().map(|(i, log)| rsx! {
                Entry{
                  t_ms: log.t_ms.clone(),
                  left_velocity: log.left_velocity.clone(),
                  right_velocity: log.right_velocity.clone(),
                  imu_rad_per_s: log.imu_rad_per_s.clone(),
                  heading_rad: log.heading_rad,
                  voltage: log.voltage,
                  dark: i % 2 == 0
                }
              })
            }
          }
          div {
            class: "self-stretch widget flex flex-row items-center justify-between bg-black/10 p-2.5 gap-2.5",
            button {
              class: "aspect-square cursor-pointer",
              onclick: move |_| {
                entries.write().clear();
              },
              Trash { size: 20, stroke_width: 2 }
            }
            button {
              class: "aspect-square cursor-pointer",
              onclick: move |_| {
                if connection_status() != ConnectionStatus::Connected {
                  return;
                }
                recording.set(!recording());
              },
              if recording() {
                SquarePause { size: 20, stroke_width: 2 }
              } else {
                Disc { size: 20, stroke_width: 2 }
              }
            }
            button {
              class: "aspect-square cursor-pointer",
              onclick: move |_| {
                write_data("output.csv", entries());
              },
              SaveAll { size: 20, stroke_width: 2 }
            }
          }
        }
        div {
          class: "bg-base widget p-2.5 flex flex-col justify-start items-center flex-1 self-stretch min-h-0 min-w-0",
          div {
            class: "self-stretch font-mono text-center text-xs select-none",
            p {
              "{connection_status}"
            }
          }
          SensorGraph { entries, class: "self-stretch flex-1 py-2.5" }
          ControlPanel {class: "self-stretch"}
        }
      }
    }
  }
}

#[component]
fn Entry(
  t_ms: u64,
  left_velocity: f32,
  right_velocity: f32,
  imu_rad_per_s: f32,
  heading_rad: f32,
  voltage: f32,
  dark: bool,
) -> Element {
  let bg = if dark { "bg-black/25" } else { "bg-black/10" };
  rsx! {
    div {
      class: "grid grid-cols-6 text-center text-xs divide-txt-muted/50 divide-x {bg}",
      // background_color: bg,
      p {
        {format_duration_ms(t_ms)}
      }
      p {
        "{left_velocity}"
      }
      p {
        "{right_velocity}"
      }
      p {
        "{imu_rad_per_s}"
      }
      p {
        "{heading_rad}"
      }
      p {
        "{voltage}"
      }
    }
  }
}
