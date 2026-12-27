# Lesson 0xAD - Sound Loading

> **Before you start:** [Lesson 0xAC - Sound Export](chapter-0xAC-sound-export.md)
>
> **Goal:** decode the sound files into memory and remember for every slot whether it worked.
>
> **Files:** [`lessons/0xAD-sound-loading/`](../lessons/0xAD-sound-loading/)

Controls: `Esc` quits.

By the end you will be able to explain what decoding is, why each sound has its own status, and why a game asks "is everything ready?" before it starts.

## What you need

- Lesson `0xAC` (sound manifest) finished
- `clang-format` for the format check

## From file to loudspeaker

An OGG file is packed, like clothes in a vacuum bag. Before anything can play it, it must be **decoded**: unpacked into a long row of numbers. Each number is one **sample**, the position of the loudspeaker at one instant. `shot.ogg` holds 22050 samples for each second and lasts 0.18 seconds, so decoding gives 3969 numbers.

raylib does this in two steps, and we keep them apart:

1. `LoadWave` opens the file and decodes it into ordinary memory. The result is a `Wave`. This needs no loudspeaker and no window.
2. `LoadSoundFromWave` hands the samples to the audio system. The result is a `Sound`, ready to play. This needs an open **audio device**, the part of the computer that makes sound.

Because the first step needs no device, a test can run it on any machine, even one without a loudspeaker.

## One status per sound

Loading can fail: the file is missing, damaged or empty. Each slot is therefore in one of three states:

| Status | Meaning |
| --- | --- |
| unloaded | nobody has tried yet |
| loaded | the data is in memory |
| failed | we tried, and it did not work |

"Unloaded" and "failed" look alike to the player, because both are silent. To the author they are very different: the first is a loading order problem, the second a file problem.

The demo adds a fifth slot, `ghost`, whose file does not exist. You will see how one failure is reported without disturbing the other four.

## New words

| Word | Meaning |
| --- | --- |
| load | bring a resource into memory |
| status | the current state of a slot |
| unloaded | not loaded yet |
| failed | loading was attempted but did not succeed |
| ready | all required slots are loaded |
| gate | block progress until a condition is true |
| slot | one manifest entry |
| decode | unpack a compressed file into plain numbers |
| sample | one measured position of a sound wave |
| wave | decoded samples in ordinary memory |
| audio device | the part of the computer that plays sound |
| upload | hand data over to the device that uses it |

## The code

```text
src/
  main.c     <- entry point
  game.h     <- window size and game_run
  bank.h     <- Real sound data for every manifest slot
  bank.c     <- Real sound data for every manifest slot
  loader.h   <- Header for sound loading state
  loader.c   <- Sound loading state
  soundfx.h  <- A manifest of named sound files
  soundfx.c  <- Manifest of sound files
  game.c     <- the demo window
assets/sfx/door.ogg
assets/sfx/hit.ogg
assets/sfx/pickup.ogg
assets/sfx/shot.ogg
tests/loader_test.c
```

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
#include "bank.h"
#include "game.h"
#include "loader.h"
#include "raylib.h"
#include "soundfx.h"

// Title shown at the top of the window.
#define TITLE "Sound Loading"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// The manifest, the state of each slot and the sound data.
static sfx_manifest_t fx;
static sfx_loader_t ld;
static sfx_bank_t bank;

/**
 * @brief Name the sounds; the last file does not exist on purpose
 *
 * @param none
 * @return none
 */
static void build_manifest(void) {
  sfx_init(&fx);
  sfx_add(&fx, "shot", "assets/sfx/shot.ogg");
  sfx_add(&fx, "hit", "assets/sfx/hit.ogg");
  sfx_add(&fx, "pickup", "assets/sfx/pickup.ogg");
  sfx_add(&fx, "door", "assets/sfx/door.ogg");
  sfx_add(&fx, "ghost", "assets/sfx/ghost.ogg");
}

/**
 * @brief Open the audio device, then decode and upload every file
 *
 * @param none
 * @return none
 */
static void load_sounds(void) {
  InitAudioDevice();
  build_manifest();
  bank_decode(&bank, &fx, &ld);
  bank_upload(&bank, &ld);
}

/**
 * @brief Label for a status
 *
 * @param s status
 * @return label
 */
static const char *status_label(sfx_status_t s) {
  if (s == SFX_LOADED)
    return "loaded";
  return s == SFX_FAILED ? "failed" : "unloaded";
}

/**
 * @brief Draw one slot row
 *
 * @param i slot index
 * @return none
 */
static void draw_row(int i) {
  int y = 100 + i * 34;
  sfx_status_t s = loader_status(&ld, i);
  DrawText(fx.slots[i].name, 40, y, 20, DARKGRAY);
  DrawText(status_label(s), 200, y, 20, s == SFX_LOADED ? DARKGREEN : MAROON);
  DrawText(TextFormat("%.2f s", bank_seconds(&bank, i)), 360, y, 20, GRAY);
}

/**
 * @brief Release the sounds and the audio device
 *
 * @param none
 * @return none
 */
static void close_sounds(void) {
  bank_unload(&bank);
  CloseAudioDevice();
}

/**
 * @brief Draw the counts and the verdict
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  int good = loader_loaded_count(&ld), bad = loader_failed_count(&ld);
  const char *verdict = loader_ready(&ld) ? "ready" : "not ready";
  DrawText(TextFormat("loaded %d  failed %d", good, bad), 40, 300, 20,
           DARKGRAY);
  DrawText(verdict, 40, 330, 20, MAROON);
}

/**
 * @brief Draw every slot and the verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < fx.count; ++i)
    draw_row(i);
  draw_status();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAD");
  load_sounds();
  loop();
  close_sounds();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xAD-sound-loading
make run
```

Four slots are `loaded` with lengths of 0.18, 0.12, 0.22 and 0.45 seconds. `ghost` is `failed` with 0.00 seconds. The summary says `loaded 4  failed 1` and `not ready`. raylib also prints a warning about the missing file in the terminal.

## Line by line

### `sfx_bank_t`

The bank is the shelf where the sounds lie: an array of `Wave`, an array of `Sound` and a count. Slot 2 of the manifest is wave 2 and sound 2 of the bank, so one number is enough to find everything.

### `bank_decode`

```c
void bank_decode(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l) {
  *b = (sfx_bank_t){.count = m->count};
  loader_init(l, m);
  for (int i = 0; i < m->count; ++i)
    decode_slot(b, m, l, i);
}
```

`(sfx_bank_t){.count = m->count}` sets the count and fills everything else with zeros. A `Wave` of zeros means "nothing here". `loader_init` marks every slot unloaded, and then the files are decoded one by one.

### `decode_slot`

```c
static void decode_slot(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l,
                        int i) {
  b->waves[i] = LoadWave(m->slots[i].path);
  if (IsWaveValid(b->waves[i]))
    loader_mark_loaded(l, i);
  else
    loader_mark_failed(l, i);
}
```

`LoadWave` gives back an empty wave when it fails. `IsWaveValid` checks that there are samples, a sample rate and a channel count. The answer is written into the loader. The function does not stop the program and does not skip the slot silently.

### `upload_slot`

```c
static void upload_slot(sfx_bank_t *b, sfx_loader_t *l, int i) {
  if (loader_status(l, i) != SFX_LOADED)
    return;
  b->sounds[i] = LoadSoundFromWave(b->waves[i]);
  if (!IsSoundValid(b->sounds[i]))
    loader_mark_failed(l, i);
}
```

Slots that failed are left alone. The others go to the audio system. If the computer has no audio device, the sound is not valid, and the slot becomes `failed`, even though its file was fine.

### `loader_ready`

```c
bool loader_ready(const sfx_loader_t *l) {
  return l->count > 0 && loader_loaded_count(l) == l->count;
}
```

All slots must be loaded. `l->count > 0` is there because "all of zero slots" would be true otherwise, and a game with an empty manifest is not ready but forgotten.

### `valid_index`

```c
static bool valid_index(const sfx_loader_t *l, int index) {
  return index >= 0 && index < l->count;
}
```

Every function that takes a slot number asks this first. Slot 99 is refused, so it cannot write past the end of the array.

### `bank_seconds`

```c
float bank_seconds(const sfx_bank_t *b, int index) {
  if (index < 0 || index >= b->count || b->waves[index].sampleRate == 0)
    return 0.0f;
  return (float)b->waves[index].frameCount / (float)b->waves[index].sampleRate;
}
```

A wave knows its number of frames and its sample rate. 3969 / 22050 = 0.18 seconds. For `ghost` the rate is 0, and the check avoids a division by zero.

### `bank_unload`

```c
void bank_unload(sfx_bank_t *b) {
  for (int i = 0; i < b->count; ++i) {
    if (IsSoundValid(b->sounds[i]))
      UnloadSound(b->sounds[i]);
    UnloadWave(b->waves[i]);
  }
  *b = (sfx_bank_t){0};
}
```

Memory that was asked for must be given back. `UnloadSound` runs only for valid sounds. `UnloadWave` of an empty wave does nothing. At the end the bank is all zeros, so unloading twice is harmless.

### The demo

```c
static void load_sounds(void) {
  InitAudioDevice();
  build_manifest();
  bank_decode(&bank, &fx, &ld);
  bank_upload(&bank, &ld);
}
```

The order matters: open the device, name the files, decode, upload. At the end of the program `close_sounds` goes backwards: first the sounds, then the device.

## Under the hood

- **Memory.** Decoded, `door.ogg` has 9923 samples. raylib stores each as a 16-bit number, which is 2 bytes, so that is 19846 bytes. The packed file has 4664.
- **Short sounds and music.** Decoding a whole file is right for a shot. A song of three minutes would need tens of megabytes, so music is *streamed*: decoded a small piece at a time. raylib has `LoadMusicStream` for that.
- **Why not stop at the first failure?** The author wants the full list of broken files at once, not one per attempt.
- **Loading takes time.** A game with hundreds of sounds shows a loading bar: loaded plus failed, divided by the count.

## Testing

`make test` runs `tests/loader_test.c`. No audio device is opened:

- after `loader_init` every slot is unloaded
- loaded and failed marks are counted separately
- one loaded slot of two is not ready, two are
- slot 99 changes nothing and reads as failed
- the two real files are decoded, and `shot.ogg` has exactly 3969 samples
- with a missing third file, two slots are loaded and the third is failed

## Common mistakes

- **No failure state.** Missing files look unloaded forever.
- **One global error.** You lose which slot failed.
- **Out-of-range writes.** A bad index corrupts memory.
- **Ready with zero slots.** An empty set is not loaded.
- **Mixing load and playback.** The module grows.
- **No summary.** The UI cannot show progress.
- **Retrying silently.** Failures disappear.
- **No tests.** State transitions break.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows four green rows and one red row.
3. Remove the `ghost` line from `build_manifest` and run again: the verdict becomes `ready`. Put it back.
4. Run `cp Makefile assets/sfx/hit.ogg` and start the demo. `hit` is now `failed`. Restore the file from Lesson `0xAC`, which has the same one.

## Exercises

1. How many samples does a sound of 0.5 seconds have at 22050 samples per second?
2. Show the names of all failed files on screen.
3. Draw a progress bar from the two counts.
4. Add a flag for optional sounds, and let `loader_ready` ignore them.
5. Load one sound per game frame, so the window stays responsive.

## Answers

1. 0.5 x 22050 = 11025.
2. Loop over the slots and draw `fx.slots[i].path` where `loader_status` is `SFX_FAILED`.
3. Width = full width x (loaded + failed) / count.
4. Keep the flag in the slot. Count the required slots and the loaded required slots, and compare those two numbers.
5. Keep a variable `next`. In `update`, decode slot `next` and add 1 until it reaches the count.

## What you learned

- Decoding turns a packed file into samples.
- Decoding needs no audio device, playing does.
- Every slot has its own status, and "failed" is not "unloaded".
- One missing file must not disturb the others.
- "Ready" means everything loaded, and an empty list is not ready.
- What you load, you unload.

## Next

[Lesson 0xAE - Sound Playback](chapter-0xAE-sound-playback.md): play the loaded sounds by name.
