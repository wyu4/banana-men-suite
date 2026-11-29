use dioxus::prelude::*;

use super::recording_panel::SensorEntry;

// SVG coordinate space; the SVG is stretched to its container with
// `preserveAspectRatio="none"`, and strokes use `non-scaling-stroke`.
const VIEW_W: f64 = 1000.0;
const VIEW_H: f64 = 400.0;

/// Which Y axis a series is scaled against.
#[derive(Clone, Copy, PartialEq)]
enum Axis {
  /// Left axis, auto-scaled and always including 0 (velocities).
  Primary,
  /// Right axis, auto-scaled to its own data only (voltage).
  Secondary,
}

/// One plottable value of a `SensorEntry`.
#[derive(Clone, Copy)]
struct Series {
  label: &'static str,
  color: &'static str,
  get: fn(&SensorEntry) -> f32,
  axis: Axis,
}

const SERIES: [Series; 5] = [
  Series {
    label: "Left (m/s)",
    color: "#60a5fa",
    get: |e| e.left_velocity,
    axis: Axis::Primary,
  },
  Series {
    label: "Right (m/s)",
    color: "#f472b6",
    get: |e| e.right_velocity,
    axis: Axis::Primary,
  },
  Series {
    label: "IMU (rad/s)",
    color: "#facc15",
    get: |e| e.imu_rad_per_s,
    axis: Axis::Primary,
  },
  Series {
    label: "Heading (deg)",
    color: "#c084fc",
    get: |e| e.heading_rad.to_degrees(),
    axis: Axis::Primary,
  },
  Series {
    label: "Voltage (V)",
    color: "#4ade80",
    get: |e| e.voltage,
    axis: Axis::Secondary,
  },
];

/// Min/max of the visible series on `axis` over `window`, padded by 5%.
/// `include_zero` keeps 0 in range (so velocity plots stay anchored).
fn axis_range(window: &[SensorEntry], vis: &[bool], axis: Axis, include_zero: bool) -> Option<(f64, f64)> {
  let (mut lo, mut hi) = if include_zero { (0.0_f64, 0.0_f64) } else { (f64::INFINITY, f64::NEG_INFINITY) };
  let mut any = false;
  for (s, _) in SERIES.iter().zip(vis).filter(|(s, v)| **v && s.axis == axis) {
    any = true;
    for e in window {
      let v = (s.get)(e) as f64;
      if v.is_finite() {
        lo = lo.min(v);
        hi = hi.max(v);
      }
    }
  }
  if !any {
    return None;
  }
  if !lo.is_finite() || !hi.is_finite() {
    (lo, hi) = (0.0, 0.0);
  }
  if hi - lo < 1e-6 {
    let grow = if include_zero { 1.0 } else { 0.5 };
    hi += grow;
    lo -= grow;
  }
  let pad = (hi - lo) * 0.05;
  Some((lo - pad, hi + pad))
}

#[component]
pub fn SensorGraph(entries: Signal<Vec<SensorEntry>>, #[props(default)] class: String) -> Element {
  let mut visible: Signal<[bool; SERIES.len()]> = use_signal(|| [true; SERIES.len()]);
  let mut window_s: Signal<f64> = use_signal(|| 10.0);

  // Entries within the last `window_s` seconds (relative to the newest entry),
  // plus the time window start/end in ms.
  let plot = use_memo(move || {
    let entries = entries.read();
    let window_ms = (window_s() * 1000.0).max(1.0);
    let Some(last) = entries.last() else {
      return None;
    };
    let end = last.t_ms as f64;
    let start = end - window_ms;

    // Entries are appended in time order, so scan back from the end.
    let first_idx = entries
      .iter()
      .rposition(|e| (e.t_ms as f64) < start)
      .map_or(0, |i| i + 1);
    let window: Vec<SensorEntry> = entries[first_idx..].to_vec();

    // Left axis always includes 0; right axis (voltage) fits its own data so sag is visible.
    let vis = visible();
    let (lo, hi) = axis_range(&window, &vis, Axis::Primary, true).unwrap_or((-1.0, 1.0));
    let secondary = axis_range(&window, &vis, Axis::Secondary, false);
    Some((window, start, end, lo, hi, secondary))
  });

  let plot = plot();

  rsx! {
    div {
      class: "flex flex-col gap-2.5 min-h-0 {class}",
      // Controls: series toggles + window length
      div {
        class: "self-stretch flex flex-row flex-wrap items-center gap-2.5 text-xs select-none",
        for (i, s) in SERIES.iter().enumerate() {
          button {
            key: "{s.label}",
            class: "cursor-pointer flex flex-row items-center gap-1.5 px-2 py-0.5 rounded-sm bg-black/20",
            opacity: if !visible()[i] { "0.4" },
            onclick: move |_| visible.with_mut(|v| v[i] = !v[i]),
            span {
              class: "inline-block w-2.5 h-2.5 rounded-sm",
              background_color: s.color,
            }
            "{s.label}"
          }
        }
        div {
          class: "ml-auto flex flex-row items-center gap-1.5 text-txt-muted",
          "Last"
          input {
            class: "w-14 px-1.5 font-mono bg-black/20 border border-line rounded-sm focus:outline-0 focus:ring-1 focus:ring-txt",
            r#type: "number",
            min: "1",
            step: "1",
            value: "{window_s}",
            oninput: move |e| {
              if let Ok(v) = e.value().parse::<f64>() {
                if v > 0.0 {
                  window_s.set(v);
                }
              }
            },
          }
          "s"
        }
      }
      // Plot area
      div {
        class: "self-stretch flex-1 min-h-0 flex flex-row gap-1.5 text-xs font-mono text-txt-muted tabular-nums",
        match plot {
          None => rsx! {
            div {
              class: "flex-1 flex items-center justify-center bg-black/10 rounded-sm select-none",
              "No data"
            }
          },
          Some((window, start, end, lo, hi, secondary)) => {
            let x = move |t: u64| (t as f64 - start) / (end - start) * VIEW_W;
            let y = move |v: f64| VIEW_H - (v - lo) / (hi - lo) * VIEW_H;
            let (lo2, hi2) = secondary.unwrap_or((lo, hi));
            let y2 = move |v: f64| VIEW_H - (v - lo2) / (hi2 - lo2) * VIEW_H;
            let y_for = move |axis: Axis, v: f64| match axis {
              Axis::Primary => y(v),
              Axis::Secondary => y2(v),
            };
            let zero_y = y(0.0);
            let vis = visible();
            rsx! {
              // Y axis labels
              div {
                class: "flex flex-col justify-between items-end select-none",
                p { "{hi:.2}" }
                p { "{(hi + lo) / 2.0:.2}" }
                p { "{lo:.2}" }
              }
              div {
                class: "flex-1 min-w-0 flex flex-col gap-1",
                svg {
                  class: "flex-1 min-h-0 w-full bg-black/10 rounded-sm",
                  view_box: "0 0 {VIEW_W} {VIEW_H}",
                  preserve_aspect_ratio: "none",
                  // Zero line
                  line {
                    x1: "0",
                    x2: "{VIEW_W}",
                    y1: "{zero_y}",
                    y2: "{zero_y}",
                    stroke: "currentColor",
                    stroke_opacity: "0.3",
                    stroke_dasharray: "4 4",
                    vector_effect: "non-scaling-stroke",
                  }
                  for (i, s) in SERIES.iter().enumerate() {
                    if vis[i] {
                      polyline {
                        key: "{s.label}",
                        fill: "none",
                        stroke: s.color,
                        stroke_width: "1.5",
                        stroke_linejoin: "round",
                        vector_effect: "non-scaling-stroke",
                        points: window
                          .iter()
                          .map(|e| format!("{:.1},{:.1}", x(e.t_ms), y_for(s.axis, (s.get)(e) as f64)))
                          .collect::<Vec<_>>()
                          .join(" "),
                      }
                    }
                  }
                }
                // X axis labels (seconds since start of recording)
                div {
                  class: "flex flex-row justify-between select-none",
                  p { "{start.max(0.0) / 1000.0:.1}s" }
                  p { "{end / 1000.0:.1}s" }
                }
              }
              // Right Y axis labels (voltage), only when a secondary series is shown
              if secondary.is_some() {
                div {
                  class: "flex flex-col justify-between items-start select-none",
                  color: SERIES.iter().find(|s| s.axis == Axis::Secondary).map(|s| s.color),
                  p { "{hi2:.2}" }
                  p { "{(hi2 + lo2) / 2.0:.2}" }
                  p { "{lo2:.2}" }
                }
              }
            }
          }
        }
      }
    }
  }
}
