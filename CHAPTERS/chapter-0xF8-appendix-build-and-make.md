# Lesson 0xF8 - Appendix: Build and Make

> **Before you start:** [Lesson 0xF7 - Beyond Milestone](chapter-0xF7-beyond-milestone.md)
>
> **Goal:** look up every compiler flag and every make rule of this book in one place, and find out with one command whether your computer has all the tools. By the end you will be able to read any `Makefile` in this book line by line.
>
> **Files:** [`lessons/0xF8-appendix-build-and-make/`](../lessons/0xF8-appendix-build-and-make/)

This is a reference chapter. It adds nothing to the game. Its program is called `doctor`, because it examines your setup.

## What you need

- Lesson `0x00`: installing the tools and the first `make`
- Lesson `0x04`: what the compiler and the linker do
- Lesson `0x3E`: how the game becomes an app

## New words

| Word | Meaning |
| --- | --- |
| flag | a short word such as `-Wall` that changes what a program does |
| target | the thing a make rule makes, such as `doctor` or `build/setup_test` |
| prerequisite | a file that must be there and up to date before a rule runs |
| recipe | the commands of a rule; each of their lines starts with a tab |
| pattern rule | one rule for many files, with `%` standing for the part that changes |
| phony target | a target that is only a name for a job, not a file |
| pipe | a connection that lets one program read what another one prints |
| exit code | the number a program leaves behind: 0 means "went well" |

## Two programs, two jobs

The compiler, `clang`, turns C into a program. It does what you ask, every time, for every file you name. You could type its command yourself:

```sh
clang -std=c11 -O2 -Wall -Wextra -Wpedantic -I/opt/homebrew/opt/raylib/include \
  src/main.c src/doctor.c ... -o doctor -L/opt/homebrew/opt/raylib/lib -lraylib -lm
```

Nobody wants to type that twice. `make` reads the command from a file named `Makefile`. It also looks at the clock: when `doctor` is newer than every file it is made from, make has nothing to do and says so.

Here is a small example with times. `doctor` was built at 10:00.

| File | Changed at | Newer than `doctor`? |
| --- | --- | --- |
| `src/main.c` | 9:12 | no |
| `src/flags.c` | 10:07 | yes |

One "yes" is enough. Make runs the recipe again. In this book the recipe compiles all files at once. The final game has a few dozen, and that takes a few seconds. Bigger projects compile each file into an object file and rebuild only what changed.

## The Makefile, piece by piece

Every lesson has nearly the same `Makefile`. These are its pieces.

**Variables.** A name on the left, a value on the right, and `$(NAME)` to use it.

| You write | It means |
| --- | --- |
| `CC := clang` | set it now |
| `RAYLIB ?= ...` | set it only when it has no value yet, so `make RAYLIB=/my/folder` wins |
| `$(shell command)` | run the command and use what it prints |
| `$(if A,B,C)` | B when A is not empty, otherwise C |
| `$(wildcard src/*.c)` | every file that fits the pattern |
| `$(filter-out a b,LIST)` | the list without a and b |
| `$(patsubst tests/%.c,build/%,LIST)` | change every `tests/x.c` in the list into `build/x` |

An example with real names: `SRC` holds `src/doctor.c`, `src/flags.c`, `src/main.c` and five more. `LIB` is the same list without `src/main.c`. Tests are linked with `LIB`, because every test has its own `main`, and a program may have only one.

**Rules.** A rule has a target, a colon, its prerequisites and below them the recipe:

```make
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)
```

Ask for `build/setup_test` and `%` becomes `setup`. Three signs need an explanation:

- `$@` is the target: `build/setup_test`.
- `$<` is the first prerequisite: `tests/setup_test.c`.
- The bar `|` in front of `build` says: this folder must exist, but its age does not matter. A folder gets a new time whenever a file is put into it. Without the bar, every new test would make all others look old.

**Signs in recipes.** Make prints each command before it runs it. `@` at the start of a line stops that. A `-` at the start says "go on, even when this command fails". `$$t` becomes `$t` for the shell, because make uses up one dollar sign.

**`.PHONY`.** `clean` is a job, not a file. If somebody made a file named `clean`, make would look at it, find it up to date and do nothing. `.PHONY: clean` tells make not to look.

**`ifeq`.** Lines between `ifeq` and `endif` count only when two texts are equal. We use it to add `.exe` on Windows. We have not run the book on Windows.

## Every target and every flag

The program `tools/flagscan.c` read the `Makefile` of every lesson and wrote these two tables. "Lessons" says how many lessons use the entry, "First" which one uses it first.

<!-- begin flags -->
| Flag | Lessons | First | What it does |
| --- | --- | --- | --- |
| `-std=` | 256 | `0x00` | which edition of the C language to use |
| `-O` | 256 | `0x00` | how hard to optimize: 0 not at all, 2 is the usual choice |
| `-Wall` | 256 | `0x00` | the usual warnings, such as an unused variable |
| `-Wextra` | 256 | `0x00` | more warnings, such as an unused parameter |
| `-Wpedantic` | 256 | `0x00` | warn about everything outside the C standard |
| `-I` | 256 | `0x00` | folder to search for header files |
| `-L` | 253 | `0x00` | folder to search for libraries |
| `-l` | 253 | `0x00` | library to link, without lib and its ending |
| `-o` | 256 | `0x00` | name of the output file, given by the next word |
| `-g` | 2 | `0x05` | write debug information for lldb |
| `-framework` | 11 | `0xED` | link a framework of macOS, named by the next word |
| `-mmacosx-version-min` | 11 | `0xED` | oldest macOS the program must run on |
| `-c` | 6 | `0xF2` | compile only, do not link |
| `-fsanitize=` | 1 | `0xFC` | build checks for bad memory or undefined behavior in |

| Target | Lessons | First | What it does |
| --- | --- | --- | --- |
| `all` | 256 | `0x00` | build the program, the target of a bare make |
| `build` | 250 | `0x00` | make the folder for tests and tools |
| `test` | 256 | `0x00` | build and run every test, no window |
| `run` | 256 | `0x00` | build and start the program |
| `clean` | 256 | `0x00` | delete everything that was built |
| `bundle` | 1 | `0x3E` | put the program into an .app folder |
| `app` | 15 | `0x3E` | make the bundle and open it |
| `art` | 8 | `0xA1` | draw the pictures again with Aseprite |
| `report` | 64 | `0xC0` | build and run every tool in tools/ |
| `measure` | 24 | `0xE0` | NOT EXPLAINED |
| `before` | 17 | `0xE7` | NOT EXPLAINED |
| `review` | 17 | `0xE7` | NOT EXPLAINED |
| `manifest` | 16 | `0xE8` | NOT EXPLAINED |
| `release` | 15 | `0xE9` | NOT EXPLAINED |
| `check` | 14 | `0xEA` | NOT EXPLAINED |
| `doubleclick` | 14 | `0xEA` | NOT EXPLAINED |
| `icon` | 13 | `0xEB` | NOT EXPLAINED |
| `libs` | 11 | `0xED` | NOT EXPLAINED |
| `sign` | 10 | `0xEE` | NOT EXPLAINED |
| `gatekeeper` | 10 | `0xEE` | NOT EXPLAINED |
| `zip` | 10 | `0xEE` | NOT EXPLAINED |
| `library` | 6 | `0xF2` | NOT EXPLAINED |
| `lantern-run` | 5 | `0xF3` | NOT EXPLAINED |
| `reference` | 4 | `0xF4` | NOT EXPLAINED |
| `refresh` | 4 | `0xF8` | write measured tables into the chapter |
| `debug` | 1 | `0xFC` | run the example in lldb |
| `leaks` | 1 | `0xFC` | look for memory that is never given back |
<!-- end flags -->

Some flags appear in chapters or scripts but in no `Makefile`:

| Flag | Where | What it does |
| --- | --- | --- |
| `-O0` | `0x05` | no optimizing, so every line and variable can be found in the debugger |
| `-E`, `-S`, `-c` | `0x04` | stop after the preprocessor, after making assembly, after making an object file |
| `-Werror` | `scripts/gate.py` | a warning stops the build |
| `-fsanitize=address,undefined` | `scripts/gate.py` | watch memory and arithmetic while the tests run |
| `--analyze` | `scripts/gate.py` | clang thinks through the code without running it |
| `-DNDEBUG` | `0x13` | defines `NDEBUG`, which switches every `assert` off |

Never build the tests with `-DNDEBUG`. They would all pass, because nothing would be checked.

## The code

This lesson brings three small modules that later appendix lessons use again: `repo` walks through the lessons, `page` collects text and puts it into a document, `tally` counts names.

```c
// src/setup.h
#ifndef SETUP_H
#define SETUP_H

#include "page.h"
#include <stdbool.h>

/**
 * @brief What the check says about one tool
 */
typedef enum {
  SETUP_OK,      // Same version as on the author's computer.
  SETUP_NEWER,   // A later version.
  SETUP_OLDER,   // An earlier version.
  SETUP_RUNS,    // It runs, but prints no version.
  SETUP_MISSING, // The command does not run.
} verdict_t;

/**
 * @brief One tool
 */
typedef struct {
  const char *name;    // Name in the report.
  const char *command; // Command that prints the version.
  const char *tested;  // Version the book was tested with.
  bool needed;         // False when only some lessons use it.
  const char *use;     // What the book does with it.
} tool_t;

/**
 * @brief Judge the output of a version command
 *
 * @param t tool
 * @param output what the command printed, or NULL when it failed
 * @param found receives the version, or an empty string
 * @return verdict
 */
verdict_t setup_judge(const tool_t *t, const char *output, char *found);

/**
 * @brief Run every version command and write one table row per tool
 *
 * @param p page
 * @return number of needed tools that are missing
 */
int setup_check(page_t *p);

#endif // SETUP_H
```

```c
// src/setup.c
#include "setup.h"
#include "raylib.h"
#include "version.h"
#include <stdio.h>

// Output kept from a version command.
#define OUTPUT_MAX 1024
// Folder of a macOS app.
#define APP(name) "/Applications/" name ".app/Contents/MacOS/"

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#else
FILE *popen(const char *command, const char *mode);
int pclose(FILE *f);
#endif

// Every tool, the needed ones first.
static const tool_t TOOLS[] = {
    {"clang", "clang --version", "21.0.0", true, "compiler"},
    {"make", "make --version", "3.81", true, "runs the Makefile"},
    {"python3", "python3 --version", "3.15.2", false, "gate.py"},
    {"clang-format", "clang-format --version", "22.1.8", false,
     "layout of code"},
    {"lldb", "lldb --version", "2103.0.34.407", false, "debugger"},
    {"git", "git --version", "2.48.1", false, "history"},
    {"sox", "sox --version", "-", false, "sounds"},
#ifdef __APPLE__
    {"Aseprite", APP("Aseprite") "aseprite --version", "1.3.18.6", false,
     "pictures"},
    {"Tiled", APP("Tiled") "Tiled --version", "1.12.2", false, "maps"},
#else
    {"Aseprite", "aseprite --version", "1.3.18.6", false, "pictures"},
    {"Tiled", "tiled --version", "1.12.2", false, "maps"},
#endif
};
// Words for verdict_t.
static const char *const WORDS[] = {"ok", "newer", "older", "runs", "MISSING"};

verdict_t setup_judge(const tool_t *t, const char *output, char *found) {
  bool any = output != NULL && version_find(output, found);
  int diff = any ? version_compare(found, t->tested) : 0;
  if (!any)
    return found[0] = '\0', output ? SETUP_RUNS : SETUP_MISSING;
  return diff == 0 ? SETUP_OK : diff > 0 ? SETUP_NEWER : SETUP_OLDER;
}

/**
 * @brief Run a command and keep the start of its output
 *
 * @param command command
 * @param out receives the text
 * @return out, or NULL when the command failed
 */
static const char *run_command(const char *command, char out[OUTPUT_MAX]) {
  FILE *f = popen(TextFormat("%s 2>&1", command), "r");
  if (f == NULL)
    return NULL;
  size_t n = fread(out, 1, OUTPUT_MAX - 1, f);
  out[n] = '\0';
  return pclose(f) == 0 ? out : NULL;
}

/**
 * @brief Check one tool and write its row
 *
 * @param p page
 * @param t tool
 * @return 1 when it is needed and missing, 0 otherwise
 */
static int check_tool(page_t *p, const tool_t *t) {
  char output[OUTPUT_MAX], found[VERSION_TEXT];
  verdict_t v = setup_judge(t, run_command(t->command, output), found);
  page_add(p, "%-13s %-8s %-14s %-14s %-8s %s\n", t->name,
           t->needed ? "needed" : "optional", t->tested, found, WORDS[v],
           t->use);
  return t->needed && v == SETUP_MISSING;
}

int setup_check(page_t *p) {
  int missing = 0, count = (int)(sizeof(TOOLS) / sizeof(TOOLS[0]));
  page_add(p, "%-13s %-8s %-14s %-14s %-8s %s\n", "tool", "", "tested with",
           "found", "verdict", "use");
  for (int i = 0; i < count; ++i)
    missing += check_tool(p, &TOOLS[i]);
  return missing;
}
```

```c
// src/version.h
#ifndef VERSION_H
#define VERSION_H

#include <stdbool.h>

// Parts of a version that are compared.
#define VERSION_PARTS 4
// Room for a version as text.
#define VERSION_TEXT 32

/**
 * @brief Copy the first version number out of a text
 *
 * A version starts with a digit, holds digits and dots, and has a dot inside.
 *
 * @param text any text, such as "GNU Make 3.81"
 * @param out receives the version, or an empty string
 * @return true when a version was found
 */
bool version_find(const char *text, char out[VERSION_TEXT]);

/**
 * @brief Compare two versions part by part, as numbers
 *
 * @param a first version
 * @param b second version
 * @return negative when a is older, 0 when equal, positive when a is newer
 */
int version_compare(const char *a, const char *b);

#endif // VERSION_H
```

```c
// src/version.c
#include "version.h"
#include <stdlib.h>
#include <string.h>

// Characters a version number starts with.
#define DIGITS "0123456789"
// Characters of a version number.
#define VERSION_CHARS "0123456789."

/**
 * @brief Length of the version number a text starts with
 *
 * @param text text that starts with a digit
 * @return length, or 0 when there is no dot inside or no room
 */
static size_t version_length(const char *text) {
  size_t n = strspn(text, VERSION_CHARS), dot = strcspn(text, ".");
  return dot + 1 < n && n < VERSION_TEXT ? n : 0;
}

bool version_find(const char *text, char out[VERSION_TEXT]) {
  const char *p = strpbrk(text, DIGITS);
  while (p != NULL && version_length(p) == 0)
    p = strpbrk(p + strspn(p, VERSION_CHARS), DIGITS);
  size_t n = p ? version_length(p) : 0;
  return memcpy(out, n ? p : "", n), out[n] = '\0', n > 0;
}

/**
 * @brief Go to the next part of a version
 *
 * @param v version
 * @return text after the next dot, or the end
 */
static const char *next_part(const char *v) {
  v += strcspn(v, ".");
  return v[0] == '.' ? v + 1 : v;
}

int version_compare(const char *a, const char *b) {
  int diff = 0;
  for (int i = 0; i < VERSION_PARTS && diff == 0; ++i) {
    diff = atoi(a) - atoi(b);
    a = next_part(a), b = next_part(b);
  }
  return diff;
}
```

```c
// src/doctor.h
#ifndef DOCTOR_H
#define DOCTOR_H

/**
 * @brief Check tools, raylib and graphics, and print a report
 *
 * @param none
 * @return 0 when everything needed works, 1 otherwise
 */
int doctor_run(void);

#endif // DOCTOR_H
```

```c
// src/doctor.c
#include "doctor.h"
#include "page.h"
#include "raylib.h"
#include "setup.h"
#include <stdio.h>

// Said when the window does not open.
#define NO_WINDOW "did not open; is the display asleep?"

// The report.
static page_t page;

/**
 * @brief Add the language version and the raylib version
 *
 * Both numbers come from the compiler, so this file proves that raylib.h was
 * found.
 *
 * @param p page
 * @return none
 */
static void add_library(page_t *p) {
  page_add(p, "\nC standard    %ld\n", (long)__STDC_VERSION__);
  page_add(p, "raylib.h      %s, the book was tested with 6.2\n",
           RAYLIB_VERSION);
}

/**
 * @brief Open a window that is never shown
 *
 * @param p page
 * @return 0 when it opened, 1 otherwise
 */
static int add_window(page_t *p) {
  SetConfigFlags(FLAG_WINDOW_HIDDEN), InitWindow(320, 180, "doctor");
  bool open = IsWindowReady();
  page_add(p, "window        %s\n", open ? "opened and closed" : NO_WINDOW);
  if (open)
    CloseWindow();
  return !open;
}

int doctor_run(void) {
  SetTraceLogLevel(LOG_NONE);
  int problems = setup_check(&page);
  add_library(&page);
  problems += add_window(&page);
  page_add(&page, "\n%s\n", problems ? "Not ready, see above." : "Ready.");
  return page_show(&page, NULL, "") && problems == 0 ? 0 : 1;
}
```

```c
// src/main.c
#include "doctor.h"

int main(void) { return doctor_run(); }
```

```c
// src/flags.h
#ifndef FLAGS_H
#define FLAGS_H

#include "tally.h"

/**
 * @brief One flag or target the book explains
 */
typedef struct {
  const char *name;  // Start of the flag, or the whole target.
  const char *about; // What it does.
} entry_t;

/**
 * @brief Explanation of a compiler flag
 *
 * @param flag flag as written, such as -Isrc
 * @return entry, or NULL when the book does not explain it
 */
const entry_t *flag_find(const char *flag);

/**
 * @brief Explanation of a make target
 *
 * @param name target, such as test
 * @return entry, or NULL when the book does not explain it
 */
const entry_t *target_find(const char *name);

/**
 * @brief Count the compiler flags of one Makefile
 *
 * @param t tally of flags, by the name of their entry
 * @param text Makefile, changed by the search
 * @param lesson lesson number
 * @return none
 */
void flags_scan(tally_t *t, char *text, int lesson);

/**
 * @brief Count the named targets of one Makefile
 *
 * @param t tally of targets
 * @param text Makefile, changed by the search
 * @param lesson lesson number
 * @return none
 */
void targets_scan(tally_t *t, char *text, int lesson);

#endif // FLAGS_H
```

```c
// src/flags.c
#include "flags.h"
#include "repo.h"
#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

// Length of a table.
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Flags of the compiler and the linker; a longer name stands before a shorter.
static const entry_t FLAGS[] = {
    {"-std=", "which edition of the C language to use"},
    {"-O", "how hard to optimize: 0 not at all, 2 is the usual choice"},
    {"-Wpedantic", "warn about everything outside the C standard"},
    {"-Wextra", "more warnings, such as an unused parameter"},
    {"-Wall", "the usual warnings, such as an unused variable"},
    {"-Werror", "treat every warning as an error"},
    {"-Wswitch", "warn when a switch forgets an enum value"},
    {"-Wformat", "check the arguments of printf"},
    {"-Wl,", "hand the rest to the linker"},
    {"-g", "write debug information for lldb"},
    {"-fsanitize=", "build checks for bad memory or undefined behavior in"},
    {"-fno-sanitize-recover", "stop at the first problem a sanitizer finds"},
    {"-framework", "link a framework of macOS, named by the next word"},
    {"-mmacosx-version-min", "oldest macOS the program must run on"},
    {"-arch", "kind of processor to build for, named by the next word"},
    {"-D", "define a name for the preprocessor"},
    {"-I", "folder to search for header files"},
    {"-L", "folder to search for libraries"},
    {"-l", "library to link, without lib and its ending"},
    {"-c", "compile only, do not link"},
    {"-o", "name of the output file, given by the next word"},
};
// Targets a reader types after make.
static const entry_t TARGETS[] = {
    {"all", "build the program, the target of a bare make"},
    {"run", "build and start the program"},
    {"test", "build and run every test, no window"},
    {"clean", "delete everything that was built"},
    {"report", "build and run every tool in tools/"},
    {"art", "draw the pictures again with Aseprite"},
    {"build", "make the folder for tests and tools"},
    {"bundle", "put the program into an .app folder"},
    {"app", "make the bundle and open it"},
    {"debug", "run the example in lldb"},
    {"leaks", "look for memory that is never given back"},
    {"refresh", "write measured tables into the chapter"},
};

const entry_t *flag_find(const char *flag) {
  for (int i = 0; i < COUNT(FLAGS); ++i)
    if (strncmp(flag, FLAGS[i].name, strlen(FLAGS[i].name)) == 0)
      return &FLAGS[i];
  return NULL;
}

const entry_t *target_find(const char *name) {
  for (int i = 0; i < COUNT(TARGETS); ++i)
    if (strcmp(name, TARGETS[i].name) == 0)
      return &TARGETS[i];
  return NULL;
}

/**
 * @brief Whether a line gives words to the compiler
 *
 * @param line line of a Makefile
 * @return true for a flag variable and for a recipe that calls the compiler
 */
static bool compiles(const char *line) {
  return line[0] != '#' &&
         (strstr(line, "$(CC)") != NULL || strstr(line, "FLAGS") != NULL ||
          strstr(line, "INCLUDES") != NULL);
}

/**
 * @brief Count every flag of one line
 *
 * Two dashes start an option of another program, such as pkg-config.
 *
 * @param t tally
 * @param line line, cut into words by the search
 * @param lesson lesson number
 * @return none
 */
static void scan_line(tally_t *t, char *line, int lesson) {
  for (char *w = strtok(line, " \t,"); w != NULL; w = strtok(NULL, " \t,")) {
    const entry_t *e = flag_find(w);
    if (w[0] == '-' && isalpha((unsigned char)w[1]))
      tally_add(t, e ? e->name : w, lesson);
  }
}

void flags_scan(tally_t *t, char *text, int lesson) {
  for (char *line = text_next_line(&text); line != NULL;
       line = text_next_line(&text))
    if (compiles(line))
      scan_line(t, line, lesson);
}

/**
 * @brief Length of the target name a line starts with
 *
 * @param line line of a Makefile
 * @return letters before the colon, 0 when the line names no simple target
 */
static size_t target_length(const char *line) {
  size_t n = strspn(line, "abcdefghijklmnopqrstuvwxyz-");
  return line[n] == ':' && line[n + 1] != '=' ? n : 0;
}

void targets_scan(tally_t *t, char *text, int lesson) {
  for (char *line = text_next_line(&text); line != NULL;
       line = text_next_line(&text)) {
    size_t n = target_length(line);
    if (n > 0)
      line[n] = '\0', tally_add(t, line, lesson);
  }
}
```

```c
// src/repo.h
#ifndef REPO_H
#define REPO_H

// Most lessons a book can have: 0x00 to 0xFF.
#define LESSON_MAX 256
// Longest path in bytes.
#define PATH_LEN 512

/**
 * @brief One lesson folder
 */
typedef struct {
  int number;          // 0 to 255, from the folder name.
  char path[PATH_LEN]; // Path of the folder.
} lesson_t;

/**
 * @brief Every lesson folder, sorted by number
 */
typedef struct {
  lesson_t at[LESSON_MAX]; // The lessons.
  int count;               // How many there are.
} repo_t;

/**
 * @brief A function that receives one file
 */
typedef void (*visit_fn)(void *user, const char *path, const char *text);

/**
 * @brief Number of a lesson folder
 *
 * @param name folder name, such as 0xF8-appendix-build-and-make
 * @return 0 to 255, or -1 when the name is not a lesson
 */
int lesson_number(const char *name);

/**
 * @brief Find every lesson folder
 *
 * @param r receives the lessons
 * @param folder folder that holds them, such as ..
 * @return number of lessons
 */
int repo_open(repo_t *r, const char *folder);

/**
 * @brief Read one file of a lesson
 *
 * @param l lesson
 * @param name file name, such as Makefile
 * @return text to free with UnloadFileText, or NULL when there is no such file
 */
char *lesson_text(const lesson_t *l, const char *name);

/**
 * @brief Read the chapter of a lesson
 *
 * The chapters are in CHAPTERS, next to the folder of the lessons.
 *
 * @param l lesson
 * @return text to free with UnloadFileText, or NULL when there is no chapter
 */
char *lesson_chapter(const lesson_t *l);

/**
 * @brief Hand every file of some ends to a function, sorted by path
 *
 * Files in a build folder are skipped: they are products, not sources.
 *
 * @param l lesson
 * @param ends file endings, such as ".c;.h"
 * @param fn function to call
 * @param user value passed on to fn
 * @return number of files
 */
int lesson_visit(const lesson_t *l, const char *ends, visit_fn fn, void *user);

/**
 * @brief Cut the next line out of a text
 *
 * @param text place in the text, moved to the line after
 * @return line without its end, or NULL at the end of the text
 */
char *text_next_line(char **text);

#endif // REPO_H
```

```c
// src/repo.c
#include "repo.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int lesson_number(const char *name) {
  bool shaped = strncmp(name, "0x", 2) == 0 && isxdigit((unsigned char)name[2]);
  if (!shaped || !isxdigit((unsigned char)name[3]) || name[4] != '-')
    return -1;
  return (int)strtol(name, NULL, 16);
}

/**
 * @brief Add a folder when its name is a lesson
 *
 * @param r lessons
 * @param path path of the folder
 * @return none
 */
static void add_lesson(repo_t *r, const char *path) {
  int number = lesson_number(GetFileName(path));
  if (number < 0 || r->count >= LESSON_MAX || !DirectoryExists(path))
    return;
  lesson_t *l = &r->at[r->count++];
  l->number = number;
  snprintf(l->path, sizeof(l->path), "%s", path);
}

/**
 * @brief Order two lessons for qsort
 *
 * @param a first lesson
 * @param b second lesson
 * @return negative, zero or positive
 */
static int by_number(const void *a, const void *b) {
  return ((const lesson_t *)a)->number - ((const lesson_t *)b)->number;
}

int repo_open(repo_t *r, const char *folder) {
  FilePathList list = LoadDirectoryFiles(folder);
  r->count = 0;
  for (unsigned int i = 0; i < list.count; ++i)
    add_lesson(r, list.paths[i]);
  UnloadDirectoryFiles(list);
  return qsort(r->at, (size_t)r->count, sizeof(r->at[0]), by_number), r->count;
}

char *lesson_text(const lesson_t *l, const char *name) {
  char path[PATH_LEN + 64];
  snprintf(path, sizeof(path), "%s/%s", l->path, name);
  return FileExists(path) ? LoadFileText(path) : NULL;
}

char *lesson_chapter(const lesson_t *l) {
  char path[PATH_LEN * 2];
  snprintf(path, sizeof(path), "%s/../CHAPTERS/chapter-%s.md",
           GetDirectoryPath(l->path), GetFileName(l->path));
  return FileExists(path) ? LoadFileText(path) : NULL;
}

/**
 * @brief Order two paths for qsort
 *
 * @param a pointer to the first path
 * @param b pointer to the second path
 * @return negative, zero or positive
 */
static int by_path(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}

/**
 * @brief Hand one file to a function
 *
 * @param path file path
 * @param fn function to call
 * @param user value passed on to fn
 * @return 1, or 0 for a product or an unreadable file
 */
static int visit_file(const char *path, visit_fn fn, void *user) {
  char *text = strstr(path, "/build/") ? NULL : LoadFileText(path);
  if (text == NULL)
    return 0;
  fn(user, path, text);
  UnloadFileText(text);
  return 1;
}

int lesson_visit(const lesson_t *l, const char *ends, visit_fn fn, void *user) {
  FilePathList list = LoadDirectoryFilesEx(l->path, ends, true);
  int n = 0;
  qsort(list.paths, list.count, sizeof(list.paths[0]), by_path);
  for (unsigned int i = 0; i < list.count; ++i)
    n += visit_file(list.paths[i], fn, user);
  return UnloadDirectoryFiles(list), n;
}

char *text_next_line(char **text) {
  char *line = *text;
  size_t n = strcspn(line, "\n");
  if (line[0] == '\0')
    return NULL;
  *text = line[n] == '\n' ? line + n + 1 : line + n;
  return line[n] = '\0', line;
}
```

```c
// src/tally.h
#ifndef TALLY_H
#define TALLY_H

// Most different names one tally holds.
#define TALLY_MAX 1024
// Longest name in bytes, with its terminator.
#define TALLY_NAME 64

/**
 * @brief One name and where it was seen
 */
typedef struct {
  char name[TALLY_NAME]; // The name.
  int lessons;           // Number of lessons that use it.
  int first;             // First lesson that uses it.
  int last;              // Last lesson counted.
} tally_row_t;

/**
 * @brief Names with their counts, in the order they were first seen
 */
typedef struct {
  tally_row_t rows[TALLY_MAX]; // The names.
  int count;                   // How many there are.
} tally_t;

/**
 * @brief Count a name, once for each lesson
 *
 * @param t tally, all zeros at the start
 * @param name name
 * @param lesson lesson number, never smaller than in the call before
 * @return none
 */
void tally_add(tally_t *t, const char *name, int lesson);

/**
 * @brief Find a name
 *
 * @param t tally
 * @param name name
 * @return its row, or NULL
 */
const tally_row_t *tally_find(const tally_t *t, const char *name);

#endif // TALLY_H
```

```c
// src/tally.c
#include "tally.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

const tally_row_t *tally_find(const tally_t *t, const char *name) {
  for (int i = 0; i < t->count; ++i)
    if (strcmp(t->rows[i].name, name) == 0)
      return &t->rows[i];
  return NULL;
}

/**
 * @brief Add a name that was never seen before
 *
 * @param t tally
 * @param name name
 * @param lesson lesson number
 * @return none
 */
static void add_row(tally_t *t, const char *name, int lesson) {
  if (t->count >= TALLY_MAX)
    return;
  tally_row_t *r = &t->rows[t->count++];
  *r = (tally_row_t){.lessons = 1, .first = lesson, .last = lesson};
  snprintf(r->name, sizeof(r->name), "%s", name);
}

void tally_add(tally_t *t, const char *name, int lesson) {
  const tally_row_t *found = tally_find(t, name);
  if (found == NULL)
    add_row(t, name, lesson), found = &t->rows[t->count - 1];
  tally_row_t *r = &t->rows[found - t->rows];
  r->lessons += r->last != lesson, r->last = lesson;
}
```

```c
// src/page.h
#ifndef PAGE_H
#define PAGE_H

#include <stdbool.h>

// Room for the text of one page in bytes.
#define PAGE_MAX (1024 * 1024)

/**
 * @brief Text that grows line by line
 */
typedef struct {
  char text[PAGE_MAX]; // The text, always terminated.
  int length;          // Bytes used.
  bool cut;            // True when something did not fit.
} page_t;

/**
 * @brief Add formatted text to the end of a page
 *
 * @param p page, all zeros at the start
 * @param format printf format
 * @param ... values for the format
 * @return none
 */
void page_add(page_t *p, const char *format, ...);

/**
 * @brief Put a page into a document, between two marker lines
 *
 * The markers are <!-- begin NAME --> and <!-- end NAME -->.
 *
 * @param p page
 * @param path document
 * @param name NAME in the markers
 * @return false when a marker is missing or the file cannot be written
 */
bool page_splice(const page_t *p, const char *path, const char *name);

/**
 * @brief Print a page, or put it into a document
 *
 * @param p page
 * @param path document, or NULL to print
 * @param name NAME in the markers
 * @return true on success
 */
bool page_show(const page_t *p, const char *path, const char *name);

#endif // PAGE_H
```

```c
// src/page.c
#include "page.h"
#include "raylib.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void page_add(page_t *p, const char *format, ...) {
  va_list args;
  va_start(args, format);
  int room = PAGE_MAX - p->length;
  int n = vsnprintf(p->text + p->length, (size_t)room, format, args);
  va_end(args), p->cut = p->cut || n < 0 || n >= room;
  p->length += p->cut ? (int)strlen(p->text + p->length) : n;
}

/**
 * @brief Find the text right after a marker line, or the marker itself
 *
 * @param text document
 * @param word begin or end
 * @param name NAME in the marker
 * @return place, or NULL when the marker is missing
 */
static const char *find_marker(const char *text, const char *word,
                               const char *name) {
  char marker[128];
  snprintf(marker, sizeof(marker), "<!-- %s %s -->\n", word, name);
  const char *at = strstr(text, marker);
  return at && strcmp(word, "begin") == 0 ? at + strlen(marker) : at;
}

/**
 * @brief Write a document with a page between two places
 *
 * @param p page
 * @param path document
 * @param head text that starts with the part before the page
 * @param size length of that part in bytes
 * @param tail text of the document after the page
 * @return true when every byte was written
 */
static bool write_parts(const page_t *p, const char *path, const char *head,
                        int size, const char *tail) {
  FILE *f = fopen(path, "wb");
  if (f == NULL)
    return false;
  bool ok = fprintf(f, "%.*s%s%s", size, head, p->text, tail) >= 0;
  return fclose(f) == 0 && ok;
}

/**
 * @brief Cut a document at its markers and write it with the new page
 *
 * @param p page
 * @param path document
 * @param text the document as read
 * @param name NAME in the markers
 * @return true on success
 */
static bool splice_text(const page_t *p, const char *path, const char *text,
                        const char *name) {
  const char *from = find_marker(text, "begin", name);
  const char *to = from ? find_marker(from, "end", name) : NULL;
  if (to == NULL || p->cut)
    return false;
  return write_parts(p, path, text, (int)(from - text), to);
}

bool page_splice(const page_t *p, const char *path, const char *name) {
  char *text = LoadFileText(path);
  bool ok = text != NULL && splice_text(p, path, text, name);
  UnloadFileText(text);
  return ok;
}

bool page_show(const page_t *p, const char *path, const char *name) {
  if (path != NULL)
    return page_splice(p, path, name);
  return printf("%s", p->text) >= 0 && !p->cut;
}
```

```c
// tools/flagscan.c
#include "flags.h"
#include "page.h"
#include "raylib.h"
#include "repo.h"
#include <stdio.h>

// Folder with the lessons when none is given.
#define FOLDER ".."

// The lessons, the counts and the text.
static repo_t repo;
static tally_t flags, targets;
static page_t page;

/**
 * @brief Count the flags and targets of one lesson
 *
 * @param l lesson
 * @return none
 */
static void scan(const lesson_t *l) {
  char *a = lesson_text(l, "Makefile"), *b = lesson_text(l, "Makefile");
  if (a != NULL)
    flags_scan(&flags, a, l->number);
  if (b != NULL)
    targets_scan(&targets, b, l->number);
  UnloadFileText(a), UnloadFileText(b);
}

/**
 * @brief Write one table row
 *
 * @param r counted name
 * @param e its explanation, or NULL
 * @return none
 */
static void row(const tally_row_t *r, const entry_t *e) {
  page_add(&page, "| `%s` | %d | `0x%02X` | %s |\n", r->name, r->lessons,
           r->first, e ? e->about : "NOT EXPLAINED");
}

/**
 * @brief Write one table
 *
 * @param title head of the first column
 * @param t tally
 * @param find function that explains a name
 * @return none
 */
static void table(const char *title, const tally_t *t,
                  const entry_t *(*find)(const char *)) {
  page_add(&page, "| %s | Lessons | First | What it does |\n", title);
  page_add(&page, "| --- | --- | --- | --- |\n");
  for (int i = 0; i < t->count; ++i)
    row(&t->rows[i], find(t->rows[i].name));
}

/**
 * @brief Count every lesson and write both tables
 *
 * @param folder folder with the lessons
 * @return none
 */
static void write_tables(const char *folder) {
  repo_open(&repo, folder);
  for (int i = 0; i < repo.count; ++i)
    scan(&repo.at[i]);
  table("Flag", &flags, flag_find), page_add(&page, "\n");
  table("Target", &targets, target_find);
}

int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_WARNING);
  write_tables(argc > 1 ? argv[1] : FOLDER);
  return page_show(&page, argc > 2 ? argv[2] : NULL, "flags") ? 0 : 1;
}
```

## Build and run

```sh
cd lessons/0xF8-appendix-build-and-make
make run
```

On the computer on which this book was made it prints:

```text
tool                   tested with    found          verdict  use
clang         needed   21.0.0         21.0.0         ok       compiler
make          needed   3.81           3.81           ok       runs the Makefile
python3       optional 3.15.2         3.15.2         ok       gate.py
clang-format  optional 22.1.8         22.1.8         ok       layout of code
lldb          optional 2103.0.34.407  2103.0.34.407  ok       debugger
git           optional 2.48.1         2.48.1         ok       history
sox           optional -                             runs     sounds
Aseprite      optional 1.3.18.6       1.3.18.6       ok       pictures
Tiled         optional 1.12.2         1.12.2         ok       maps

C standard    201112
raylib.h      6.2, the book was tested with 6.2
window        opened and closed

Ready.
```

The last lines need a word. The program opens a real window that stays hidden, and closes it again. On our first try the screen was locked and asleep. Then macOS has no display to offer, and the program said `did not open; is the display asleep?` and `Not ready, see above.` That was an honest answer. Wake the display and try again.

The column "tested with" is not a rule. It says which version we used. An older or newer one will often work. Only `clang` and `make` are needed to build the lessons. The others are for the art, the maps, the sounds and the checks.

`make refresh` reads the lessons again and writes the two tables above anew.

## Line by line

### setup.c

- `popen` and `pclose` run a command and let us read what it prints. They are not part of the C standard, so with `-std=c11` their declarations are hidden, and we write them ourselves. Windows calls them `_popen` and `_pclose`.
- `TOOLS` lists each tool: name, command, tested version, whether the lessons need it, and what for.
- `setup_judge` compares. For make it gets the text "GNU Make 3.81" and finds "3.81", the same as tested: `SETUP_OK`. The text of sox holds no version on our computer, so all it can say is `SETUP_RUNS`. No output at all means `SETUP_MISSING`.
- `run_command` adds `2>&1` to the command, which sends error messages the same way as normal output. The exit code decides: a shell that cannot find a program ends with 127, and we return `NULL`.
- `check_tool` writes one row. It returns 1 only for a tool that is needed and missing.
- `setup_check` writes the head and every row, and adds up the missing tools.

### version.c

- `version_length` measures a run of digits and dots, such as 6 for "21.0.0". It returns 0 when no dot is inside. That way the 2 in "clang2" is not mistaken for a version.
- `version_find` jumps from number to number until one has a dot.
- `next_part` goes behind the next dot: "3.81" becomes "81".
- `version_compare` compares part by part as numbers. "3.9" is older than "3.81", because 9 is less than 81. A comparison of letters would say the opposite, because "9" comes after "8".

### doctor.c

- `add_library` prints `__STDC_VERSION__`, a number built into the compiler. 201112 means the edition of December 2011, which is C11. `RAYLIB_VERSION` comes from `raylib.h`.
- `add_window` opens a window that stays hidden. It closes it only when it was open. Closing a window that never opened ended our first version with a crash.
- `doctor_run` joins the parts and returns 0 or 1 as exit code, so a script can use the answer.

### flags.c

- `FLAGS` and `TARGETS` hold the explanations of the tables.
- `flag_find` compares only as many letters as the entry has. So `-O2` finds `-O`, and `-I/opt/x` finds `-I`. The order matters: `-Wl,` must come before any shorter entry it starts with.
- `target_find` wants the exact name.
- `compiles` picks the lines that give words to the compiler: recipes with `$(CC)` and variables with `FLAGS` or `INCLUDES` in their name.
- `scan_line` cuts a line at spaces and commas. A word counts when it has one dash and then a letter. `--cflags` has two dashes and belongs to `pkg-config`.
- `flags_scan` does this for a whole file. `target_length` measures a name before a colon, but not before `:=`, which is a variable. `targets_scan` counts those names.

### repo.c

- `lesson_number` turns "0xF8-appendix" into 248 (15 x 16 + 8). It returns -1 for "scripts".
- `add_lesson` keeps a folder when it has such a name. `by_number` and `by_path` tell `qsort` what comes first.
- `repo_open` lists a folder and sorts the lessons. `lesson_text` reads one file of a lesson, and `lesson_chapter` its chapter from `CHAPTERS`.
- `visit_file` hands a file to your function, but skips everything in `build`. `lesson_visit` does it for all files with some endings.
- `text_next_line` cuts a text into lines. It writes a zero byte over the line end and moves your pointer to the next line.

### tally.c and page.c

- `tally_find` looks for a name and `add_row` appends one. `tally_add` counts a lesson once, even when a name appears there ten times: it compares with `last`.
- `page_add` works like `printf`, but appends to one large text. When something does not fit, `cut` becomes true and the page is never written.
- `find_marker` looks for a line such as `<!-- begin flags -->`, which Markdown does not show. `splice_text` cuts the document there, and `write_parts` writes the part before, the new page and the part after.
- `page_splice` reads the document first. `page_show` prints instead when no document is given.

### flagscan.c

- `scan` counts one lesson. It reads the `Makefile` twice, because each scan writes zero bytes into its text.
- `table` writes the head of a table and one row for each name in a tally. A name without an explanation gets the words NOT EXPLAINED, so we notice a new flag.
- `write_tables` scans every lesson and then writes both tables.

## Under the hood

### Why the order of libraries matters

`-lraylib` stands at the end, after our own files. Many linkers read their list from left to right and take from a library only what is still missing at that moment. If the library comes first, nothing is missing yet, and later the names are not found. The linker of macOS is not so strict, but the order works everywhere.

### What `-O2` changes

Optimizing makes the program faster by moving, joining and removing work. Its result must stay the same, as long as your program follows the rules of C. In a debugger you notice it: lines run in another order, and variables disappear. For that reason lesson [0xFC](chapter-0xFC-appendix-lldb.md) builds with `-O0 -g`.

## Testing

`make test` prints:

```text
flags: find, flags, targets: ok
repo: numbers, lines, walk, page: ok
setup: find, compare, judge: ok
```

- **flags:** a small `Makefile` in a string holds a comment with `-g`, a recipe with `rm -rf` and an option `--libs`. None of the three may be counted.
- **repo:** the test makes two tiny lessons in `build/book` and walks through them. A file in a `build` folder must not appear.
- **setup:** versions are compared in both directions, and a tool can be fine, newer, older, without a number, or missing.

Broken on purpose, each version was caught: counting words with two dashes, taking `name:=` for a target, comparing versions as letters, and visiting the `build` folder. The first test did not catch the second one, because it had a space before `:=`. We changed the test.

What no test covers: `doctor` itself asks the real computer, and that is different everywhere.

## Common mistakes

- **Spaces in place of a tab.** Make then says `missing separator`. Every recipe line needs a real tab.
- **`make: Nothing to be done`.** This is not an error. Everything is up to date.
- **`No such file or directory: raylib.h`.** `-I` points to the wrong folder. Look at what `brew --prefix raylib` prints.
- **`Undefined symbols ... _InitWindow`.** The compiler found the header but the linker did not find the library. `-L` or `-l` is missing.

## Checkpoint

You are done when

- `make run` ends with `Ready.`, or you know which line says why not,
- you can say what `$@` and `$<` stand for in the rule for tests,
- you can explain why `clean` is phony.

## Exercises

1. In the rule for tests, what are `%`, `$<` and `$@` when you ask for `build/flags_test`?
2. Which version is newer, 1.12.2 or 1.9.4, and how does `version_compare` find out?
3. Add `cmake` to the table as an optional tool, tested with a version of your choice. What does `doctor` say when it is not installed?
4. Run `touch src/page.h` and then `make`. Why does the program build again?

## Answers

1. `%` is `flags`, `$<` is `tests/flags_test.c`, and `$@` is `build/flags_test`.
2. 1.12.2. The first parts are equal, so it compares 12 with 9 and returns 3, a positive number.
3. Add `{"cmake", "cmake --version", "4.0", false, "other builds"}`. Without cmake the row says `MISSING`, and the last line can still be `Ready.`, because the tool is optional.
4. `touch` gives the file a new time. `HEADERS` is a prerequisite of the program, so the program is now older than one of them.

## What you learned

- A flag tells the compiler how to work, a rule tells make when to call it.
- Make compares times, not contents.
- A table in a chapter can be made by a program, and then it is never out of date for long.
- Versions are compared as numbers, part by part.

## Next

Which functions of raylib does the book use, and where are they explained? [0xF9 - Appendix: raylib](chapter-0xF9-appendix-raylib.md).
