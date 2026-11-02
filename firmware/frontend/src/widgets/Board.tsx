import { forwardRef } from "react";

const BoardWidget = forwardRef<
  HTMLDivElement,
  DivAttributes & {
    metadata?: BoardMetadata;
  }
>(({ metadata }, fr) => {
  return (
    <div
      ref={fr}
      className="relative flex flex-col bg-card rounded-xl p-5 gap-2 justify-center items-center w-[30rem] overflow-clip"
    >
      <Entry
        name="Main Port"
        value={metadata ? `PORT ${metadata.serverPort}` : "..."}
      />
      <Line />
      <Entry
        name="Stream Port"
        value={metadata ? `PORT ${metadata.streamPort}` : "..."}
      />
      <Line />
      <Entry
        name="Board Temperature"
        value={metadata ? `${metadata.temperatureCelsius} °C` : "..."}
      />
      <Line />
      <Entry
        name="PSRAM Usage"
        value={
          metadata
            ? formatUsage(metadata.freePSRAM, metadata.totalPSRAM)
            : "..."
        }
      />
      <Line />
      <Entry
        name="Heap Usage"
        value={
          metadata ? formatUsage(metadata.freeHeap, metadata.totalHeap) : "..."
        }
      />
      <Line />
      <Entry
        name="Flash Usage"
        value={
          metadata
            ? formatUsage(metadata.freeFlash, metadata.totalFlash)
            : "..."
        }
      />
    </div>
  );
});

const formatUsage = (free: number, total: number) => {
  free = free / 1000;
  total = total / 1000;
  const used = total - free;
  return `${used.toFixed(2)} / ${total.toFixed(2)} kb (${((used * 100) / total).toFixed(2)}%)`;
};

const Line = () => {
  return <div className="relative w-full bg-border h-[1px]" />;
};

const Entry = ({ name, value }: { name: string; value: any }) => {
  return (
    <div className="relative w-full flex flex-row gap-2 justify-start items-center">
      <h2>
        <b>{name}</b>
      </h2>
      <p>-</p>
      <p>{value}</p>
    </div>
  );
};

export default BoardWidget;
