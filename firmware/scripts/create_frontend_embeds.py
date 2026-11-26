# pyright: reportUndefinedVariable=false
import inspect
import os
from pathlib import Path
from shutil import which
import subprocess
import gzip

LOAD_ENABLED: bool = False

# Get environment paths
Import("env")
include_dir = os.path.join(env.subst("$PROJECT_DIR"), "include")
frontend_dir = os.path.join(env.subst("$PROJECT_DIR"), "frontend")
build_dir = os.path.join(frontend_dir, "artifacts")
index_html = os.path.join(build_dir, "index.html")
index_css = os.path.join(build_dir, "index.css")
index_js = os.path.join(build_dir, "index.js")
artifact = os.path.join(include_dir, "Frontend.h")
script_name = os.path.relpath(inspect.getframeinfo(inspect.currentframe()).filename, env.subst("$PROJECT_DIR"))

CONTENT_TYPES = {
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
}

TOP = f"""
// This file is auto-maintained by 'scripts/create_frontend_embeds.py' prior to each compilation.
// Please do not touch this file.

#pragma once 
""".strip()

NAMESPACE = """
namespace Frontend
""".strip()

STRUCT = f"""
  struct SourceFile {{
    const char* path;
    const unsigned char* source;
    const char* content_type;
    const size_t length;
  }};
"""

FILE_VAR = "const SourceFile FILES[]"
COUNT_VAR = "const size_t COUNT"
ENCODING_VAR = "const char *ENCODING = \"gzip\";"

default_content = f"""
{TOP}

// NPM could not build the frontend code.

{NAMESPACE} {{
{STRUCT}
  {ENCODING_VAR}
  {FILE_VAR} = {{ nullptr }};
  
  {COUNT_VAR} = 0;
}}
"""

def content_type(p: Path):
  return CONTENT_TYPES.get(p.suffix.lower(), "text/plain; charset=utf-8")

def escape(s):
  return str(s).replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("?", "\\?")

def run(args: list[str]):
    return subprocess.check_output(args=args, cwd=frontend_dir).decode("utf-8").strip()
  
def write_default():
  try:
    with open(artifact, "x", encoding="utf-8") as f:
      f.write(default_content)
  except FileExistsError:
    print(f"\tExisting build file [{artifact}] was found. Not writing.")

def main():
  print("\n=====================")
  
  if not LOAD_ENABLED:
    print("Loading frontend files was disabled.")
    write_default()
    return

  print("Verifying npm...")
  if not which("npm"):
    print("WARNING >> npm is not installed, could not update the frontend build.")
    write_default()
    return

  # Build and get sources
  print("Building...")
  try:
    # print(run(["npm", "install"]))
    print(run(["npm", "run", "build"]))
  except subprocess.CalledProcessError as e:
    print("WARNING >> npm failed to install or build source code: ", e)
    write_default()
    return

  if not os.path.isdir(build_dir):
    print("WARNING >> npm failed to build the frontend files.")
    return

  print("Reading build files...")
  source_paths = [p for p in Path(build_dir).rglob("*") if p.is_file()]
  source_bytes: list[bytes] = []

  for p in source_paths:
    with open(file=os.path.join(build_dir, p), mode="rb") as f:
      source = f.read()
      print(f"> Read {len(source)} bytes from {p}")
      
      source_bytes.append(gzip.compress(source))
      
  print("> Creating embeded variables...")
  embeded_variables = ""
  embeded_structs = ""
  file_sizes = "/* Content sizes:\n"
  for i in range(len(source_paths)):
    str_path = escape(source_paths[i].relative_to(build_dir))
    if str_path == "index.html":
      str_path = ""
      
    if i > 0:
      embeded_structs += ","
      
    src = source_bytes[i]
    length = len(src)
    path_name = f"PATH_{i}"
    src_name = f"FILE_{i}"
    type_name = f"T_{i}"
    stringified_bytes = ','.join(f'0x{b:02x}' for b in src)
    embeded_variables += f"\n  const char {path_name}[] = \"/{str_path}\";"
    embeded_variables += f"\n  const unsigned char {src_name}[] = {{{stringified_bytes}}};"
    embeded_variables += f"\n  const char {type_name}[] = \"{content_type(source_paths[i])}\";"
    embeded_structs += f"{{.path={path_name},.source={src_name},.content_type={type_name},.length={length}}}"
    file_sizes += f"* [/{str_path}]: {(length / 1000):.2f} kb\n"
    
  file_sizes += "*/\n"

  # Code template
  content = f"""
{TOP}

{file_sizes}
{NAMESPACE} {{
  {ENCODING_VAR}
{STRUCT}
  
  {embeded_variables}
    
  {FILE_VAR} = {{{embeded_structs}}};
  {COUNT_VAR} = {len(source_bytes)};
}}
""".strip()

  with open(file=artifact, mode="w", encoding="utf-8") as f:
    f.write(content)
    print(f"Wrote to {artifact}")
    
  print("=====================\n")
  
main()