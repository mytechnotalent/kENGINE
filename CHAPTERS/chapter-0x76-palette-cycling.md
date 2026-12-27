# Lesson 0x76 - Palette Cycling

> **Before you start:** [Lesson 0x75 - Aseprite Export](chapter-0x75-aseprite-export.md)
>
> **Goal:** animate art without touching its pixels. Rotate a range of palette entries over time and every pixel using that range appears to flow - an effect many 1990s games used for lava, water and waterfalls. The rotation is tested; the demo animates a lava band while the palette strip shows the cycling range.
>
> **Files:** [`lessons/0x76-palette-cycling/`](../lessons/0x76-palette-cycling/)

By the end you will be able to explain palette cycling, why it needs a base palette, how a range rotates, and why it was the cheapest animation in the 1990s.

## What you need

- Lessons `0x74` (remaps) and `0x75` (Aseprite export) finished
- `clang-format` for the format check

## The trick

An index image stores palette indices. If a texture uses indices 8..15 and those entries hold a smooth ramp from dark red to yellow, then rotating entries 8..15 shifts every band one color along - and the pattern *appears to move* while not one pixel changed.

```
palette range:  [8]=dark [9]=red [10]=orange ... [15]=yellow
rotate left 1:  [8]=red  [9]=orange ... [14]=yellow [15]=dark
result: every pixel using 8..15 shifts one step, art looks moved
```

Cost: one palette rotation, not `width * height` pixel writes. Here the palette range is 8 entries of 4 bytes, so 32 bytes change and the picture does not. DOOM itself did not animate its liquids this way. It swaps the whole floor picture between a few drawn frames, for example `NUKAGE1`, `NUKAGE2` and `NUKAGE3`.

## The range

```c
typedef struct {
  int start;   // First entry.
  int len;     // Entries in the cycle, at least 2.
  float speed; // Entries per second.
} cycle_t;
```

Several ranges can animate independently (lava and water in the same level):

```c
typedef struct {
  cycle_t ranges[CYCLE_MAX];
  int count;
} cycles_t;
```

`cycles_add` validates (`start >= 0`, `len` from 2 to 256) and appends; a full set refuses.

## Rotating

The shift is time times speed, rounded down:

```c
rotate_range(pal, cy, (int)floorf(time * cy->speed));
```

`rotate_range` copies the range rotated into scratch, then writes it back:

```c
int s = ((shift % cy->len) + cy->len) % cy->len;
for (int i = 0; i < cy->len; ++i)
  memcpy(tmp + i * 4, pal + (cy->start + (i + s) % cy->len) * 4, 4);
memcpy(pal + cy->start * 4, tmp, (size_t)cy->len * 4);
```

- The positive modulo handles negative shifts (a negative speed cycles backwards). A shift of -1 with 8 entries gives `(-1 + 8) % 8 = 7`: seven steps left is one step right.
- The copy makes the rotation simultaneous; rotating in place would cascade.
- Four bytes per entry (RGBA).

A shift of a full range length is the identity, and a range that does not fit the palette is skipped.

## Always rebuild from the base

The crucial detail in the demo:

```c
memcpy(PAL, BASE, sizeof(PAL));
cycles_apply(PAL, PAL_N, &cyc, t);
```

`cycles_apply` rotates by an absolute shift computed from time. Applying it to the *already rotated* palette every frame would accumulate the rotation quadratically - colors spinning ever faster. Rebuild the working palette from the untouched base each frame, then apply. The base palette is the ground truth, like the `base` palette in `0x23` and the base image in `0x4C`.

## The demo

A 32x32 index image: a dark border and an interior filled with indices 8..15 in diagonal bands. The palette's 8 hot entries form a lava ramp, cycled at 6 entries per second. The strips at the bottom show all 16 entries with the cycling range outlined, and you can watch the colors move through it while the art flows.

## New words

| Word | Meaning |
| --- | --- |
| palette cycling | animating by rotating palette entries |
| range | the entries that cycle |
| shift | entries rotated, from time times speed |
| base palette | the unmodified source |
| working palette | the per-frame rotated copy |
| ramp | a sequence of shades forming a gradient |
| positive modulo | remainder fixed for negative values |
| lava effect | the classic use of a red-orange ramp |

## The code

```
src/
  main.c      <- entry point
  game.c      <- lava art, palette and animation
  game.h
  cycle.c     <- ranges and their rotation
  cycle.h
tests/
  cycle_test.c <- add, shift, full, reverse, two ranges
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
// src/cycle.h
#ifndef CYCLE_H
#define CYCLE_H

#include <stdbool.h>

// Maximum animated ranges.
#define CYCLE_MAX 4
// Longest range, a whole 256-color palette.
#define CYCLE_LONG 256

/**
 * @brief One animated palette range
 */
typedef struct {
  int start;   // First entry.
  int len;     // Entries in the cycle, 2 to CYCLE_LONG.
  float speed; // Entries per second.
} cycle_t;

/**
 * @brief A set of animated ranges
 */
typedef struct {
  cycle_t ranges[CYCLE_MAX]; // Ranges.
  int count;                 // Ranges defined.
} cycles_t;

/**
 * @brief Empty the set
 *
 * @param c cycles
 * @return none
 */
void cycles_init(cycles_t *c);

/**
 * @brief Add one animated range
 *
 * @param c cycles
 * @param start first entry
 * @param len entries, at least 2
 * @param speed entries per second, may be negative
 * @return false when full or invalid
 */
bool cycles_add(cycles_t *c, int start, int len, float speed);

/**
 * @brief Rotate every range by the time elapsed
 *
 * Apply to a copy of the base palette, not repeatedly to the same one.
 *
 * @param pal RGBA palette, modified
 * @param n entries
 * @param c cycles
 * @param time seconds since the animation started
 * @return none
 */
void cycles_apply(unsigned char *pal, int n, const cycles_t *c, float time);

#endif // CYCLE_H
```

```c
// src/cycle.c
#include "cycle.h"
#include <math.h>
#include <string.h>

// Scratch for one rotated range, RGBA per entry.
static unsigned char tmp[CYCLE_LONG * 4];

void cycles_init(cycles_t *c) { c->count = 0; }

bool cycles_add(cycles_t *c, int start, int len, float speed) {
  if (c->count >= CYCLE_MAX || start < 0 || len < 2 || len > CYCLE_LONG)
    return false;
  c->ranges[c->count++] = (cycle_t){start, len, speed};
  return true;
}

/**
 * @brief Rotate one range left by a shift
 *
 * @param pal palette
 * @param cy range
 * @param shift entries, any sign
 * @return none
 */
static void rotate_range(unsigned char *pal, const cycle_t *cy, int shift) {
  int s = ((shift % cy->len) + cy->len) % cy->len;
  for (int i = 0; i < cy->len; ++i)
    memcpy(tmp + i * 4, pal + (cy->start + (i + s) % cy->len) * 4, 4);
  memcpy(pal + cy->start * 4, tmp, (size_t)cy->len * 4);
}

/**
 * @brief Rotate one range by the time elapsed
 *
 * @param pal palette
 * @param n entries
 * @param cy range
 * @param time seconds
 * @return none
 */
static void rotate_at(unsigned char *pal, int n, const cycle_t *cy,
                      float time) {
  if (cy->len > n - cy->start)
    return;
  rotate_range(pal, cy, (int)floorf(time * cy->speed));
}

void cycles_apply(unsigned char *pal, int n, const cycles_t *c, float time) {
  for (int i = 0; i < c->count; ++i)
    rotate_at(pal, n, &c->ranges[i], time);
}
```

```c
// src/game.c
#include "game.h"
#include "cycle.h"
#include "raylib.h"
#include <string.h>

// Art size in index pixels.
#define ART 32
// Screen pixels per index pixel.
#define PX 8
// Palette entries.
#define PAL_N 16
// Entries in the animated range.
#define CYCLE_START 8
#define CYCLE_LEN 8
// Entries per second.
#define CYCLE_SPEED 6.0f

// Base palette bytes, never modified.
static unsigned char BASE[PAL_N * 4];
// Working palette, rebuilt from BASE each frame.
static unsigned char PAL[PAL_N * 4];
// The index art.
static unsigned char PX_ART[ART][ART];
// The animated ranges.
static cycles_t cyc;
// Seconds since start.
static float t;

/**
 * @brief The palette color at an index
 *
 * @param i index
 * @return color
 */
static Color at(int i) {
  unsigned char *p = &PAL[i * 4];
  return (Color){p[0], p[1], p[2], p[3]};
}

/**
 * @brief Fill the base palette: cool tones, then a hot lava ramp
 *
 * @param none
 * @return none
 */
/**
 * @brief Fill one palette entry
 *
 * @param i entry index
 * @return none
 */
static void fill_entry(int i) {
  unsigned char *p = &BASE[i * 4];
  p[0] = (unsigned char)(i < 8 ? 30 + i * 18 : 170 + (i - 8) * 10);
  p[1] = (unsigned char)(i < 8 ? 50 + i * 12 : 30 + (i - 8) * 18);
  p[2] = (unsigned char)(i < 8 ? 80 + i * 6 : 20);
  p[3] = 255;
}

/**
 * @brief Build the base palette
 *
 * @param none
 * @return none
 */
static void fill_palette(void) {
  for (int i = 0; i < PAL_N; ++i)
    fill_entry(i);
}

/**
 * @brief Fill the art with a bordered band pattern
 *
 * @param none
 * @return none
 */
static void fill_art(void) {
  for (int y = 0; y < ART; ++y)
    for (int x = 0; x < ART; ++x) {
      bool border = x < 2 || y < 2 || x >= ART - 2 || y >= ART - 2;
      PX_ART[y][x] =
          border ? 0 : (unsigned char)(CYCLE_START + (x / 2 + y) % CYCLE_LEN);
    }
}

/**
 * @brief Rebuild the palette from the base and the animation time
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  memcpy(PAL, BASE, sizeof(PAL));
  cycles_apply(PAL, PAL_N, &cyc, t);
}

/**
 * @brief Draw the index art through the palette
 *
 * @param none
 * @return none
 */
static void draw_art(void) {
  for (int y = 0; y < ART; ++y)
    for (int x = 0; x < ART; ++x)
      DrawRectangle(40 + x * PX, 60 + y * PX, PX, PX, at(PX_ART[y][x]));
}

/**
 * @brief Draw the palette with the animated range outlined
 *
 * @param none
 * @return none
 */
static void draw_palette(void) {
  for (int i = 0; i < PAL_N; ++i)
    DrawRectangle(40 + i * 40, 340, 36, 36, at(i));
  DrawRectangleLines(40 + CYCLE_START * 40, 340, CYCLE_LEN * 40 - 4, 36,
                     MAROON);
}

/**
 * @brief Draw the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("The lava band is one index image: only its palette range moves", 40,
           30, 16, GRAY);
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
  draw_art();
  draw_palette();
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
 * @brief Set up the palette, art and animated range
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fill_palette();
  fill_art();
  cycles_init(&cyc);
  cycles_add(&cyc, CYCLE_START, CYCLE_LEN, CYCLE_SPEED);
  memcpy(PAL, BASE, sizeof(PAL));
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x76: Cycling");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x76-palette-cycling
make run
```

The lava bands flow up and to the left while the palette strip's hot range cycles in place - the same bytes in two views. Why up? In this art the index grows by 1 for each row further down. After one step, a pixel with index 8 shows the color that index 9 had, the color of the row below it. So every color moves up one row.

## Line by line

### `cycle_t` and `cycles_t`

A range and a speed, in a bounded set. Nothing about the art or the image - only the palette.

### `cycles_init`

No ranges.

### `cycles_add`

Validation and a capacity check, then a compound-literal append. The upper limit `CYCLE_LONG` is the size of the scratch buffer in `rotate_range`. Without it a range of 300 entries would write past the end of that buffer.

### `rotate_range`

The positive modulo of the shift, the rotated copy into scratch, the write back. Eight lines that are the whole effect.

### `rotate_at`

Guard the range against the palette size, scale time by speed, hand off. Negative speeds come out as negative shifts and are wrapped by `rotate_range`.

### `cycles_apply`

Every range in order; disjoint ranges do not interact.

### `BASE`, `PAL` and `at`

The immutable ground truth, the per-frame working copy, and the lookup that turns an index into a color.

### `fill_palette`

Cool grays for 0..7, a hot ramp for 8..15 - the range that will cycle.

### `fill_art`

A border of index 0 and diagonal bands of 8..15. The band pattern is what makes rotation visible.

### `update`

Advance time, restore the base, apply. The restore is the lesson's most important line.

### `draw_art`, `draw_palette`, `draw_hud`

The index image painted through the current palette, the full palette with the range outlined, and a caption.

## Under the hood

- **Why it was everywhere:** zero per-pixel work and a handful of bytes changed. On 1990s hardware, cheap animation was precious.
- **DOOM's animations** swap pictures, for liquids and for switches alike. Its palette changes are for the whole screen: red for damage, yellow for pickups, green for the radiation suit.
- **The shader version:** in `0x70`'s palette lookup shader, add `int(time * speed) % len` to indices inside the range before lookup - no CPU palette upload at all.
- **Multiple ranges** let lava and water animate at different rates, each with its own base entries.
- **Timing:** drive by accumulated seconds, not frames, so the speed is display-independent.
- **Restoring from base** is mandatory for absolute-time shifts; relative-time shifts applied every frame would be the alternative (and drift).
- **Color choice:** a ramp that loops smoothly (the last entry near the first) makes the motion seamless; a bad ramp pops.
- **Palette cycling versus remapping (`0x74`):** cycling changes the colors behind indices globally; remapping changes which index a sprite points at. Both are index-space animation.

## Testing

`make test` runs `tests/cycle_test.c` against the real `cycle.c`:

- ranges validate and the set caps
- a shift rotates the range and leaves outside entries alone
- a full-range shift is the identity
- a negative speed rotates the other way
- two ranges move independently
- a range of 256 entries works and one of 257 is refused

The outside-entries assertion is the one that keeps the range bounded.

## Common mistakes

- **Applying to the working palette every frame.** The rotation compounds.
- **Negative modulo uncorrected.** The cycle reverses wrongly.
- **Rotating in place without a copy.** The entries cascade.
- **A length of 1 or 0.** Nothing to cycle; reject.
- **A range past the palette end.** Guard it.
- **Frame-based speed.** Rate changes with FPS.
- **A non-looping ramp.** The animation pops.
- **Forgetting to redraw the palette strip** in the demo.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The lava flows up and to the left, and its border stands still.
- Only the outlined half of the palette strip changes.
- With a negative `CYCLE_SPEED` the flow turns around.
- `make test` passes.

## Exercises

1. Move the cycling into the `0x70` palette shader.
2. Add a second range for water with a different speed.
3. Make the speed adjustable with keys.
4. Draw the palette before and after rotation side by side.
5. Cycle a texture's palette in a raycast scene.
6. Load ranges from a map property (`0x65`).
7. Add a pause key.
8. Compare rotating by absolute time versus accumulating deltas.

## Answers

1. Pass `start`, `len` and the shift as uniforms. For an index inside the range use `start + (index - start + shift) % len`.
2. Give entries 1 to 7 a blue ramp, add `cycles_add(&cyc, 1, 7, 3.0f)`, and paint part of the art with those indices.
3. Do not multiply the whole time by a new speed, that makes the picture jump. Add `dt * speed` to a phase and use the phase.
4. Draw a second strip that reads `BASE` instead of `PAL`.
5. Store wall textures as indices and look the colors up in `PAL` when drawing each column.
6. Read `start`, `len` and `speed` from an object and pass them to `cycles_add`; it refuses bad values.
7. Skip `t += GetFrameTime()` while paused. The rest keeps running with the same `t`.
8. Absolute time gives the right shift after any pause or slow frame. Adding deltas needs a rest for the fraction, or slow speeds never reach a whole step.

## What you learned

- Palette cycling animates color by rotating palette entries, not pixels.
- A range is a start, a length and a speed; several can run at once.
- The shift is time times speed, wrapped with a positive modulo, applied via a scratch copy.
- Always rebuild from the base palette before applying an absolute-time shift.
- Negative speeds reverse the flow.
- It is the cheapest animation in the book - a few bytes per frame - and maps directly to a shader.

## Next

[Lesson 0x77 - Palette Limits](chapter-0x77-palette-limits.md): what a limited palette forces you to do, and how to choose one.
