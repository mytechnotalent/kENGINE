#!/usr/bin/env python3
"""House checks for the kENGINE book.

Checks, for every lesson or only for the lessons named on the command line:

- functions are at most 8 lines, with no blank line inside
- header prototypes and static functions have a complete doc block, and its
  @param names match the real parameters in order
- printf-style raylib calls (TextFormat, TraceLog) get the right types
- chapter listings match their source files, and every source is mentioned
- links in the chapters, and in the root documents, lead somewhere

Usage:
  python3 scripts/check.py                      every lesson and root document
  python3 scripts/check.py 0x03 lessons/0x04-*  only these lessons
"""

import bisect
import concurrent.futures
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
MAX_LINES = 8
NOT_FUNCTIONS = {"if", "for", "while", "switch", "return", "sizeof", "defined"}
QUALIFIERS = {"static", "inline", "extern", "_Noreturn"}
FORMAT_HEADER = """#include "raylib.h"
const char *TextFormat(const char *text, ...)
    __attribute__((format(printf, 1, 2)));
void TraceLog(int level, const char *text, ...)
    __attribute__((format(printf, 2, 3)));
"""


def blank_code(text):
    """Blank comments, literals and preprocessor lines, keeping positions."""
    keep_newlines = lambda m: re.sub(r"[^\n]", " ", m.group(0))
    token = re.compile(
        r"//(?:\\\n|[^\n])*|/\*.*?\*/"
        r'|"(?:\\.|[^"\\\n])*"' + r"|'(?:\\.|[^'\\\n])*'",
        re.S,
    )
    text = token.sub(keep_newlines, text)
    return re.sub(r"^[ \t]*#(?:\\\n|[^\n])*", keep_newlines, text, flags=re.M)


def matching(text, start, opening, closing):
    """Index of the bracket closing the one at start, or the last index."""
    depth = 0
    for i in range(start, len(text)):
        depth += (text[i] == opening) - (text[i] == closing)
        if depth == 0:
            return i
    return len(text) - 1


def split_params(args):
    """Parameter names of an argument list, in order."""
    parts, depth, part = [], 0, ""
    for c in args:
        depth += (c in "([") - (c in ")]")
        if c == "," and depth == 0:
            parts.append(part)
            part = ""
        else:
            part += c
    parts.append(part)
    names = []
    for part in (p.strip() for p in parts):
        pointer = re.search(r"\(\s*\*\s*(\w+)", part)
        words = re.findall(r"\w+", re.sub(r"\[.*", "", part, flags=re.S))
        if part == "...":
            names.append("...")
        elif pointer:
            names.append(pointer.group(1))
        elif words and part != "void":
            names.append(words[-1])
    return names


class Function:
    """One prototype or definition found in a file."""

    def __init__(self, signature, start, end, is_definition):
        opening = signature.index("(")
        head = re.match(r"(.*?)(\w+)\s*$", signature[:opening], re.S)
        words = re.findall(r"\w+|\*", head.group(1))
        closing = matching(signature, opening, "(", ")")
        self.name = head.group(2)
        self.static = "static" in words
        self.returns = " ".join(w for w in words if w not in QUALIFIERS)
        self.params = split_params(signature[opening + 1 : closing])
        self.start, self.end = start, end
        self.is_definition = is_definition


def is_function(chunk):
    """Whether a top-level chunk of code declares a function."""
    head = re.match(r"\s*([\w\s*]+?)(\w+)\s*\((?!\s*\*)", chunk)
    if not head or not head.group(1).strip():
        return False
    return "typedef" not in head.group(1).split() and (
        head.group(2) not in NOT_FUNCTIONS
    )


def functions(text):
    """Every function in a file; start and end are 0-based line numbers."""
    code = blank_code(text)
    newlines = [i for i, c in enumerate(code) if c == "\n"]
    line_of = lambda pos: bisect.bisect_left(newlines, pos)
    found, begin, i = [], 0, 0
    while i < len(code):
        if code[i] not in ";{":
            i += 1
            continue
        chunk = code[begin:i]
        start = begin + len(chunk) - len(chunk.lstrip())
        closing = matching(code, i, "{", "}") if code[i] == "{" else i
        if is_function(chunk):
            found.append(
                Function(
                    chunk.strip(), line_of(start), line_of(closing), code[i] == "{"
                )
            )
            begin = closing + 1
        elif code[i] == ";":
            begin = i + 1
        i = closing + 1
    return found


def doc_block(lines, start):
    """Lines (first, last) of the doc block right above start, or None."""
    if start == 0 or not lines[start - 1].strip().endswith("*/"):
        return None
    first = start - 1
    while first > 0 and not lines[first].lstrip().startswith("/*"):
        first -= 1
    if not lines[first].lstrip().startswith("/**"):
        return None
    return None if any("@file" in l for l in lines[first:start]) else (first, start)


def doc_problems(func, doc):
    """What is wrong with one doc block."""
    params = re.findall(r"^\s*\*\s*@param[ \t]+(\S+)[ \t]*(.*)$", doc, re.M)
    names = [re.sub(r"\[.*|[,:]$", "", n) for n, _ in params]
    returned = re.search(r"^\s*\*\s*@return\b[ \t]*(.*)$", doc, re.M)
    if not names:
        yield "missing @param"
    elif not func.params and names != ["none"]:
        yield "should say @param none"
    elif func.params and names != func.params:
        yield f"@param names {names} do not match {func.params}"
    for name, about in params:
        if name != "none" and (not about.strip() or about.startswith("TODO")):
            yield f"@param {name} has no description"
    if not returned:
        yield "missing @return"
    elif not returned.group(1).strip() or returned.group(1).startswith("TODO"):
        yield "@return has no description"
    elif func.returns == "void" and returned.group(1).strip(" .") != "none":
        yield "should say @return none"
    elif func.returns != "void" and returned.group(1).strip(" .") == "none":
        yield f"returns {func.returns} but says @return none"
    if returned and params and doc.rfind("@param") > returned.start():
        yield "has @return before @param"


def check_functions(path):
    """Length, blank lines and doc blocks of every function in a file."""
    text = path.read_text()
    lines, found = text.splitlines(), functions(text)
    defined = {f.name for f in found if f.is_definition}
    for f in found:
        where = f"{path}:{f.start + 1}: {f.name}"
        if f.is_definition and f.end - f.start + 1 > MAX_LINES:
            yield f"{where}: {f.end - f.start + 1} lines, at most {MAX_LINES}"
        for k in range(f.start, f.end):
            if not lines[k].strip():
                yield f"{path}:{k + 1}: blank line inside {f.name}"
        block = doc_block(lines, f.start)
        if block:
            for problem in doc_problems(f, "\n".join(lines[block[0] : block[1]])):
                yield f"{where}: {problem}"
        elif f.name == "main" or (not f.is_definition and f.name in defined):
            continue
        elif path.suffix == ".h" or f.static:
            yield f"{where}: undocumented"


def chapter_of(lesson):
    """The chapter that belongs to a lesson folder."""
    return ROOT / "CHAPTERS" / f"chapter-{lesson.name}.md"


def raylib_include():
    """The raylib include folder, or None when raylib is not installed."""
    candidates = [os.environ.get("RAYLIB", ""), "/opt/homebrew/opt/raylib"]
    candidates += ["/usr/local/opt/raylib", "/usr/local", "/usr"]
    for tool in (["brew", "--prefix", "raylib"],
                 ["pkg-config", "--variable=prefix", "raylib"]):
        if shutil.which(tool[0]):
            out = subprocess.run(tool, capture_output=True, text=True)
            candidates.append(out.stdout.strip())
    for prefix in candidates:
        if prefix and (pathlib.Path(prefix) / "include/raylib.h").is_file():
            return pathlib.Path(prefix) / "include"
    return None


def format_errors(path, header, include):
    """Compile one file with TextFormat and TraceLog marked as printf-like."""
    lesson = path.parent.parent
    command = ["clang", "-std=c11", "-fsyntax-only", "-Wformat"]
    command += ["-fno-color-diagnostics", "-include", str(header)]
    command += [f"-I{include}", f"-I{lesson / 'src'}", f"-I{path.parent}", str(path)]
    out = subprocess.run(command, capture_output=True, text=True).stderr
    wanted = re.compile(r": (?:fatal )?error: |\[-Wformat")
    return [line for line in out.splitlines() if wanted.search(line)]


def check_formats(paths):
    """Wrong argument types in printf-style raylib calls."""
    paths = [p for p in paths if '"raylib.h"' in p.read_text()]
    include = raylib_include()
    if not paths:
        return []
    if not include or not shutil.which("clang"):
        return ["format check NOT RUN: it needs clang and raylib"]
    with tempfile.TemporaryDirectory() as folder:
        header = pathlib.Path(folder) / "format.h"
        header.write_text(FORMAT_HEADER)
        with concurrent.futures.ThreadPoolExecutor() as pool:
            results = pool.map(lambda p: format_errors(p, header, include), paths)
            return [line for result in results for line in result]


def fences(lines):
    """Fenced blocks as (first content line, end line), 0-based."""
    start = None
    for i, line in enumerate(lines):
        if not line.startswith("```"):
            continue
        if start is None:
            start = i + 1
        else:
            yield start, i
            start = None


def anchor(lines):
    """Index of the first #include/#ifndef line, or 0."""
    for i, line in enumerate(lines):
        if line.startswith(("#include", "#ifndef")):
            return i
    return 0


def check_listings(lesson):
    """Chapter listings that differ from a source, and unmentioned sources."""
    readme = chapter_of(lesson)
    text = readme.read_text()
    lines = text.splitlines()
    for start, end in fences(lines):
        name = re.match(r"// ((?:src|tools|tests)/\S+\.[ch])\s*$", lines[start])
        if not name or start == end:
            continue
        where = f"{readme}:{start + 1}: listing {name.group(1)}"
        source = lesson / name.group(1)
        if not source.is_file():
            yield f"{where} has no such file"
            continue
        want, have = source.read_text().splitlines(), lines[start + 1 : end]
        want, have = want[anchor(want) :], have[anchor(have) :]
        if want != have:
            pairs = enumerate(zip(want + [""], have + [""]))
            first = next((i for i, (a, b) in pairs if a != b), 0)
            yield f"{where} differs from the source at its line {first + 1}"
    for source in sorted((lesson / "src").glob("*.[ch]")):
        if source.name not in text:
            yield f"{readme}: src/{source.name} is never mentioned"


def slug(heading):
    """The anchor GitHub gives a heading."""
    text = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading).strip().lower()
    return re.sub(r"[^\w\- ]", "", text).replace(" ", "-")


def prose(path):
    """The lines of a document, with fenced blocks blanked."""
    lines = path.read_text().splitlines()
    for start, end in fences(list(lines)):
        for i in range(start - 1, end + 1):
            lines[i] = ""
    return lines


def anchors(path):
    """Every heading anchor in a document, with GitHub's -1, -2 suffixes."""
    seen, out = {}, set()
    for line in prose(path):
        if re.match(r"#{1,6} ", line):
            name = slug(line.lstrip("#"))
            out.add(f"{name}-{seen[name]}" if name in seen else name)
            seen[name] = seen.get(name, 0) + 1
    return out


def check_links(path):
    """Relative links that lead to a missing file or heading."""
    for i, line in enumerate(prose(path)):
        line = re.sub(r"`[^`]*`", "", line)
        for target in re.findall(r"\]\(<?([^)>\s]+)", line):
            if re.match(r"[a-z][a-z0-9+.-]*:", target):
                continue
            name, _, heading = target.partition("#")
            goal = (path.parent / name) if name else path
            if not goal.exists():
                yield f"{path}:{i + 1}: broken link {target}"
            elif heading and goal.suffix == ".md" and heading not in anchors(goal):
                yield f"{path}:{i + 1}: no such heading {target}"


def find_lessons(names):
    """Lesson folders for names such as 0x03 or lessons/0x03-data."""
    found = []
    for name in names:
        path = pathlib.Path(name)
        matches = [path.resolve()] if (path / "src").is_dir() else []
        matches = matches or sorted((ROOT / "lessons").glob(f"{path.name}-*"))
        if not matches:
            sys.exit(f"no such lesson: {name}")
        found += matches
    return found or sorted(p for p in (ROOT / "lessons").glob("0x*") if p.is_dir())


def check_lesson(lesson):
    """Every problem in one lesson except the printf-style calls."""
    problems = []
    for pattern in ("src/*.c", "src/*.h", "tests/*.[ch]", "tools/*.[ch]"):
        for path in sorted(lesson.glob(pattern)):
            problems += check_functions(path)
    if not chapter_of(lesson).is_file():
        return problems + [f"{lesson}: no chapter"]
    return problems + [*check_listings(lesson), *check_links(chapter_of(lesson))]


def main():
    """Check the lessons named on the command line, or everything."""
    if {"-h", "--help"} & set(sys.argv[1:]):
        print(__doc__)
        return 0
    lessons, problems = find_lessons(sys.argv[1:]), []
    for lesson in lessons:
        problems += check_lesson(lesson)
    problems += check_formats([p for d in lessons for p in sorted(d.glob("src/*.c"))])
    if not sys.argv[1:]:
        extra = [ROOT / "CHAPTERS/README.md", *ROOT.glob("lessons/*/*.md")]
        for path in [*sorted(ROOT.glob("*.md")), *sorted(ROOT.glob("docs/*.md")), *extra]:
            problems += check_links(path)
    if problems:
        print("\n".join(p.replace(f"{ROOT}/", "") for p in problems))
        print(f"house checks: {len(problems)} problems")
        return 1
    print(f"house checks: all pass ({len(lessons)} lessons)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
