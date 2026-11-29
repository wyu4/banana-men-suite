use dioxus::prelude::*;
use dioxus_icons::lucide::Archive;
use dioxus_icons::lucide::Cog;
use dioxus_icons::lucide::Power;

use crate::AppContext;
use crate::BoardMetadata;
use crate::ConnectionStatus;

#[component]
pub fn BoardPanel(#[props(default)] class: String) -> Element {
  let context: AppContext = use_context::<AppContext>();
  let metadata: BoardMetadata = context.board_metadata;

  let mut settings_open: Signal<bool> = context.settings_open;
  let mut restart_open: Signal<bool> = context.restart_open;
  let mut recording_open: Signal<bool> = context.recording_open;

  let connection_status: Signal<ConnectionStatus> = context.connection_status;

  let psram_total: u64 = (metadata.psram_total)().max(1);
  let psram_used: u64 = psram_total - (metadata.psram_free)();

  let heap_total: u64 = (metadata.heap_total)().max(1);
  let heap_used: u64 = heap_total - (metadata.heap_free)();

  let flash_total: u64 = (metadata.flash_total)().max(1);
  let flash_used: u64 = flash_total - (metadata.flash_free)();

  let voltage: f32 = (metadata.voltage)().max(0_f32);
  let max_voltage: f32 = (metadata.max_voltage)().max(1_f32);

  let psram_used_kb: f64 = psram_used as f64 * 0.001_f64;
  let psram_total_kb: f64 = psram_total as f64 * 0.001_f64;
  let psram_percent: f64 = (psram_used as f64) / (psram_total as f64) * 100_f64;
  let heap_used_kb: f64 = heap_used as f64 * 0.001_f64;
  let heap_total_kb: f64 = heap_total as f64 * 0.001_f64;
  let heap_percent: f64 = (heap_used_kb as f64) / (heap_total_kb as f64) * 100_f64;
  let flash_used_kb: f64 = flash_used as f64 * 0.001_f64;
  let flash_total_kb: f64 = flash_total as f64 * 0.001_f64;
  let flash_percent: f64 = (flash_used_kb as f64) / (flash_total_kb as f64) * 100_f64;

  let filtered_deg: f32 = (metadata.filtered_heading_rad)() * 180.0_f32 / 3.14159268_f32;

  rsx! {
    div {
      class: "widget place-items-center p-2.5 {class}",
      div {
        class: "relative rounded-xl bg-black/10 h-full w-full flex flex-col justify-start items-center divide-y pt-2.5 px-2.5 gap-1.25 divide-line",
        div {
          class: "relative self-stretch pb-2.5 flex flex-row gap-2.5 justify-end items-center",
          button {
            class: "aspect-square cursor-pointer",
            onclick: move |_| restart_open.set(true),
            Power{ size: 20, stroke_width: 2 }
          }
          button {
            class: "aspect-square cursor-pointer",
            onclick: move |_| recording_open.set(true),
            Archive{ size: 20, stroke_width: 2 }
          }
          button {
            class: "aspect-square cursor-pointer",
            onclick: move |_| settings_open.set(true),
            Cog{ size: 20, stroke_width: 2 }
          }
        }
        TableEntry {label: "Connection", text: "{connection_status}"}
        // TableEntry {label: "IP Address*", text: metadata.ip}
        // TableEntry {label: "Primary Port*", text: "{metadata.port}"}
        TableEntry {label: "Stream Port", text: "{metadata.stream_port}"}
        // TableEntry {label: "Stream Interval", text: "{metadata.stream_interval_ms}ms"}
        TableEntry {label: "PSRAM Use", text: "{psram_used_kb:.1}/{psram_total_kb:.1}kb ({psram_percent:.1}%)"}
        TableEntry {label: "Heap Use", text: "{heap_used_kb:.1}/{heap_total_kb:.1}kb ({heap_percent:.1}%)"}
        TableEntry {label: "Flash Use", text: "{flash_used_kb:.1}/{flash_total_kb:.1}kb ({flash_percent:.1}%)"}
        TableEntry {label: "Internal Temperature", text: "{metadata.temperature}°C"}
        div {
          class: "flex flex-row justify-between items-center self-stretch gap-1.25",
          TableEntry {label: "Left/Right m", text: "{metadata.left_m}m"}
          TableEntry {label: "", text: "{metadata.right_m}m"}
        }
        div {
          class: "flex flex-row justify-between items-center self-stretch gap-1.25",
          TableEntry {label: "Left/Right m/s", text: "{metadata.left_m_per_s}m/s"}
          TableEntry {label: "", text: "{metadata.right_m_per_s}m/s"}
        }
        TableEntry {label: "IMU rad/s", text: "{metadata.imu_rad_per_s} rad/s"}
        TableEntry {label: "Filtered deg", text: "{filtered_deg}°"}
        Battery {voltage: voltage, maxvoltage: max_voltage}
      }
    }
  }
}

#[component]
fn TableEntry(label: String, text: String) -> Element {
  rsx! {
    div {
      class: "flex flex-row justify-start items-start text-xs gap-2.5 pb-1.25 self-stretch text-txt-muted",
      h1 {
        class: "select-none",
        "{label}:"
      },
      p {
        class: "font-mono",
        {text}
      }
    }
  }
}

#[component]
fn Battery(voltage: f32, maxvoltage: f32) -> Element {
  let VOLTAGE_CURVE: [(f32, f32); 11] = [
    (3.27, 0.00),
    (3.61, 0.05),
    (3.69, 0.10),
    (3.71, 0.15),
    (3.73, 0.20),
    (3.77, 0.30),
    (3.79, 0.40),
    (3.84, 0.50),
    (3.87, 0.60),
    (3.95, 0.70),
    (4.20, 1.00),
  ];

  let cells = (maxvoltage / 4.2).round().max(1.0);
  let per_cell_voltage = voltage / cells;
  let percent = match VOLTAGE_CURVE
    .iter()
    .position(|&(v, _)| per_cell_voltage < v)
  {
    Some(0) => 0.0,
    None => 1.0,
    Some(i) => {
      let (v0, p0) = VOLTAGE_CURVE[i - 1];
      let (v1, p1) = VOLTAGE_CURVE[i];
      p0 + (per_cell_voltage - v0) / (v1 - v0) * (p1 - p0)
    }
  };

  let right = (1.0 - percent) * 100.0;
  let accent_line = if percent >= 0.2 {
    "var(--color-line)"
  } else {
    "var(--color-error)"
  };

  let bg_class = if percent >= 0.5 {
    "bg-ok"
  } else if percent >= 0.2 {
    "bg-warn"
  } else {
    "bg-error"
  };

  rsx! {
    div {
      class: "relative flex-1 self-stretch flex flex-row justify-center items-center pt-1.25 pb-2.5 gap-0.5",
      div {
        class: "relative overflow-clip flex-1 self-stretch border transition-colors rounded-2xl flex justify-center items-center",
        border_color: accent_line,
        p {
          class: "relative text-center font-bold text-xl rounded-xl bg-black/25 p-2.5 font-mono z-10 select-none",
          "{voltage}V"
        }
        div {
          class: "absolute left-0 top-0 bottom-0 {bg_class} transition-[right,background-color] z-5",
          right: "{right}%"
        }
      }
      div {
        class: "relative w-1 h-1/5 transition-colors rounded-r-full",
        background_color: accent_line
      }
    }
  }
}
