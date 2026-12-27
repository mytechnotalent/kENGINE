# Lesson 0x39 - Hot Reload

> **Before you start:** [Lesson 0x38 - Animation System](chapter-0x38-animation-system.md)
>
> **Goal:** change a file while the program runs and see the result immediately. A tested watcher detects modification-time changes; the game reloads its settings live.
>
> **Files:** [`lessons/0x39-hot-reload/`](../lessons/0x39-hot-reload/)

Controls: edit `hot.cfg` and save, `R` forces a reload, `Esc` exits.

By the end you will be able to explain what hot reload is, the levels it works at (data, assets, shaders, code), why a modification-time baseline matters, why the comparison is not-equal rather than greater-than, and the safety rule for replacing live resources.

## What you need

- Lesson `0x38` finished
- `clang-format` for the format check

## What hot reload is

Hot reload means changing something while the program runs and seeing the effect without restarting. It is an iteration-speed tool: tweak a color, save, look; adjust a shader, save, look.

Four levels, increasing in difficulty:

| Level | What changes | How |
| --- | --- | --- |
| Settings | numbers, colors | re-read a config file |
| Assets | textures, sounds, maps, palettes | reload the file, swap the resource |
| Shaders | GLSL | recompile and rebind uniforms |
| Code | C functions | rebuild a shared library and swap pointers |

This lesson does the first completely and discusses the rest.

## Detecting a change

Two approaches:

- **Polling:** ask the file system for the file's modification time every frame and compare. Portable, simple, one cheap call - and it can miss changes within the timestamp granularity.
- **Events:** subscribe to OS notifications (FSEvents on macOS, inotify on Linux, ReadDirectoryChangesW on Windows, kqueue descriptors). Efficient and instant, but platform-specific and fiddly.

raylib gives us `GetFileModTime(path)` - a timestamp, counted in seconds since 1970, or 0 when the file does not exist - so polling is a few lines and works everywhere. That is the choice here.

## The watcher

```c
typedef struct {
  long last;  // Last modification time.
  bool valid; // Whether a baseline was recorded.
} watcher_t;

bool watch_update(watcher_t *w, long mod_time) {
  if (mod_time <= 0)
    return false;
  bool changed = w->valid && mod_time != w->last;
  w->valid = true, w->last = mod_time;
  return changed;
}
```

Three decisions in six lines:

- **The first time is a baseline, not a change.** The caller loads the initial file itself; the watcher only reports *later* differences. Returning true on the first call would double-load.
- **Compare with `!=`, not `>`.** Modification times can move backwards - you copy an older version over the file, or unpack an archive. Any difference means the content may have changed.
- **A time of 0 or less means unavailable** (missing file, error) and is ignored, keeping the old baseline. The file may be briefly absent while an editor saves atomically (write a temp file, rename over the original).

## Reading and applying

```c
char *text = LoadFileText(HOT_PATH);
if (text == NULL)
  return;
reloads += settings_parse(&settings, text);
UnloadFileText(text);
```

raylib loads the whole file as text. The parse:

```c
settings_t n = {.color.a = 255};
if (!scan(&n, text)) // sscanf must return 5
  return false;
n.speed = limit(n.speed, SPEED_MIN, SPEED_MAX);
n.size = limit(n.size, SIZE_MIN, SIZE_MAX), *s = n;
return true;
```

`sscanf` returns how many values it managed to read. The file has five: speed, size, red, green and blue. Anything less means the file is broken or only half written, so nothing is applied. Alpha starts at 255, because the file has no alpha and `Color` needs one.

**Apply safely:** the numbers go into `n`, a fresh struct, and reach the live settings in one step at the very end. Never free the old resource before the new one exists. A reload that fails should leave the working version alone.

## Reloading assets

A texture reload is:

```c
Texture2D fresh = LoadTexture(path);
if (fresh.id > 0)
  UnloadTexture(old), old = fresh;
```

Load first, validate, then unload the old. Unloading first risks having nothing if the new file is broken. The texture id changes, so anything caching the old one must be updated - a handle indirection (like `0x21`) solves that.

Shaders use the same pattern plus re-fetching uniform locations, because a recompiled program has new ones.

## Reloading code

The hard version: compile the game into a shared library, load it with `dlopen`, look up functions with `dlsym`, and swap a table of function pointers when the library changes. The host keeps the window and the game state; the library holds the logic.

Why it is hard:

- The game state must live in a struct the host owns, so the new library picks it up.
- Function signatures and struct layouts must match - an ABI contract.
- The old library can be unloaded only when no code from it is on the stack.
- macOS adds codesigning and hardened-runtime concerns for loaded libraries.

Live-coding engines do exactly this. Our watcher is the change-detection half of it.

## The demo

`hot.cfg` holds:

```
speed = 220
size = 24
color = 200 48 48
```

A square bounces around. Every frame the watcher polls the file's modification time; when you save a change, the settings reload: the square changes speed, size and color mid-flight. The HUD counts reloads and shows the last modification time.

## New words

| Word | Meaning |
| --- | --- |
| hot reload | applying changes without restarting |
| watcher | code that detects a file change |
| modification time | the file system's timestamp for a file |
| baseline | the first observed value, not a change |
| polling | checking repeatedly |
| file event | OS notification of a change |
| debounce | ignoring a burst of changes |
| atomic save | write a temp file, rename over the original |
| live coding | hot reloading code itself |
| swap | replace a resource after the new one is ready |

## The code

```
src/
  main.c      <- entry point
  game.c      <- square, settings and polling
  game.h
  watcher.c   <- baseline and change detection
  watcher.h
  settings.c  <- parse and check the settings file
  settings.h
tests/
  watcher_test.c  <- baseline, same, changed, invalid, large times
  settings_test.c <- complete, refused and out-of-range files
hot.cfg       <- editable settings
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
// src/settings.h
#ifndef SETTINGS_H
#define SETTINGS_H

#include "raylib.h"
#include <stdbool.h>

// Allowed speeds in pixels per second.
#define SPEED_MIN 0.0f
#define SPEED_MAX 2000.0f
// Allowed sizes: half the square side in pixels.
#define SIZE_MIN 4.0f
#define SIZE_MAX 200.0f

/**
 * @brief Live settings read from the file
 */
typedef struct {
  float speed; // Pixels per second.
  float size;  // Half the square side.
  Color color; // Fill.
} settings_t;

/**
 * @brief Parse the settings text
 *
 * All five numbers must be there. Speed and size are pulled into their
 * allowed ranges. The settings are unchanged unless the result is true.
 *
 * @param s settings to replace
 * @param text file contents
 * @return true when the text was complete and applied
 */
bool settings_parse(settings_t *s, const char *text);

#endif // SETTINGS_H
```

```c
// src/settings.c
#include "settings.h"
#include <math.h>
#include <stdio.h>

// The file's shape: two decimal numbers and three color parts.
#define FORMAT "speed = %f size = %f color = %hhu %hhu %hhu"

/**
 * @brief Pull a value into a range
 *
 * @param v value, may be NaN
 * @param lo smallest result
 * @param hi largest result
 * @return value inside the range, lo for NaN
 */
static float limit(float v, float lo, float hi) {
  return fminf(fmaxf(v, lo), hi);
}

/**
 * @brief Read the five numbers of a settings file
 *
 * @param s receives the numbers
 * @param text file contents
 * @return true when all five were there
 */
static bool scan(settings_t *s, const char *text) {
  return sscanf(text, FORMAT, &s->speed, &s->size, &s->color.r, &s->color.g,
                &s->color.b) == 5;
}

bool settings_parse(settings_t *s, const char *text) {
  settings_t n = {.color.a = 255};
  if (!scan(&n, text))
    return false;
  n.speed = limit(n.speed, SPEED_MIN, SPEED_MAX);
  n.size = limit(n.size, SIZE_MIN, SIZE_MAX), *s = n;
  return true;
}
```

```c
// src/watcher.h
#ifndef WATCHER_H
#define WATCHER_H

#include <stdbool.h>

/**
 * @brief Last seen modification time of one file
 */
typedef struct {
  long last;  // Last modification time.
  bool valid; // Whether a baseline was recorded.
} watcher_t;

/**
 * @brief Forget the baseline
 *
 * @param w watcher
 * @return none
 */
void watch_init(watcher_t *w);

/**
 * @brief Feed the current modification time
 *
 * The first valid time records a baseline without reporting a change, so
 * the caller decides when to load the initial version.
 *
 * @param w watcher
 * @param mod_time modification time, 0 or less when unavailable
 * @return true when the time differs from the baseline
 */
bool watch_update(watcher_t *w, long mod_time);

#endif // WATCHER_H
```

```c
// src/watcher.c
#include "watcher.h"

void watch_init(watcher_t *w) {
  w->last = 0;
  w->valid = false;
}

bool watch_update(watcher_t *w, long mod_time) {
  if (mod_time <= 0)
    return false;
  bool changed = w->valid && mod_time != w->last;
  w->valid = true, w->last = mod_time;
  return changed;
}
```

```c
// src/game.c
#include "game.h"
#include "settings.h"
#include "watcher.h"
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Settings file, relative to the lesson folder.
#define HOT_PATH "hot.cfg"

// Current settings.
static settings_t settings = {220.0f, 24.0f, {200, 48, 48, 255}};
// Watcher for the settings file.
static watcher_t watch;
// Successful reloads.
static int reloads;
// Square center.
static Vector2 sq = {400, 225};
// Square velocity.
static Vector2 sq_vel = {180, 140};

/**
 * @brief Read the settings file and apply it when it is complete
 *
 * @param none
 * @return none
 */
static void reload(void) {
  char *text = LoadFileText(HOT_PATH);
  if (text == NULL)
    return;
  reloads += settings_parse(&settings, text);
  UnloadFileText(text);
}

/**
 * @brief Reload when the file's modification time changes
 *
 * @param none
 * @return none
 */
static void poll(void) {
  if (watch_update(&watch, GetFileModTime(HOT_PATH)))
    reload();
}

/**
 * @brief Reverse a velocity and pull a coordinate inside
 *
 * @param pos coordinate
 * @param vel velocity on that axis
 * @param min smallest allowed value
 * @param max largest allowed value
 * @return none
 */
static void bounce(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max)
    *vel = -*vel, *pos = Clamp(*pos, min, max);
}

/**
 * @brief Move and bounce the square
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_square(float dt) {
  sq.x += sq_vel.x * settings.speed * dt / 220.0f;
  sq.y += sq_vel.y * settings.speed * dt / 220.0f;
  bounce(&sq.x, &sq_vel.x, settings.size, SCREEN_W - settings.size);
  bounce(&sq.y, &sq_vel.y, settings.size, SCREEN_H - settings.size);
}

/**
 * @brief Move the square and poll the file
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_square(GetFrameTime());
  poll();
  if (IsKeyPressed(KEY_R))
    reload();
}

/**
 * @brief Draw the moving square
 *
 * @param none
 * @return none
 */
static void draw_square(void) {
  DrawRectangle((int)(sq.x - settings.size), (int)(sq.y - settings.size),
                (int)(settings.size * 2), (int)(settings.size * 2),
                settings.color);
}

/**
 * @brief Draw the reload count and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("reloads %d   mtime %ld", reloads, watch.last), 10, 10,
           16, DARKGRAY);
  DrawText("edit hot.cfg while it runs   R: reload now   Esc: quit", 10, 30, 16,
           GRAY);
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
  draw_square();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

/**
 * @brief Open the window and start watching files
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x39: Hot Reload");
  watch_init(&watch);
  reload();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x39-hot-reload
make run
```

Change a value in `hot.cfg`, save, and watch the square react. Try `speed = 800` or a new color.

## Line by line

### `watcher_t`

One stored time and a validity flag. The time is a `long`, the type `GetFileModTime` returns: an `int` runs out of seconds in January 2038. The flag says whether a baseline was recorded yet.

### `watch_init`

Forget everything: the next valid time becomes the baseline.

### `watch_update`

```c
if (mod_time <= 0)
  return false;
bool changed = w->valid && mod_time != w->last;
w->valid = true, w->last = mod_time;
return changed;
```

Times of 0 or less are ignored. Suppose the file has time 100, disappears for one frame while the editor saves, and comes back with time 105. The watcher is fed 100, 0, 105 and reports exactly one change, at 105. If 0 counted as a time, it would report two, and the first reload would find no file.

A change is reported only when a baseline exists and the time differs. The baseline updates either way, so each change is reported once.

### `settings_t` and `settings_parse`

The live settings struct and its parser. A space in the `sscanf` pattern matches any amount of blank space, line breaks included. Counting to 5 is the whole safety check: `size = 40` alone matches nothing and returns 0, so the old settings stay.

`limit` pulls a number into a range. Size stops at 200, because the window is 450 pixels tall and a square with half-side 400 would have nowhere to go: it would sit pinned against the edges. `limit(400, 4, 200)` gives 200. The odd value `nan`, which `sscanf` accepts as a number, becomes the lower end.

### `reload`

Load, parse, count, unload. `settings_parse` returns `true` or `false`, and C counts those as 1 and 0, so only a complete file adds to `reloads`. A missing file returns without touching the settings - the safe failure.

### `poll`

One call to `GetFileModTime` per frame, fed to the watcher; reload on a change. Cheap enough to run every frame, and easy to throttle.

### `bounce` and `update_square`

The clamp-and-flip pattern, with speed and size coming from the live settings. Change `size` in the file and the square resizes and re-bounces against the new limits.

### `update`

Move, poll, and allow a manual reload with `R` - useful when the timestamp granularity misses a quick edit.

### `game_run`

Init the watcher, load once, then loop. The initial load is the caller's job, which is why the watcher's first observation is only a baseline.

## Under the hood

- **Timestamp granularity.** Modification times are often whole seconds. Two saves within one second may look identical, so a change can be missed; a manual reload key covers it, and size or content hashing is the robust alternative.
- **Atomic saves.** Editors often write a temporary file and rename it over the target. The original briefly disappears and the new file may have a new inode - which is why a missing file must not clear the baseline.
- **Debouncing.** Saves can produce several events in a row (or a partial file mid-write). Waiting a fraction of a second after the first change, then reloading once, avoids reading a half-written file.
- **Reading a file being written.** Even with a change detected, the content may be incomplete. Parsing defensively (keep old values on failure) is the guard.
- **Event-based watchers.** `kqueue` with `EVFILT_VNODE` on macOS, `inotify` on Linux, `ReadDirectoryChangesW` on Windows, or the higher-level FSEvents. They report instantly without polling, at the cost of platform code.
- **Reloading textures.** Load the new, validate, then unload the old. Ids change, so caches must be invalidated or indirection used.
- **Reloading shaders.** Recompile, re-query every uniform location, rebind. A failed compile should keep the old shader.
- **Reloading code.** A shared library plus a state struct plus a function table. The ABI is the contract; unloading is only safe when nothing from it is running.
- **State and determinism.** A reload mid-run changes behavior; replays and saves must agree on when reloads happened, or record the settings with the save.
- **Polling cost.** One `stat` per frame is negligible; dozens of watched files still are. Throttling to a few times per second is common.

## Testing

`make test` runs `tests/watcher_test.c` against the real `watcher.c`:

- the first valid time is a baseline, not a change
- the same time is not a change
- any different time is a change, newer or older
- a time of 0 or less is ignored and keeps the baseline, so a file that vanishes and returns unchanged is no change
- times too large for an `int` are kept whole

It also runs `tests/settings_test.c` against the real `settings.c`:

- a complete file replaces all settings
- empty, partial and half-written files change nothing
- values outside the allowed ranges are pulled inside

Three of these matter most. The baseline test prevents double-loading, the older-time test catches a `>` comparison, and the half-written test protects a running game from an editor caught in the middle of saving.

## Common mistakes

- **Reporting the first time as a change.** The file loads twice.
- **Using `>` instead of `!=`.** Older timestamps go unnoticed.
- **Clearing the baseline on a missing file.** Atomic saves briefly remove the file.
- **Unloading the old resource before loading the new.** A broken file leaves nothing.
- **Reloading every frame.** The watcher updates its baseline, but a failed parse that does not update state can loop.
- **Ignoring timestamp granularity.** Quick saves are missed.
- **Parsing a half-written file.** Keep old values when parsing fails.
- **Assuming reloaded texture ids stay the same.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- Change `speed` in `hot.cfg` and save: the square speeds up at once, and `reloads` goes up by one.
- Delete the `color` line and save: nothing changes and the counter stays. Put it back.
- Set `size = 400` and save: the square grows only to 200 and still moves.
- Rename `hot.cfg` for a moment and rename it back: the game keeps running with the old values.

## Exercises

1. Debounce reloads by waiting 0.2 seconds after a change.
2. Watch several files and reload each independently.
3. Reload a texture from disk and swap it safely.
4. Reload the CRT shader from `0x2D` when its GLSL file changes.
5. Compare modification time with file size as a change signal.
6. Implement an event-based watcher with `kqueue` on macOS.
7. Reload the palette from `0x23` live.
8. Add a "last error" line when a reload fails to parse.

## Answers

1. On a change, store `GetTime() + 0.2` instead of reloading, and move that moment later when another change arrives. Reload once the time has passed. Five quick saves then cause one reload.
2. Make an array with a path, a `watcher_t` and a function to call for each file. Loop over it once per frame. One broken file must not stop the others.
3. Load the new texture first and check that its `id` is above 0. Only then unload the old one and store the new one. If the file is broken, the old picture stays on the screen.
4. Load with `LoadShader(NULL, path)` and check `IsShaderValid`. After a swap ask for every uniform location again: they are numbers that belong to one compiled program.
5. The size catches a second save within the same second, when the time does not change. It misses edits of the same length, such as 220 to 230. Using both, or a hash of the content, closes that gap.
6. Open the file, register it with `EVFILT_VNODE` and the flags `NOTE_WRITE`, `NOTE_DELETE` and `NOTE_RENAME`, and call `kevent` with a timeout of 0 each frame. Many editors replace the file on saving, so after a delete or rename open it again.
7. Watch the `.gpl` file and call `palette_load` on a change. It already keeps the old palette when the new file is bad, so nothing else is needed.
8. Let `settings_parse` tell how many values it found and keep a text such as `expected 5 values, found 3`. Draw it in red and clear it on the next good reload. Otherwise the player sees that nothing happened, but not why.

## What you learned

- Hot reload applies changes without restarting, at the settings, asset, shader or code level.
- Polling modification times is portable and simple; OS events are efficient but platform-specific.
- A watcher's first observation is a baseline, and any difference - not only a newer time - signals a change.
- Missing files and half-written saves must not destroy the current state.
- Safe swapping means loading and validating the new resource before releasing the old.
- Code hot reload is a shared library plus a state contract plus a function table.

## Next

[Lesson 0x3A - Unit Testing](chapter-0x3A-unit-testing.md): a tiny test framework that counts checks, names failures and tests itself.
