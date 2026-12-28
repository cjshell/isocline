#!/usr/bin/env python3
"""Check standalone C/C++ formatting, header amalgamation, and metadata."""

from __future__ import annotations

import argparse
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
STANDALONE_DIRS = ("examples", "tests")
C_EXTENSIONS = {".c", ".cc", ".cpp", ".h", ".hpp"}
USES_RE = re.compile(r"^\s*-?\s*uses:\s*([^\s#]+)", re.M)
PINNED_SHA_RE = re.compile(r"^[^@]+@[0-9a-f]{40}$")


def collect_standalone_sources() -> list[Path]:
    files: list[Path] = []
    for dirname in STANDALONE_DIRS:
        base = ROOT / dirname
        if not base.exists():
            continue
        for path in sorted(base.rglob("*")):
            if path.is_file() and path.suffix in C_EXTENSIONS:
                files.append(path)
    return files


def check_formatting(clang_format: str, fix: bool) -> list[str]:
    files = collect_standalone_sources()
    if not files:
        return []
    cmd = [clang_format, "-i"] if fix else [clang_format, "--dry-run", "--Werror"]
    cmd.extend(str(p) for p in files)
    result = subprocess.run(cmd, cwd=ROOT, text=True, capture_output=True, check=False)
    if result.returncode != 0:
        detail = (result.stderr or result.stdout).strip()
        return [f"clang-format check failed:\n{detail}"]
    return []


def check_metadata() -> list[str]:
    errors: list[str] = []

    version_path = ROOT / "VERSION"
    if not version_path.is_file():
        errors.append("Missing VERSION file.")
    else:
        version = version_path.read_text(encoding="utf-8").strip()
        if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
            errors.append(f"VERSION must match X.Y.Z, found: {version!r}")

    commit_path = ROOT / "CJSH_COMMIT"
    if not commit_path.is_file():
        errors.append("Missing CJSH_COMMIT file.")
    else:
        commit = commit_path.read_text(encoding="utf-8").strip()
        if not re.fullmatch(r"[0-9a-f]{40}", commit):
            errors.append(f"CJSH_COMMIT must contain a 40-hex commit SHA, found: {commit!r}")

    for workflow in sorted((ROOT / ".github/workflows").glob("*.yml")):
        text = workflow.read_text(encoding="utf-8")
        for match in USES_RE.finditer(text):
            ref = match.group(1)
            if ref.startswith("./"):
                continue
            if not PINNED_SHA_RE.match(ref):
                rel = workflow.relative_to(ROOT).as_posix()
                errors.append(f"{rel}: action reference must pin a full 40-hex SHA: {ref}")

    return errors


def check_amalgamation() -> list[str]:
    result = subprocess.run(
        [sys.executable, str(ROOT / "tools/amalgamate.py"), "--check"],
        cwd=ROOT,
        text=True,
        capture_output=True,
        check=False,
    )
    if result.returncode != 0:
        detail = (result.stderr or result.stdout).strip()
        return [f"amalgamate check failed: {detail}"]
    return []


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fix", action="store_true", help="format standalone C/C++ files in place")
    parser.add_argument(
        "--clang-format",
        default=shutil.which("clang-format") or "clang-format",
        help="path to clang-format binary",
    )
    parser.add_argument(
        "--skip-format",
        action="store_true",
        help="skip clang-format check when clang-format is unavailable",
    )
    args = parser.parse_args(argv)

    errors: list[str] = []
    errors.extend(check_metadata())
    errors.extend(check_amalgamation())

    if not args.skip_format:
        if shutil.which(args.clang_format) or Path(args.clang_format).is_file():
            errors.extend(check_formatting(args.clang_format, args.fix))
        else:
            errors.append(f"clang-format not found: {args.clang_format}")

    if errors:
        for err in errors:
            print(err, file=sys.stderr)
        return 1

    print("All standalone lint checks passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
