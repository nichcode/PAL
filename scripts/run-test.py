#!/usr/bin/env python3

import os
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path


def worker(info: tuple) -> tuple:
    """Worker that runs a test application"""

    program, name = info
    result = subprocess.run(
        [str(program)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    return name, result.returncode


def main() -> None:
    root_dir = Path(__file__).resolve().parents[1]
    path = root_dir / "build/tests.json"
    os.chdir(root_dir)

    if not os.path.exists(path):
        print(f"Failed to find tests.json: {path}")
        sys.exit(1)

    buildpath = root_dir / "bin/debug"
    if len(sys.argv) > 1:
        if sys.argv[1] == "release":
            buildpath = root_dir / "bin/release"

    with open(path, "r") as file:
        files = json.load(file)

    print(f"Found {len(files)} tests. Running parallel...\n")

    extention = ""
    if sys.platform == "win32":
        extention = ".exe"

    passed = 0
    failed = 0

    with ThreadPoolExecutor() as pool:
        workers = []
        for f in files:
            program = buildpath / (f + extention)
            info = (program, f)
            workers.append(pool.submit(worker, info))

        for w in as_completed(workers):
            name, code = w.result()
            if code == 0:
                print(f"{name}: PASSED")
                passed += 1
            else:
                print(f"{name}: FAILED")
                failed += 1

    print("")
    print(f"Test: {len(files)}")
    print(f"Passed: {passed}")
    print(f"Failed: {failed}")

    sys.exit(1 if failed > 0 else 0)


if __name__ == "__main__":
    main()