declare type BoardMetadata = {
  serverPort: number;
  streamPort: number;
  streamIntervalMs: number;
  freePSRAM: number;
  totalPSRAM: number;
  freeHeap: number;
  totalHeap: number;
  freeFlash: number;
  totalFlash: number;
  temperatureCelsius: number;
  build: {
    git_branch: str;
    git_hash: str;
    git_author: str;
    git_date: str;
    git_message: str;
    git_tree: str;
    git_changes_are_committed: bool;
    build_date: str;
    changed_files: str[];
  };
};
