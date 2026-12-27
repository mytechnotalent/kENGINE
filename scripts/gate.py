#!/usr/bin/env python3
"""Run the whole verification gate for one lesson, several, or all.

Each lesson is copied to a temporary folder and tested there, so the gate
never changes the book. The steps are:

  build     make, with warnings as errors
  test      make test, with warnings as errors
  sanitize  make test under AddressSanitizer and UndefinedBehaviorSanitizer
  analyze   clang --analyze on every source
  format    clang-format in dry-run mode
  house     every check of scripts/check.py

The gate does not open a window. Playing the demo stays a human job.

Usage:
  python3 scripts/gate.py                      every lesson
  python3 scripts/gate.py 0x03 lessons/0x04-*  only these lessons
"""

import concurrent.futures
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
import check  # noqa: E402

FLAGS = "-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"
SANITIZE = "-std=c11 -O1 -g -Wall -Wextra -Wpedantic -Werror"
SANITIZE += " -fsanitize=address,undefined -fno-sanitize-recover=all"
SECONDS = 300
LEFTOVERS = shutil.ignore_patterns("build", "*.dSYM", "*.plist", "*.app")


def run(command, folder):
    """Run one command; return "" on success, or what it printed."""
    try:
        done = subprocess.run(
            command,
            cwd=folder,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=SECONDS,
        )
    except FileNotFoundError:
        return f"{command[0]} is not installed"
    except subprocess.TimeoutExpired:
        return f"{' '.join(command)}: no end after {SECONDS} s"
    if done.returncode == 0:
        return ""
    text = done.stdout.decode(errors="replace").strip()
    return text or f"{' '.join(command)}: exit code {done.returncode}"


def make(folder, flags, *targets):
    """Run make with the given compiler flags."""
    return run(["make", f"CFLAGS={flags}", *targets], folder)


def clean_test(folder, flags):
    """Rebuild and run the tests from an empty build folder."""
    return run(["make", "clean"], folder) or make(folder, flags, "test")


def analyze(folder, include):
    """Run the clang static analyzer on every source."""
    command = ["clang", "--analyze", "-std=c11", "-Isrc", "-Itools"]
    command += ["-Xanalyzer", "-analyzer-output=text", "-Xanalyzer"]
    command += ["-analyzer-werror", "-o", os.devnull]
    command += [f"-I{include}"] if include else []
    sources = sorted([*folder.glob("src/*.c"), *folder.glob("tools/*.c")])
    results = [run([*command, str(p.relative_to(folder))], folder) for p in sources]
    return "\n".join(r for r in results if r)


def formatted(folder):
    """Compare every C file with the house format."""
    style = f"--style=file:{check.ROOT / '.clang-format'}"
    files = [p for d in ("src", "tests", "tools") for p in folder.glob(f"{d}/*.[ch]")]
    names = sorted(str(p.relative_to(folder)) for p in files)
    return run(["clang-format", style, "--dry-run", "--Werror", *names], folder)


def house(lesson):
    """Run the house checks on the real lesson."""
    problems = check.check_lesson(lesson)
    problems += check.check_formats(sorted(lesson.glob("src/*.c")))
    return "\n".join(p.replace(f"{check.ROOT}/", "") for p in problems)


def gate(lesson, include):
    """Run every step for one lesson; return the failures by step."""
    with tempfile.TemporaryDirectory() as temporary:
        folder = pathlib.Path(temporary).resolve() / lesson.name
        shutil.copytree(lesson, folder, ignore=LEFTOVERS)
        steps = {
            "build": run(["make", "clean"], folder) or make(folder, FLAGS),
            "test": clean_test(folder, FLAGS),
            "sanitize": clean_test(folder, SANITIZE),
            "analyze": analyze(folder, include),
            "format": formatted(folder),
            "house": house(lesson),
        }
    return {step: output for step, output in steps.items() if output}


def report(lesson, failures):
    """Print the result of one lesson."""
    print(f"{'FAIL' if failures else 'ok  '} {lesson.name}", flush=True)
    for step, output in failures.items():
        lines = output.splitlines()
        print(f"  {step}:")
        print("\n".join(f"    {line}" for line in lines[:20]))
        if len(lines) > 20:
            print(f"    ... {len(lines) - 20} more lines")


def main():
    """Gate the lessons named on the command line, or every lesson."""
    if {"-h", "--help"} & set(sys.argv[1:]):
        print(__doc__)
        return 0
    lessons, include = check.find_lessons(sys.argv[1:]), check.raylib_include()
    if include:
        os.environ["RAYLIB"] = str(include.parent)
    failed = 0
    with concurrent.futures.ThreadPoolExecutor() as pool:
        for lesson, failures in zip(
            lessons, pool.map(lambda d: gate(d, include), lessons)
        ):
            report(lesson, failures)
            failed += bool(failures)
    print(f"gate: {len(lessons) - failed} of {len(lessons)} lessons pass")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
