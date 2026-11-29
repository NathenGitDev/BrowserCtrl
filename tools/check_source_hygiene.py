#!/usr/bin/env python3
"""Check text-file encoding and source hygiene without requiring the CEF SDK."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
TEXT_SUFFIXES = {
    ".cpp",
    ".h",
    ".cmake",
    ".py",
    ".yml",
    ".yaml",
    ".json",
    ".md",
    ".txt",
}
SOURCE_SUFFIXES = {".cpp", ".h", ".cmake", ".py", ".yml", ".yaml", ".json"}
EXPLICIT_FILES = {
    "CMakeLists.txt",
    ".clang-format",
    ".editorconfig",
    ".gitignore",
}
IGNORED_DIRECTORIES = {".git", ".vs", "build", "out"}

FILES = {
    path
    for path in ROOT.rglob("*")
    if path.is_file()
    and not any(part in IGNORED_DIRECTORIES for part in path.relative_to(ROOT).parts)
    and (path.suffix.lower() in TEXT_SUFFIXES or path.name in EXPLICIT_FILES)
}

errors = []
for path in sorted(FILES):
    data = path.read_bytes()
    relative = path.relative_to(ROOT)

    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        errors.append(f"{relative}: file is not valid UTF-8")
        continue

    if data and not data.endswith(b"\n"):
        errors.append(f"{relative}: missing final newline")

    if path.suffix.lower() in SOURCE_SUFFIXES or path.name == "CMakeLists.txt":
        for line_number, line in enumerate(text.splitlines(), start=1):
            if line.rstrip(" \t") != line:
                errors.append(f"{relative}:{line_number}: trailing whitespace")

if errors:
    print("\n".join(errors))
    sys.exit(1)

print(f"Source hygiene passed for {len(FILES)} text files.")
