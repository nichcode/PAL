#!/usr/bin/env python3

import re
import sys
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parents[1]
VUID_HEADER = Path(ROOT_DIR / "src/graphics/debug/debug_helper.h")
VUID_TABLE = Path(ROOT_DIR / "src/graphics/debug/debug_helper.c")
DEBUG_SRC = Path(ROOT_DIR / "src/graphics/debug")

# Matches printf specifiers like %u, %llu, 0x%x, %p (ignores %%)
FMT_SPEC_RE = re.compile(r"(?<!%)%(?:ll|l|h|hh|z)?[duxXp]")


def strip_comments(text: str) -> str:
    return re.sub(r"/\*.*?\*/|//.*", "", text, flags=re.S)


def parse_vuid_defs(header_text: str) -> list[str]:
    clean = strip_comments(header_text)
    enum_match = re.search(
        r"typedef\s+enum\s+DebugVuid\s*\{([^}]*)\}", clean, re.S)

    if enum_match:
        vuids = re.findall(r"\b(DEBUG_VUID_[A-Z0-9_]+)\b", enum_match.group(1))
    else:
        vuids = re.findall(
            r"^\s*#define\s+(DEBUG_VUID_[A-Z0-9_]+)\b", clean, re.M)
    return [v for v in vuids if v not in ("DEBUG_VUID_NONE", "DEBUG_VUID_COUNT", "DEBUG_VUID_MAX_ENUM")]


def parse_format_table(table_text: str) -> dict[str, str]:
    clean = strip_comments(table_text)
    entries = re.findall(
        r"\[(DEBUG_VUID_[A-Z0-9_]+)\]\s*=\s*\"((?:\\.|[^\"\\])*)\"", clean)
    return dict(entries)


def split_c_args(arg_str: str) -> list[str]:
    args, depth, current = [], 0, []
    in_str = False
    for i, ch in enumerate(arg_str):
        if ch == '"' and (i == 0 or arg_str[i - 1] != "\\"):
            in_str = not in_str

        if not in_str:
            if ch in "([{":
                depth += 1
            elif ch in ")]}":
                depth -= 1
            elif ch == "," and depth == 0:
                args.append("".join(current).strip())
                current = []
                continue
        current.append(ch)

    if current:
        args.append("".join(current).strip())
    return args


def main() -> None:
    errors = []
    defined_vuids = parse_vuid_defs(VUID_HEADER.read_text(encoding="utf-8"))
    fmt_table = parse_format_table(VUID_TABLE.read_text(encoding="utf-8"))

    for vuid in defined_vuids:
        if vuid not in fmt_table:
            errors.append(
                f"[MISSING_MSG] {vuid} is in {VUID_HEADER.name} but missing from s_VuidMessages")

    for vuid in fmt_table:
        if vuid not in defined_vuids and vuid != "DEBUG_VUID_NONE":
            errors.append(
                f"[EXTRA_MSG] {vuid} is in s_VuidMessages but not in {VUID_HEADER.name}")

    # Scan debug backend C source files for usage & argument count match
    used_vuids = set()
    call_re = re.compile(r"\bLOG_VALIDATION_ERROR\s*\(")

    for c_file in DEBUG_SRC.rglob("*.c"):
        if c_file.resolve() == VUID_TABLE.resolve():
            continue
        text = strip_comments(c_file.read_text(encoding="utf-8"))

        for vuid in re.findall(r"\b(DEBUG_VUID_[A-Z0-9_]+)\b", text):
            used_vuids.add(vuid)

        for m in call_re.finditer(text):
            idx, depth = m.end(), 1
            while idx < len(text) and depth > 0:
                if text[idx] == "(":
                    depth += 1
                elif text[idx] == ")":
                    depth -= 1
                idx += 1

            args = split_c_args(text[m.end():idx - 1])
            if len(args) >= 1:
                vuid = args[0]
                varargs = args[1:]
                if vuid in fmt_table:
                    expected_count = len(FMT_SPEC_RE.findall(fmt_table[vuid]))
                    if len(varargs) != expected_count:
                        errors.append(
                            f"[ARG_MISMATCH] {c_file}: {vuid} expects {expected_count} varargs, got {len(varargs)}"
                        )

    # Check for dead/unused VUIDs
    for vuid in defined_vuids:
        if vuid not in used_vuids:
            errors.append(
                f"[UNUSED_VUID] {vuid} is defined in {VUID_HEADER.name} but never used")

    if errors:
        for err in errors:
            print(err, file=sys.stderr)
        sys.exit(1)

    print(f"VUID verification passed.")
    sys.exit(0)


if __name__ == "__main__":
    main()
