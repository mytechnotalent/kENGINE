# Lesson 0xFD - Appendix: Glossary

> **Before you start:** [Lesson 0xFC - Appendix: lldb](chapter-0xFC-appendix-lldb.md)
>
> **Goal:** look up any word this book has defined, on a page or with a program. By the end you will be able to read a table from a text file, search it, and keep a list of more than a thousand entries in order without sorting it by hand.
>
> **Files:** [`lessons/0xFD-appendix-glossary/`](../lessons/0xFD-appendix-glossary/)

This is a reference chapter. It adds nothing to the game. The words are in [glossary.md](../lessons/0xFD-appendix-glossary/glossary.md), and the program is called `word`.

## What you need

- Lesson `0x11`: what it means to look something up by a key
- Lesson `0x12`: text files
- Lesson `0xF8`: the modules `repo` and `page`

## New words

| Word | Meaning |
| --- | --- |
| glossary | a list of words with their meanings |
| Markdown | the text format of these pages, with `#` for headings and bars for tables |
| comparison key | a changed copy of a word that is used only for comparing, here in small letters and without marks |
| to curate | to choose and improve entries by hand |
| comparison function | a function that tells `qsort` which of two things comes first |

## A list nobody types twice

Nearly every lesson has a table with the heading "New words". Together they define more than 2,000 rows. Many words appear several times, because a chapter repeats what it needs. "Palette" alone is explained in several places, each time from another side.

A good glossary has one clear meaning per word. So we split the work:

- **A program collects.** `tools/collect.c` reads the tables of all lessons and puts every word into `glossary.md`, sorted, with a link to the lesson that defines it first.
- **A person edits.** The first meaning is often short, or fits only one lesson. More than 500 entries were written again by hand so that they make sense on their own.

What happens when the program runs again? It must find new words but never destroy the edited ones. The rule:

| The word is | Then |
| --- | --- |
| in the lessons and in the glossary | keep the meaning from the glossary, take the link from the lessons |
| only in the lessons | add it with the meaning from its lesson |
| only in the glossary | remove it, no lesson defines it now |

In this way a link never points to a lesson that does not explain the word.

## When are two words the same?

One lesson writes `Arena`, another one `arena`, a third puts marks around it for code. For a reader it is one word. The program makes a comparison key: small letters, without `*` and backticks.

```text
Arena      ->  arena
`Arena`    ->  arena
*arena*    ->  arena
```

All three have the same key, so the first one stays and the others are not added. "Ring buffer" and "ring buffers" have different keys. The program knows no grammar.

## The code

```c
// src/glossary.h
#ifndef GLOSSARY_H
#define GLOSSARY_H

#include "page.h"
#include <stdbool.h>

// Most words in the glossary.
#define GLOSSARY_MAX 2400
// Longest word, meaning and link in bytes.
#define WORD_LEN 80
#define MEANING_LEN 400
#define LINK_LEN 120

/**
 * @brief One word with its meaning
 */
typedef struct {
  char word[WORD_LEN];       // The word as written in the table.
  char meaning[MEANING_LEN]; // What it means.
  char link[LINK_LEN];       // Markdown link to the lesson.
} term_t;

/**
 * @brief Every word of the book
 */
typedef struct {
  term_t rows[GLOSSARY_MAX]; // The words.
  int count;                 // How many there are.
} glossary_t;

/**
 * @brief Cut a line of a Markdown table into its cells
 *
 * A bar behind a backslash belongs to the text of a cell.
 *
 * @param line line, changed
 * @param cells receives the cells without spaces at their ends
 * @param max most cells to return
 * @return number of cells, 0 when the line is not part of a table
 */
int table_cells(char *line, char *cells[], int max);

/**
 * @brief Make the form of a word that is compared: small letters, no marks
 *
 * @param key receives the form
 * @param word word
 * @return key
 */
char *word_key(char key[WORD_LEN], const char *word);

/**
 * @brief Find a word, however it is written
 *
 * @param g glossary
 * @param word word
 * @return index, or -1
 */
int glossary_find(const glossary_t *g, const char *word);

/**
 * @brief Add a word when it is not there yet
 *
 * @param g glossary
 * @param word word
 * @param meaning meaning
 * @param link Markdown link to a lesson
 * @return true when it was added
 */
bool glossary_add(glossary_t *g, const char *word, const char *meaning,
                  const char *link);

/**
 * @brief Take over the edited meanings of an older glossary
 *
 * Words that only the older one has are gone: no lesson defines them now.
 *
 * @param g glossary made from the lessons
 * @param old glossary with edited meanings
 * @return number of words that both have
 */
int glossary_keep(glossary_t *g, const glossary_t *old);

/**
 * @brief Read every table row of a glossary file
 *
 * @param g glossary, all zeros at the start
 * @param text content of the file, changed
 * @return number of words
 */
int glossary_parse(glossary_t *g, char *text);

/**
 * @brief Sort the words and write one table per letter
 *
 * @param g glossary, sorted by this call
 * @param p page
 * @return none
 */
void glossary_write(glossary_t *g, page_t *p);

#endif // GLOSSARY_H
```

```c
// src/glossary.c
#include "glossary.h"
#include "repo.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Remove the spaces at both ends of a text
 *
 * @param s text, changed
 * @return its first letter that is not a space
 */
static char *trim(char *s) {
  s += strspn(s, " ");
  size_t n = strlen(s);
  while (n > 0 && s[n - 1] == ' ')
    s[--n] = '\0';
  return s;
}

/**
 * @brief Find the next bar that is not behind a backslash
 *
 * @param s text
 * @return the bar, or NULL
 */
static char *next_bar(char *s) {
  char *bar = strchr(s, '|');
  while (bar != NULL && bar > s && bar[-1] == '\\')
    bar = strchr(bar + 1, '|');
  return bar;
}

/**
 * @brief Cut off one cell at the next bar
 *
 * @param at place in the line, moved behind the bar
 * @return the cell, or NULL when no bar follows
 */
static char *cut_cell(char **at) {
  char *cell = *at, *bar = next_bar(cell);
  if (bar == NULL)
    return NULL;
  *bar = '\0', *at = bar + 1;
  return trim(cell);
}

int table_cells(char *line, char *cells[], int max) {
  int n = 0;
  if (*line++ != '|')
    return 0;
  while (n < max && (cells[n] = cut_cell(&line)) != NULL)
    ++n;
  return n;
}

char *word_key(char key[WORD_LEN], const char *word) {
  int n = 0;
  for (; *word != '\0' && n < WORD_LEN - 1; ++word)
    if (*word != '`' && *word != '*')
      key[n++] = (char)tolower((unsigned char)*word);
  key[n] = '\0';
  return key;
}

int glossary_find(const glossary_t *g, const char *word) {
  char a[WORD_LEN], b[WORD_LEN];
  word_key(a, word);
  for (int i = 0; i < g->count; ++i)
    if (strcmp(a, word_key(b, g->rows[i].word)) == 0)
      return i;
  return -1;
}

/**
 * @brief Fill in a word
 *
 * @param t place
 * @param word word
 * @param meaning meaning
 * @param link link
 * @return none
 */
static void fill(term_t *t, const char *word, const char *meaning,
                 const char *link) {
  snprintf(t->word, WORD_LEN, "%s", word);
  snprintf(t->meaning, MEANING_LEN, "%s", meaning);
  snprintf(t->link, LINK_LEN, "%s", link);
}

bool glossary_add(glossary_t *g, const char *word, const char *meaning,
                  const char *link) {
  if (g->count >= GLOSSARY_MAX || glossary_find(g, word) >= 0)
    return false;
  fill(&g->rows[g->count++], word, meaning, link);
  return true;
}

/**
 * @brief Take over the edited meaning of one word
 *
 * @param t word
 * @param old glossary with edited meanings
 * @return 1 when the older glossary has the word, otherwise 0
 */
static int keep_one(term_t *t, const glossary_t *old) {
  int at = glossary_find(old, t->word);
  if (at < 0)
    return 0;
  strcpy(t->meaning, old->rows[at].meaning);
  return 1;
}

int glossary_keep(glossary_t *g, const glossary_t *old) {
  int kept = 0;
  for (int i = 0; i < g->count; ++i)
    kept += keep_one(&g->rows[i], old);
  return kept;
}

int glossary_parse(glossary_t *g, char *text) {
  char *c[3];
  for (char *l = text_next_line(&text); l != NULL; l = text_next_line(&text))
    if (table_cells(l, c, 3) == 3 && c[2][0] == '[')
      glossary_add(g, c[0], c[1], c[2]);
  return g->count;
}

/**
 * @brief Letter under which a word is listed
 *
 * @param t word
 * @return capital letter, or '#' for words that start with something else
 */
static char letter_of(const term_t *t) {
  char key[WORD_LEN];
  int first = (unsigned char)word_key(key, t->word)[0];
  return isalpha(first) ? (char)toupper(first) : '#';
}

/**
 * @brief Order of two words, for qsort
 *
 * @param a first word
 * @param b second word
 * @return negative, zero or positive
 */
static int by_word(const void *a, const void *b) {
  const term_t *x = a, *y = b;
  char kx[WORD_LEN], ky[WORD_LEN];
  int letters = letter_of(x) - letter_of(y);
  return letters ? letters
                 : strcmp(word_key(kx, x->word), word_key(ky, y->word));
}

/**
 * @brief Write the heading of a letter and the head of its table
 *
 * @param p page
 * @param letter letter, or '#'
 * @return none
 */
static void write_letter(page_t *p, char letter) {
  const char title[] = {letter, '\0'};
  page_add(p, "%s## %s\n\n", p->length > 0 ? "\n" : "",
           letter == '#' ? "Numbers and signs" : title);
  page_add(p, "| Word | Meaning | Lesson |\n| --- | --- | --- |\n");
}

/**
 * @brief Write one word, after the head of its table when a new letter starts
 *
 * @param p page
 * @param t word
 * @param first whether no word stands before it
 * @return none
 */
static void write_term(page_t *p, const term_t *t, bool first) {
  if (first || letter_of(t) != letter_of(t - 1))
    write_letter(p, letter_of(t));
  page_add(p, "| %s | %s | %s |\n", t->word, t->meaning, t->link);
}

void glossary_write(glossary_t *g, page_t *p) {
  qsort(g->rows, (size_t)g->count, sizeof(g->rows[0]), by_word);
  for (int i = 0; i < g->count; ++i)
    write_term(p, &g->rows[i], i == 0);
}
```

```c
// src/chapter.h
#ifndef CHAPTER_H
#define CHAPTER_H

#include "glossary.h"

/**
 * @brief Add the words a chapter defines under its heading New words
 *
 * @param g glossary
 * @param text chapter in Markdown, changed
 * @param link link to the lesson for the words that are added
 * @return number of words the chapter defines
 */
int chapter_words(glossary_t *g, char *text, const char *link);

#endif // CHAPTER_H
```

```c
// src/chapter.c
#include "chapter.h"
#include "repo.h"
#include <ctype.h>
#include <string.h>

/**
 * @brief Whether a table row defines a word
 *
 * @param word first cell of the row
 * @return false for the head of the table and the line below it
 */
static bool defines(const char *word) {
  return strcmp(word, "Word") != 0 && strncmp(word, "---", 3) != 0;
}

/**
 * @brief Add the word of one table row
 *
 * @param g glossary
 * @param line line of the chapter, changed
 * @param link link to the lesson
 * @return 1 when the line defines a word, otherwise 0
 */
static int read_row(glossary_t *g, char *line, const char *link) {
  char *c[2];
  if (table_cells(line, c, 2) < 2 || !defines(c[0]))
    return 0;
  c[1][0] = (char)toupper((unsigned char)c[1][0]);
  glossary_add(g, c[0], c[1], link);
  return 1;
}

/**
 * @brief Whether a line belongs to the section New words
 *
 * @param line line of the chapter
 * @param inside answer for the line before
 * @return the same answer, until a heading changes it
 */
static bool in_section(const char *line, bool inside) {
  return line[0] == '#' ? strcmp(line, "## New words") == 0 : inside;
}

int chapter_words(glossary_t *g, char *text, const char *link) {
  int n = 0;
  bool inside = false;
  for (char *l = text_next_line(&text); l; l = text_next_line(&text))
    if ((inside = in_section(l, inside)))
      n += read_row(g, l, link);
  return n;
}
```

```c
// src/lookup.h
#ifndef LOOKUP_H
#define LOOKUP_H

#include "glossary.h"

/**
 * @brief Print the meaning of a word, or the words that contain it
 *
 * @param g glossary
 * @param word word to look for
 * @return number of words printed
 */
int lookup(const glossary_t *g, const char *word);

/**
 * @brief Read a glossary file and look up the words of a command line
 *
 * @param path glossary file
 * @param argc number of words
 * @param argv words, joined with spaces
 * @return 0 when something was found, 1 otherwise
 */
int lookup_run(const char *path, int argc, char **argv);

#endif // LOOKUP_H
```

```c
// src/lookup.c
#include "lookup.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Print one word
 *
 * @param t word
 * @return none
 */
static void show(const term_t *t) {
  printf("%s (%.4s)\n  %s\n", t->word, t->link + 1, t->meaning);
}

/**
 * @brief Print every word that contains a text
 *
 * @param g glossary
 * @param part text to look for
 * @return number of words printed
 */
static int show_parts(const glossary_t *g, const char *part) {
  char a[WORD_LEN], b[WORD_LEN];
  int n = 0;
  for (const term_t *t = g->rows; t < g->rows + g->count; ++t)
    if (strstr(word_key(b, t->word), word_key(a, part)) != NULL)
      show(t), ++n;
  return n;
}

int lookup(const glossary_t *g, const char *word) {
  int i = glossary_find(g, word);
  if (i < 0)
    return word[0] != '\0' ? show_parts(g, word) : 0;
  show(&g->rows[i]);
  return 1;
}

/**
 * @brief Join the words of a command line with spaces
 *
 * @param out receives the text
 * @param argc number of words
 * @param argv words
 * @return out
 */
static char *join(char out[WORD_LEN], int argc, char **argv) {
  int n = 0;
  out[0] = '\0';
  for (int i = 0; i < argc && n < WORD_LEN; ++i)
    n += snprintf(out + n, (size_t)(WORD_LEN - n), "%s%s", i ? " " : "",
                  argv[i]);
  return out;
}

/**
 * @brief Read a glossary file
 *
 * @param g glossary, all zeros at the start
 * @param path file
 * @return number of words, 0 when the file is missing
 */
static int load(glossary_t *g, const char *path) {
  char *text = LoadFileText(path);
  int count = text != NULL ? glossary_parse(g, text) : 0;
  return UnloadFileText(text), count;
}

int lookup_run(const char *path, int argc, char **argv) {
  static glossary_t g;
  char word[WORD_LEN];
  int count = load(&g, path);
  if (lookup(&g, join(word, argc, argv)) > 0)
    return 0;
  return printf("nothing for \"%s\" in %d words\n", word, count), 1;
}
```

```c
// src/main.c
#include "lookup.h"
#include "raylib.h"

int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE);
  return lookup_run("glossary.md", argc - 1, argv + 1);
}
```

```c
// tools/collect.c
#include "chapter.h"
#include "raylib.h"
#include "repo.h"
#include <stdio.h>

// The lessons, the words before and now, and the text made from them.
static repo_t repo;
static glossary_t old, words;
static page_t page;

/**
 * @brief Read the words that are in the glossary already
 *
 * @param path glossary file
 * @return none
 */
static void read_glossary(const char *path) {
  char *text = LoadFileText(path);
  if (text != NULL)
    glossary_parse(&old, text);
  UnloadFileText(text);
}

/**
 * @brief Read the new words of one lesson
 *
 * @param l lesson
 * @return number of words the lesson defines
 */
static int read_lesson(const lesson_t *l) {
  char link[LINK_LEN], *text = lesson_chapter(l);
  snprintf(link, sizeof(link), "[0x%02X](../../CHAPTERS/chapter-%s.md)",
           (unsigned)l->number, GetFileName(l->path));
  int n = text != NULL ? chapter_words(&words, text, link) : 0;
  return UnloadFileText(text), n;
}

/**
 * @brief Print the words of one glossary that another one does not have
 *
 * @param a glossary
 * @param b the other one
 * @param what text before each word
 * @return none
 */
static void print_missing(const glossary_t *a, const glossary_t *b,
                          const char *what) {
  for (int i = 0; i < a->count; ++i)
    if (glossary_find(b, a->rows[i].word) < 0)
      printf("  %s: %s\n", what, a->rows[i].word);
}

/**
 * @brief Print what changed and take over the edited meanings
 *
 * @param lessons number of lessons
 * @param rows number of words they define
 * @return none
 */
static void compare(int lessons, int rows) {
  print_missing(&words, &old, "new"), print_missing(&old, &words, "gone");
  int kept = glossary_keep(&words, &old);
  printf("%d lessons, %d rows, %d words, %d new, %d gone\n", lessons, rows,
         words.count, words.count - kept, old.count - kept);
}

/**
 * @brief Read every lesson and report the numbers
 *
 * @param folder folder with the lessons
 * @return none
 */
static void read_book(const char *folder) {
  int rows = 0, count = repo_open(&repo, folder);
  for (int i = 0; i < count; ++i)
    rows += read_lesson(&repo.at[i]);
  compare(count, rows);
}

int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE);
  read_glossary("glossary.md"), read_book(argc > 1 ? argv[1] : "..");
  glossary_write(&words, &page);
  if (words.count > 0 && page_splice(&page, "glossary.md", "words"))
    return 0;
  return printf("could not write glossary.md\n"), 1;
}
```

These files are unchanged:

| File | What it does | Explained in |
| --- | --- | --- |
| `src/repo.h`, `src/repo.c` | walks through the lessons, cuts text into lines | `0xF8` |
| `src/page.h`, `src/page.c` | collects text and writes it into a document | `0xF8` |

## Build and run

```sh
cd lessons/0xFD-appendix-glossary
make
./word linedef
```

```text
linedef (0x61)
  A line in the map that does something when you cross or use it
```

The number in parentheses is the lesson. Words with a space work without quotes:

```text
./word ring buffer
ring buffer (0x13)
  An array of fixed size where new entries take the place of the oldest ones
```

If no word fits exactly, the program shows every word that contains your text:

```text
./word map
action map (0x7A)
  Bindings from raw sources to logical actions
colormap (0x44)
  DOOM's table that turns a color and a light level into a darker color
component mapping (0x65)
  Properties to component fields
hash map (0x11)
  Container mapping keys to values
height map (0x80)
  Grid of floor heights and solids
identity map (0x74)
  A color table that changes nothing
lightmap (0x44)
  Texture storing light per texel
mapping (0x2F)
  Assigning device inputs to actions
minimap (0x58)
  Top-down view of the grid and player
mipmap (0x07)
  Pre-shrunk copy of a texture
remap (0x23)
  To change which color a palette number shows
remap table (0x74)
  Index-to-index mapping
tone mapping (0x4F)
  Mapping HDR light into a display range
```

`make refresh` reads all lessons again:

```text
256 lessons, 2286 rows, 1569 words, 0 new, 0 gone
```

"new" and "gone" words are also listed by name. A new word has the meaning from its lesson. Read it, and improve it in `glossary.md` when it does not stand on its own.

## Line by line

### glossary.c

- `trim` removes spaces at both ends of a cell.
- `next_bar` finds the next `|`. A bar behind a backslash is part of the text: the word for "or" in C is written `\|\|` in a table.
- `cut_cell` puts a zero byte over the bar, so the cell ends there. `table_cells` does it until the line ends. `| tile | a square |` gives two cells, "tile" and "a square".
- `word_key` makes the comparison key.
- `glossary_find` compares keys one after the other and returns the place, or -1.
- `fill` copies the three texts. `glossary_add` does nothing when the word is there already.
- `keep_one` takes over one edited meaning, and `glossary_keep` does it for all. It returns how many words both lists have.
- `glossary_parse` reads the file. A row counts when its third cell starts with `[`, a link. That leaves out the head of each table.
- `letter_of` gives the heading: "tile" goes to T, "60 fps" to "Numbers and signs".
- `by_word` compares two words for `qsort`: first by heading, then by key.
- `write_letter` starts a table, `write_term` writes one row, `glossary_write` sorts and writes all.

### chapter.c

- `defines` leaves out the head of a table and the line of dashes.
- `read_row` adds one word and starts its meaning with a capital letter. Of a row with three cells it uses the first two.
- `in_section` changes its answer only at a heading: true at "New words", false at any other one.
- `chapter_words` reads a whole chapter and returns the number of words in its table.

### lookup.c

- `show` prints a word. The link begins with `[0x0F]`, and `%.4s` prints four letters from the second one on: `0x0F`.
- `show_parts` prints all words that contain the text.
- `lookup` tries the exact word first. An empty text finds nothing. Without that rule it would find everything, because every word contains the empty text.
- `join` puts the words of the command line together: "ring", "buffer" becomes "ring buffer".
- `load` reads the file, `lookup_run` does the whole job and returns 1 when nothing was found.

### collect.c

- `read_glossary` loads the list as it was. `read_lesson` adds the words of one lesson to a new list and builds the link from the folder's name.
- `print_missing` prints the words that one list has and the other has not. Called twice, with the lists swapped, it prints "new" and "gone".
- `compare` takes over the edited meanings and prints the numbers. `read_book` visits all lessons.
- `main` writes the result, but never an empty list. If you name a wrong folder, your glossary stays as it is.

## Under the hood

### Why a text file and not C code?

We could have written the words as an array in a `.c` file. The search would be a little quicker. But then the page for people and the data for the program would be two things, and one day they would disagree. Here both are the same file. You correct a meaning once, and the page and the program both have it.

### Reading over a thousand rows for one word

The program reads the whole file each time and compares word after word. While reading, `glossary_add` looks for every new word among all words before it. For 1,500 words that is about 1,500 x 750, a million comparisons. A computer does that before you have lifted your finger from the key. With a million words we would need the hash table of lesson `0x11`.

## Testing

`make test` ends with:

```text
glossary: cells, chapter, keep, write, round trip, lookup: ok
```

- **cells:** a bar behind a backslash stays in its cell, a line without a bar at the start is no table.
- **chapter:** only rows under "New words" count, and the same word with other capitals is not added twice.
- **keep:** an edited meaning stays, the link comes from the lessons, a word that is gone stays away.
- **write and round trip:** signs come before A. Reading the written page and writing it again gives the same text, letter by letter.
- **lookup:** an exact word gives one answer, a part gives all, nothing gives nothing.

Broken on purpose, each version was caught: reading every table of a chapter, cutting at bars behind a backslash, and losing the edited meanings.

No test can say whether a meaning is good. For that somebody has to read.

## Common mistakes

- **Editing the links.** The next `make refresh` writes them again.
- **Editing outside the table.** Only the part between the two marker lines is written by the program. The text above it is yours.
- **A bar in a meaning.** Write `\|`, or the table breaks in two.

## Checkpoint

You are done when

- `./word arena` shows a meaning and a lesson,
- you can say what happens to a meaning you edited when you run `make refresh`,
- `make test` ends with the line above.

## Exercises

1. What is the comparison key of `*Tile Layer*`?
2. What does `table_cells` return for `| a | b`, and why?
3. Make the program find words in the meanings, too: `./word -m memory`.
4. Choose a word from `glossary.md` whose meaning you would write better. Change it, run `make refresh`, and look whether it is still there.

## Answers

1. `tile layer`: small letters, no stars, the space stays.
2. 1. The second cell has no bar at its end, so it does not count.
3. In `lookup_run`, notice `-m` as first word and call a variant of `show_parts` that searches `t->meaning`. Make small letters of both texts first.
4. It is. The word is in both lists, so the meaning of the glossary wins.

## What you learned

- A comparison key decides what counts as the same.
- Data that people read and data that a program reads can be one file.
- A program that runs again must know what belongs to it and what belongs to a person.

## Next

You know enough to read the source of a famous game: [0xFE - The Road to kDOOM](chapter-0xFE-the-road-to-kdoom.md).
