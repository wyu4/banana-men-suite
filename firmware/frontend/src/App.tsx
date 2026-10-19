import { useEffect, useState } from "react";
import FeedWidget from "./widgets/Feed";
import { HOST, isDev, METADATA_API, PORT } from "./utils/api-helpers";
import BoardWidget from "./widgets/Board";

const REFRESH_INT_MS = 5000;

export default function App() {
  const [boardState, setBoardState] = useState<BoardMetadata | undefined>();

  useEffect(() => {
    if (isDev) {
      console.log(
        `This is a development environment. Host [${HOST}] and port [${PORT}] will be used in APIs.`,
      );
    }
  }, []);

  useEffect(() => {
    let controller: AbortController | undefined = undefined;
    let id: number | undefined = undefined;

    const updateMetadata = async () => {
      controller = new AbortController();
      const signal = controller.signal;

      try {
        const res = await fetch(METADATA_API, {
          method: "GET",
          cache: "no-store",
          signal: signal,
        });

        const parsed = await res.json();
        setBoardState(parsed as BoardMetadata);
      } catch (e) {
        console.error(`An error occurred while fetching metadata: ${e}`);
      }

      id = setTimeout(updateMetadata, REFRESH_INT_MS);
    };
    updateMetadata();

    return () => {
      if (id) clearTimeout(id);
      if (controller) controller.abort("useEffect cleanup triggered.");
    };
  }, []);

  return (
    <main className="bg-bg min-h-screen">
      <div className="relative h-full flex flex-row justify-center items-start p-10 gap-10">
        <div className="relative flex flex-col gap-10">
          <FeedWidget port={boardState?.streamPort} />
          <BoardWidget metadata={boardState} />
        </div>
      </div>
    </main>
  );
}
