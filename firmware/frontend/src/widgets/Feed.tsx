import { forwardRef, useEffect, useRef, useState } from "react";
import { bindRefAndForwardRef } from "../utils/ref-helpers";
import { createCameraUrl } from "../utils/api-helpers";

const REFRESH_INT_MS = 2000;

const FeedWidget = forwardRef<
  HTMLDivElement,
  DivAttributes & {
    port?: number;
  }
>(({ port }, fr) => {
  const containerRef = useRef<HTMLDivElement>(null);
  const [statusState, setStatusState] = useState<
    "connecting..." | "connected" | "stream unavailable"
  >("connecting...");
  const [streamSrc, setStreamSrc] = useState<string | undefined>();

  useEffect(() => {
    if (!port) {
      setStreamSrc(undefined);
      return;
    }

    let cancelled = false;
    let controller: AbortController | undefined = undefined;
    let watchdogId: number | undefined = undefined;
    let refreshId: number | undefined = undefined;
    let lastBloburl: string | undefined = undefined;

    const findMarker = (buffer: Uint8Array, marker: number, from: number) => {
      for (let i = from; i < buffer.length - 1; i++)
        if (buffer[i] === 0xff && buffer[i + 1] === marker) return i;
      return -1;
    };

    const showFrame = (jpeg: ArrayBuffer) => {
      const blobUrl = URL.createObjectURL(
        new Blob([jpeg], { type: "image/jpeg" }),
      );
      setStreamSrc(blobUrl);
      if (lastBloburl) URL.revokeObjectURL(lastBloburl);
      lastBloburl = blobUrl;
    };

    const resetWatchdog = () => {
      if (watchdogId) clearTimeout(watchdogId);
      watchdogId = setTimeout(connect, REFRESH_INT_MS);
    };

    const onStall = () => {
      if (watchdogId) clearTimeout(watchdogId);
      controller?.abort();
      if (cancelled) return;
      setStatusState("stream unavailable");
      refreshId = setTimeout(connect, REFRESH_INT_MS);
    };

    const connect = async () => {
      setStatusState("connecting...");

      controller = new AbortController();
      const url = createCameraUrl(port);
      const signal = controller.signal;
      let hasFrame = false;

      try {
        const res = await fetch(url, {
          method: "GET",
          cache: "no-store",
          signal: signal,
        });
        if (!res.ok || !res.body) throw new Error(`HTTP CODE ${res.status}`);
        const reader = res.body!.getReader();
        let last_buffer = new Uint8Array(0);
        resetWatchdog();

        while (true) {
          const { done, value } = await reader.read();
          if (done) break;
          resetWatchdog();

          const lastLen = last_buffer.length;
          const buffer = new Uint8Array(lastLen + value.length);
          buffer.set(last_buffer);
          buffer.set(value, lastLen);
          last_buffer = buffer;

          let start: number | undefined = findMarker(last_buffer, 0xd8, 0);
          while (start >= 0) {
            const end = findMarker(last_buffer, 0xd9, start + 2);
            if (end <= -1) break;
            showFrame(last_buffer.slice(start, end + 2).buffer);
            if (!hasFrame) {
              hasFrame = true;
              setStatusState("connected");
            }
            last_buffer = last_buffer.slice(end + 2);
            start = findMarker(last_buffer, 0xd8, 0);
          }
        }
        onStall();
      } catch {
        if (!signal.aborted) onStall();
      }
    };

    connect();

    return () => {
      cancelled = true;
      controller?.abort();
      if (watchdogId) clearTimeout(watchdogId);
      if (refreshId) clearTimeout(refreshId);
      if (lastBloburl) URL.revokeObjectURL(lastBloburl);
    };
  }, [port]);

  // useEffect(() => {
  //   if (streamSrc) return;
  //   setStatusState("stream unavailable");
  // }, [streamSrc]);

  useEffect(() => {
    if (statusState === "connected") return;
  }, [statusState]);

  return (
    <div
      ref={(n) => bindRefAndForwardRef(n, fr, containerRef)}
      className="relative flex flex-col bg-card rounded-xl p-5 gap-5 justify-center items-center w-[30rem] overflow-clip"
    >
      <img
        className="relative w-full"
        draggable={false}
        src={streamSrc}
        onError={() => console.warn("Feed error!")}
        alt="Camera Stream"
      />
      <div className="status relative inline-flex items-center justify-center px-4 py-1.5 gap-2 rounded-full border border-border">
        <div
          className="aspect-square w-2 rounded-full"
          style={{
            background: `var(--${statusState === "connecting..." ? "warn" : statusState === "connected" ? "ok" : "err"})`,
          }}
        />
        <p className="text-sm leading-none">{statusState}</p>
      </div>
    </div>
  );
});

export default FeedWidget;
