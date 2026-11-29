#!/usr/bin/env python3
"""Check basic repository source-file hygiene without requiring the CEF SDK."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
CHECKED_SUFFIXES = {".cpp", ".h", ".cmake"}
FILES = [ROOT / "CMakeLists.txt"]
FILES.extend(
    path
    for path in (ROOT / "src").rglob("*")
    if path.is_file() and path.suffix in CHECKED_SUFFIXES
)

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

    for line_number, line in enumerate(text.splitlines(), start=1):
        if line.rstrip(" \t") != line:
            errors.append(f"{relative}:{line_number}: trailing whitespace")

if errors:
    print("\n".join(errors))
    sys.exit(1)

print(f"Source hygiene passed for {len(FILES)} files.")
