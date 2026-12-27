# Lesson 0xF4 - API Documentation

> **Before you start:** [Lesson 0xF3 - A Second Game](chapter-0xF3-a-second-game.md)
>
> **Goal:** write a reference for the library, a list of every function with its meaning and its parameters. We do not type it. The comments in our headers already say everything, so a small program collects them. And a test makes sure that no public function is ever missing.
>
> **Files:** [`lessons/0xF4-api-documentation/`](../lessons/0xF4-api-documentation/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xF3` finished
- Nothing to install. There is a famous program for this job, Doxygen, and our comments follow its rules. But we do not need it

## New words

| Word | Meaning |
| --- | --- |
| API | application programming interface: the functions, types and names that a library offers |
| reference | a complete list to look things up, not to read from start to end |
| Doxygen comment | a comment that begins with `/**` and uses words such as `@param` |
| to parse | to take a text apart and find out what its pieces are |
| to generate | to let a program write a file |
| Markdown | simple text with marks for titles and lists, like this book |

## The comments are already there

Since the first lessons every function had a comment like this one:

```c
/**
 * @brief Add a frame's time and take as many fixed steps as fit
 *
 * @param t ticker
 * @param frame_dt seconds since the last frame
 * @param max_ticks safety limit per frame
 * @return steps to simulate now
 */
int ticker_update(ticker_t *t, float frame_dt, int max_ticks);
```

A person sees five things: a short description, the parameters with their meaning, the result, the name and the types. All of them are at fixed places, behind fixed words. So a program can see them, too. It turns the comment into this:

```text
### `ticker_update`

Add a frame's time and take as many fixed steps as fit

- `t`: ticker
- `frame_dt`: seconds since the last frame
- `max_ticks`: safety limit per frame
- return steps to simulate now
```

## Reading C without understanding C

A compiler needs many thousands of lines to understand C. We do not need to understand it. We look at the first letter of a line, outside of any comment:

| The line begins with | It is | It ends |
| --- | --- | --- |
| nothing, an empty line | a gap | right there |
| `/` | a comment | at `*/` or at the end of the line |
| `#` | a macro, or `#include`, `#ifndef` | at the end of the line, if there is no `\` |
| anything else | a function or a type | at the next `;` outside of `{ }` |

That is enough, because our headers are tidy: `clang-format` puts every declaration at the start of a line. For the headers of somebody else it would not be enough, and we do not pretend it is.

How do comment and function find each other? The comment is remembered. When a declaration follows, it gets the comment. An empty line in between makes the program forget it. That is how the comment at the top of the file, with the license, stays out.

## Comments go bad

A comment is not checked by the compiler. Somebody adds a parameter and forgets the comment, and from then on it lies. Now that we can read both, we compare them:

- Is there a comment, and has it a `@brief`?
- Is there a `@param` line for each parameter, with the same names and in the same order?
- Is there a `@return`?

On the first run our program complained twice, about `paths.h`. Two types for functions had a comment without `@brief`. We had missed that since `0xEC`, for eight lessons.

## Up to date, or not finished

A reference that is one year old is worse than none. So `docs/api.md` is written by a program, and `make test` writes it again and compares. If you change a header and forget `make reference`, the test fails.

That still leaves one question: did our program overlook a function? It would not notice that itself. So we ask somebody else, the compiler. `nm` from `0xF2` lists the functions in the library, and each of them must have a title in the reference.

## The code

```text
src/
  apidoc.h, apidoc.c           <- new: takes headers apart, writes Markdown
  paths.h                      <- changed: two comments got their @brief
tests/
  apidoc_test.c                <- new: small headers and what must come out
  reference_test.sh            <- new: complete and up to date?
tools/
  apidoc.c                     <- new: the program
docs/
  api.md                       <- new: the reference, written by make reference
Makefile                       <- changed: the target reference
```

We do not show `docs/api.md` here, because it is long and a program wrote it. Open it beside this chapter.

These files in `src/` did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62`, `0xF1` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0`, `0xF2` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0`, `0xF1` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6`, `0xF2` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1`, `0xF2` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1`, `0xF2`, `0xF0` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2`, `0xF0` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3`, `0xF0` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5`, `0xF0` |
| `bot.h`, `bot.c` | a program that plays | `0xC5`, `0xF2` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7`, `0xF1`, `0xF0` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, `0xDE`, `0xEC`, `0xF1` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `game.h` | names `game_run` | `0xC0`, `0xEA`, `0xF0`, `0xF1` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA`, `0xF0` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE`, `0xF0` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF`, `0xF1` |
| `game.c` | the game loop | `0xCE`, `0xE0` to `0xE8`, `0xEC`, `0xF0`, `0xF1`, `0xF2` |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |
| `shape.h`, `shape.c` | the level as triangles | `0xE5` |
| `goals.h`, `goals.c` | the limits the game keeps | `0xE6` |
| `review.h`, `review.c` | compares two measurements | `0xE7` |
| `manifest.h`, `manifest.c` | the list of all files | `0xE8` |
| `plist.h`, `plist.c` | turns name, version and icon into an `Info.plist` | `0xEA` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `paths.c` | finds the assets and the user folder | `0xEC`, `0xF2` |
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |
| `parcel.h`, `parcel.c` | name and checksum of a release | `0xEE` |
| `selfcheck.h`, `selfcheck.c` | checks the files, and lets the bot play | `0xEA`, `0xEF`, `0xF1` |
| `safepath.h`, `safepath.c` | finds files inside a folder and refuses every way out | `0xF0` |
| `modcheck.h`, `modcheck.c` | checks a picture, sound or map of a mod | `0xF0`, `0xF1` |
| `mods.h`, `mods.c` | lists the mods and chooses between their files and ours | `0xF0` |
| `reach.h`, `reach.c` | looks for a way from the start to an exit | `0xF1`, `0xF2` |
| `mapcheck.h`, `mapcheck.c` | checks a map and explains what is wrong | `0xF1`, `0xF2` |
| `packs.h`, `packs.c` | reads and checks the map packs | `0xF1` |
| `kengine.h` | names every header of the library | `0xF2` |
| `special.h` | names what a line can do | `0xF2` |
| `cave.h`, `cave.c` | a cave, its lamps, shades and rules | `0xF3` |
| `dig.h`, `dig.c` | digs caves and keeps those that can be won | `0xF3` |
| `guide.h`, `guide.c` | a program that plays the caves | `0xF3` |
| `run.h`, `run.c` | one cave after the other, points and best result | `0xF3` |
| `scene.h`, `scene.c` | draws the caves | `0xF3` |
| `lantern.h`, `lantern.c` | window, keys and command line of the second game | `0xF3` |
| `lantern_main.c` | hands the command line to `lantern_run` | `0xF3` |

```c
// src/apidoc.h
#ifndef APIDOC_H
#define APIDOC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

// Longest name, comment and declaration that can be read.
#define APIDOC_NAME 64
#define APIDOC_TEXT 2048
// Most characters of a complaint.
#define APIDOC_WHY 160

/**
 * @brief Kinds of things a header offers
 */
typedef enum {
  APIDOC_FUNCTION, // Something to call.
  APIDOC_TYPE,     // A type made with typedef.
  APIDOC_MACRO,    // A name made with #define.
} apidoc_kind_t;

/**
 * @brief One thing of a header
 */
typedef struct {
  apidoc_kind_t kind;      // What it is.
  char name[APIDOC_NAME];  // Its name.
  char code[APIDOC_TEXT];  // Its declaration, as it was written.
  char about[APIDOC_TEXT]; // Its comment without stars and slashes.
} apidoc_t;

/**
 * @brief Place in a header where the reading goes on
 */
typedef struct {
  const char *at;          // Next letter.
  char about[APIDOC_TEXT]; // Comment that waits for its declaration.
} apidoc_scan_t;

/**
 * @brief Read the next thing of a header
 *
 * @param s place, set at to the text and about to "" before the first call
 * @param d receives the thing
 * @return false at the end of the text
 */
bool apidoc_next(apidoc_scan_t *s, apidoc_t *d);

/**
 * @brief Compare a comment with its declaration
 *
 * Everything needs a comment. That of a function needs a brief, a line for
 * every parameter in the right order, and a line about the result.
 *
 * @param d thing
 * @param why receives the complaint, APIDOC_WHY characters
 * @return true when nothing is missing
 */
bool apidoc_check(const apidoc_t *d, char *why);

/**
 * @brief Write one thing as Markdown
 *
 * @param d thing
 * @param f open file
 * @return none
 */
void apidoc_write(const apidoc_t *d, FILE *f);

/**
 * @brief Read a whole header and write its chapter of the reference
 *
 * @param name name of the header, for the title and for complaints
 * @param text its text
 * @param f open file for the chapter
 * @param log open file for complaints
 * @param count receives the number of things of each kind, added to what is
 * there
 * @return number of complaints
 */
int apidoc_header(const char *name, const char *text, FILE *f, FILE *log,
                  int *count);

#endif // APIDOC_H
```

```c
// src/apidoc.c
#include "apidoc.h"
#include <ctype.h>
#include <string.h>

/**
 * @brief Add letters to a text as long as there is room
 *
 * @param out text, APIDOC_TEXT characters
 * @param from first letter
 * @param n number of letters
 * @return none
 */
static void add(char *out, const char *from, size_t n) {
  size_t used = strlen(out), room = APIDOC_TEXT - 1 - used;
  n = n < room ? n : room;
  memcpy(out + used, from, n), out[used + n] = '\0';
}

/**
 * @brief Find the end of a line
 *
 * @param p letter in the line
 * @return the line break, or the end of the text
 */
static const char *line_end(const char *p) { return p + strcspn(p, "\n"); }

/**
 * @brief Whether a letter only decorates a comment
 *
 * @param c letter
 * @return true for blanks, stars and slashes
 */
static bool decoration(char c) { return c == ' ' || c == '*' || c == '/'; }

/**
 * @brief Remove stars, slashes and blanks from both ends of a line
 *
 * @param from first letter, moved to the first word
 * @param to letter behind the last one, moved to the end of the last word
 * @return none
 */
static void trim(const char **from, const char **to) {
  while (*from < *to && decoration(**from))
    ++*from;
  while (*from < *to && decoration((*to)[-1]))
    --*to;
}

/**
 * @brief Add one line of a comment, without its stars and slashes
 *
 * The first and the last line of a block have no words and are left out.
 *
 * @param s place
 * @param from first letter of the line
 * @param to letter behind the last one
 * @return none
 */
static void add_line(apidoc_scan_t *s, const char *from, const char *to) {
  bool last = to[-1] == '/';
  trim(&from, &to);
  if (from < to || (s->about[0] && !last))
    add(s->about, from, (size_t)(to - from)), add(s->about, "\n", 1);
}

/**
 * @brief Find the end of the last line of a comment
 *
 * @param p first slash
 * @return the line break, or the end of the text
 */
static const char *comment_end(const char *p) {
  const char *last = strncmp(p, "/*", 2) == 0 ? strstr(p, "*/") : p;
  return last ? line_end(last) : p + strlen(p);
}

/**
 * @brief Read a comment and remember it
 *
 * @param s place at the first slash
 * @return none
 */
static void read_comment(apidoc_scan_t *s) {
  const char *end, *stop = comment_end(s->at);
  for (; s->at < stop; s->at = end + (*end == '\n'))
    end = line_end(s->at), add_line(s, s->at, end);
}

/**
 * @brief Whether a letter may be part of a name
 *
 * @param c letter
 * @return true for letters, digits and _
 */
static bool name_letter(char c) {
  return isalnum((unsigned char)c) || c == '_';
}

/**
 * @brief Copy the name that ends before a place
 *
 * @param from start of the text
 * @param to place, letters that are no name are skipped
 * @param out receives the name, APIDOC_NAME characters
 * @return none
 */
static void name_before(const char *from, const char *to, char *out) {
  while (to > from && !name_letter(to[-1]))
    --to;
  const char *first = to;
  while (first > from && name_letter(first[-1]))
    --first;
  snprintf(out, APIDOC_NAME, "%.*s", (int)(to - first), first);
}

/**
 * @brief Hand over a thing together with the comment that waited for it
 *
 * The line break after the thing is skipped too, so each line break that
 * apidoc_next sees is an empty line.
 *
 * @param s place at the first letter of the thing
 * @param d receives the thing
 * @param n number of its letters
 * @return none
 */
static void take(apidoc_scan_t *s, apidoc_t *d, size_t n) {
  d->code[0] = d->about[0] = '\0';
  add(d->code, s->at, n);
  add(d->about, s->about, strlen(s->about));
  s->at += n, s->at += *s->at == '\n';
}

/**
 * @brief Find the end of a macro, which may have several lines
 *
 * @param p first letter
 * @return the line break, or the end of the text
 */
static const char *macro_end(const char *p) {
  const char *end = line_end(p);
  while (*end && end > p && end[-1] == '\\')
    end = line_end(end + 1);
  return end;
}

/**
 * @brief Read a line that begins with #
 *
 * @param s place
 * @param d receives the macro
 * @return false for #include and others, and for a macro without a value
 */
static bool read_macro(apidoc_scan_t *s, apidoc_t *d) {
  int n = 0;
  take(s, d, (size_t)(macro_end(s->at) - s->at)), d->kind = APIDOC_MACRO;
  return sscanf(d->code, "#define %63[A-Za-z0-9_]%n", d->name, &n) == 1 &&
         d->code[n] != '\0';
}

/**
 * @brief Find the semicolon that ends a declaration
 *
 * @param p first letter
 * @return letter behind it, or the end of the text
 */
static const char *code_end(const char *p) {
  int depth = 0;
  for (; *p && (*p != ';' || depth > 0); ++p)
    depth += (*p == '{') - (*p == '}');
  return p + (*p == ';');
}

/**
 * @brief Find the letter behind the name in a declaration
 *
 * @param code declaration
 * @param type true for a type
 * @return place in the declaration
 */
static const char *behind_name(const char *code, bool type) {
  const char *open = strchr(code, '('), *last = code + strlen(code);
  if (open == NULL || (type && strchr(code, '{')))
    return last;
  const char *pointer = type ? strchr(open, ')') : NULL;
  return pointer ? pointer : open;
}

/**
 * @brief Read a function or a type
 *
 * @param s place
 * @param d receives the thing
 * @return true
 */
static bool read_code(apidoc_scan_t *s, apidoc_t *d) {
  take(s, d, (size_t)(code_end(s->at) - s->at)), s->about[0] = '\0';
  bool type = strncmp(d->code, "typedef", 7) == 0;
  d->kind = type ? APIDOC_TYPE : APIDOC_FUNCTION;
  return name_before(d->code, behind_name(d->code, type), d->name), true;
}

/**
 * @brief Read what begins at the start of a line
 *
 * @param s place
 * @param d receives the thing
 * @return true for a thing, false for a comment or an empty line
 */
static bool read_any(apidoc_scan_t *s, apidoc_t *d) {
  if (*s->at == '\n')
    return ++s->at, s->about[0] = '\0', false;
  if (*s->at == '/')
    return read_comment(s), false;
  return *s->at == '#' ? read_macro(s, d) : read_code(s, d);
}

bool apidoc_next(apidoc_scan_t *s, apidoc_t *d) {
  bool found = false;
  while (*s->at && !found)
    found = read_any(s, d);
  return found;
}

/**
 * @brief Find the next line of a comment that begins with a word
 *
 * @param p place in the comment
 * @param word word such as "@param "
 * @return letter behind the word, NULL when there is no such line
 */
static const char *find_line(const char *p, const char *word) {
  for (; *p; p = line_end(p), p += *p == '\n')
    if (strncmp(p, word, strlen(word)) == 0)
      return p + strlen(word);
  return NULL;
}

/**
 * @brief Find the end of a parameter
 *
 * @param p first letter
 * @return the comma or the closing bracket behind it, or the end
 */
static const char *param_end(const char *p) {
  int depth = 0;
  for (; *p && (depth > 0 || (*p != ',' && *p != ')')); ++p)
    depth += (*p == '(') - (*p == ')');
  return p;
}

/**
 * @brief Name of the next parameter
 *
 * The name of "double (*clock)(void)" stands before the first bracket that
 * closes, and that of "int out[2]" before the square one.
 *
 * @param from first letter
 * @param to letter behind the last one
 * @param out receives the name, "none" for void
 * @return none
 */
static void param_name(const char *from, const char *to, char *out) {
  size_t n = strcspn(from, ")[");
  name_before(from, from + n < to ? from + n : to, out);
  if (strcmp(out, "void") == 0)
    snprintf(out, APIDOC_NAME, "none");
}

/**
 * @brief Write a complaint
 *
 * @param why receives the complaint
 * @param d thing it is about
 * @param text what is wrong
 * @param name more text
 * @return false
 */
static bool complain(char *why, const apidoc_t *d, const char *text,
                     const char *name) {
  snprintf(why, APIDOC_WHY, "%s: %s%s", d->name, text, name);
  return false;
}

/**
 * @brief Find the next line about a parameter when it names a certain parameter
 *
 * @param line place in the comment
 * @param real name of the parameter
 * @return the name in the line, NULL when the line is about another one
 */
static const char *same_param(const char *line, const char *real) {
  char told[APIDOC_NAME] = "";
  line = find_line(line, "@param ");
  if (line)
    sscanf(line, "%63s", told);
  return strcmp(real, told) == 0 ? line : NULL;
}

/**
 * @brief Compare the comment with the parameters, one after the other
 *
 * @param d function
 * @param real receives the name of the last parameter that was looked at
 * @return place behind the last line of them, NULL when one is missing
 */
static const char *match_params(const apidoc_t *d, char *real) {
  const char *p = strchr(d->code, '('), *line = d->about, *end;
  for (real[0] = '\0'; line && p && *p && *p != ')'; p = end) {
    end = param_end(p + 1), param_name(p + 1, end, real);
    line = same_param(line, real);
  }
  return line;
}

/**
 * @brief Whether a function has a line for its result and each parameter
 *
 * @param d function
 * @param why receives the complaint
 * @return true when nothing is missing, and nothing is too much
 */
static bool check_function(const apidoc_t *d, char *why) {
  char real[APIDOC_NAME];
  const char *line = match_params(d, real);
  if (!line || find_line(line, "@param "))
    return complain(why, d, line ? "too many @param" : "no @param for ",
                    line ? "" : real);
  return find_line(d->about, "@return ") || complain(why, d, "no @return", "");
}

bool apidoc_check(const apidoc_t *d, char *why) {
  if (d->about[0] == '\0')
    return complain(why, d, "no comment", "");
  if (d->kind != APIDOC_MACRO && !find_line(d->about, "@brief "))
    return complain(why, d, "no @brief", "");
  return d->kind != APIDOC_FUNCTION || check_function(d, why);
}

/**
 * @brief Write one line of a comment as Markdown
 *
 * @param line first letter
 * @param n number of letters
 * @param f open file
 * @return none
 */
static void write_line(const char *line, int n, FILE *f) {
  bool param = strncmp(line, "@param ", 7) == 0;
  int skip = param ? 7 : *line == '@' ? 1 : 0;
  int name = param ? (int)strcspn(line + skip, " \n") : 0;
  line += skip, n -= skip + name;
  fprintf(f, param ? "- `%.*s`:" : skip ? "- %.*s" : "%.*s", name, line);
  fprintf(f, "%.*s\n", n, line + name);
}

/**
 * @brief Write a comment as Markdown
 *
 * @param p the comment
 * @param f open file
 * @return none
 */
static void write_about(const char *p, FILE *f) {
  const char *end;
  p += strncmp(p, "@brief ", 7) == 0 ? 7 : 0;
  for (; *p; p = end + (*end == '\n'))
    end = line_end(p), write_line(p, (int)(end - p), f);
}

void apidoc_write(const apidoc_t *d, FILE *f) {
  fprintf(f, "### `%s`\n\n", d->name), write_about(d->about, f);
  fprintf(f, "\n```c\n%s\n```\n\n", d->code);
}

/**
 * @brief Write the title of a chapter
 *
 * @param name name of the header
 * @param text its text
 * @param f open file
 * @return none
 */
static void write_title(const char *name, const char *text, FILE *f) {
  const char *brief = strstr(text, "@brief ");
  brief = brief ? brief + strlen("@brief ") : "";
  fprintf(f, "## %s\n\n%.*s\n\n", name, (int)(line_end(brief) - brief), brief);
}

/**
 * @brief Write one thing, and complain when its comment is not complete
 *
 * @param d thing
 * @param name name of the header
 * @param f open file for the chapter
 * @param log open file for complaints
 * @return number of complaints, 0 or 1
 */
static int write_thing(const apidoc_t *d, const char *name, FILE *f,
                       FILE *log) {
  char why[APIDOC_WHY];
  bool ok = apidoc_check(d, why);
  apidoc_write(d, f);
  return ok ? 0 : (fprintf(log, "%s: %s\n", name, why), 1);
}

// Thing that is being written, too large to live on the stack of a function.
static apidoc_t now;

int apidoc_header(const char *name, const char *text, FILE *f, FILE *log,
                  int *count) {
  apidoc_scan_t s = {.at = text};
  int bad = 0;
  for (write_title(name, text, f); apidoc_next(&s, &now); ++count[now.kind])
    bad += write_thing(&now, name, f, log);
  return bad;
}
```

```c
// src/paths.h
#ifndef PATHS_H
#define PATHS_H

#include <stdbool.h>
#include <stddef.h>

// Longest folder name we accept, with the end of the text.
#define PATHS_MAX 512

/**
 * @brief Systems the game is made for
 */
typedef enum {
  OS_MACOS,   // Apple computers.
  OS_LINUX,   // Linux and similar systems.
  OS_WINDOWS, // Windows.
} os_t;

/**
 * @brief Looks up an environment variable, NULL when it is not set
 */
typedef const char *(*env_fn)(const char *name);

/**
 * @brief Renames a file and returns 0 on success
 */
typedef int (*rename_fn)(const char *from, const char *to);

/**
 * @brief System this program was built for
 *
 * @param none
 * @return system
 */
os_t paths_os(void);

/**
 * @brief Name the program, before any other function of this module is called
 *
 * @param name name of its folder for saves, such as "kENGINE"
 * @param proof a file that is there when the assets are there, NULL when the
 * program has none
 * @return none
 */
void paths_app(const char *name, const char *proof);

/**
 * @brief Work out the folder for saves, options and keys
 *
 * Nothing is created. Any system can be asked for on any other.
 *
 * @param os system
 * @param env looks up environment variables
 * @param out receives the folder without a slash at the end
 * @param size room in out
 * @return false when no variable helps or the name is too long
 */
bool paths_user_folder(os_t os, env_fn env, char *out, size_t size);

/**
 * @brief Go to the assets and remember where the user folder belongs
 *
 * No folder is created yet. A program without assets stays where it is.
 *
 * @param os system
 * @param env looks up environment variables
 * @param program folder of the program, with a slash at the end
 * @return true when the assets were found
 */
bool paths_begin(os_t os, env_fn env, const char *program);

/**
 * @brief The same for the system and the program that are running
 *
 * @param none
 * @return true when the assets were found
 */
bool paths_start(void);

/**
 * @brief Full name of a file in the user folder
 *
 * The folder is created if it does not exist.
 *
 * @param name name such as "slot1.sav"
 * @return path, valid until the next call, empty when there is no folder
 */
const char *paths_user(const char *name);

/**
 * @brief Give a new file the name of an old one, which it replaces
 *
 * @param from new file
 * @param to name of the old file, which may exist or not
 * @return true on success, on failure the old file is still there
 */
bool paths_replace(const char *from, const char *to);

/**
 * @brief The same with another function for renaming, for tests
 *
 * @param move renames one file
 * @param from new file
 * @param to name of the old file
 * @return true on success
 */
bool paths_replace_with(rename_fn move, const char *from, const char *to);

#endif // PATHS_H
```

```c
// tests/apidoc_test.c
#include "apidoc.h"
#include <assert.h>
#include <string.h>

// A header with one thing of every kind.
static const char HEADER[] =
    "/**\n * @file x.h\n * @brief The head\n */\n\n#ifndef X_H\n#define X_H\n\n"
    "#include <stdio.h>\n\n"
    "// Two sizes.\n#define WIDE 24\n#define AREA (WIDE * \\\n  2)\n\n"
    "/**\n * @brief A pair; of numbers\n */\n"
    "typedef struct {\n  int a; // First.\n  int b; // Second.\n} pair_t;\n\n"
    "/**\n * @brief A caller\n */\ntypedef int (*call_t)(int x);\n\n"
    "/**\n * @brief Add\n *\n * More words.\n *\n * @param p pair\n"
    " * @param out receives\n * the sum\n * @return true\n */\n"
    "bool add_up(const pair_t *p, int out[2]);\n\n#endif // X_H\n";

// Place in the header, and the thing that was found.
static apidoc_scan_t scan;
static apidoc_t thing;

/**
 * @brief Expect a thing
 *
 * @param kind kind
 * @param name name
 * @param about beginning of its comment
 * @param code words in its declaration
 * @return none
 */
static void expect(apidoc_kind_t kind, const char *name, const char *about,
                   const char *code) {
  char why[APIDOC_WHY];
  assert(apidoc_next(&scan, &thing) && thing.kind == kind);
  assert(strcmp(thing.name, name) == 0 && apidoc_check(&thing, why));
  assert(strncmp(thing.about, about, strlen(about)) == 0);
  assert(strstr(thing.code, code));
}

/**
 * @brief All five things are found, and nothing else
 *
 * @param none
 * @return none
 */
static void test_kinds(void) {
  scan = (apidoc_scan_t){.at = HEADER};
  expect(APIDOC_MACRO, "WIDE", "Two sizes.", "24");
  expect(APIDOC_MACRO, "AREA", "Two sizes.", "2)");
  expect(APIDOC_TYPE, "pair_t", "@brief A pair; of", "int b; // Second.");
  expect(APIDOC_TYPE, "call_t", "@brief A caller", "(int x);");
  expect(APIDOC_FUNCTION, "add_up", "@brief Add\n\nMore", "out[2]);");
}

/**
 * @brief Read a header with one thing and check its comment
 *
 * @param text header
 * @param say expected complaint, "" for none
 * @return none
 */
static void complaint(const char *text, const char *say) {
  char why[APIDOC_WHY] = "";
  scan = (apidoc_scan_t){.at = text};
  assert(apidoc_next(&scan, &thing));
  assert(apidoc_check(&thing, why) == (say[0] == '\0'));
  assert(strcmp(why, say) == 0);
}

/**
 * @brief Every gap in a comment is noticed
 *
 * @param none
 * @return none
 */
static void test_gaps(void) {
  complaint("int f(void);", "f: no comment");
  complaint("/** @brief Far away */\n\nint f(void);", "f: no comment");
  complaint("// Short.\nint f(void);", "f: no @brief");
  complaint("/**\n * @brief A\n * @param none\n */\nint f(void);",
            "f: no @return");
}

// A comment for a function with the parameters a and b.
#define TWO                                                                    \
  "/**\n * @brief A\n * @param a x\n * @param b y\n * @return z\n */\n"

/**
 * @brief The parameters are compared by name, order and number
 *
 * @param none
 * @return none
 */
static void test_params(void) {
  complaint("/**\n * @brief A\n */\nint f(void);", "f: no @param for none");
  complaint(TWO "int f(int a, char b[2][3]);", "");
  complaint(TWO "int f(int (*a)(int, int), int b);", "");
  complaint(TWO "int f(int b, int a);", "f: no @param for b");
  complaint(TWO "int f(int a);", "f: too many @param");
  complaint(TWO "int f(int a, int b, int c);", "f: no @param for c");
}

/**
 * @brief Read a text to its end
 *
 * @param text text
 * @return number of things
 */
static int read_all(const char *text) {
  char why[APIDOC_WHY];
  int n = 0;
  scan = (apidoc_scan_t){.at = text};
  for (; apidoc_next(&scan, &thing); ++n)
    apidoc_check(&thing, why);
  return n;
}

/**
 * @brief The end of the text may come at any place
 *
 * @param none
 * @return none
 */
static void test_cut(void) {
  char text[sizeof(HEADER)];
  assert(read_all(HEADER) == 5 && read_all("") == 0);
  for (size_t n = 0; n < sizeof(HEADER); ++n) {
    memcpy(text, HEADER, n), text[n] = '\0';
    assert(read_all(text) <= 5);
  }
}

/**
 * @brief Read a small file and close it
 *
 * @param f open file
 * @return its text, good until the next call
 */
static const char *read_back(FILE *f) {
  static char text[4096];
  rewind(f), memset(text, 0, sizeof(text));
  assert(fread(text, 1, sizeof(text) - 1, f) > 0 && fclose(f) == 0);
  return text;
}

/**
 * @brief Markdown of the header
 *
 * @param none
 * @return none
 */
static void test_write(void) {
  const char *want = "## x.h\n\nThe head\n\n### `WIDE`\n";
  int count[3] = {0};
  FILE *f = tmpfile();
  assert(f && apidoc_header("x.h", HEADER, f, stderr, count) == 0);
  assert(count[0] == 1 && count[1] == 2 && count[2] == 2);
  assert(strncmp(read_back(f), want, strlen(want)) == 0);
}

/**
 * @brief Markdown of a function: a list of parameters and the result
 *
 * @param none
 * @return none
 */
static void test_list(void) {
  FILE *f = tmpfile();
  scan = (apidoc_scan_t){.at = TWO "int f(int a, int b);"};
  assert(f && apidoc_next(&scan, &thing)), apidoc_write(&thing, f);
  assert(strcmp(read_back(f), "### `f`\n\nA\n- `a`: x\n- `b`: y\n- return z\n"
                              "\n```c\nint f(int a, int b);\n```\n\n") == 0);
}

int main(void) {
  test_kinds(), test_gaps(), test_params(), test_cut(), test_write();
  test_list();
  printf("apidoc: every test passed\n");
  return 0;
}
```

```sh
#!/bin/sh
# tests/reference_test.sh
# Is the reference new, and does it hold every function of the library?
set -eu

fail() {
  echo "reference: $*"
  exit 1
}

# Written again, it must be the file that is in the folder already.
./build/apidoc build/api.md "$@" >build/apidoc.txt 2>&1 ||
  fail "$(cat build/apidoc.txt)"
cmp -s build/api.md docs/api.md || fail "docs/api.md is old, run make reference"

# The compiler knows best which functions there are. On macOS every name in an
# object file begins with one more _ than in the source.
dash=$([ "$(uname -s)" = Darwin ] && echo _ || echo)
nm -g build/libkengine.a | awk '$2 == "T" {print $3}' | sed "s/^$dash//" |
  sort -u >build/names.txt
[ -s build/names.txt ] || fail "nm shows nothing"
while read -r name; do
  grep -qxF "### \`$name\`" docs/api.md || fail "$name is not in it"
done <build/names.txt

# And the other way around: nothing is described that does not exist.
functions=$(sed -n 's/^reference: \([0-9]*\) functions.*/\1/p' build/apidoc.txt)
exist=$(grep -c . build/names.txt)
[ "$functions" -eq "$exist" ] || fail "$functions described, $exist exist"
echo "reference: up to date, all $exist functions are in it"
```

```c
// tools/apidoc.c
#include "apidoc.h"
#include "raylib.h"

// Words at the top of the reference.
#define TOP                                                                    \
  "# The library behind kENGINE\n\nThis file is written by `make reference` "  \
  "from the comments in the headers.\nDo not change it by hand.\n\n"
// Numbers at the bottom.
#define NUMBERS "%d functions, %d types, %d macros"

/**
 * @brief Add one header to the reference
 *
 * @param path header
 * @param f open file for the reference
 * @param count numbers of things so far
 * @return number of complaints
 */
static int add_header(const char *path, FILE *f, int *count) {
  char *text = LoadFileText(path);
  int bad = 1;
  if (text != NULL)
    bad = apidoc_header(GetFileName(path), text, f, stderr, count);
  return UnloadFileText(text), bad;
}

/**
 * @brief Write the whole reference
 *
 * @param f open file
 * @param paths headers, the last one is NULL
 * @return number of complaints
 */
static int add_all(FILE *f, char **paths) {
  int bad = 0, c[3] = {0};
  for (fputs(TOP, f); *paths != NULL; ++paths)
    bad += add_header(*paths, f, c);
  fprintf(f, "In all: " NUMBERS ".\n", c[0], c[1], c[2]);
  printf("reference: " NUMBERS ", %d complaints\n", c[0], c[1], c[2], bad);
  return bad;
}

/**
 * @brief Write the reference
 *
 * @param argc number of words on the command line
 * @param argv program, file to write, headers
 * @return 0 when every comment is complete
 */
int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_WARNING);
  FILE *f = argc > 2 ? fopen(argv[1], "wb") : NULL;
  if (f == NULL)
    return fprintf(stderr, "use: apidoc reference.md header.h ...\n"), 2;
  int bad = add_all(f, argv + 2);
  return fclose(f) == 0 && bad == 0 ? 0 : 1;
}
```

```make
# Makefile
# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# raylib location: Homebrew on macOS, pkg-config elsewhere
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES := $(if $(RAYLIB),-I$(RAYLIB)/include,$(shell pkg-config --cflags raylib))
LDFLAGS := $(if $(RAYLIB),-L$(RAYLIB)/lib -lraylib,$(shell pkg-config --libs raylib)) -lm

# On macOS: put raylib into the program, and name the parts of macOS it uses
ifeq ($(shell uname -s),Darwin)
  ARCHIVE := $(wildcard $(RAYLIB)/lib/libraylib.a)
  PARTS := OpenGL Cocoa IOKit QuartzCore CoreAudio CoreVideo
endif
ifneq ($(ARCHIVE),)
  LDFLAGS := $(ARCHIVE) $(foreach p,$(PARTS),-framework $(p))
  # Oldest macOS that this raylib was built for
  MACOS_MIN ?= $(shell otool -l $(ARCHIVE) | awk '/minos/ {print $$2; exit}')
endif
ifneq ($(MACOS_MIN),)
  LDFLAGS += -mmacosx-version-min=$(MACOS_MIN)
  # Object files are made for the same system as the program they end up in
  INCLUDES += -mmacosx-version-min=$(MACOS_MIN)
endif

# On macOS: the icon in the Dock is set through the Objective-C library
ifeq ($(shell uname -s),Darwin)
  LDFLAGS += -lobjc
endif

# The modules of the library. They know nothing about the game.
ENGINE := appicon codec frametime health json laps level manifest memuse \
  menu mover panel path paths prof rng safepath \
  sectors shape stopwatch textfile ticker tiledmap world

# The modules of the second game, Lantern Cave
SECOND := cave dig guide lantern lantern_main run scene

# Sources of the game, and an object file for each of them
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
GAME := $(filter-out $(ENGINE:%=src/%.c) $(SECOND:%=src/%.c),$(SRC))
OBJ := $(GAME:src/%.c=build/game/%.o)

# The library, and the only headers its users see
KLIB := build/libkengine.a
PUBLIC := build/include/kengine.h $(ENGINE:%=build/include/%.h)

# The second game: its objects see their own headers and those of the library
CAVEOBJ := $(SECOND:%=build/second/%.o)
CAVELIB := $(filter-out build/second/lantern_main.o,$(CAVEOBJ)) $(KLIB)
CAVEHEADERS := $(patsubst %,src/%.h,$(filter-out lantern_main,$(SECOND)))

# LIB is everything a test may use, without the window code
LIB := $(filter-out build/game/main.o build/game/game.o,$(OBJ)) $(KLIB)

# Words for the linker that take every module, whether it is used or not
ifeq ($(shell uname -s),Darwin)
  WHOLE := -Wl,-force_load,$(KLIB)
else
  WHOLE := -Wl,--whole-archive $(KLIB) -Wl,--no-whole-archive
endif

# Programs that are not the game. HELPERS are parts of every tool.
HELPERS := tools/canvas.c tools/replay.c tools/oldwalls.c
TESTS := $(patsubst tests/%.c,build/%,$(wildcard tests/*_test.c))
TOOLS := $(patsubst tools/%.c,build/%,$(filter-out $(HELPERS),$(wildcard tools/*.c)))
CANVAS_LIBS := $(if $(filter Darwin,$(shell uname -s)),-framework OpenGL)

# Tools that measure this computer; they need up to a minute
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile build/compare build/goals

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := kengine.exe
  CAVE := lantern.exe
else
  BIN := kengine
  CAVE := lantern
endif

# The application folder, and the folders inside it
APP := build/kENGINE.app
CONTENTS := $(APP)/Contents
# Tools that belong to packing
PACKING := build/apidoc build/mkplist build/iconinfo build/libcheck build/parcel

# The icon, and the picture it is made from
ICON := build/kENGINE.icns
PICTURE ?= ../../kENGINE.png

# A home folder for checks, so that no file of the player is touched
HOUSE := $(CURDIR)/build/home
TRIAL := env HOME="$(HOUSE)" XDG_DATA_HOME= APPDATA="$(HOUSE)"

# Phony targets
.PHONY: all clean run test reference library lantern-run report measure before review manifest release \
	check app doubleclick icon libs \
	sign gatekeeper zip

# Default target
all: $(BIN) $(CAVE)

# Executable rule
$(BIN): $(OBJ) $(KLIB)
	$(CC) $(CFLAGS) $(OBJ) $(KLIB) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools, and those for the parts of the library
build build/game build/engine build/include build/second build/cave:
	mkdir -p $@

# Object rule for the game
$(OBJ): build/game/%.o: src/%.c $(HEADERS) | build/game
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Header rule: the library comes with copies of its headers and no others
$(PUBLIC): build/include/%.h: src/%.h | build/include
	cp $< $@

# Object rule for the library. A copy is compiled in a folder without any other
# header, so a module that needs the game cannot be compiled at all.
$(ENGINE:%=build/engine/%.o): build/engine/%.o: src/%.c $(PUBLIC) | build/engine
	cp $< build/engine/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include -c build/engine/$*.c -o $@

# Library rule: all object files in one file
$(KLIB): $(ENGINE:%=build/engine/%.o)
	rm -f $@
	ar rcs $@ $^

# Second game rules. Its headers are copied to a folder of their own, so an
# include of the first game cannot be found.
$(CAVEHEADERS:src/%=build/cave/%): build/cave/%.h: src/%.h | build/cave
	cp $< $@

$(CAVEOBJ): build/second/%.o: src/%.c $(CAVEHEADERS:src/%=build/cave/%) $(PUBLIC) \
	  | build/second
	cp $< build/second/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include \
	  -c build/second/$*.c -o $@

$(CAVE): $(CAVEOBJ) $(KLIB)
	$(CC) $(CFLAGS) $(CAVEOBJ) $(KLIB) -o $(CAVE) $(LDFLAGS)

build/cave_test: tests/cave_test.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include $< $(CAVELIB) -o $@ $(LDFLAGS)

build/caveshot: tools/caveshot.c tools/canvas.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include -Itools \
	  $< tools/canvas.c $(CAVELIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Reference target: write docs/api.md again after a change in a header
reference: build/apidoc $(PUBLIC)
	mkdir -p docs
	./build/apidoc docs/api.md $(PUBLIC)

# Library target
library: $(KLIB)

# Proof rule: this test sees the library only, and takes all of it
build/engine_test: tests/engine_test.c $(KLIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include $< $(WHOLE) -o $@ $(LDFLAGS)

# Test rule (no window is opened)
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Tool rule (no window is opened)
build/%: tools/%.c $(HELPERS) $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc -Itools $< $(HELPERS) $(LIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Test target, in a home of its own: every test in C, then the scripts
test: $(TESTS) $(BIN) $(CAVE) build/manifest build/relnotes build/apidoc
	@for t in $(TESTS); do $(TRIAL) ./$$t || exit 1; done
	@$(TRIAL) sh tests/missing_test.sh
	@$(TRIAL) sh tests/build_test.sh
	@$(TRIAL) sh tests/loaders_test.sh
	@$(TRIAL) CC="$(CC)" sh tests/library_test.sh "$(INCLUDES)"
	@$(TRIAL) sh tests/reference_test.sh $(PUBLIC)
	@$(TRIAL) sh tests/modrun_test.sh
	@$(TRIAL) sh tests/lantern_test.sh

# Manifest target: write the list of files again after a change in assets/
manifest: build/manifest
	./build/manifest write

# Report target: run every tool that does not measure or pack
report: $(filter-out $(MEASURE) $(PACKING) build/review,$(TOOLS))
	@for t in $^; do ./$$t || exit 1; done

# Measure target: how fast is the game on this computer?
measure: $(MEASURE)
	@for t in $(MEASURE); do ./$$t || exit 1; done

# Before target: keep the results of today
before: build/review
	./build/review save

# Review target: compare the game with the results that were kept
review: build/review
	./build/review

# Release target. On a Mac: test, build, sign, zip, unpack elsewhere and start.
# On other systems build.sh makes the package.
ifeq ($(shell uname -s),Darwin)
release: test zip
	sh pack/trial.sh build/mac/*.zip
else
release:
	sh build.sh
endif

# Check target: try files and saving without a window, in a home of its own
check: $(BIN) | build
	mkdir -p "$(HOUSE)"
	$(TRIAL) ./$(BIN) --check

# Library target: no library may come from outside macOS (macOS)
libs: $(BIN) build/libcheck
	otool -L $(BIN) | ./build/libcheck

# Icon rule: ten pictures in one file (macOS)
$(ICON): $(PICTURE) pack/icon.sh | build
	sh pack/icon.sh $(PICTURE) $(ICON)

# Icon target: make the icon and list what is inside
icon: $(ICON) build/iconinfo
	./build/iconinfo

# App target: put program, assets and Info.plist into one folder (macOS)
app: $(BIN) build/mkplist icon libs
	rm -rf $(APP)
	mkdir -p $(CONTENTS)/MacOS $(CONTENTS)/Resources
	cp $(BIN) $(CONTENTS)/MacOS/kengine
	cp -R assets $(CONTENTS)/Resources/
	rm -f $(CONTENTS)/Resources/assets/sfx/build.sh
	cp $(ICON) $(CONTENTS)/Resources/
	./build/mkplist > $(CONTENTS)/Info.plist
	plutil -replace LSMinimumSystemVersion -string \
	  "$$(otool -l $(BIN) | awk '/minos/ {print $$2; exit}')" $(CONTENTS)/Info.plist
	plutil -lint $(CONTENTS)/Info.plist

# Sign target: seal the app without an identity, and check the seal
sign: app
	codesign --force --sign - $(APP)
	codesign --verify --strict --verbose=2 $(APP)

# Gatekeeper target: ask what another Mac would say; it says rejected
gatekeeper: sign
	-spctl --assess --verbose=2 $(APP)

# Zip target: one file to hand out, and its checksum
zip: sign build/parcel
	sh pack/zip.sh $(APP) build/mac

# Double-click target: let macOS open the app, and show what it printed
doubleclick: sign
	sh pack/doubleclick.sh $(APP)

# Run target
run: $(BIN)
	./$(BIN)

# Second game target
lantern-run: $(CAVE)
	./$(CAVE)

# Clean target
clean:
	rm -rf build $(BIN) $(CAVE)
```

## Build and run

```sh
make reference
```

```text
reference: 107 functions, 34 types, 24 macros, 0 complaints
```

Open `docs/api.md` in a program that shows Markdown, such as VS Code. This is one entry:

```text
### `appicon_set`

Show a picture as the icon of the running program

Call it after the window is open. On macOS the icon is in the Dock, on
Windows and Linux in the taskbar.

- `path`: PNG file
- return false when the picture could not be read; the icon stays as it was
```

Below it stands the declaration, as it is in the header.

Now make a mistake. Rename `path` in the comment of `src/appicon.h` to `file`, but not in the function, and run `make reference` again:

```text
appicon.h: appicon_set: no @param for path
reference: 107 functions, 34 types, 24 macros, 1 complaints
make: *** [reference] Error 1
```

Change it back when you have seen it.

## Line by line

### `apidoc.c`: pieces of text

`add` appends letters to a text of fixed size and stops when it is full. `line_end` finds the end of a line with `strcspn`, which counts letters until one of a set appears. `name_letter` is true for letters, digits and `_`.

`name_before` reads backward. In `int ticker_update(` it starts at the `(`, goes left over everything that is no part of a name, and then left as long as letters belong to it. What it passed is the name, `ticker_update`.

### `apidoc.c`: comments

`read_comment` takes a comment line by line up to the place that `comment_end` finds. `trim` removes blanks, stars and slashes from both sides, and `decoration` says which letters these are. `add_line` keeps what is left. Empty lines at the beginning are dropped, those in the middle stay, because they separate paragraphs.

### `apidoc.c`: declarations

`apidoc_next` reads until it has found one thing. `read_any` is the table from above in code. `read_macro` accepts `#define NAME value` only. The guard `#define TICKER_H` has no value behind the name, so it is left out. `macro_end` follows macros over several lines.

`code_end` counts braces. `{` adds 1, `}` takes 1 away, and a `;` counts only when the sum is 0. In `typedef struct { int a; int b; } pair_t;` the first two semicolons come at 1, the third at 0.

`behind_name` knows where the name ends:

| Declaration | The name ends before |
| --- | --- |
| `int f(void);` | the first `(` |
| `typedef struct { ... } pair_t;` | the end |
| `typedef int (*call_t)(int x);` | the first `)` |

`read_code` uses both, and `take` hands over declaration and comment.

### `apidoc.c`: comparing

`apidoc_check` asks for a comment and a `@brief`, and calls `check_function` for functions. `find_line` finds the next line that begins with a word.

`match_params` walks through the parameters and the `@param` lines at the same time. `param_end` finds the next comma, but not one inside of parentheses. `param_name` takes the last name before a `[` or a `)`: `out` from `int out[2]`, and `a` from `int (*a)(int, int)`. For `void` it says "none", because that is what we write in our comments. `same_param` compares. If one line is missing, too much or in the wrong order, `complain` writes what is wrong.

### `apidoc.c`: writing

`write_title` begins a chapter, `write_about` and `write_line` turn the comment into text and lists, and `apidoc_write` adds the declaration. `write_thing` does that for one thing and reports a complaint. `apidoc_header` does it for a whole file and counts functions, types and macros.

### `tools/apidoc.c`

`add_header` loads one header, `add_all` goes over all and writes the numbers at the end. The program ends with 1 when there was a complaint, so `make` notices.

### `reference_test.sh`

The first part writes the reference again into `build` and compares. The second lists all functions with `nm` and looks for the title of each. On macOS every name begins with an extra `_`, which `sed` removes. The third part compares the two numbers, 107 and 107. So nothing is described that does not exist.

## Under the hood

- **A function that takes a function.** `prof_clock(double (*clock)(void))` broke our first version: it looked for the first `)` and called the parameter "none". That is why `param_end` counts parentheses.
- **Only the library.** The reference holds the 25 public headers. The game has many more functions, but nobody outside calls them.
- **Why keep a generated file?** Whoever only wants to read needs no compiler. And in a history of versions you can see how the library changed.
- **And Doxygen?** It understands all of C and C++, makes web pages and draws pictures. Since our comments follow its rules, you can run it on them any time. We did not, because it is not installed here.

## Testing

```text
apidoc: every test passed
reference: up to date, all 107 functions are in it
```

`apidoc_test.c` uses a small header with one thing of each kind and checks name, comment and code. Then come comments with one gap each, and the complaint must be the right one. At last it cuts the header off after every single letter. A text that ends in the middle of a comment must not lead the program into the memory behind it.

Four broken versions failed: a public function without a comment, a function that our reader overlooked, a reference that was too old, and parameters that are functions.

## Common mistakes

- **Changing `api.md` by hand.** The next `make reference` writes over it. Change the comment.
- **Comments that repeat the name.** "`set_speed`: sets the speed" helps nobody. Say the unit and what happens with strange values.
- **Letting a tool check itself.** It cannot know what it did not see.
- **Writing the reference at the end of the project.** By then nobody remembers why.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make reference` reports 0 complaints.
- You found `level_slide` in `docs/api.md` and understood its parameters.
- You can say how the program tells a type from a function.
- You can explain why `nm` is needed for the test.
- `make test` passes.

## Exercises

1. Which name does `name_before` find in `const char *paths_user(`?
2. Count the braces in `typedef struct { struct { int x; } p; int y; } q_t;`. At which semicolon does the declaration end?
3. Add a function `int rng_dice(rng_t *r);` to `rng.h` and `rng.c` without a comment. What does `make reference` say?
4. Let the tool write a list of all functions in the order of the alphabet at the top. Where would you collect the names?

## Answers

1. `paths_user`. It goes left from the `(` and stops at the `*`.
2. The sum is 2 at the first semicolon, 1 at the second, 1 at the third and 0 at the last. It ends at the last one.
3. `rng.h: rng_dice: no comment`, and the program ends with an error.
4. In `tools/apidoc.c`. Keep the names in an array while `add_all` goes over the headers, sort them with `qsort`, and write the list. It must come before the chapters, so read all headers twice.

## What you learned

- Comments with fixed words can be read by programs.
- A simple reader is enough when the input is tidy, and a test shows that it is.
- Generated files need a check that they are fresh.
- Ask a second, independent source whether something is complete.

## Next

The game can tell what its functions do. In [Lesson 0xF5](chapter-0xF5-demo-replay.md) it learns to tell what *you* did: every step of a level, to be watched again.
