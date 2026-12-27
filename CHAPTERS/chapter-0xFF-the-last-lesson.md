# Lesson 0xFF - The Last Lesson

> **Before you start:** [Lesson 0xFE - The Road to kDOOM](chapter-0xFE-the-road-to-kdoom.md)
>
> **Goal:** look back at what was built, count it honestly, name what is missing, and choose what to do next. By the end you will have a program that measures a whole book of code, and a plan of your own.
>
> **Files:** [`lessons/0xFF-the-last-lesson/`](../lessons/0xFF-the-last-lesson/)

`0xFF` is 255, the largest number that fits into one byte. We began at `0x00`, so this is lesson number 256. The program of this last lesson is called `count`.

## What you need

- Everything, or as much of it as you have done
- Lesson `0xF8`: the modules `repo` and `page`
- Lesson `0xF9`: `code_blank`, which removes comments and strings from a source

## New words

| Word | Meaning |
| --- | --- |
| line of code | a line that still holds something after comments and empty lines are gone |
| snapshot | a complete copy of something at one moment, as every lesson holds a copy of the game |
| hash | a number calculated from data, nearly always different for different data |
| scope | what belongs to a project, and what does not |
| to fork | to take a copy of a project and develop it in your own direction |

## What you built

In lesson `0x00` a window opened and showed one line of text. Since then you have built, piece by piece:

- **the ground:** memory, arrays, files, strings, states, tests (`0x02` to `0x1C`)
- **an engine:** time, input, assets, sound, text, particles, path finding (`0x20` to `0x3F`)
- **a world in three dimensions:** meshes, light, sectors, doors, lifts, sprites (`0x40` to `0x5F`)
- **a pipeline:** maps from Tiled, pictures from Aseprite, checks for both (`0x60` to `0x7F`)
- **a game:** weapons, enemies, items, keys, menus, saves (`0x80` to `0x9F`)
- **its content:** pictures, sounds and six levels (`0xA0` to `0xCF`)
- **a product:** balance, tests, speed, a package that others can start (`0xD0` to `0xF7`)

That is a small first-person shooter from the first line to the last. You can explain every part of it, because you wrote every part of it.

## Counting honestly

How much code is it? A large number sounds good, and you can get one without any work. Each lesson holds a snapshot of the program, so the same file lies in many folders. Counting all of them would count your work many times. So the program makes three columns:

| Column | What it counts |
| --- | --- |
| All lessons | every `.c` and `.h` file, copies included |
| Each file once | files with exactly the same text count only the first time |
| Last game | the files of the last lesson that holds the whole game |

The middle column is still generous: a file that changed by one letter counts again. The last column is the honest answer to "how large is the game?".

Lines need the same care. Every file starts with a license of about 20 lines, and every function has a comment. Look at this example with 7 lines:

```c
/**
 * @brief Double a number
 */
int twice(int n) {

  return 2 * n;
}
```

Lines: 7. Lines with code: 3. We print both.

Here are the numbers. The table was written by the program with `make refresh`.

<!-- begin numbers -->
256 lessons; the last game is in 0xF7.

| Counted | All lessons | Each file once | Last game |
| --- | --- | --- | --- |
| C files | 7649 | 1508 | 210 |
| Lines | 969821 | 195888 | 28127 |
| Lines with code | 307847 | 64999 | 9049 |
| Functions | 42824 | 9861 | 1287 |
| Test programs | 673 | 281 | 29 |
| Checks | 10083 | 4184 | 504 |
<!-- end numbers -->

What each row means: "Functions" are functions with a body. "Test programs" are the files in folders named `tests`. "Checks" are calls of `assert`. One check inside a loop may run a thousand times, but it counts once.

## What the game does not have

A finished game is one whose makers decided what to leave out. This is our list, and you can check every line in the source:

- **No music.** There are sound effects, made by a script with SoX, but no melody. We decided that early.
- **Enemies have one side.** A sprite always shows its front, also when the enemy walks away. Doom draws each figure from eight sides.
- **No rooms above rooms.** A cell has one floor and one ceiling. No bridge that you can walk over and under.
- **Only square walls.** The map is a grid. No slanted walls, no round halls.
- **No jumping, no crouching.**
- **No automap**, the map view on which Doom players find their way.
- **No gamepad in the finished game.** Lessons `0x2F` and `0x7A` show how to read one, but the game is played with keyboard and mouse.
- **No multiplayer**, and no editor inside the game. Tiled is the editor.
- **Art made by scripts.** It fits together and it is ours, but a trained artist would do it better.
- **Built and tested on one kind of computer:** a Mac with Apple Silicon. The code avoids what only macOS has, but nobody ran the game on Windows or Linux while this book was written. If you do, expect small problems, and write down what you find.

None of this is a secret or a shame. A list like this is part of every good release.

## Where you can go

Choose one thing, small enough to finish in a week.

**Small, with what you know**

1. A seventh level. Lesson [0xFB](chapter-0xFB-appendix-tiled.md) has everything a map can hold, and `campaign.c` has the list of levels.
2. A new enemy. Add a line to the table of kinds in `defs.c`, a sheet, and one new idea for its behavior.
3. A new palette. All pictures use 64 colors, so one changed file gives the game another mood.

**Medium, with something new**

4. Music. raylib plays it with `LoadMusicStream` and `UpdateMusicStream`. Make one loop in LMMS (lesson `0x1C`) and stop it in the pause menu.
5. The gamepad. Lesson `0x7A` has the mapping. The work is in the menus and in the options screen.
6. Enemies with eight sides. Lesson `0x50` has the mathematics. You need seven more drawings per frame.
7. An automap: draw the `sectors` layer from above and show only what the player has seen.

**Large**

8. Build and test the game on Linux or Windows, and repair what breaks.
9. Make another game with the same engine. Then you will see which parts are really engine and which are game.
10. Go to the real thing: [kDOOM Development](https://github.com/mytechnotalent/kDOOM-Development) and, for the view from outside, [kDOOM Hacking](https://github.com/mytechnotalent/kDOOM-Hacking). Lesson [0xFE](chapter-0xFE-the-road-to-kdoom.md) is the bridge.

And show it to somebody. Watch them play and say nothing. You will learn more in ten minutes than in a week alone.

## The code

```c
// src/count.h
#ifndef COUNT_H
#define COUNT_H

#include <stdbool.h>
#include <stdint.h>

// Most different files that can be told apart.
#define SEEN_MAX 32768

/**
 * @brief What is counted
 */
typedef enum {
  N_FILES,     // Files that end in .c or .h.
  N_LINES,     // All lines.
  N_CODE,      // Lines with code: no comments, strings alone or # lines.
  N_FUNCTIONS, // Functions with a body.
  N_TESTS,     // Files in a folder named tests.
  N_CHECKS,    // Calls of assert.
  N_KINDS,     // Number of kinds.
} number_t;

/**
 * @brief Numbers for a group of files, indexed by number_t
 */
typedef struct {
  int n[N_KINDS]; // One number per kind.
} count_t;

/**
 * @brief Files that were seen, by a number made from their text
 */
typedef struct {
  uint64_t marks[SEEN_MAX]; // One number per different file.
  int count;                // How many there are.
} seen_t;

/**
 * @brief Count one file
 *
 * @param path path of the file
 * @param text its content, blanked by this call
 * @return the numbers of this file
 */
count_t count_file(const char *path, char *text);

/**
 * @brief Add the numbers of one group to another
 *
 * @param sum numbers that grow
 * @param c numbers to add
 * @return none
 */
void count_add(count_t *sum, const count_t *c);

/**
 * @brief Remember a file by its text
 *
 * @param s files seen before
 * @param text content of the file
 * @return true when no file with this text was seen before
 */
bool seen_first(seen_t *s, const char *text);

#endif // COUNT_H
```

```c
// src/count.c
#include "count.h"
#include "code.h"
#include <string.h>

/**
 * @brief Count the lines of a text
 *
 * @param text text
 * @param code true to count only lines that are not empty
 * @return number of lines
 */
static int count_lines(const char *text, bool code) {
  int n = 0;
  for (size_t size; *text != '\0'; text += size + (text[size] == '\n')) {
    size = strcspn(text, "\n");
    n += !code || strspn(text, " \t") < size;
  }
  return n;
}

/**
 * @brief Whether a sign is a space or a line end
 *
 * @param c sign
 * @return true for signs without ink
 */
static bool is_blank(char c) { return c == ' ' || c == '\n' || c == '\t'; }

/**
 * @brief Count the functions with a body
 *
 * A brace outside every other brace starts a function when the last sign
 * before it is a closing parenthesis.
 *
 * @param text blanked source
 * @return number of functions
 */
static int count_functions(const char *text) {
  int n = 0, depth = 0;
  char last = ' ';
  for (; *text != '\0'; last = is_blank(*text) ? last : *text, ++text)
    n += *text == '{' && depth == 0 && last == ')',
        depth += (*text == '{') - (*text == '}');
  return n;
}

/**
 * @brief Count the calls of assert
 *
 * @param text blanked source
 * @return number of calls
 */
static int count_checks(const char *text) {
  char word[WORD_LEN];
  bool call;
  int n = 0;
  while (next_word(&text, word, &call))
    n += call && strcmp(word, "assert") == 0;
  return n;
}

count_t count_file(const char *path, char *text) {
  count_t c = {{1, count_lines(text, false), 0, 0, 0, 0}};
  code_blank(text);
  c.n[N_CODE] = count_lines(text, true);
  c.n[N_FUNCTIONS] = count_functions(text);
  c.n[N_TESTS] = strstr(path, "/tests/") != NULL;
  return c.n[N_CHECKS] = count_checks(text), c;
}

void count_add(count_t *sum, const count_t *c) {
  for (int i = 0; i < N_KINDS; ++i)
    sum->n[i] += c->n[i];
}

/**
 * @brief Make a number from a text, with the rule FNV-1a
 *
 * @param text text
 * @return number, different for different texts in all likelihood
 */
static uint64_t mark_of(const char *text) {
  uint64_t h = 14695981039346656037u;
  for (; *text != '\0'; ++text)
    h = (h ^ (unsigned char)*text) * 1099511628211u;
  return h;
}

/**
 * @brief Whether a number is in the list
 *
 * @param s files seen before
 * @param mark number of a file
 * @return true when it is
 */
static bool has_mark(const seen_t *s, uint64_t mark) {
  for (int i = 0; i < s->count; ++i)
    if (s->marks[i] == mark)
      return true;
  return false;
}

bool seen_first(seen_t *s, const char *text) {
  uint64_t mark = mark_of(text);
  if (has_mark(s, mark) || s->count >= SEEN_MAX)
    return false;
  s->marks[s->count++] = mark;
  return true;
}
```

```c
// src/book.h
#ifndef BOOK_H
#define BOOK_H

#include "count.h"
#include "page.h"

/**
 * @brief Everything counted in a book
 */
typedef struct {
  int lessons;  // Lessons with a chapter.
  int game;     // Last lesson that holds the game, or -1.
  count_t all;  // Every file of every lesson.
  count_t once; // Files with the same text counted once.
  count_t part; // Files of the lesson being read.
  count_t play; // Files of the last game.
  seen_t seen;  // Files seen so far.
} book_t;

/**
 * @brief Count every lesson
 *
 * @param b book, all zeros at the start
 * @param folder folder with the lessons
 * @return number of lessons
 */
int book_read(book_t *b, const char *folder);

/**
 * @brief Write the numbers as a table
 *
 * @param b book
 * @param p page
 * @return none
 */
void book_write(const book_t *b, page_t *p);

/**
 * @brief Count a book and show the table
 *
 * @param folder folder with the lessons
 * @param document document to refresh, or NULL to print
 * @return 0 on success, 1 otherwise
 */
int book_run(const char *folder, const char *document);

#endif // BOOK_H
```

```c
// src/book.c
#include "book.h"
#include "raylib.h"
#include "repo.h"
#include <stdio.h>

// Every lesson folder.
static repo_t repo;

// Head of the table.
#define HEAD                                                                   \
  "| Counted | All lessons | Each file once | Last game |\n"                   \
  "| --- | --- | --- | --- |\n"

// Names of the numbers in the table, indexed by number_t.
static const char *const NAMES[N_KINDS] = {"C files",         "Lines",
                                           "Lines with code", "Functions",
                                           "Test programs",   "Checks"};

/**
 * @brief Count a text without changing it
 *
 * @param path file path
 * @param text content
 * @return numbers
 */
static count_t count_copy(const char *path, const char *text) {
  char *copy = MemAlloc(TextLength(text) + 1);
  TextCopy(copy, text);
  count_t c = count_file(path, copy);
  return MemFree(copy), c;
}

/**
 * @brief Count one visited file
 *
 * @param user book_t
 * @param path file path
 * @param text content
 * @return none
 */
static void visit(void *user, const char *path, const char *text) {
  book_t *b = user;
  count_t c = count_copy(path, text);
  count_add(&b->all, &c), count_add(&b->part, &c);
  if (seen_first(&b->seen, text))
    count_add(&b->once, &c);
}

/**
 * @brief Whether a lesson has a file
 *
 * @param l lesson
 * @param name file name
 * @return true when it exists
 */
static bool has(const lesson_t *l, const char *name) {
  return FileExists(TextFormat("%s/%s", l->path, name));
}

/**
 * @brief Count one lesson
 *
 * @param b book
 * @param l lesson
 * @return none
 */
static void read_lesson(book_t *b, const lesson_t *l) {
  b->part = (count_t){0};
  char *chapter = lesson_chapter(l);
  b->lessons += chapter != NULL, UnloadFileText(chapter);
  lesson_visit(l, ".c;.h", visit, b);
  if (has(l, "src/game.c") && has(l, "src/level.c"))
    b->game = l->number, b->play = b->part;
}

int book_read(book_t *b, const char *folder) {
  int n = repo_open(&repo, folder);
  b->game = -1;
  for (int i = 0; i < n; ++i)
    read_lesson(b, &repo.at[i]);
  return b->lessons;
}

/**
 * @brief Write one row of the table
 *
 * @param b book
 * @param p page
 * @param i kind of number
 * @return none
 */
static void write_row(const book_t *b, page_t *p, int i) {
  page_add(p, "| %s | %d | %d | %d |\n", NAMES[i], b->all.n[i], b->once.n[i],
           b->play.n[i]);
}

void book_write(const book_t *b, page_t *p) {
  page_add(p, "%d lessons; the last game is in 0x%02X.\n\n", b->lessons,
           (unsigned)b->game);
  page_add(p, "%s", HEAD);
  for (int i = 0; i < N_KINDS; ++i)
    write_row(b, p, i);
}

int book_run(const char *folder, const char *document) {
  static book_t book;
  static page_t page;
  SetTraceLogLevel(LOG_NONE);
  if (book_read(&book, folder) == 0)
    return printf("no lessons in %s\n", folder), 1;
  return book_write(&book, &page), !page_show(&page, document, "numbers");
}
```

```c
// src/main.c
#include "book.h"
#include <stddef.h>

int main(int argc, char **argv) {
  return book_run(argc > 1 ? argv[1] : "..", argc > 2 ? argv[2] : NULL);
}
```

These files are unchanged:

| File | What it does | Explained in |
| --- | --- | --- |
| `src/code.h`, `src/code.c` | removes comments and strings, finds names | `0xF9` |
| `src/repo.h`, `src/repo.c` | walks through the lessons and their files | `0xF8` |
| `src/page.h`, `src/page.c` | collects text and writes it into a document | `0xF8` |

## Build and run

```sh
cd lessons/0xFF-the-last-lesson
make run
```

It prints the table from above for the lessons on your disk. If you changed your copy of the book, your numbers are different, and they are yours. `./count FOLDER` counts another folder with lessons, and `make refresh` writes the table into this chapter.

## Line by line

### count.c

- `count_lines` jumps from line end to line end. With `code` true it counts a line only when something other than spaces is in it. `strspn` measures the spaces at the start; if they fill the whole line, the line is empty.
- `is_blank` names the signs without ink.
- `count_functions` reads sign by sign and keeps the depth of braces. A `{` at depth 0 begins a struct, a table or a function. Only before a function the last sign is `)`. In `int f(int a) {` it is, in `struct s {` it is not.
- `count_checks` counts the word `assert` in front of a `(`.
- `count_file` counts all lines first. Then `code_blank` removes comments, strings and lines with `#`, and the other numbers are taken from what is left.
- `count_add` adds one group of numbers to another, kind by kind.
- `mark_of` makes a hash from a text, with the rule FNV-1a from lesson `0x11`, here with 64 bits.
- `has_mark` searches the list, and `seen_first` says whether a text is new and remembers it.

### book.c

- `count_copy` counts a copy, because counting blanks the text and we still need the original for the hash.
- `visit` is called for every file. It adds the numbers to all lessons and to this lesson, and to "each file once" only when the text is new.
- `has` asks whether a lesson has a file.
- `read_lesson` counts one lesson. When it holds both `game.c` and `level.c`, it is the whole game, and its numbers replace those of an earlier one. After the last lesson the newest game is left.
- `book_read` goes through all lessons. `write_row` and `book_write` make the table, and `book_run` joins everything.

## Under the hood

### Can two different files have the same hash?

Yes, in theory. A hash with 64 bits has about 18 billion billion possible values. With a few thousand files the chance that two different ones meet is far smaller than one in a billion. For counting, that is good enough. For a password or a signature it would not be, because somebody could look for a match on purpose, and FNV-1a makes that easy.

### Did we count right?

A program that counts is quickly written and quickly wrong. So we wrote a second one in Python that finds functions by another rule: a line that starts at the left edge and ends with `) {`. Both gave the same numbers in all rows that both count: files, lines, lines with code, functions and checks, with copies and without.

## Testing

`make test` ends with:

```text
count: file, book: ok
```

- **file:** a source of 12 lines holds a brace in a comment, a declaration without a body, a struct and an `assert` in a comment. The result must be 12 lines, 8 with code, 2 functions and 3 checks.
- **book:** the test builds four tiny lessons in `build/book`. Two files are equal, one lies in a `build` folder, one lesson has no chapter, and one has a `game.c` but no `level.c`. Every number is known beforehand.

Broken on purpose, each version was caught: comments counted as code, braces inside functions counted as functions, and equal files counted twice.

## Common mistakes

- **Measuring work in lines.** Deleting 100 lines that nobody needs is a good day. The number says how much there is to read, not how good it is.
- **Counting copies.** Always ask what a big number includes.
- **Starting the next project with an engine.** Start with a game. The engine is what is left when you make the second one.
- **Waiting until it is perfect.** Show it now.

## Checkpoint

You are done when

- you can start your game and play it to the credits,
- you can open any file of it and say what it is for,
- you have written down one thing that you will do next.

## Exercises

1. How many lines and how many lines with code does `int a;`, an empty line and `// b` have together?
2. Why does `count_functions` not count `if (a) {` inside a function?
3. Let the program find the longest function of the last game. No function in this book should have more than 8 lines.
4. Write a list like "What the game does not have" for your own next project, before you start it.

## Answers

1. 3 lines, 1 with code.
2. The last sign before the brace is a `)`, but the depth is 1, not 0.
3. Remember the line number when a function begins and compare it when the depth returns to 0. Add the lines of the head, which may be more than one.
4. There is no wrong answer. But a project without such a list never ends.

## What you learned

- Numbers about code need a rule, and the rule must be written next to them.
- A list of what is missing makes a project honest and finished.
- You can build a whole game from nothing, understand all of it, and prove that it works.

## Next

There is no next lesson. There is your next project. Start again at [0x00](chapter-0x00-hello-window.md) with an empty folder, and this time you decide what the window shows.

Thank you for reading.
