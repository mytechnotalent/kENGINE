# Lesson 0xDD - Release Notes

> **Before you start:** [Lesson 0xDC - Final QA](chapter-0xDC-final-qa.md)
>
> **Goal:** players want to know what is new, and they do not want to read our code to find out. We keep one small text file with a line for every change, and a program turns it into release notes. By the end you will be able to write changes in the words of a player, design a tiny file format, and find a wrong line in it.
>
> **Files:** [`lessons/0xDD-release-notes/`](../lessons/0xDD-release-notes/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses.

## What you need

- Lessons `0xC0` to `0xDC` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| release notes | a text that tells players what changed in a version |
| version | one numbered state of the game |
| Markdown | a simple way to write headings and lists in plain text, used by this book too |
| format | the rules for how a file is written |
| generate | let a program write something |
| comment | a line for people that the program skips |

## Two readers, two languages

Remember the lift from `0xDC`. This is how a programmer would write it down:

> turn_lifts: MOVE_BACK to MOVE_AWAY if level_fits fails with HEAD_ROOM

A player has never heard of `MOVE_BACK`. This is the same change for a player:

> A lift could rise under one shoulder and trap you.

Good release notes follow three rules. Say what the player **notices**. Write one change per line. Leave out what nobody can notice, such as a function with a better name.

## Write it down at once

Who can remember on the last day what was changed in eight weeks? So you write the line on the day of the change, while you still know it. All lines live in one file, `changes.txt`:

```text
# What changed for the player. The newest version comes first.
# Every change begins with new, changed or fixed.
version 1.0.0
new: The screen shakes and flashes red when you are hurt.
new: A short white flash shows that you picked something up.
new: Sparks fly where a shot lands.
new: You hear your own footsteps.
fixed: A lift could rise under one shoulder and trap you.
version 0.9.0
new: Six levels, from The Gatehouse to The Warden.
new: Four weapons and seven kinds of enemies.
new: Three difficulties: easy, normal and hard.
new: Three save slots.
new: Options for volume, mouse speed, view angle and fullscreen.
new: Every key can be changed.
```

The format has four rules, and you can learn it in a minute:

| Line begins with | Meaning |
| --- | --- |
| `#` | a comment, skipped |
| `version ` | the lines below belong to this version |
| `new: ` | something that was not there before |
| `changed: ` | something that works in another way |
| `fixed: ` | a bug that is gone |

## Why a program writes the notes

We could write the finished notes by hand. Then we would sort them by hand, too, and put the headings in, and one day a fix would stand under "New". The program does the dull part. You write the lines in any order, and they come out sorted: the newest version first, and in each version new, changed, fixed.

More important, the program checks. Suppose somebody writes `added:` instead of `new:`. A program that silently skips lines it does not know would lose this change, and nobody would notice. Ours stops:

```text
changes.txt: line 6 makes no sense
```

I got this message by changing line 6 in a copy. A number is worth a lot here. "The file is wrong" would send you searching.

## The code

```text
changes.txt                <- new: every change, one line each
src/
  notes.h, notes.c         <- new: reads and prints the changes
tests/
  notes_test.c             <- new
tools/
  relnotes.c               <- new: writes the notes
```

The game itself does not change. The soak test of `0xDC` stays in its lesson.

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `shell.h`, `shell.c` | the table of all menus | `0xCE` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `game.c` | the game loop with all screens | `0xDA` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |

```c
// src/notes.h
#ifndef NOTES_H
#define NOTES_H

#include <stdbool.h>
#include <stdio.h>

// Largest changes file in bytes, and most versions and changes in it.
#define NOTES_BYTES 16384
#define VERSIONS_MAX 32
#define NOTES_MAX 256

/**
 * @brief Kinds of changes, in the order of the notes
 */
typedef enum {
  NOTE_NEW,     // Something that was not there before.
  NOTE_CHANGED, // Something that works in another way.
  NOTE_FIXED,   // A bug that is gone.
  NOTE_KINDS,   // Number of kinds.
} note_kind_t;

/**
 * @brief One change
 */
typedef struct {
  int version;      // Index of its version.
  note_kind_t kind; // Kind.
  const char *text; // Sentence for the player.
} note_t;

/**
 * @brief A changes file in memory
 */
typedef struct {
  char bytes[NOTES_BYTES];            // Text of the file, cut into pieces.
  const char *versions[VERSIONS_MAX]; // Version numbers, newest first.
  int version_count;                  // Versions stored.
  note_t notes[NOTES_MAX];            // Changes in file order.
  int count;                          // Changes stored.
  int bad_line;                       // First line that makes no sense, or 0.
} notes_t;

/**
 * @brief Read a changes file
 *
 * @param n notes
 * @param path file
 * @return false when the file is missing or a line makes no sense
 */
bool notes_load(notes_t *n, const char *path);

/**
 * @brief Write the notes as Markdown, sorted by version and kind
 *
 * @param n notes
 * @param f open file
 * @return none
 */
void notes_print(const notes_t *n, FILE *f);

#endif // NOTES_H
```

```c
// src/notes.c
#include "notes.h"
#include "textfile.h"
#include <string.h>

// Most lines in a changes file.
#define LINES_MAX 512

// Beginnings of the lines and headings of the notes, by note_kind_t.
static const char *const WORDS[NOTE_KINDS] = {"new: ", "changed: ", "fixed: "};
static const char *const HEADINGS[NOTE_KINDS] = {"New", "Changed", "Fixed"};
// Lines of the file.
static char *lines[LINES_MAX];

/**
 * @brief Text after a word at the beginning of a line
 *
 * @param line line
 * @param word word
 * @return rest of the line, NULL when it begins with something else
 */
static const char *after(const char *line, const char *word) {
  size_t n = strlen(word);
  return strncmp(line, word, n) == 0 ? line + n : NULL;
}

/**
 * @brief Store a version
 *
 * @param n notes
 * @param line line of the file
 * @return true when the line names a version
 */
static bool read_version(notes_t *n, const char *line) {
  const char *text = after(line, "version ");
  if (text == NULL || n->version_count >= VERSIONS_MAX)
    return false;
  n->versions[n->version_count++] = text;
  return true;
}

/**
 * @brief Kind of change that a line begins with
 *
 * @param line line of the file
 * @return note_kind_t, NOTE_KINDS when it is no change
 */
static int kind_of(const char *line) {
  int k = 0;
  while (k < NOTE_KINDS && after(line, WORDS[k]) == NULL)
    ++k;
  return k;
}

/**
 * @brief Store a change of the version read last
 *
 * @param n notes
 * @param line line of the file
 * @return true when the line is a change and has a version above it
 */
static bool read_note(notes_t *n, const char *line) {
  int k = kind_of(line), version = n->version_count - 1;
  if (k == NOTE_KINDS || version < 0 || n->count >= NOTES_MAX)
    return false;
  const char *text = after(line, WORDS[k]);
  n->notes[n->count++] = (note_t){version, (note_kind_t)k, text};
  return true;
}

/**
 * @brief Read one line
 *
 * @param n notes
 * @param line line without spaces at its ends
 * @return false when it makes no sense
 */
static bool read_line(notes_t *n, const char *line) {
  return line[0] == '\0' || line[0] == '#' || read_version(n, line) ||
         read_note(n, line);
}

/**
 * @brief Read every line of the text in memory
 *
 * @param n notes
 * @return number of the first line that makes no sense, 0 when all are fine
 */
static int read_all(notes_t *n) {
  int count = text_lines(n->bytes, lines, LINES_MAX);
  for (int i = 0; i < count; ++i)
    if (!read_line(n, lines[i]))
      return i + 1;
  return 0;
}

bool notes_load(notes_t *n, const char *path) {
  n->version_count = n->count = n->bad_line = 0;
  if (file_read(path, n->bytes, NOTES_BYTES) < 0)
    return false;
  n->bad_line = read_all(n);
  return n->bad_line == 0 && n->count > 0;
}

/**
 * @brief Write one change, with a heading above the first one
 *
 * @param t change
 * @param first true for the first change of its kind
 * @param f open file
 * @return none
 */
static void print_note(const note_t *t, bool first, FILE *f) {
  if (first)
    fprintf(f, "\n### %s\n\n", HEADINGS[t->kind]);
  fprintf(f, "- %s\n", t->text);
}

/**
 * @brief Write the changes of one kind in one version
 *
 * @param n notes
 * @param version index of the version
 * @param kind kind
 * @param f open file
 * @return none
 */
static void print_kind(const notes_t *n, int version, int kind, FILE *f) {
  int written = 0;
  for (const note_t *t = n->notes; t < n->notes + n->count; ++t)
    if (t->version == version && (int)t->kind == kind)
      print_note(t, written++ == 0, f);
}

void notes_print(const notes_t *n, FILE *f) {
  fprintf(f, "# kENGINE release notes\n");
  for (int v = 0; v < n->version_count; ++v) {
    fprintf(f, "\n## Version %s\n", n->versions[v]);
    for (int k = 0; k < NOTE_KINDS; ++k)
      print_kind(n, v, k, f);
  }
}
```

```c
// tools/relnotes.c
#include "notes.h"

// The changes, and the notes made from them.
#define CHANGES_FILE "changes.txt"
#define NOTES_FILE "build/RELEASE_NOTES.md"

/**
 * @brief Write the notes to the screen and to a file
 *
 * @param n notes
 * @return true on success
 */
static bool publish(const notes_t *n) {
  FILE *f = fopen(NOTES_FILE, "w");
  if (f == NULL)
    return false;
  notes_print(n, stdout), notes_print(n, f);
  return fclose(f) == 0;
}

/**
 * @brief Make the release notes
 *
 * @param none
 * @return 0 on success, 1 when a file or a line is wrong
 */
int main(void) {
  static notes_t n;
  if (notes_load(&n, CHANGES_FILE) && publish(&n))
    return 0;
  printf("%s: line %d makes no sense\n", CHANGES_FILE, n.bad_line);
  return 1;
}
```

```c
// tests/notes_test.c
#include "notes.h"
#include "textfile.h"
#include <assert.h>
#include <string.h>

// Files of the test.
#define CHANGES "build/test_changes.txt"
#define OUTPUT "build/test_notes.md"

// A changes file that is not sorted by kind, and the notes made from it.
static const char INPUT[] = "# hi\nversion 2.0.0\nfixed: B.\nnew: A.\n"
                            "fixed: C.\n\nversion 1.0.0\nchanged: D.\n";
static const char WANTED[] =
    "# kENGINE release notes\n\n## Version 2.0.0\n\n### New\n\n- A.\n"
    "\n### Fixed\n\n- B.\n- C.\n\n## Version 1.0.0\n\n### Changed\n\n- D.\n";
// Notes and the text that was written.
static notes_t n;
static char out[NOTES_BYTES];

/**
 * @brief Read changes from a text
 *
 * @param text content of the changes file
 * @return true when every line made sense
 */
static bool load(const char *text) {
  assert(file_write(CHANGES, text));
  return notes_load(&n, CHANGES);
}

/**
 * @brief Changes are sorted by version and kind, comments disappear
 *
 * @param none
 * @return none
 */
static void test_sorted(void) {
  assert(load(INPUT));
  FILE *f = fopen(OUTPUT, "wb");
  assert(f != NULL);
  notes_print(&n, f), fclose(f);
  assert(file_read(OUTPUT, out, sizeof(out)) > 0);
  assert(strcmp(out, WANTED) == 0);
}

/**
 * @brief The number of a wrong line is reported
 *
 * @param none
 * @return none
 */
static void test_wrong(void) {
  assert(!load("version 1.0.0\nnew: A.\nadded: B.\n") && n.bad_line == 3);
  assert(!load("new: A.\nversion 1.0.0\n") && n.bad_line == 1);
  assert(!load("version 1.0.0\nnew:\n") && n.bad_line == 2);
  assert(!load("version 1.0.0\n") && n.bad_line == 0);
  assert(!notes_load(&n, "build/none.txt"));
}

/**
 * @brief The changes of the game can be read, and no version is empty
 *
 * @param none
 * @return none
 */
static void test_game(void) {
  int used[VERSIONS_MAX] = {0};
  assert(notes_load(&n, "changes.txt"));
  for (int i = 0; i < n.count; ++i)
    ++used[n.notes[i].version];
  for (int v = 0; v < n.version_count; ++v)
    assert(used[v] > 0);
}

int main(void) {
  test_sorted(), test_wrong(), test_game();
  puts("notes: sorted, complete, and wrong lines are found");
  return 0;
}
```

## Build and run

```sh
make report
make test
```

`make report` prints the notes:

```text
# kENGINE release notes

## Version 1.0.0

### New

- The screen shakes and flashes red when you are hurt.
- A short white flash shows that you picked something up.
- Sparks fly where a shot lands.
- You hear your own footsteps.

### Fixed

- A lift could rise under one shoulder and trap you.

## Version 0.9.0

### New

- Six levels, from The Gatehouse to The Warden.
- Four weapons and seven kinds of enemies.
- Three difficulties: easy, normal and hard.
- Three save slots.
- Options for volume, mouse speed, view angle and fullscreen.
- Every key can be changed.
```

The same text is now in `build/RELEASE_NOTES.md`. The `#` signs mean headings in Markdown, and many websites show them that way.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### `after`

It compares the beginning of a line with a word. For `"new: You hear"` and the word `"new: "` it returns the address five characters later, so the rest is `"You hear"`. Nothing is copied. For any other beginning it returns `NULL`.

### `read_version`, `kind_of` and `read_note`

`read_version` stores the text after `version `. `kind_of` tries the three words in order and returns 0, 1 or 2, and 3 when none fits. `read_note` stores the change together with the version that was read last. If two versions were read, that is number 1. A change above the first version belongs to nobody and is refused.

### `read_line`, `read_all` and `notes_load`

`read_line` accepts an empty line, a comment, a version or a change. `||` stops at the first yes. `read_all` returns the number of the first bad line. The computer counts from 0 and people count from 1, so it adds 1. `notes_load` clears the counters, reads the file, and wants at least one change.

### `print_note`, `print_kind` and `notes_print`

`print_kind` goes through all changes and prints those of one version and one kind. Before the first one `print_note` prints the heading. `written++ == 0` is true only once, so a kind without changes gets no heading. `notes_print` is two loops around it. With 2 versions and 3 kinds it looks through the list six times, which is nothing for a list of a few lines.

### `publish` and `main`

`publish` writes the same notes to the screen and to `build/RELEASE_NOTES.md`. `main` names the bad line if there is one, and its exit code of 1 stops `make`.

## Under the hood

- **One big block of text.** The whole file is read into `bytes`. `text_lines` cuts it into lines, and every version and change is only an address inside this block. So `notes_t` must stay alive as long as you use the texts.
- **Limits.** There is room for 16384 bytes, 32 versions and 256 changes. A change too many is reported as a line that makes no sense, and not written past the end of the array.
- **Why not from the history of the code?** Some projects make their notes from the messages that programmers write when they store their work. Those messages are for programmers. We would be back at `MOVE_BACK`.
- **The order of versions.** The program keeps the order of the file. It does not compare numbers. Put the newest version at the top.

## Testing

`tests/notes_test.c` checks:

- unsorted changes in two versions come out sorted, compared letter by letter with the expected text
- the unknown word `added:` in line 3 is reported as line 3
- a change before the first version, and a change without a text, are refused
- a file with a version but no change, and a missing file, are refused
- the real `changes.txt` can be read, and none of its versions is empty

```text
notes: sorted, complete, and wrong lines are found
```

## Common mistakes

- **Writing for yourself.** Read each line and ask: would a player understand it?
- **Waiting until the last day.** Half of the changes are forgotten by then.
- **Promising what is not there.** Notes tell what the game does today, not what you plan.
- **Skipping unknown lines silently.** Report them with their number.
- **Hiding fixes.** "You could get trapped" is not nice to write, but the player who was trapped is glad to read it.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints two versions.
- You added a line of your own, and it appeared under the right heading.
- You broke a line, and the program named its number.
- You can say why the notes do not mention a renamed function.

## Exercises

1. Rewrite for a player: "sane_ent refuses vel above SPEED_MAX".
2. Which number does `kind_of` return for the line `fixed: The door.`? And for `Fixed: The door.`?
3. Add a fourth kind, `removed: `. How many places must change?
4. Print a last line such as "6 changes in version 1.0.0".

## Answers

1. For example: "A broken save file could freeze the game."
2. 2 for the first one. 3, which means none, for the second one, because a capital F is another letter.
3. Three: the list `note_kind_t`, the array `WORDS` and the array `HEADINGS`. The loops use `NOTE_KINDS` and follow by themselves.
4. Count the notes with `t->version == v` in `notes_print` and print the number. The expected text in the test must get the line, too.

## What you learned

- Release notes are for players and tell what they notice.
- Write a change down on the day you make it.
- A tiny format with clear rules is enough.
- A good error message names the line.
- Let a program do the sorting and the checking.

## Next

[Lesson 0xDE - Version Number](chapter-0xDE-version-number.md): what the three numbers in 1.0.0 mean, and how the game, its saves and its notes agree on them.
