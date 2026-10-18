const feed = document.getElementById("camera-feed");
const statusEl = document.getElementById("stream-status");
const memStatusEl = document.getElementById("psram-status");

function setStatus(state, text) {
  statusEl.dataset.state = state;
  statusEl.textContent = text;
}

function setMemoryStatus(current, full) {
  if (!full) {
    memStatusEl.textContent = "psram: unknown";
    return;
  }
  memStatusEl.textContent =
    "psram: " + (((full - current) / full) * 100).toFixed(2) + "% used";
}

const FIRST_FRAME_TIMEOUT_MS = 5000;
const HEARTBEAT_INTERVAL_MS = 2000;
const HEARTBEAT_TIMEOUT_MS = 1500;

let streamUrl = null;
let firstFrameTimer = null;
let connected = false;
let metadata = {};

function failStream(text) {
  clearTimeout(firstFrameTimer);
  feed.removeAttribute("src");
  setStatus("error", text);
}

function startStream() {
  setStatus("connecting", "Connecting…");
  clearTimeout(firstFrameTimer);
  firstFrameTimer = setTimeout(
    () => failStream("Stream unavailable"),
    FIRST_FRAME_TIMEOUT_MS,
  );
  feed.src = `${streamUrl}?t=${Date.now()}`;
}

async function fetch_metadata() {
  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), HEARTBEAT_TIMEOUT_MS);
  try {
    const response = await fetch("http://10.0.0.2/metadata", {
      cache: "no-store",
      signal: controller.signal,
    });
    return await response.json();
  } finally {
    clearTimeout(timer);
  }
}

async function heartbeat() {
  try {
    metadata = await fetch_metadata();
    setMemoryStatus(metadata.freePSRAM ?? 0, metadata.totalPSRAM ?? null);
    if (!connected) {
      connected = true;
      // streamUrl = `${location.protocol}//${location.hostname}:${metadata.streamPort}/`;
      streamUrl = "http://10.0.0.2:81"
      startStream();
    }
  } catch {
    if (connected || streamUrl === null) {
      connected = false;
      failStream(
        streamUrl === null ? "Unable to create stream URL" : "Connection lost",
      );
    }
  } finally {
    setTimeout(heartbeat, HEARTBEAT_INTERVAL_MS);
  }
}

feed.addEventListener("load", () => {
  clearTimeout(firstFrameTimer);
  setStatus("live", "Live");
});
feed.addEventListener("error", () => failStream("Stream unavailable"));

setStatus("connecting", "Connecting…");
heartbeat();
