# pyright: reportUndefinedVariable=false
import inspect
import os

# Get environment paths
Import("env")
include_dir = os.path.join(env.subst("$PROJECT_DIR"), "include")
frontend_dir = os.path.join(env.subst("$PROJECT_DIR"), "frontend")
index_html = os.path.join(frontend_dir, "index.html")
index_css = os.path.join(frontend_dir, "index.css")
index_js = os.path.join(frontend_dir, "index.js")
artifact = os.path.join(include_dir, "Frontend.h")
script_name = os.path.relpath(inspect.getframeinfo(inspect.currentframe()).filename, env.subst("$PROJECT_DIR"))

def escape(s: str):
  return s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")

# Get source code
index_html_content = ""
index_css_content = ""
index_js_content = ""
if not os.path.isfile(index_html):
  print(f"Could not find {index_html}")
  exit(1)
  
if not os.path.isfile(index_css):
  print(f"Could not find {index_css}")
  exit(1)
  
if not os.path.isfile(index_js):
  print(f"Could not find {index_js}")
  exit(1)


print(f"Reading {index_html}")
with open(index_html, "r", encoding="utf-8") as f:
  index_html_content = escape(f.read());
  
print(f"Reading {index_css}")
with open(index_css, "r", encoding="utf-8") as f:
  index_css_content = escape(f.read());

print(f"Reading {index_js}")
with open(index_js, "r", encoding="utf-8") as f:
  index_js_content = escape(f.read());

# Code template
content = f"""
// This file is auto-maintained by '{script_name}' prior to each compilation.
// Please do not touch this file.

// Estimated file sizes:
// INDEX_HTML: {len(index_html_content) / 1000}kb
// INDEX_CSS: {len(index_css_content) / 1000}kb
// INDEX_JS: {len(index_js_content) / 1000}kb

#pragma once

namespace Frontend {{
  constexpr char INDEX_HTML[] = \"{index_html_content}\";
  constexpr char INDEX_CSS[] = \"{index_css_content}\";
  constexpr char INDEX_JS[] = \"{index_js_content}\";
}}
""".strip()

# Write to file
with open(artifact, "w", encoding="utf-8") as f:
  f.write(content)
  print(f"Wrote frontend code to {artifact}")