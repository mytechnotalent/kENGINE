# Lesson 0xAF - Sound and Metadata Milestone

> **Before you start:** [Lesson 0xAE - Sound Playback](chapter-0xAE-sound-playback.md)
>
> **Goal:** finish block 22 with one state that reads the label of a map, loads its sounds and plays them by name.
>
> **Files:** [`lessons/0xAF-sound-metadata-milestone/`](../lessons/0xAF-sound-metadata-milestone/)

Controls: `1` shot, `2` hit, `3` pickup, `4` door, `Esc` quits.

By the end you will be able to explain how five small modules work together behind one owner, in which order they must run, and what "ready" means when several things can fail.

## What you need

- Lessons `0xAB` to `0xAE` finished
- `clang-format` for the format check

## A conductor

Four musicians can each play well and still make noise together. Somebody has to say who starts when. In this **milestone**, a lesson that joins earlier pieces, `audio_meta_t` is the conductor. It owns five parts:

| Part | From lesson | Job |
| --- | --- | --- |
| `meta` | `0xAB` | title, author, version, par time |
| `sfx` | `0xAC` | names and files of the sounds |
| `loader` | `0xAD` | which files worked |
| `bank` | `0xAD` | the sounds themselves |
| `player` | `0xAE` | which requests are accepted |

The conductor adds almost no logic of its own. It only knows the order: name the sounds, read the map, decode, then play.

## Ready means everything

`audio_meta_ready` is true when the map file was read, its metadata is valid **and** every sound is loaded. If one file is missing, the milestone is not ready, and the screen says so in red. The sounds that did load still play.

## New words

| Word | Meaning |
| --- | --- |
| milestone | a lesson that integrates several systems |
| compose | build a larger thing from smaller parts |
| manifest | a list of named sounds |
| loader | state for load results |
| player | state for play requests |
| metadata | data about the map |
| ready | safe to use |
| owner | the one place that creates and releases something |
| order of use | what must happen before what |

## The code

```text
src/
  main.c        <- entry point
  game.h        <- window size and game_run
  audio_meta.h  <- Map metadata and real sounds behind one owner
  audio_meta.c  <- Map metadata and real sounds behind one owner
  bank.h        <- Real sound data for every manifest slot
  bank.c        <- Real sound data for every manifest slot
  json.h        <- Header for the small JSON parser
  json.c        <- The small JSON parser
  loader.h      <- Header for sound loading state
  loader.c      <- Sound loading state
  meta_load.h   <- Read map metadata from a Tiled JSON file
  meta_load.c   <- Read map metadata from a Tiled JSON file
  metadata.h    <- Header for map metadata
  metadata.c    <- Map metadata
  player.h      <- Header for sound playback requests
  player.c      <- Play requests gated by load state
  soundfx.h     <- A manifest of named sound files
  soundfx.c     <- Manifest of sound files
  textfile.h    <- Header for bounded file and string helpers
  textfile.c    <- Bounded file and string helpers
  game.c        <- the demo window
assets/maps/dungeon.json
assets/sfx/door.ogg
assets/sfx/hit.ogg
assets/sfx/pickup.ogg
assets/sfx/shot.ogg
tests/audio_meta_test.c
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
// src/audio_meta.h
#ifndef AUDIO_META_H
#define AUDIO_META_H

#include "bank.h"
#include "loader.h"
#include "metadata.h"
#include "player.h"
#include "soundfx.h"

/**
 * @brief Sound and metadata state
 */
typedef struct {
  map_meta_t meta;     // Map metadata.
  bool map_loaded;     // Whether the metadata came from a map file.
  sfx_manifest_t sfx;  // Sound manifest.
  sfx_loader_t loader; // Load state.
  sfx_bank_t bank;     // Sound data.
  sfx_player_t player; // Playback state.
} audio_meta_t;

/**
 * @brief Name the sounds and start with nothing loaded
 *
 * @param a state
 * @return none
 */
void audio_meta_init(audio_meta_t *a);

/**
 * @brief Read the map metadata and decode every sound file
 *
 * @param a state
 * @param map_path Tiled JSON file
 * @return true when the map was read and every sound was decoded
 */
bool audio_meta_load_all(audio_meta_t *a, const char *map_path);

/**
 * @brief Play a sound by name
 *
 * @param a state
 * @param name slot name
 * @return true when accepted
 */
bool audio_meta_play(audio_meta_t *a, const char *name);

/**
 * @brief Whether the map was read, its metadata is valid and every sound is
 * loaded
 *
 * @param a state
 * @return true when ready
 */
bool audio_meta_ready(const audio_meta_t *a);

/**
 * @brief Release every sound
 *
 * @param a state
 * @return none
 */
void audio_meta_unload(audio_meta_t *a);

#endif // AUDIO_META_H
```

```c
// src/audio_meta.c
#include "audio_meta.h"
#include "meta_load.h"

/**
 * @brief Build the sound manifest
 *
 * @param m manifest
 * @return none
 */
static void init_sfx(sfx_manifest_t *m) {
  sfx_init(m);
  sfx_add(m, "shot", "assets/sfx/shot.ogg");
  sfx_add(m, "hit", "assets/sfx/hit.ogg");
  sfx_add(m, "pickup", "assets/sfx/pickup.ogg");
  sfx_add(m, "door", "assets/sfx/door.ogg");
}

void audio_meta_init(audio_meta_t *a) {
  *a = (audio_meta_t){0};
  meta_init(&a->meta);
  init_sfx(&a->sfx);
  loader_init(&a->loader, &a->sfx);
  player_init(&a->player, &a->sfx);
}

bool audio_meta_load_all(audio_meta_t *a, const char *map_path) {
  a->map_loaded = meta_load(&a->meta, map_path);
  bank_unload(&a->bank);
  bank_decode(&a->bank, &a->sfx, &a->loader);
  return a->map_loaded && loader_ready(&a->loader);
}

bool audio_meta_play(audio_meta_t *a, const char *name) {
  if (!player_play(&a->player, &a->sfx, &a->loader, name))
    return false;
  bank_play(&a->bank, sfx_find(&a->sfx, name));
  return true;
}

bool audio_meta_ready(const audio_meta_t *a) {
  return a->map_loaded && loader_ready(&a->loader) && meta_valid(&a->meta);
}

void audio_meta_unload(audio_meta_t *a) { bank_unload(&a->bank); }
```

```c
// src/bank.h
#ifndef BANK_H
#define BANK_H

#include "loader.h"
#include "raylib.h"
#include "soundfx.h"
#include <stdbool.h>

/**
 * @brief Decoded and uploaded sounds, one per manifest slot
 */
typedef struct {
  Wave waves[SFX_MAX];   // Decoded samples in our memory.
  Sound sounds[SFX_MAX]; // Copies owned by the audio device.
  int count;             // Slots used.
} sfx_bank_t;

/**
 * @brief Decode every manifest file and mark each slot loaded or failed
 *
 * @param b bank
 * @param m manifest
 * @param l loader, started again
 * @return none
 */
void bank_decode(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l);

/**
 * @brief Hand the decoded sounds to the audio device, which must be open
 *
 * @param b bank
 * @param l loader, a slot that cannot be uploaded becomes failed
 * @return none
 */
void bank_upload(sfx_bank_t *b, sfx_loader_t *l);

/**
 * @brief Play one slot, doing nothing when it was never uploaded
 *
 * @param b bank
 * @param index slot index
 * @return true when a sound was started
 */
bool bank_play(const sfx_bank_t *b, int index);

/**
 * @brief Length of a decoded slot
 *
 * @param b bank
 * @param index slot index
 * @return seconds, or 0 when there is no sound data
 */
float bank_seconds(const sfx_bank_t *b, int index);

/**
 * @brief Release every wave and sound
 *
 * @param b bank
 * @return none
 */
void bank_unload(sfx_bank_t *b);

#endif // BANK_H
```

```c
// src/bank.c
#include "bank.h"

/**
 * @brief Decode one file and record the result
 *
 * @param b bank
 * @param m manifest
 * @param l loader
 * @param i slot index
 * @return none
 */
static void decode_slot(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l,
                        int i) {
  b->waves[i] = LoadWave(m->slots[i].path);
  if (IsWaveValid(b->waves[i]))
    loader_mark_loaded(l, i);
  else
    loader_mark_failed(l, i);
}

void bank_decode(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l) {
  *b = (sfx_bank_t){.count = m->count};
  loader_init(l, m);
  for (int i = 0; i < m->count; ++i)
    decode_slot(b, m, l, i);
}

/**
 * @brief Upload one decoded slot
 *
 * @param b bank
 * @param l loader
 * @param i slot index
 * @return none
 */
static void upload_slot(sfx_bank_t *b, sfx_loader_t *l, int i) {
  if (loader_status(l, i) != SFX_LOADED)
    return;
  b->sounds[i] = LoadSoundFromWave(b->waves[i]);
  if (!IsSoundValid(b->sounds[i]))
    loader_mark_failed(l, i);
}

void bank_upload(sfx_bank_t *b, sfx_loader_t *l) {
  for (int i = 0; i < b->count; ++i)
    upload_slot(b, l, i);
}

bool bank_play(const sfx_bank_t *b, int index) {
  if (index < 0 || index >= b->count || !IsSoundValid(b->sounds[index]))
    return false;
  PlaySound(b->sounds[index]);
  return true;
}

float bank_seconds(const sfx_bank_t *b, int index) {
  if (index < 0 || index >= b->count || b->waves[index].sampleRate == 0)
    return 0.0f;
  return (float)b->waves[index].frameCount / (float)b->waves[index].sampleRate;
}

void bank_unload(sfx_bank_t *b) {
  for (int i = 0; i < b->count; ++i) {
    if (IsSoundValid(b->sounds[i]))
      UnloadSound(b->sounds[i]);
    UnloadWave(b->waves[i]);
  }
  *b = (sfx_bank_t){0};
}
```

```c
// src/loader.h
#ifndef LOADER_H
#define LOADER_H

#include "soundfx.h"
#include <stdbool.h>

/**
 * @brief Load status for one slot
 */
typedef enum {
  SFX_UNLOADED, // Not loaded.
  SFX_LOADED,   // Loaded.
  SFX_FAILED,   // Load failed.
} sfx_status_t;

/**
 * @brief Sound loader state
 */
typedef struct {
  sfx_status_t status[SFX_MAX]; // Status per slot.
  int count;                    // Number of slots tracked.
} sfx_loader_t;

/**
 * @brief Start a loader for a manifest
 *
 * @param l loader
 * @param m manifest
 * @return none
 */
void loader_init(sfx_loader_t *l, const sfx_manifest_t *m);

/**
 * @brief Mark a slot as loaded
 *
 * @param l loader
 * @param index slot index
 * @return none
 */
void loader_mark_loaded(sfx_loader_t *l, int index);

/**
 * @brief Mark a slot as failed
 *
 * @param l loader
 * @param index slot index
 * @return none
 */
void loader_mark_failed(sfx_loader_t *l, int index);

/**
 * @brief Status for a slot
 *
 * @param l loader
 * @param index slot index
 * @return status
 */
sfx_status_t loader_status(const sfx_loader_t *l, int index);

/**
 * @brief Number of loaded slots
 *
 * @param l loader
 * @return count
 */
int loader_loaded_count(const sfx_loader_t *l);

/**
 * @brief Number of failed slots
 *
 * @param l loader
 * @return count
 */
int loader_failed_count(const sfx_loader_t *l);

/**
 * @brief Whether all slots loaded
 *
 * @param l loader
 * @return true when all loaded
 */
bool loader_ready(const sfx_loader_t *l);

#endif // LOADER_H
```

```c
// src/loader.c
#include "loader.h"

/**
 * @brief Whether an index is valid
 *
 * @param l loader
 * @param index slot index
 * @return true when valid
 */
static bool valid_index(const sfx_loader_t *l, int index) {
  return index >= 0 && index < l->count;
}

void loader_init(sfx_loader_t *l, const sfx_manifest_t *m) {
  l->count = m->count;
  for (int i = 0; i < l->count; ++i)
    l->status[i] = SFX_UNLOADED;
}

void loader_mark_loaded(sfx_loader_t *l, int index) {
  if (valid_index(l, index))
    l->status[index] = SFX_LOADED;
}

void loader_mark_failed(sfx_loader_t *l, int index) {
  if (valid_index(l, index))
    l->status[index] = SFX_FAILED;
}

sfx_status_t loader_status(const sfx_loader_t *l, int index) {
  if (!valid_index(l, index))
    return SFX_FAILED;
  return l->status[index];
}

int loader_loaded_count(const sfx_loader_t *l) {
  int n = 0;
  for (int i = 0; i < l->count; ++i)
    if (l->status[i] == SFX_LOADED)
      n++;
  return n;
}

int loader_failed_count(const sfx_loader_t *l) {
  int n = 0;
  for (int i = 0; i < l->count; ++i)
    if (l->status[i] == SFX_FAILED)
      n++;
  return n;
}

bool loader_ready(const sfx_loader_t *l) {
  return l->count > 0 && loader_loaded_count(l) == l->count;
}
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
// src/player.h
#ifndef PLAYER_H
#define PLAYER_H

#include "loader.h"
#include "soundfx.h"
#include <stdbool.h>

/**
 * @brief Sound playback state
 */
typedef struct {
  int plays[SFX_MAX]; // Play count per slot.
  int count;          // Number of slots tracked.
} sfx_player_t;

/**
 * @brief Start a player for a manifest
 *
 * @param p player
 * @param m manifest
 * @return none
 */
void player_init(sfx_player_t *p, const sfx_manifest_t *m);

/**
 * @brief Request a sound by name
 *
 * @param p player
 * @param m manifest
 * @param l loader
 * @param name slot name
 * @return true when accepted
 */
bool player_play(sfx_player_t *p, const sfx_manifest_t *m,
                 const sfx_loader_t *l, const char *name);

/**
 * @brief Play count for a slot
 *
 * @param p player
 * @param index slot index
 * @return count
 */
int player_plays(const sfx_player_t *p, int index);

/**
 * @brief Total play requests accepted
 *
 * @param p player
 * @return count
 */
int player_total(const sfx_player_t *p);

#endif // PLAYER_H
```

```c
// src/player.c
#include "player.h"

void player_init(sfx_player_t *p, const sfx_manifest_t *m) {
  p->count = m->count;
  for (int i = 0; i < p->count; ++i)
    p->plays[i] = 0;
}

/**
 * @brief Whether a slot exists and is loaded
 *
 * @param p player
 * @param l loader
 * @param i slot index
 * @return true when it may play
 */
static bool can_play(const sfx_player_t *p, const sfx_loader_t *l, int i) {
  if (i < 0 || i >= p->count)
    return false;
  return loader_status(l, i) == SFX_LOADED;
}

bool player_play(sfx_player_t *p, const sfx_manifest_t *m,
                 const sfx_loader_t *l, const char *name) {
  int i = sfx_find(m, name);
  if (!can_play(p, l, i))
    return false;
  p->plays[i]++;
  return true;
}

int player_plays(const sfx_player_t *p, int index) {
  if (index < 0 || index >= p->count)
    return 0;
  return p->plays[index];
}

int player_total(const sfx_player_t *p) {
  int n = 0;
  for (int i = 0; i < p->count; ++i)
    n += p->plays[i];
  return n;
}
```

```c
// src/soundfx.h
#ifndef SOUNDFX_H
#define SOUNDFX_H

#include <stdbool.h>

// Maximum sound slots.
#define SFX_MAX 16
// Maximum text length.
#define SFX_TEXT 64

/**
 * @brief A sound slot
 */
typedef struct {
  char name[SFX_TEXT]; // Slot name.
  char path[SFX_TEXT]; // File path.
} sfx_slot_t;

/**
 * @brief A sound manifest
 */
typedef struct {
  sfx_slot_t slots[SFX_MAX]; // Slots.
  int count;                 // Number used.
} sfx_manifest_t;

/**
 * @brief Start an empty manifest
 *
 * @param m manifest
 * @return none
 */
void sfx_init(sfx_manifest_t *m);

/**
 * @brief Add a sound slot
 *
 * @param m manifest
 * @param name slot name
 * @param path file path
 * @return true when added
 */
bool sfx_add(sfx_manifest_t *m, const char *name, const char *path);

/**
 * @brief Find a slot by name
 *
 * @param m manifest
 * @param name slot name
 * @return index, or -1 when missing
 */
int sfx_find(const sfx_manifest_t *m, const char *name);

/**
 * @brief Path for a slot
 *
 * @param m manifest
 * @param name slot name
 * @return path, or empty string when missing
 */
const char *sfx_path(const sfx_manifest_t *m, const char *name);

/**
 * @brief Whether a path looks like an OGG file
 *
 * @param path file path
 * @return true when it ends with .ogg
 */
bool sfx_is_ogg(const char *path);

/**
 * @brief Whether the manifest is valid
 *
 * @param m manifest
 * @return true when valid
 */
bool sfx_valid(const sfx_manifest_t *m);

/**
 * @brief Whether a file really starts like an OGG file
 *
 * @param path file path
 * @return true when the first four bytes are OggS
 */
bool sfx_file_ok(const char *path);

#endif // SOUNDFX_H
```

```c
// src/soundfx.c
#include "soundfx.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Copy a text that is known to fit
 *
 * @param dst field of SFX_TEXT bytes
 * @param src text
 * @return none
 */
static void copy_text(char *dst, const char *src) {
  snprintf(dst, SFX_TEXT, "%s", src);
}

void sfx_init(sfx_manifest_t *m) { m->count = 0; }

/**
 * @brief Whether a text is missing, empty or too long for a slot
 *
 * @param text text, may be NULL
 * @return true when it cannot be stored
 */
static bool bad_text(const char *text) {
  return text == NULL || text[0] == '\0' || strlen(text) >= SFX_TEXT;
}

/**
 * @brief Whether a slot must be refused
 *
 * @param m manifest
 * @param name slot name
 * @param path file path
 * @return true when the manifest is full, a text is bad or the name is taken
 */
static bool bad_slot(const sfx_manifest_t *m, const char *name,
                     const char *path) {
  if (m->count >= SFX_MAX || bad_text(name) || bad_text(path))
    return true;
  return sfx_find(m, name) >= 0;
}

bool sfx_add(sfx_manifest_t *m, const char *name, const char *path) {
  if (bad_slot(m, name, path))
    return false;
  copy_text(m->slots[m->count].name, name);
  copy_text(m->slots[m->count].path, path);
  m->count++;
  return true;
}

int sfx_find(const sfx_manifest_t *m, const char *name) {
  if (name == NULL)
    return -1;
  for (int i = 0; i < m->count; ++i)
    if (strcmp(m->slots[i].name, name) == 0)
      return i;
  return -1;
}

const char *sfx_path(const sfx_manifest_t *m, const char *name) {
  int i = sfx_find(m, name);
  if (i < 0)
    return "";
  return m->slots[i].path;
}

/**
 * @brief Whether a string ends with a suffix
 *
 * @param text text
 * @param suffix suffix
 * @return true when it ends with suffix
 */
static bool ends_with(const char *text, const char *suffix) {
  size_t tl = strlen(text);
  size_t sl = strlen(suffix);
  if (sl > tl)
    return false;
  return strcmp(text + tl - sl, suffix) == 0;
}

bool sfx_is_ogg(const char *path) {
  if (path == NULL)
    return false;
  return ends_with(path, ".ogg");
}

bool sfx_valid(const sfx_manifest_t *m) {
  for (int i = 0; i < m->count; ++i)
    if (!sfx_is_ogg(m->slots[i].path))
      return false;
  return m->count > 0;
}

bool sfx_file_ok(const char *path) {
  char magic[4] = {0};
  FILE *f = path != NULL ? fopen(path, "rb") : NULL;
  if (f == NULL)
    return false;
  size_t n = fread(magic, 1, sizeof(magic), f);
  return fclose(f) == 0 && n == 4 && memcmp(magic, "OggS", 4) == 0;
}
```

```c
// src/game.c
#include "audio_meta.h"
#include "game.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Sound Milestone"
// Key help shown at the bottom.
#define KEYS "1 shot  2 hit  3 pickup  4 door  Esc quit"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/maps/dungeon.json"

// The milestone state.
static audio_meta_t am;

/**
 * @brief Open the audio device and load the map metadata and the sounds
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitAudioDevice();
  audio_meta_init(&am);
  audio_meta_load_all(&am, MAP_PATH);
  bank_upload(&am.bank, &am.loader);
}

/**
 * @brief Read the number keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  for (int i = 0; i < am.sfx.count; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      audio_meta_play(&am, am.sfx.slots[i].name);
}

/**
 * @brief Draw one sound row
 *
 * @param i slot index
 * @return none
 */
static void draw_row(int i) {
  int y = 180 + i * 30;
  DrawText(TextFormat("%d  %s", i + 1, am.sfx.slots[i].name), 40, y, 20,
           DARKGRAY);
  DrawText(TextFormat("%.2f s  plays: %d", bank_seconds(&am.bank, i),
                      player_plays(&am.player, i)),
           260, y, 20, MAROON);
}

/**
 * @brief Release the sounds and the audio device
 *
 * @param none
 * @return none
 */
static void close_all(void) {
  audio_meta_unload(&am);
  CloseAudioDevice();
}

/**
 * @brief Draw the metadata
 *
 * @param none
 * @return none
 */
static void draw_meta(void) {
  const map_meta_t *m = &am.meta;
  DrawText(TextFormat("%s by %s", m->name, m->author), 40, 90, 20, DARKGRAY);
  DrawText(TextFormat("version %d  par %d s", m->version, m->par_time), 40, 120,
           20, DARKGRAY);
}

/**
 * @brief Draw the metadata, the sounds and the verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  bool ok = audio_meta_ready(&am);
  draw_meta();
  for (int i = 0; i < am.sfx.count; ++i)
    draw_row(i);
  DrawText(ok ? "ready" : "not ready", 40, 330, 20, ok ? DARKGREEN : MAROON);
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
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAF");
  setup();
  loop();
  close_all();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xAF-sound-metadata-milestone
make run
```

The window shows `The Dungeon by Kevin Thomas`, version 1, par 90 seconds, and the four sounds with their lengths. The verdict is `ready`. Keys `1` to `4` play the sounds and raise the counts.

## Line by line

### `audio_meta_init`

```c
void audio_meta_init(audio_meta_t *a) {
  *a = (audio_meta_t){0};
  meta_init(&a->meta);
  init_sfx(&a->sfx);
  loader_init(&a->loader, &a->sfx);
  player_init(&a->player, &a->sfx);
}
```

`(audio_meta_t){0}` fills everything with zeros, so the bank is empty and can be released safely even if nothing is ever loaded. The metadata gets its defaults. The manifest is built *before* the loader and the player, because both take their number of slots from it.

### `audio_meta_load_all`

```c
bool audio_meta_load_all(audio_meta_t *a, const char *map_path) {
  a->map_loaded = meta_load(&a->meta, map_path);
  bank_unload(&a->bank);
  bank_decode(&a->bank, &a->sfx, &a->loader);
  return a->map_loaded && loader_ready(&a->loader);
}
```

The map is read first, and `map_loaded` remembers the answer. `bank_unload` releases sounds from an earlier call, so loading twice does not leak memory. Then every file is decoded, and each slot is marked by `bank_decode`, not by hand. Only if both parts worked is the answer `true`.

Why not return at once when the map is missing? Because the author wants to see all problems in one run.

### `audio_meta_play`

```c
bool audio_meta_play(audio_meta_t *a, const char *name) {
  if (!player_play(&a->player, &a->sfx, &a->loader, name))
    return false;
  bank_play(&a->bank, sfx_find(&a->sfx, name));
  return true;
}
```

The gate of Lesson `0xAE` decides, the bank plays. The caller sees one function with one name to pass.

In a test, no audio device is open. The sound in the bank is then not valid, `bank_play` does nothing, and the request is still counted. That is why this function can be tested in silence.

### `audio_meta_ready`

```c
bool audio_meta_ready(const audio_meta_t *a) {
  return a->map_loaded && loader_ready(&a->loader) && meta_valid(&a->meta);
}
```

Three questions, joined with "and". `map_loaded` is needed because the *defaults* of the metadata are valid too: without it, a missing map would look like a map called "untitled".

### The demo

```c
static void setup(void) {
  InitAudioDevice();
  audio_meta_init(&am);
  audio_meta_load_all(&am, MAP_PATH);
  bank_upload(&am.bank, &am.loader);
}
```

The audio device is opened first. `bank_upload` is the only step that needs it.

```c
static void close_all(void) {
  audio_meta_unload(&am);
  CloseAudioDevice();
}
```

Released in the opposite order: first the sounds, then the device they live on.

## Under the hood

- **One owner.** The whole state is one variable. A second map with its own sounds is a second variable, not a rewrite.
- **Copying the struct is a trap.** Two copies would hold the same sounds, and releasing one would leave the other with addresses that are no longer valid. Pass a pointer.
- **Growing the milestone.** A new sound is one line in `init_sfx` and one file. No other function changes.
- **Where the time goes.** Decoding dominates. The metadata is one small text file.

## Testing

`make test` runs `tests/audio_meta_test.c`:

- after `init` there are four slots and nothing is ready
- loading reads the real map and decodes the real sounds, and then it is ready
- "shot" is accepted and counted, "nope" is refused
- the title from the file is "The Dungeon"
- a missing map file makes loading return `false`, and the milestone is not ready although every sound is
- an added slot without a file makes loading return `false`, keeps the milestone from being ready, and is refused by the player

## Common mistakes

- **Global audio state.** Hard to reset and test.
- **Skipping the manifest.** Paths scatter.
- **Playing before load.** Missing sounds fail badly.
- **No metadata validation.** Bad map info leaks in.
- **Mixing modules.** One file owns everything.
- **No ready check.** The game starts half-loaded.
- **No tests.** Integration breaks silently.
- **Skipping the milestone.** Pieces never meet.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows `ready` in green, and four sounds can be heard.
3. Rename `assets/sfx/door.ogg` and run again: `not ready`, the door is refused, the other three still play. Rename it back.
4. Rename `assets/maps/dungeon.json`: the title becomes `untitled` and the verdict `not ready`. Rename it back.

## Exercises

1. In step 4 of the checkpoint the metadata is valid and all sounds are loaded. Which of the three questions stops the verdict?
2. Show the names of the slots that failed.
3. Read the name of a song from the map and show it.
4. Add a loading screen that shows for one frame before the files are decoded.
5. Load a second map with other sounds when `Tab` is pressed.

## Answers

1. `map_loaded`. The defaults "untitled" and version 1 pass every check, so only the memory of the failed read tells the difference.
2. Loop over `am.sfx.slots` and test `loader_status(&am.loader, i) == SFX_FAILED`.
3. Add the field to `map_meta_t` as in exercise 1 of Lesson `0xAB`.
4. Draw one frame with the text "loading" before calling `setup`.
5. Call `audio_meta_unload`, then `audio_meta_init`, then load the other path and upload again.

## What you learned

- A milestone joins modules and adds an order, not new tricks.
- Building the manifest comes before everything that counts slots.
- Status comes from decoding real files, never from a hand-set flag.
- "Ready" joins the answers of several modules.
- One owner creates and releases everything.
- Block 22 is complete: tags, atlas, schema, metadata and sound.

## Next

[Lesson 0xB0 - Content Table](chapter-0xB0-content-table.md): block 23 starts with a table for everything the game can contain.
