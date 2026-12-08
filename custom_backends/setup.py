from pathlib import Path
import subprocess
import sys


def get_configured_backends(backends_file: Path) -> list[str]:
    if not backends_file.exists():
        return []

    backends: list[str] = []
    for raw_line in backends_file.read_text(encoding="utf-8").splitlines():
        line = raw_line.split("#", 1)[0].strip()
        if line and line not in backends:
            backends.append(line)
    return backends


def get_expected_library(backend_dir: Path, name: str) -> Path:
    if sys.platform.startswith("win"):
        return backend_dir / f"{name}.dll"
    return backend_dir / f"lib{name}.so"


def main() -> None:
    root_dir = Path(__file__).resolve().parent
    backends_file = root_dir / "backends.txt"

    backends = get_configured_backends(backends_file)
    if not backends:
        print("No custom backends listed in backends.txt.")
        sys.exit(0)

    for name in backends:
        backend_dir = root_dir / name
        if not backend_dir.is_dir():
            print(
                f"[ERROR] Backend folder not found: {backend_dir}", file=sys.stderr)
            sys.exit(1)

        setup_script = backend_dir / "setup.py"
        if setup_script.exists():
            print(f"[{name}] Running CI setup...")
            result = subprocess.run(
                [sys.executable, str(setup_script)],
                cwd=backend_dir,
            )

            if result.returncode != 0:
                print(
                    f"[ERROR] Setup failed for backend '{name}' (exit code {result.returncode})", file=sys.stderr)
                sys.exit(1)
        else:
            print(f"[{name}] No setup.py found, skipping setup.")

        expected_lib = get_expected_library(backend_dir, name)
        if not expected_lib.is_file():
            print(
                f"[ERROR] Expected library not found: {expected_lib}", file=sys.stderr)
            sys.exit(1)

    print("All custom backend setups completed successfully.")
    sys.exit(0)


if __name__ == "__main__":
    main()