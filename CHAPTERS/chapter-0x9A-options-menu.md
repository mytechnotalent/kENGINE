# Lesson 0x9A - Options Menu

> **Before you start:** [Lesson 0x99 - Pause Menu](chapter-0x99-pause-menu.md)
>
> **Goal:** let the player change the game. One struct holds volume, mouse sensitivity, difficulty and fullscreen; setters keep every value in its range; and each setting really does something you can hear or see.
>
> **Files:** [`lessons/0x9A-options-menu/`](../lessons/0x9A-options-menu/)

Controls: `V`/`B` volume up/down, `N`/`M` sensitivity up/down, `D` difficulty, `F` fullscreen, move the mouse to try the sensitivity, `Esc` quit.

By the end you will be able to explain why settings live in one struct, what a clamped setter protects, when a value should stop at the end and when it should wrap around, and why a menu that only shows numbers is not finished.

## What you need

- Lesson `0x99` (pause menu) finished
- Lesson `0x09` (audio basics), because the volume is made audible with a generated tone
- `clang-format` for the format check

## One struct for all settings

```c
typedef struct {
  float volume;      // Master volume.
  float sensitivity; // Mouse sensitivity.
  int difficulty;    // Difficulty level.
  bool fullscreen;   // Fullscreen flag.
} options_t;
```

Think of the fuse box in a house: one place, every switch labeled. Without it the volume would be a global in the audio code, the sensitivity a constant in the camera, and saving the settings would mean searching the whole program.

| Setting | Range | At the start | Step |
| --- | --- | --- | --- |
| volume | 0.0 (silent) to 1.0 (full) | 1.0 | 0.1 |
| sensitivity | 0.0 to 2.0 | 1.0 | 0.1 |
| difficulty | 0 easy, 1 normal, 2 hard | 1 | next level |
| fullscreen | off or on | off | switch |

## Setters that clamp

```c
void options_set_volume(options_t *o, float v) {
  o->volume = clampf(v, VOL_MIN, VOL_MAX);
}
```

The volume is 1.0 and the player presses `V` again. The menu asks for 1.1, `clampf` sees that 1.1 is above 1.0 and answers 1.0. The menu does not have to know the limits. It asks, and reads back what it got.

A **setter** is a function that changes one value. As long as everybody uses it, a volume of 7 cannot exist anywhere in the game.

## Stop at the end, or go around?

Volume stops at both ends: louder than full makes no sense, and jumping from full to silent would be a nasty surprise. The difficulty has only one key. If it stopped at hard, there would be no way back to easy. So it goes around:

```c
void options_next_difficulty(options_t *o) {
  o->difficulty = o->difficulty >= DIFF_MAX ? DIFF_MIN : o->difficulty + 1;
}
```

Normal, hard, easy, normal: three presses and you are where you began. Rule of thumb: two keys, stop at the ends; one key, wrap around.

## A setting must do something

A menu can look finished while nothing behind it works. Here every line is connected:

- **Volume** goes to `SetMasterVolume`, and each press plays a short tone at the new volume.
- **Sensitivity** scales the mouse. The blue dot in the box moves `mouse travel * sensitivity`: with 2.0 a mouse movement of 30 pixels moves it 60, with 0.0 it does not move at all.
- **Difficulty** shows its name. `0x9E` hands it to `gamestate_init`.
- **Fullscreen** calls `ToggleFullscreen`, and the window changes.

## New words

| Word | Meaning |
| --- | --- |
| options | settings the player may change |
| setter | a function that changes one value and checks it |
| getter | a function that returns one value |
| clamp | force a value into a range |
| wrap around | after the last value comes the first |
| sensitivity | how far the view moves for a given mouse movement |
| master volume | one volume for all sounds together |

## The code

```
src/
  main.c      <- entry point
  game.c      <- menu, test tone, mouse box
  game.h
  options.c   <- the settings and their limits
  options.h
tests/
  options_test.c <- start values, limits, wrapping, switching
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
// src/options.h
#ifndef OPTIONS_H
#define OPTIONS_H

#include <stdbool.h>

/**
 * @brief Game options
 */
typedef struct {
  float volume;      // Master volume.
  float sensitivity; // Mouse sensitivity.
  int difficulty;    // Difficulty level.
  bool fullscreen;   // Fullscreen flag.
} options_t;

/**
 * @brief Start with default options
 *
 * @param o options
 * @return none
 */
void options_init(options_t *o);

/**
 * @brief Set the master volume, clamped to 0..1
 *
 * @param o options
 * @param v volume
 * @return none
 */
void options_set_volume(options_t *o, float v);

/**
 * @brief Set the sensitivity, clamped to 0..2
 *
 * @param o options
 * @param v sensitivity
 * @return none
 */
void options_set_sensitivity(options_t *o, float v);

/**
 * @brief Set the difficulty, clamped to the valid range
 *
 * @param o options
 * @param v difficulty
 * @return none
 */
void options_set_difficulty(options_t *o, int v);

/**
 * @brief Pick the next difficulty, going from the last back to the first
 *
 * @param o options
 * @return none
 */
void options_next_difficulty(options_t *o);

/**
 * @brief Toggle fullscreen
 *
 * @param o options
 * @return none
 */
void options_toggle_fullscreen(options_t *o);

/**
 * @brief Master volume
 *
 * @param o options
 * @return volume
 */
float options_volume(const options_t *o);

/**
 * @brief Mouse sensitivity
 *
 * @param o options
 * @return sensitivity
 */
float options_sensitivity(const options_t *o);

/**
 * @brief Difficulty level
 *
 * @param o options
 * @return difficulty
 */
int options_difficulty(const options_t *o);

/**
 * @brief Fullscreen flag
 *
 * @param o options
 * @return true when fullscreen
 */
bool options_fullscreen(const options_t *o);

#endif // OPTIONS_H
```

```c
// src/options.c
#include "options.h"

// Limits for the options.
#define VOL_MIN 0.0f
#define VOL_MAX 1.0f
#define SEN_MIN 0.0f
#define SEN_MAX 2.0f
#define DIFF_MIN 0
#define DIFF_MAX 2

/**
 * @brief Clamp a float to a range
 *
 * @param v value
 * @param lo low
 * @param hi high
 * @return clamped value
 */
static float clampf(float v, float lo, float hi) {
  if (v < lo)
    return lo;
  if (v > hi)
    return hi;
  return v;
}

/**
 * @brief Clamp an int to a range
 *
 * @param v value
 * @param lo low
 * @param hi high
 * @return clamped value
 */
static int clampi(int v, int lo, int hi) {
  if (v < lo)
    return lo;
  if (v > hi)
    return hi;
  return v;
}

void options_init(options_t *o) {
  o->volume = 1.0f;
  o->sensitivity = 1.0f;
  o->difficulty = 1;
  o->fullscreen = false;
}

void options_set_volume(options_t *o, float v) {
  o->volume = clampf(v, VOL_MIN, VOL_MAX);
}

void options_set_sensitivity(options_t *o, float v) {
  o->sensitivity = clampf(v, SEN_MIN, SEN_MAX);
}

void options_set_difficulty(options_t *o, int v) {
  o->difficulty = clampi(v, DIFF_MIN, DIFF_MAX);
}

void options_next_difficulty(options_t *o) {
  o->difficulty = o->difficulty >= DIFF_MAX ? DIFF_MIN : o->difficulty + 1;
}

void options_toggle_fullscreen(options_t *o) { o->fullscreen = !o->fullscreen; }

float options_volume(const options_t *o) { return o->volume; }

float options_sensitivity(const options_t *o) { return o->sensitivity; }

int options_difficulty(const options_t *o) { return o->difficulty; }

bool options_fullscreen(const options_t *o) { return o->fullscreen; }
```

```c
// src/game.c
#include "game.h"
#include "options.h"
#include "raylib.h"
#include "raymath.h"

// Test tone: samples per second, length in samples and pitch in hertz.
#define RATE 22050
#define TONE_LEN 5512
#define PITCH 440.0f

// The options.
static options_t o;
// The dot that shows the sensitivity.
static Vector2 dot = {600, 225};
// A short tone that shows the volume.
static Sound tone;

/**
 * @brief One sample of the tone, fading out so it does not click
 *
 * @param i sample index
 * @return 16-bit sample
 */
static short tone_sample(int i) {
  float fade = 1.0f - (float)i / TONE_LEN;
  return (short)(9000.0f * fade * sinf(2.0f * PI * PITCH * i / RATE));
}

/**
 * @brief Build the test tone
 *
 * @param none
 * @return none
 */
static void load_tone(void) {
  static short pcm[TONE_LEN];
  for (int i = 0; i < TONE_LEN; ++i)
    pcm[i] = tone_sample(i);
  tone = LoadSoundFromWave((Wave){TONE_LEN, RATE, 16, 1, pcm});
}

/**
 * @brief Change the volume, apply it and play the tone
 *
 * @param step change, -0.1 or 0.1
 * @return none
 */
static void change_volume(float step) {
  options_set_volume(&o, options_volume(&o) + step);
  SetMasterVolume(options_volume(&o));
  PlaySound(tone);
}

/**
 * @brief Read the volume keys
 *
 * @param none
 * @return none
 */
static void read_volume(void) {
  if (IsKeyPressed(KEY_V))
    change_volume(0.1f);
  if (IsKeyPressed(KEY_B))
    change_volume(-0.1f);
}

/**
 * @brief Read the sensitivity keys
 *
 * @param none
 * @return none
 */
static void read_sensitivity(void) {
  if (IsKeyPressed(KEY_N))
    options_set_sensitivity(&o, options_sensitivity(&o) + 0.1f);
  if (IsKeyPressed(KEY_M))
    options_set_sensitivity(&o, options_sensitivity(&o) - 0.1f);
}

/**
 * @brief Read the difficulty and fullscreen keys
 *
 * @param none
 * @return none
 */
static void read_other(void) {
  if (IsKeyPressed(KEY_D))
    options_next_difficulty(&o);
  if (IsKeyPressed(KEY_F))
    options_toggle_fullscreen(&o);
  if (options_fullscreen(&o) != IsWindowFullscreen())
    ToggleFullscreen();
}

/**
 * @brief Move the dot by the mouse travel times the sensitivity
 *
 * @param none
 * @return none
 */
static void move_dot(void) {
  Vector2 step = Vector2Scale(GetMouseDelta(), options_sensitivity(&o));
  dot.x = Clamp(dot.x + step.x, 480.0f, 780.0f);
  dot.y = Clamp(dot.y + step.y, 130.0f, 340.0f);
}

/**
 * @brief Read every key and move the dot
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_volume();
  read_sensitivity();
  read_other();
  move_dot();
}

/**
 * @brief Draw one option line
 *
 * @param y top
 * @param label name and keys
 * @param value current value
 * @return none
 */
static void draw_line(int y, const char *label, const char *value) {
  DrawText(label, 60, y, 20, DARKGRAY);
  DrawText(value, 320, y, 20, MAROON);
}

/**
 * @brief Name of the chosen difficulty
 *
 * @param none
 * @return text for the menu
 */
static const char *level_name(void) {
  static const char *const NAMES[] = {"Easy", "Normal", "Hard"};
  return NAMES[options_difficulty(&o)];
}

/**
 * @brief Draw the four options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  draw_line(140, "Volume (V/B)", TextFormat("%.1f", options_volume(&o)));
  draw_line(180, "Sensitivity (N/M)",
            TextFormat("%.1f", options_sensitivity(&o)));
  draw_line(220, "Difficulty (D)", level_name());
  draw_line(260, "Fullscreen (F)", options_fullscreen(&o) ? "on" : "off");
}

/**
 * @brief Draw the title and the pad with the dot
 *
 * @param none
 * @return none
 */
static void draw_pad(void) {
  DrawText("Options", 300, 60, 36, MAROON);
  DrawRectangleLines(470, 120, 320, 230, GRAY);
  DrawCircleV(dot, 6.0f, DARKBLUE);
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
  draw_options();
  draw_pad();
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
 * @brief Open the sound device, build the tone and set the defaults
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitAudioDevice();
  load_tone();
  options_init(&o);
  SetMasterVolume(options_volume(&o));
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9A: Options");
  setup();
  loop();
  UnloadSound(tone), CloseAudioDevice();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x9A-options-menu
make run
```

Press `B` five times: each tone is quieter, and the number reads 0.5. Then set the sensitivity to 2.0 with `N` and move the mouse; the dot rushes ahead. `F` fills the screen, and `F` again brings the window back.

## Line by line

### The limits

Six `#define` lines at the top of `options.c`. They are not in the header, because nobody outside needs them.

### `clampf` and `clampi`

The same three questions, once for `float` and once for `int`: below the range, above the range, or fine as it is.

### `options_init`

Sensible start values: full volume, normal mouse, normal difficulty, a window. A struct that nobody filled contains random numbers, so this must be the first call.

### The four getters

`options_volume`, `options_sensitivity`, `options_difficulty` and `options_fullscreen` return one member each and take a `const` pointer: reading cannot change anything.

### `tone_sample` and `load_tone`

A tone is a list of numbers, here 5512 of them for a quarter of a second at 22050 per second. `sinf` makes a wave that swings 440 times per second. `fade` runs from 1 down to 0, so the tone ends in silence and does not click. `load_tone` fills the list and wraps it into a `Sound`.

### `change_volume`

```c
options_set_volume(&o, options_volume(&o) + step);
SetMasterVolume(options_volume(&o));
PlaySound(tone);
```

Ask for the new value, read back the clamped one, give that to raylib, play. The second line reads the getter instead of using its own sum; at the end of the range the two differ.

### `read_other`

`D` steps the difficulty, `F` flips the flag. Then the flag is compared with the real window. If they differ, `ToggleFullscreen` is called once. The options say what is wanted, and the window follows.

### `move_dot`

`GetMouseDelta` tells how far the mouse moved since the last frame. `Vector2Scale` multiplies that by the sensitivity, and `Clamp` keeps the dot inside the box. A first-person camera uses the same line with an angle instead of a position.

### The drawing

`draw_line` writes a label at x = 60 and a value at x = 320, so four calls make a tidy table. `draw_pad` draws the box and the dot.

## Under the hood

- **Adding 0.1 ten times.** 0.1 cannot be stored exactly as a `float`. After several steps the volume may be a tiny bit above or below 0.3. On the screen `%.1f` rounds it, and the clamp catches the ends. If you need exact steps, store whole numbers from 0 to 10.
- **Hearing is not linear.** Going from 1.0 to 0.5 sounds like a small step, from 0.1 to 0 like a big one. Many games send `volume * volume` to the audio system.
- **Fullscreen in raylib.** `ToggleFullscreen` switches the monitor mode and may change the resolution. `ToggleBorderlessWindowed` keeps the resolution of the desktop.
- **Why `int difficulty` and not `diff_t`?** The options do not include `diff.h`; they are a store of plain values. `0x9E` converts with `(diff_t)`, and `diff_set` clamps once more.
- **Saving.** The four values fit in a small chunk of the file format in `0x9C`.

## Testing

`make test` runs `tests/options_test.c`:

- the start values are 1.0, 1.0, normal and a window
- volume stops at 0.0 and 1.0, sensitivity at 0.0 and 2.0, difficulty at 0 and 2
- the difficulty key goes from normal to hard to easy
- switching fullscreen twice gives the first value again

The tests check the values. The tone, the dot and the window need your ears and eyes.

## Common mistakes

- **A menu without effect.** The number changes, the sound does not.
- **One key that stops at the end.** Hard can be chosen and never left.
- **Writing the struct directly.** `o.volume = 7` skips the limits.
- **Limits in the menu code.** The second menu will use different ones.
- **Using the asked value instead of the stored one.** Read it back after setting.
- **No start values.** The first volume is whatever was in memory.
- **Calling `ToggleFullscreen` every frame.** The window flickers; compare first.

## Checkpoint

Before moving on, check that you can say yes to each line:

- At volume 0.0 the keys `V` and `B` still work, and the tone is silent only at 0.0.
- `D` pressed three times shows Normal again.
- At sensitivity 0.0 the dot stands still.
- `make test` prints no assertion message.

## Exercises

1. Add a switch for vertical sync.
2. Add a reset key.
3. Turn the mouse upside down.
4. Store the volume as a whole number.
5. Add a separate volume for effects.
6. Draw the volume as a bar.
7. Save the options.
8. Test that 100 steps down never go below zero.

## Answers

1. Add `bool vsync` and a toggle. In raylib 6.2 use `SetWindowState(FLAG_VSYNC_HINT)` and `ClearWindowState(FLAG_VSYNC_HINT)`.
2. `options_init(&o)` on `Backspace`, followed by `SetMasterVolume(options_volume(&o))`.
3. Add `bool invert` and multiply the y of the mouse movement by -1 when it is set.
4. Use `int volume` from 0 to 10, step 1, and call `SetMasterVolume(volume / 10.0f)`. Rounding errors are gone.
5. Add `float effects` and call `SetSoundVolume(tone, effects)`. The master volume still applies to everything.
6. `DrawRectangle(320, 140, (int)(100 * options_volume(&o)), 16, MAROON)`; at 0.7 it is 70 pixels wide.
7. Write a chunk with four 32-bit values: volume and sensitivity times 100, difficulty and fullscreen. `0x9C` shows the file around it.
8. Loop `options_set_volume(&o, options_volume(&o) - 0.1f)` 100 times and assert that the result is exactly `0.0f`.

## What you learned

- All settings live in one struct.
- Setters guard the ranges, so every reader can trust the values.
- Two keys stop at the ends, one key wraps around.
- After setting, read the value back.
- A setting is finished when its effect can be heard or seen.

## Next

[Lesson 0x9B - High Score](chapter-0x9B-high-score.md): a short list of the best runs that is always in order.
