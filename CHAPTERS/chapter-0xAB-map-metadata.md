# Lesson 0xAB - Map Metadata

> **Before you start:** [Lesson 0xAA - Tiled Schema](chapter-0xAA-tiled-schema.md)
>
> **Goal:** read the title, author, version and par time of a map out of its file, with safe defaults for whatever is missing.
>
> **Files:** [`lessons/0xAB-map-metadata/`](../lessons/0xAB-map-metadata/)

Controls: `Esc` quits.

By the end you will be able to explain metadata as data about the map, read a custom property from a Tiled file, and say why a default and a check are two different protections.

## What you need

- Lesson `0xAA` (map schema) finished
- `clang-format` for the format check

## The label on the box

A jar of jam has jam inside and a label outside. The label is not jam. It tells you what is inside, who made it and when. **Metadata** is the label of a map: its title, its author, its version, and a **par time**, the number of seconds a good player needs. The game shows it on the loading screen and in the level list, without looking at a single tile.

## Where it is stored

In Tiled you open Map > Map Properties and add your own properties. In the file they look like this, taken from `assets/maps/dungeon.json`:

```json
{"name": "author", "type": "string", "value": "Kevin Thomas"},
{"name": "map_version", "type": "int", "value": 1},
{"name": "par_time", "type": "int", "value": 90},
```

So the metadata travels inside the map. Nobody can lose the label, because it is printed on the jar.

`map_version` counts the revisions of *this map*: raise it when you change the map. It is not `schema_version` from the last lesson, which counts revisions of the *format*.

## Default, then check

Two different things can go wrong:

- A property is **missing**. Then a **default** is used: the title "untitled", version 1. The game still works.
- A property is **wrong**, such as a par time of -3. A default would hide the mistake. The check reports it, so the author can repair it.

## New words

| Word | Meaning |
| --- | --- |
| metadata | data about data |
| par time | a target completion time |
| version | a number that identifies a revision |
| bounded string | a string with a maximum size |
| terminator | the `'\0'` byte that ends a C string |
| default | a safe starting value |
| setter | a function that updates a field |
| property | a name and value you add to a map in Tiled |
| revision | one saved state in the history of a file |

## The code

```text
src/
  main.c       <- entry point
  game.h       <- window size and game_run
  json.h       <- Header for the small JSON parser
  json.c       <- The small JSON parser
  meta_load.h  <- Read map metadata from a Tiled JSON file
  meta_load.c  <- Read map metadata from a Tiled JSON file
  metadata.h   <- Header for map metadata
  metadata.c   <- Map metadata
  textfile.h   <- Header for bounded file and string helpers
  textfile.c   <- Bounded file and string helpers
  game.c       <- the demo window
assets/maps/dungeon.json
tests/metadata_test.c
```

`json.h`, `json.c`, `textfile.h`, `textfile.c` come unchanged from [Lesson 0x1B](chapter-0x1B-tiled-basics.md), which prints and explains every line, so they are not printed again here. Copy them into `src/`.

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/meta_load.h
#ifndef META_LOAD_H
#define META_LOAD_H

#include "metadata.h"
#include <stdbool.h>

/**
 * @brief Fill metadata from the custom properties of a map
 *
 * @param m metadata, set to defaults first
 * @param text Tiled JSON
 * @return true when the text is JSON
 */
bool meta_from_map(map_meta_t *m, const char *text);

/**
 * @brief Fill metadata from a map file
 *
 * @param m metadata, set to defaults first
 * @param path file path
 * @return true when the file was read and is JSON
 */
bool meta_load(map_meta_t *m, const char *path);

#endif // META_LOAD_H
```

```c
// src/meta_load.c
#include "meta_load.h"
#include "json.h"
#include "textfile.h"
#include <stddef.h>
#include <string.h>

// Largest map file, terminator included.
#define MAP_TEXT_MAX 32768
// Largest whole number accepted from a map.
#define WHOLE_MAX 1000000

/**
 * @brief Whether a property has a name
 *
 * @param j document
 * @param p property object
 * @param name wanted name
 * @return true when equal
 */
static bool is_named(const json_t *j, const json_node_t *p, const char *name) {
  char key[META_TEXT];
  const char *got = json_string(json_get(j, p, "name"), key, sizeof(key));
  return got != NULL && strcmp(got, name) == 0;
}

/**
 * @brief Value of a custom map property
 *
 * @param j document
 * @param name property name
 * @return value node, or NULL when missing
 */
static const json_node_t *property(const json_t *j, const char *name) {
  const json_node_t *list = json_get(j, json_root(j), "properties");
  for (int i = 0; i < json_child_count(j, list); ++i)
    if (is_named(j, json_at(j, list, i), name))
      return json_get(j, json_at(j, list, i), "value");
  return NULL;
}

/**
 * @brief Copy a text property over a default
 *
 * @param j document
 * @param name property name
 * @param dst field of META_TEXT bytes, kept when the property is missing or too
 * long
 * @return none
 */
static void read_text(const json_t *j, const char *name, char *dst) {
  char buf[META_TEXT];
  if (json_string(property(j, name), buf, sizeof(buf)) != NULL)
    memcpy(dst, buf, strlen(buf) + 1);
}

/**
 * @brief Whole number property with a default
 *
 * @param j document
 * @param name property name
 * @param fallback value when missing
 * @return number, or -1 when it is out of range
 */
static int read_whole(const json_t *j, const char *name, int fallback) {
  double v = json_number(property(j, name), fallback);
  return v >= 0 && v < WHOLE_MAX ? (int)v : -1;
}

/**
 * @brief Copy every known property into the metadata
 *
 * @param m metadata with defaults
 * @param j parsed map
 * @return none
 */
static void read_all(map_meta_t *m, const json_t *j) {
  int version = read_whole(j, "map_version", m->version);
  int par_time = read_whole(j, "par_time", m->par_time);
  read_text(j, "title", m->name);
  read_text(j, "author", m->author);
  meta_set_info(m, version, par_time);
}

bool meta_from_map(map_meta_t *m, const char *text) {
  static json_t j;
  meta_init(m);
  if (!json_parse(&j, text))
    return false;
  read_all(m, &j);
  return true;
}

bool meta_load(map_meta_t *m, const char *path) {
  static char text[MAP_TEXT_MAX];
  int n = file_read(path, text, sizeof(text));
  meta_init(m);
  return n >= 0 && n < MAP_TEXT_MAX - 1 && meta_from_map(m, text);
}
```

```c
// src/metadata.h
#ifndef METADATA_H
#define METADATA_H

#include <stdbool.h>

// Maximum text length.
#define META_TEXT 32

/**
 * @brief Map metadata
 */
typedef struct {
  char name[META_TEXT];   // Map name.
  char author[META_TEXT]; // Author name.
  int version;            // Map version.
  int par_time;           // Par time in seconds.
} map_meta_t;

/**
 * @brief Start with defaults
 *
 * @param m metadata
 * @return none
 */
void meta_init(map_meta_t *m);

/**
 * @brief Set the map name
 *
 * @param m metadata
 * @param name name
 * @return none
 */
void meta_set_name(map_meta_t *m, const char *name);

/**
 * @brief Set the author
 *
 * @param m metadata
 * @param author author
 * @return none
 */
void meta_set_author(map_meta_t *m, const char *author);

/**
 * @brief Set version and par time
 *
 * @param m metadata
 * @param version version
 * @param par_time par time
 * @return none
 */
void meta_set_info(map_meta_t *m, int version, int par_time);

/**
 * @brief Whether metadata is valid
 *
 * @param m metadata
 * @return true when valid
 */
bool meta_valid(const map_meta_t *m);

/**
 * @brief Name of the first problem
 *
 * @param m metadata
 * @return message
 */
const char *meta_error(const map_meta_t *m);

#endif // METADATA_H
```

```c
// src/metadata.c
#include "metadata.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Copy text into a bounded field
 *
 * @param dst destination
 * @param src source
 * @return none
 */
static void copy_text(char *dst, const char *src) {
  if (src == NULL)
    src = "";
  snprintf(dst, META_TEXT, "%s", src);
}

void meta_init(map_meta_t *m) {
  copy_text(m->name, "untitled");
  copy_text(m->author, "unknown");
  m->version = 1;
  m->par_time = 0;
}

void meta_set_name(map_meta_t *m, const char *name) {
  copy_text(m->name, name);
}

void meta_set_author(map_meta_t *m, const char *author) {
  copy_text(m->author, author);
}

void meta_set_info(map_meta_t *m, int version, int par_time) {
  m->version = version;
  m->par_time = par_time;
}

/**
 * @brief Whether a text field is usable
 *
 * @param text text
 * @return true when non-empty
 */
static bool text_ok(const char *text) {
  return text != NULL && text[0] != '\0';
}

bool meta_valid(const map_meta_t *m) {
  return text_ok(m->name) && text_ok(m->author) && m->version >= 1 &&
         m->par_time >= 0;
}

/**
 * @brief Name of the first numeric problem
 *
 * @param m metadata
 * @return message or NULL
 */
static const char *number_error(const map_meta_t *m) {
  if (m->version < 1)
    return "bad version";
  return m->par_time < 0 ? "bad par time" : NULL;
}

const char *meta_error(const map_meta_t *m) {
  if (!text_ok(m->name))
    return "missing name";
  if (!text_ok(m->author))
    return "missing author";
  const char *err = number_error(m);
  return err ? err : "ok";
}
```

```c
// src/game.c
#include "game.h"
#include "meta_load.h"
#include "metadata.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Map Metadata"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/maps/dungeon.json"

// The metadata, and whether the file was read.
static map_meta_t meta;
static bool loaded;

/**
 * @brief Read the metadata from the map file
 *
 * @param none
 * @return none
 */
static void load(void) { loaded = meta_load(&meta, MAP_PATH); }

/**
 * @brief Draw one line
 *
 * @param label label
 * @param value value
 * @param y top
 * @return none
 */
static void draw_line(const char *label, const char *value, int y) {
  DrawText(label, 40, y, 20, DARKGRAY);
  DrawText(value, 200, y, 20, MAROON);
}

/**
 * @brief Draw the fields
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  draw_line("file:", loaded ? MAP_PATH : "could not read the map", 110);
  draw_line("name:", meta.name, 150);
  draw_line("author:", meta.author, 180);
  draw_line("version:", TextFormat("%d", meta.version), 210);
  draw_line("par time:", TextFormat("%d s", meta.par_time), 240);
  draw_line("status:", meta_error(&meta), 280);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAB");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xAB-map-metadata
make run
```

The window shows the file name and the five values read from it. The status is `ok`.

## Line by line

### `map_meta_t`

The struct has two texts of fixed size and two whole numbers. A fixed size means the struct contains the letters themselves and not a pointer to letters somewhere else. You can copy it, save it or keep it after the map text is gone.

### `meta_from_map`

```c
bool meta_from_map(map_meta_t *m, const char *text) {
  static json_t j;
  meta_init(m);
  if (!json_parse(&j, text))
    return false;
  read_all(m, &j);
  return true;
}
```

First the defaults are written. Then the text is parsed. If it is not JSON, the function returns `false` and the defaults remain. Otherwise `read_all` replaces the defaults with what the file has.

### `property`

```c
static const json_node_t *property(const json_t *j, const char *name) {
  const json_node_t *list = json_get(j, json_root(j), "properties");
  for (int i = 0; i < json_child_count(j, list); ++i)
    if (is_named(j, json_at(j, list, i), name))
      return json_get(j, json_at(j, list, i), "value");
  return NULL;
}
```

`properties` is a list of objects, and each has a `name`. The loop looks at them one after another and returns the `value` of the first match. If the map has no properties at all, `json_get` returns `NULL`, `json_child_count` of `NULL` is 0, and the loop does not run once.

### `read_text`

```c
static void read_text(const json_t *j, const char *name, char *dst) {
  char buf[META_TEXT];
  if (json_string(property(j, name), buf, sizeof(buf)) != NULL)
    memcpy(dst, buf, strlen(buf) + 1);
}
```

The text is copied to `buf` first. `json_string` returns `NULL` when the property is missing, is not a text, or does not fit in `META_TEXT` bytes. In all three cases `dst` keeps its default. `strlen(buf) + 1` copies the letters and the terminator, the `'\0'` byte that marks the end of a text in C.

### `read_whole`

```c
static int read_whole(const json_t *j, const char *name, int fallback) {
  double v = json_number(property(j, name), fallback);
  return v >= 0 && v < WHOLE_MAX ? (int)v : -1;
}
```

JSON numbers can have a fraction and can be gigantic, so they arrive as `double`. Turning a `double` that is too large into an `int` is undefined in C, which means anything may happen. So the range is checked first. A bad number becomes -1, which is not a legal version and not a legal time, and the validator will say so.

### `meta_error`

```c
const char *meta_error(const map_meta_t *m) {
  if (!text_ok(m->name))
    return "missing name";
  if (!text_ok(m->author))
    return "missing author";
  const char *err = number_error(m);
  return err ? err : "ok";
}
```

The checks run in a fixed order and the first problem is returned. `meta_valid` asks whether the message is "ok".

### The demo

```c
static void load(void) { loaded = meta_load(&meta, MAP_PATH); }
```

`loaded` remembers whether the file was read. The screen shows either the path or a message, so a missing file is not mistaken for an untitled map.

## Under the hood

- **Why bound the title?** A title of one million letters is a legal JSON file. Without a limit it would overwrite whatever lies behind the field in memory.
- **UTF-8.** A letter such as é takes two bytes. The limit counts bytes, not letters.
- **Order of properties.** Tiled sorts them by name when it saves. The reader searches by name, so the order does not matter.
- **Reading the map twice.** Schema, metadata and loader each parse the file. These files are a few kilobytes, so nobody notices. A larger game would parse once and hand the document around.

## Testing

`make test` runs `tests/metadata_test.c`:

- the defaults are valid, a name can be set, an empty name is refused
- version 0 and a par time of -5 are reported with their own message
- the dungeon file gives exactly "The Dungeon", "Kevin Thomas", version 1 and 90 seconds
- a map with an empty property list keeps the defaults
- a par time of -3 *in a file* is caught as `bad par time`
- a missing file returns `false`

## Common mistakes

- **Unbounded `strcpy`.** Long names overflow.
- **No terminator.** The string reads past memory.
- **No defaults.** Missing fields hold garbage.
- **Accepting negative time.** The timer breaks.
- **Version zero.** No way to tell revisions apart.
- **Raw pointers to strings.** The source may vanish.
- **No validation.** Bad metadata reaches saves.
- **Mixing metadata and map cells.** The module grows.

## Checkpoint

1. `make test` ends without an error.
2. Change the title in `assets/maps/dungeon.json`, run without compiling anything, and see the new title.
3. Delete the whole `title` line. The window says `untitled` and the status is still `ok`.
4. Set `par_time` to -3. The status becomes `bad par time`. Undo your changes, because a test compares the values.

## Exercises

1. Add a `music` property with the name of a song.
2. Show the par time as minutes and seconds.
3. Read `difficulty` from 1 to 3 and refuse other numbers.
4. Make a missing title an error for released maps.
5. Load three maps and show their titles sorted by name.

## Answers

1. Add `char music[META_TEXT];`, give it a default in `meta_init`, and add `read_text(j, "music", m->music);` to `read_all`.
2. `TextFormat("%d:%02d", t / 60, t % 60)`. For 90 this gives `1:30`.
3. Read it with `read_whole` and a default of 1, and add a check to `meta_error`.
4. Use the empty text as default. `meta_error` already refuses an empty name.
5. Load them into an array and sort it with `qsort` and `strcmp` on the names.

## What you learned

- Metadata describes a map without being part of it.
- Tiled properties keep the label inside the map file.
- Defaults cover what is missing, checks catch what is wrong.
- Numbers from a file are range checked before they become an `int`.
- Fixed-size texts can be copied and saved safely.
- The version of a map and the version of the format are different numbers.

## Next

[Lesson 0xAC - Sound Export](chapter-0xAC-sound-export.md): name the sound files the game expects, and make four of them.
