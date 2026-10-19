import { useEffect, useState } from "react";
import FeedWidget from "./widgets/Feed";
import { HOST, isDev, METADATA_API, PORT } from "./utils/api-helpers";

export default function App() {
  const [boardState, setBoardState] = useState<BoardMetadata | null>();

  useEffect(() => {
    if (isDev) {
      console.log(
        `This is a development environment. Host [${HOST}] and port [${PORT}] will be used in APIs.`,
      );
    }
  }, []);

  const updateMetadata = () => {
    fetch(METADATA_API, {
      method: "GET",
      cache: "no-store",
    })
      .then((v) => v.json())
      .then((parsed) => {
        setBoardState(parsed as BoardMetadata);
      })
      .catch((reason) => {
        console.error(
          `Could not get board metadata [${METADATA_API}]: ${reason}`,
        );
      });
  };

  useEffect(() => {
    updateMetadata();
  }, []);

  return (
    <main className="bg-bg min-h-screen">
      <div className="relative flex flex-row p-1 gap-1">
        <div className="relative flex flex-col gap-1">
          <FeedWidget port={boardState?.streamPort} />
        </div>
      </div>
    </main>
  );
}
