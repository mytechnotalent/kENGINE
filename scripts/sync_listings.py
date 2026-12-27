#!/usr/bin/env python3
"""Resync a lesson chapter's C listings with its sources.

Every fenced block that starts with "// src/<name>" (or tools/, tests/) has
its body replaced by the current file from the first #include/#ifndef line
onward. Lines before that anchor are kept. A listing whose source does not
exist is reported and makes the script fail.

Usage: python3 scripts/sync_listings.py lessons/0x87-weapon-switching
"""

import pathlib
import re
import sys

sys.dont_write_bytecode = True
from check import chapter_of, find_lessons  # noqa: E402

BLOCK = re.compile(r"^```c\n// ((?:src|tools|tests)/\S+)\n(.*?)^```", re.S | re.M)


def anchor(lines):
    """Index of the first #include/#ifndef line, or 0."""
    for i, line in enumerate(lines):
        if line.startswith(("#include", "#ifndef")):
            return i
    return 0


def sync(lesson: pathlib.Path) -> tuple[int, int]:
    """Rewrite one chapter; return how many listings changed and are missing."""
    readme = chapter_of(lesson)
    text = readme.read_text()
    changed = missing = 0

    def repl(match):
        nonlocal changed, missing
        name, block = match.group(1), match.group(2)
        src = lesson / name
        if not src.is_file():
            print(f"{readme}: listing {name} has no such file")
            missing += 1
            return match.group(0)
        src_lines = src.read_text().splitlines()
        block_lines = block.splitlines()
        body = block_lines[: anchor(block_lines)] + src_lines[anchor(src_lines):]
        changed += body != block_lines
        return "```c\n// " + name + "\n" + "\n".join(body) + "\n```"

    new = BLOCK.sub(repl, text)
    if new != text:
        readme.write_text(new)
    return changed, missing


def main() -> int:
    """Sync every given lesson chapter."""
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    total = absent = 0
    for lesson in find_lessons(sys.argv[1:]):
        changed, missing = sync(lesson)
        total, absent = total + changed, absent + missing
    print(f"{total} listings synced")
    return 1 if absent else 0


if __name__ == "__main__":
    sys.exit(main())
