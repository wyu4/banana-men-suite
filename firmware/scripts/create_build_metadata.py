# pyright: reportUndefinedVariable=false
from datetime import datetime
import inspect
import os
from shutil import which
import subprocess

# Get environment paths
Import("env")
include_dir = os.path.join(env.subst("$PROJECT_DIR"), "include")
credentials_file = os.path.join(include_dir, "BuildMetadata.h")
script_name = os.path.relpath(inspect.getframeinfo(inspect.currentframe()).filename, env.subst("$PROJECT_DIR"))

def run(args: list[str]):
  return subprocess.check_output(args=args, cwd=env.subst("$PROJECT_DIR")).decode("utf-8").strip()

def escape(s: str):
  return s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")

# Get GitHub metadata using Git
git_fetched = False
current_branch = "Git not installed"
commit_hash = "Git not installed"
commit_author = "Git not installed"
commit_date = "Git not installed"
commit_message = "Git not installed"
current_url = "Git not installed"
uncommitted_files = []
uncommitted_init = "nullptr"
build_date = datetime.now().astimezone().isoformat()

if which("git") is not None:
  commit_hash, commit_author, commit_date, commit_message = escape(run(
    ["git", "log", "-1", "--pretty=format:%H%x00%an%x00%aI%x00%s"]
  )).split("\x00")
    
  current_branch = escape(run(["git", "branch", "--show-current"]))

  current_url = escape(run(["git", "config", "--get", "remote.origin.url"])).removesuffix(".git") + "/tree/" + commit_hash

  uncommitted_files = sorted(set(
    run(["git", "diff", "--name-only", "HEAD", "--", "."]).splitlines()
    + run(["git", "ls-files", "--others", "--exclude-standard", "--full-name", "--", "."]).splitlines()
  ))
  uncommitted_init = ",".join(f"\\\"{escape(f)}\\\"" for f in uncommitted_files) or ""
  
  git_fetched = True
else:
  print("Could not read Git metadata. Please make sure the Git command line is installed.")

# Print received data
print("\n=====================")
print("Current Git metadata:")
print(f"> Branch: \"{current_branch}\"")
print(f"> Hash: {commit_hash}")
print(f"> Author: \"{commit_author}\"")
print(f"> Date: {commit_date}") # ISO 8601
print(f"> Message: \"{commit_message}\"")
print(f"> Tree: \"{current_url}\"")
print(f"> Uncommited: {uncommitted_files}")
print(f"> Build: {build_date}")
print()

# Create source code for generated file
extra_comment = "\n\n// There was trouble fetching the GitHub metadata while building." if not git_fetched else ""
content = f"""
// This file is auto-maintained by '{script_name}' prior to each compilation.
// Please do not touch this file.{extra_comment}

#pragma once

namespace BuildMetadata {{
  constexpr char GIT_BRANCH[] = \"{current_branch}\";
  constexpr char GIT_HASH[] = \"{commit_hash}\";
  constexpr char GIT_AUTHOR[] = \"{commit_author}\";
  constexpr char GIT_DATE[] = \"{commit_date}\";
  constexpr char GIT_MESSAGE[] = \"{commit_message}\";
  constexpr char GIT_TREE[] = \"{current_url}\";
  constexpr char GIT_UNCOMMITTED[] = \"[{uncommitted_init}]\";
  constexpr bool GIT_CHANGES_ARE_COMMITTED = {str(len(uncommitted_files) == 0).lower()};
  constexpr char BUILD_DATE[] = \"{build_date}\";
}}
""".strip()

# temp = "\t" + content.replace('\n', '\n\t')
# print(f"Writing to {credentials_file}:\n{temp}\n")

# Write code to file
with open(credentials_file, "w", encoding="utf-8") as file:
  file.write(content)
  print(f"Wrote to {credentials_file}")
print("=====================\n")