#!/usr/bin/env python3
"""Complete the @param and @return tags of existing function doc blocks.

For every doc block above a function this puts one @param per argument (or
"@param none") in order, then one @return ("none" for void). Existing
descriptions are kept, also when they run over several lines. A missing
description becomes TODO, which check.py reports until a person writes it.
Tags for parameters that no longer exist are removed and printed.

Usage: python3 scripts/fix_docs.py lessons/0x86-reload-animation
"""

import pathlib
import re
import sys

sys.dont_write_bytecode = True
from check import doc_block, functions  # noqa: E402

TAG = re.compile(r"^\s*\*\s*@(param|return)\b[ \t]*(\S*)")


def split_block(body):
    """Split a doc body into prose lines, param tags and return tags."""
    text, params, returns, current = [], {}, [], None
    for line in body:
        tag = TAG.match(line)
        if tag and tag.group(1) == "param":
            name = re.sub(r"\[.*|[,:]$", "", tag.group(2))
            current = params.setdefault(name, [])
        elif tag:
            returns.append([])
            current = returns[-1]
        elif line.strip() == "*" or re.match(r"^\s*\*\s*@", line):
            current = None
        (text if current is None else current).append(line)
    while text and text[-1].strip() == "*":
        text.pop()
    return text, params, returns


def complete(block, func):
    """The completed block and the names of the tags it dropped."""
    text, params, returns = split_block(block[1:-1])
    tags = []
    for name in func.params or ["none"]:
        todo = "" if name == "none" else " TODO"
        tags += params.pop(name, [f" * @param {name}{todo}"])
    default = "none" if func.returns == "void" else f"TODO {func.returns}"
    tags += returns[0] if returns else [f" * @return {default}"]
    return [block[0], *text, " *", *tags, block[-1]], [n for n in params if n != "none"]


def normalize(path):
    """Rewrite one file and return how many doc blocks changed."""
    text = path.read_text()
    lines, changed = text.splitlines(), 0
    for func in reversed(functions(text)):
        where = doc_block(lines, func.start)
        if not where or where[1] - where[0] < 2:
            continue
        old = lines[where[0] : where[1]]
        new, dropped = complete(old, func)
        if new != old:
            lines[where[0] : where[1]] = new
            changed += 1
        for name in dropped:
            print(f"{path}: {func.name}: removed @param {name}")
    if changed:
        path.write_text("\n".join(lines) + "\n")
    return changed


def main():
    """Normalize every .c/.h file under the given paths."""
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    changed = 0
    for root in map(pathlib.Path, sys.argv[1:]):
        files = [root] if root.is_file() else sorted(root.rglob("*.[ch]"))
        changed += sum(normalize(f) for f in files)
    print(f"{changed} doc blocks normalized")
    return 0


if __name__ == "__main__":
    sys.exit(main())
