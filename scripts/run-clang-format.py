#!/usr/bin/env python3

from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys

SOURCE_DIRS = [
    "src",
    "include",
    "tests",
    "tools/abi-dump"
]

EXTENSIONS = ("*.c", "*.h")


def worker(info) -> int:
    """Worker that runs clang-format for a file."""
    file, check = info
    cmd = ["clang-format"]
    if check:
        cmd.extend(["--dry-run", "--Werror"])
    else:
        cmd.append("-i")

    cmd.append(file)
    result = subprocess.run(cmd, shell=False, capture_output=True, text=True)

    if result.stdout:
        print(result.stdout, end="", flush=True)

    if result.stderr:
        print(result.stderr, end="", file=sys.stderr, flush=True)

    return result.returncode


def collect_files(root_dir: Path) -> list[str]:
    """Recursively collect .c and .h files from SOURCE_DIRS."""
    files = set()
    for rel_dir in SOURCE_DIRS:
        base_dir = root_dir / rel_dir
        if not base_dir.exists():
            print(f"Warning: Directory not found: {base_dir}", file=sys.stderr)
            continue

        for ext in EXTENSIONS:
            for file_path in base_dir.rglob(ext):
                files.add(str(file_path.resolve()))

    return sorted(files)


def main() -> None:
    check = "check" in sys.argv[1:] or "--check" in sys.argv[1:]
    root_dir = Path(__file__).resolve().parents[1]
    files = collect_files(root_dir)

    if not files:
        print("No .c or .h files found.")
        sys.exit(0)

    print(f"Found {len(files)} targets. Running parallel...")

    workers = [(f, check) for f in files]
    with ThreadPoolExecutor() as pool:
        results = list(pool.map(worker, workers))

    if any(code != 0 for code in results):
        sys.exit(1)


if __name__ == "__main__":
    main()
