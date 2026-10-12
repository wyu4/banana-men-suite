# pyright: reportUndefinedVariable=false
import os
import shutil

Import("env")

include_dir = os.path.join(env.subst("$PROJECT_DIR"), "include")
credentials_file = os.path.join(include_dir, "Credentials.h")
example_file = os.path.join(include_dir, "Credentials.example.h")

if not os.path.isfile(credentials_file):
  if not os.path.isfile(example_file):
      raise FileNotFoundError(f"Cannot create Credentials.h: {example_file} not found")
  shutil.copyfile(example_file, credentials_file)
  print(f"Created {credentials_file} from Credentials.example.h. Fill in your credentials.")
