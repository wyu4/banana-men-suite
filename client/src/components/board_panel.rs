use dioxus::prelude::*;

#[component]
pub fn BoardPanel(#[props(default)] class: String) -> Element {
  rsx! {
    div {
      class: "widget place-items-center p-2.5 {class}",
      div {
        class: "relative rounded-xl bg-black/10 h-full w-full flex flex-col justify-start items-center divide-y pt-2.5 px-2.5 gap-1.25 divide-line",
        TableEntry {label: "IPv4", text: "10.0.0.2"}
        TableEntry {label: "Primary Port", text: "80"}
        TableEntry {label: "Stream Port", text: "81"}
        TableEntry {label: "Stream Interval", text: "100ms"}
        TableEntry {label: "PSRAM Usage", text: "0/0"}
        TableEntry {label: "Heap Usage", text: "0/0"}
        TableEntry {label: "Flash Usage", text: "0/0"}
        TableEntry {label: "Internal Temperature", text: "33°C"}
        Battery {voltage: 11.4, maxvoltage: 12.6}
      } 
    }
  }
}

#[component]
fn TableEntry(label: String, text: String) -> Element {
  rsx! {
    div {
      class: "flex flex-row justify-start items-start text-sm gap-2.5 pb-1.25 self-stretch text-txt-muted",
      h1 {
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
  let bg_class = if percent >= 0.5 {
    "bg-ok"
  } else if percent >= 0.2 {
    "bg-warn"
  } else {
    "bg-error"
  };

  rsx! {
    div {
      class: "relative flex-1 self-stretch flex flex-row justify-center items-center p-2.5 gap-0.5",
      div {
        class: "relative overflow-clip flex-1 self-stretch border border-line rounded-2xl flex justify-center items-center",
        p {
          class: "relative text-center font-bold text-xl rounded-xl bg-black/25 p-2.5 font-mono z-10",
          "{voltage}V"
        }
        div {
          class: "absolute left-0 top-0 bottom-0 {bg_class} transition-[right] z-5",
          right: "{right}%"
        }
      }
      div {
        class: "relative w-1 h-1/5 bg-line rounded-r-full"
      }
    }
  }
}
