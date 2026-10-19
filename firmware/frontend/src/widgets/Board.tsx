import { forwardRef } from "react";

const BoardWidget = forwardRef<
  HTMLDivElement,
  DivAttributes & {
    metadata?: BoardMetadata;
  }
>(({ metadata }, fr) => {
  const usedPSRAM = metadata ? metadata.totalPSRAM - metadata.freePSRAM : -1;

  return (
    <div
      ref={fr}
      className="relative flex flex-col bg-card rounded-xl p-5 gap-2 justify-center items-center w-[30rem] overflow-clip"
    >
      <Entry name="Main Port" value={metadata ? `PORT ${metadata.serverPort}` : "..."} />
      <Line />
      <Entry name="Stream Port" value={metadata ? `PORT ${metadata.streamPort}` : "..."} />
      <Line />
      <Entry
        name="Board Temperature (Celcius)"
        value={metadata ? `${metadata.temperatureCelsius} C°` : "..."}
      />
      <Line />
      <Entry
        name="PSRAM Usage"
        value={
          metadata
            ? `${usedPSRAM} / ${metadata.totalPSRAM} (${((usedPSRAM * 100) / metadata.totalPSRAM).toFixed(2)}%)`
            : "..."
        }
      />
    </div>
  );
});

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
