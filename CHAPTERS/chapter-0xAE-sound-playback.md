# Lesson 0xAE - Sound Playback

> **Before you start:** [Lesson 0xAD - Sound Loading](chapter-0xAD-sound-loading.md)
>
> **Goal:** play sounds by name. A request is accepted only if the slot exists and its file was loaded, and accepted requests are really heard.
>
> **Files:** [`lessons/0xAE-sound-playback/`](../lessons/0xAE-sound-playback/)

Controls: `1` shot, `2` hit, `3` pickup, `4` door, `5` ghost (refused), `Esc` quits.

By the end you will be able to explain why the game asks for a sound by name, what the gate in front of the loudspeaker checks, and how sound code can be tested in silence.

## What you need

- Lesson `0xAD` (sound loading) finished
- A loudspeaker or headphones
- `clang-format` for the format check

## Asking at the counter

In a library you ask for a book by its title. You do not walk into the storeroom. The person at the counter knows the shelf, and tells you when the book is not there.

The game asks the **player** for "shot". The player looks up the slot, checks the status, and says yes or no. On "yes" the **bank** from the last lesson plays the sound.

## Two parts, one of them silent

| Part | Knows | Needs a loudspeaker |
| --- | --- | --- |
| `player` | names, status, how often each sound was accepted | no |
| `bank` | samples and the audio system | yes |

Why not one function that does both? Because a test cannot listen. The decision "may this sound play" is ordinary logic, and a test can check it by looking at the counts. Only the last small step, `PlaySound`, needs ears.

The slot `ghost` has no file. Press `5`: the request is refused, the count stays at 0, and the game goes on. A missing sound is a pity, not a crash.

## New words

| Word | Meaning |
| --- | --- |
| playback | playing a sound |
| request | an ask to play a sound |
| gate | allow only when conditions are met |
| slot | one named sound |
| loaded | ready in memory |
| count | how many times a sound played |
| decouple | keep code from depending on file details |
| refuse | answer a request with no, and change nothing |
| alias | a second handle that plays the same samples |

## The code

```text
src/
  main.c     <- entry point
  game.h     <- window size and game_run
  bank.h     <- Real sound data for every manifest slot
  bank.c     <- Real sound data for every manifest slot
  loader.h   <- Header for sound loading state
  loader.c   <- Sound loading state
  player.h   <- Header for sound playback requests
  player.c   <- Play requests gated by load state
  soundfx.h  <- A manifest of named sound files
  soundfx.c  <- Manifest of sound files
  game.c     <- the demo window
assets/sfx/door.ogg
assets/sfx/hit.ogg
assets/sfx/pickup.ogg
assets/sfx/shot.ogg
tests/player_test.c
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
#include "bank.h"
#include "game.h"
#include "loader.h"
#include "player.h"
#include "raylib.h"
#include "soundfx.h"

// Title shown at the top of the window.
#define TITLE "Sound Playback"
// Key help shown at the bottom.
#define KEYS "1 shot  2 hit  3 pickup  4 door  5 ghost  Esc quit"

// Manifest, load state, sound data and player.
static sfx_manifest_t fx;
static sfx_loader_t ld;
static sfx_bank_t bank;
static sfx_player_t pl;
// Result of the last request.
static const char *last = "press a number";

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
 * @brief Open the audio device and load every sound
 *
 * @param none
 * @return none
 */
static void load_sounds(void) {
  InitAudioDevice();
  build_manifest();
  bank_decode(&bank, &fx, &ld);
  bank_upload(&bank, &ld);
  player_init(&pl, &fx);
}

/**
 * @brief Ask for a sound by name and play it when the gate agrees
 *
 * @param name slot name
 * @return none
 */
static void request(const char *name) {
  bool ok = player_play(&pl, &fx, &ld, name);
  last = ok ? "accepted" : "refused: not loaded";
  if (ok)
    bank_play(&bank, sfx_find(&fx, name));
}

/**
 * @brief Read the number keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  for (int i = 0; i < fx.count; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      request(fx.slots[i].name);
}

/**
 * @brief Draw one slot row
 *
 * @param i slot index
 * @return none
 */
static void draw_row(int i) {
  int y = 100 + i * 34;
  DrawText(TextFormat("%d  %s", i + 1, fx.slots[i].name), 40, y, 20, DARKGRAY);
  DrawText(TextFormat("plays: %d", player_plays(&pl, i)), 260, y, 20, MAROON);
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
 * @brief Draw every slot, the total and the last answer
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < fx.count; ++i)
    draw_row(i);
  DrawText(TextFormat("total: %d", player_total(&pl)), 40, 300, 20, DARKGRAY);
  DrawText(last, 40, 340, 20, DARKBLUE);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAE");
  load_sounds();
  loop();
  close_sounds();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xAE-sound-playback
make run
```

Press `1` to `4`. You hear a bang, a low hit, a rising beep and a dull door, and the counts go up. Press `5`: silence, and the text says `refused: not loaded`.

## Line by line

### `can_play`

```c
static bool can_play(const sfx_player_t *p, const sfx_loader_t *l, int i) {
  if (i < 0 || i >= p->count)
    return false;
  return loader_status(l, i) == SFX_LOADED;
}
```

`sfx_find` returns -1 for an unknown name, so the first check covers unknown names too. Then only the status counts: loaded, or not.

### `player_play`

```c
bool player_play(sfx_player_t *p, const sfx_manifest_t *m,
                 const sfx_loader_t *l, const char *name) {
  int i = sfx_find(m, name);
  if (!can_play(p, l, i))
    return false;
  p->plays[i]++;
  return true;
}
```

Look up, check, count, answer. If the check fails, nothing is counted. The return value tells the caller what happened, and ignoring it would hide a missing sound.

### `bank_play`

```c
bool bank_play(const sfx_bank_t *b, int index) {
  if (index < 0 || index >= b->count || !IsSoundValid(b->sounds[index]))
    return false;
  PlaySound(b->sounds[index]);
  return true;
}
```

`IsSoundValid` is a second lock on the door: even if the caller made a mistake with the number, an empty sound is never handed to the audio system. `PlaySound` starts the sound and returns at once. The sound goes on by itself while the game draws the next frames.

### `request`

```c
static void request(const char *name) {
  bool ok = player_play(&pl, &fx, &ld, name);
  last = ok ? "accepted" : "refused: not loaded";
  if (ok)
    bank_play(&bank, sfx_find(&fx, name));
}
```

This is the only place in the demo where the two parts meet. First the player decides, then the bank plays. A real game has exactly one such function, and everything else calls it with a name.

### `update`

```c
static void update(void) {
  for (int i = 0; i < fx.count; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      request(fx.slots[i].name);
}
```

`KEY_ONE + i` works because the number keys have neighbouring codes: 49 for `1`, 50 for `2` and so on.

## Under the hood

- **The same sound twice.** `PlaySound` on a sound that is still playing starts it again from the beginning. For a slow pistol that is fine. For a machine gun you want the shots to overlap. raylib offers `LoadSoundAlias`: a second handle on the same samples. With four aliases, four shots can be heard at once.
- **A separate thread.** The audio system runs beside your game and asks for new samples many times per second. That is why a slow frame makes the picture stutter but not the sound.
- **Volume.** `SetSoundVolume` changes one sound, `SetMasterVolume` all of them.
- **Names or numbers?** Comparing a few short names costs nearly nothing. If a game played thousands of sounds per second, it would look up the number once and keep it.

## Testing

`make test` runs `tests/player_test.c` in silence:

- a loaded slot is accepted and counted
- a slot that is not loaded is refused and not counted
- an unknown name is refused
- the total counts accepted requests only
- after the real files were decoded, `hit` is accepted

What no test can check is whether you *hear* anything. That is your part of the checkpoint.

## Common mistakes

- **Playing by path.** Call sites become fragile.
- **No load check.** Missing audio crashes or stutters.
- **Ignoring return value.** Failures disappear.
- **Global player state.** Hard to test.
- **No counts.** Behavior is invisible.
- **Mixing playback and loading.** Modules tangle.
- **Magic names everywhere.** Use manifest slots.
- **No tests.** Gates break silently.

## Checkpoint

1. `make test` ends without an error.
2. In the demo, keys `1` to `4` make four different sounds.
3. Key `5` makes none, and the total does not change.
4. Press `4` twice quickly. The door starts again and does not overlap with itself.

## Exercises

1. Count the refused requests and show the number.
2. Add a mute key.
3. Allow each sound only once every 0.1 seconds.
4. Use aliases so shots can overlap.
5. Play the shot at a slightly different pitch each time.

## Answers

1. Add `int refused;` to the player and raise it before `return false`.
2. On `M`, call `SetMasterVolume(muted ? 0.0f : 1.0f)` and flip `muted`.
3. Store the time of the last play per slot. Refuse when `GetTime()` is less than 0.1 later.
4. Keep an array of four aliases made with `LoadSoundAlias` and play them in turn. Release them with `UnloadSoundAlias` before the original sound.
5. `SetSoundPitch(sound, 0.95f + GetRandomValue(0, 10) / 100.0f)` before `PlaySound`.

## What you learned

- The game asks by name, the manifest knows the file.
- The gate accepts only loaded sounds and answers yes or no.
- The decision is separate from the loudspeaker, so a test can check it.
- A missing sound is refused, the game goes on.
- A sound that is played again starts over, unless you use aliases.

## Next

[Lesson 0xAF - Sound and Metadata Milestone](chapter-0xAF-sound-metadata-milestone.md): put the map label and the sounds behind one owner.
