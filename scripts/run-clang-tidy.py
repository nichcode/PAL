#!/usr/bin/env python3

import os
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re

ANSI_ESCAPE = re.compile(r"\x1b\[[0-9;]*m")


def worker(info) -> None:
    """Worker that runs clang tidy for a file"""

    file, buildpath = info
    cmd = ["clang-tidy", "--quiet", "--use-color", file, "-p", buildpath]
    if sys.platform == "win32":
        cmd.append("--extra-arg=--target=x86_64-w64-mingw32")

    result = subprocess.run(cmd, shell=False, capture_output=True, text=True)

    skip = False
    output = []
    for line in result.stdout.splitlines():
        clean = ANSI_ESCAPE.sub("", line)
        if ": note: " in clean:
            skip = True
        elif ": warning: " in clean or ": error: " in clean:
            skip = False
        if not skip:
            output.append(line)

    if output:
        print("\n".join(output) + "\x1b[0m", flush=True)

    if result.stderr:
        print(result.stderr + "\x1b[0m", end="", file=sys.stderr, flush=True)


def main() -> None:
    root_dir = Path(__file__).resolve().parents[1]
    path = root_dir / "build/compile_commands.json"

    if not os.path.exists(path):
        print(f"Failed to find compile_commands.json: {path}")
        sys.exit(1)

    buildpath = os.path.dirname(path)
    with open(path, "r") as file:
        commands = json.load(file)

    files = []
    for entry in commands:
        files.append(os.path.normpath(entry["file"]))

    print(f"Found {len(files)} targets. Running parallel...")

    workers = []
    for f in files:
        workers.append((f, buildpath))

    with ThreadPoolExecutor() as pool:
        pool.map(worker, workers)


if __name__ == "__main__":
    main()
