# Lesson 0x08 - Sprite Animation

> **Before you start:** [Lesson 0x07 - Textures and Images](chapter-0x07-textures-and-images.md)
>
> **Goal:** animate a 2D sprite from a sheet of frames, driven by time instead of frame rate, and learn the animation state that every actor in the game will carry.
>
> **Files:** [`lessons/0x08-sprite-animation/`](../lessons/0x08-sprite-animation/)

Controls: `WASD` or arrows move the creature; the walk cycle plays while it
moves and freezes on frame 0 when it stops. `Esc` exits.

By the end you will be able to explain what an animation frame is, why timing
must use seconds rather than rendered frames, how a sprite sheet maps a frame
number to a rectangle, and how a small state machine decides what to play.

## What you need

- Lessons `0x02` (time) and `0x07` (textures) finished
- `clang-format` for the format check

## Animation is a flipbook with a clock

A sprite animation is a list of pictures played in order, like a flipbook. The
computer needs four numbers:

```
frame       which picture is showing now       (0..frame_count-1)
frame_count how many pictures there are        (4)
frame_time  seconds each picture stays         (0.12)
timer       seconds spent on the current one   (0..frame_time)
```

Each update adds the elapsed time to `timer`. When the timer reaches
`frame_time`, advance one frame, subtract `frame_time`, and repeat if the frame
was long enough to skip several. When the frame index passes the last picture,
wrap to zero with `%`.

```
frame_time = 0.12 s

frame:   0        1        2        3        0
        |--------|--------|--------|--------|
time:   0.00     0.12     0.24     0.36     0.48
```

This is the same `dt` idea as `0x02`, applied to pictures instead of positions:
the animation advances by seconds, so it plays at the same speed at 30, 60 or
144 FPS. If animation advanced one frame per rendered frame instead, it would
play twice as fast on a 120 Hz display.

### A worked example

Start: `frame = 0`, `timer = 0`, `frame_time = 0.12`.

| event | `timer` after | `steps` | `frame` after |
| --- | --- | --- | --- |
| `dt = 0.05` | 0.05 | 0 | 0 |
| `dt = 0.08` | 0.13 -> 0.01 | 1 | 1 |
| `dt = 0.30` | 0.31 -> 0.07 | 2 | 3 |
| `dt = 0.20` | 0.27 -> 0.03 | 2 | 1 (3 + 2 = 5, 5 % 4 = 1) |

The `steps` column is `(int)(timer / frame_time)`: how many whole frames fit in
the time that accumulated. The leftover stays in `timer` so the clock does not
drift.

## Sprite sheets

Four separate 32x32 textures would mean four uploads and four draw-call flushes.
Instead, put all frames side by side in one image - a **sprite sheet** - and pick
a source rectangle:

```
sheet (128 x 32)
+--------+--------+--------+--------+
| frame0 | frame1 | frame2 | frame3 |
+--------+--------+--------+--------+
  ^ source rectangle for frame 1: {32, 0, 32, 32}
```

`DrawTexturePro(sheet, src, dst, ...)` draws only that rectangle. Same texture,
different picture - exactly the technique `0x07` used for the cropped view.

In this lesson the sheet is generated in code: `GenImageColor` makes a blank
image, and `ImageDrawRectangle` draws a body and two alternating legs per frame.
Later, Aseprite will export the same thing as a PNG plus metadata.

## New words

| Word | Meaning |
| --- | --- |
| animation | a sequence of frames played over time |
| frame | one picture of the sequence |
| frame time | seconds one picture stays |
| timer | seconds accumulated in the current frame |
| cycle | the sequence repeating from the start |
| modulo `%` | the remainder that wraps the frame index |
| state machine | code that chooses between named behaviors |
| idle | the do-nothing state |
| sprite sheet | one texture holding many frames |
| source rectangle | the part of the sheet for one frame |
| destination rectangle | where that frame is drawn on screen |

## The code

```
src/
  main.c      <- entry point
  game.c      <- sheet, player and drawing
  game.h
  anim.c      <- the animation state
  anim.h
tests/
  anim_test.c <- tick, catch-up, wrap and guards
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
// src/anim.h
#ifndef ANIM_H
#define ANIM_H

/**
 * @brief One looping frame animation
 */
typedef struct {
  int frame;        // Current frame.
  int frame_count;  // Frames in the cycle.
  float frame_time; // Seconds per frame.
  float timer;      // Seconds spent in the current frame.
} anim_t;

/**
 * @brief Start a looping animation at frame 0
 *
 * @param a animation
 * @param frames number of frames, clamped to at least 1
 * @param frame_time seconds per frame, clamped above zero
 * @return none
 */
void anim_start(anim_t *a, int frames, float frame_time);

/**
 * @brief Advance an animation
 *
 * @param a animation
 * @param dt seconds since the last update, ignored when not positive
 * @return none
 */
void anim_update(anim_t *a, float dt);

#endif // ANIM_H
```

```c
// src/anim.c
#include "anim.h"

void anim_start(anim_t *a, int frames, float frame_time) {
  a->frame = 0;
  a->frame_count = frames > 0 ? frames : 1;
  a->frame_time = frame_time > 0.0f ? frame_time : 1.0f;
  a->timer = 0.0f;
}

void anim_update(anim_t *a, float dt) {
  if (dt <= 0.0f)
    return;
  a->timer += dt;
  int steps = (int)(a->timer / a->frame_time);
  a->timer -= steps * a->frame_time;
  a->frame = (a->frame + steps) % a->frame_count;
}
```

```c
// src/game.c
#include "game.h"
#include "anim.h"
#include "raylib.h"
#include "raymath.h"

// Sprite frame size in pixels.
#define FRAME_W 32
#define FRAME_H 32
// Frames in the walk cycle.
#define FRAMES 4
// Seconds per animation frame.
#define FRAME_TIME 0.12f
// On-screen magnification of one frame.
#define DRAW_SCALE 4
// Drawn sprite size and half of it.
#define DRAW_SIZE (FRAME_W * DRAW_SCALE)
#define HALF (DRAW_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 220.0f

// The walk-cycle animation.
static anim_t walk;
// Sprite sheet on the GPU.
static Texture2D sheet;
// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Draw one frame of the creature into the sheet
 *
 * @param img sheet image
 * @param i frame index
 * @return none
 */
static void draw_frame(Image *img, int i) {
  int x = i * FRAME_W;
  ImageDrawRectangle(img, x + 8, 8, 16, 16, MAROON);
  ImageDrawRectangle(img, x + 8, 24, 6, 4 + (i % 2) * 4, DARKGRAY);
  ImageDrawRectangle(img, x + 18, 24, 6, 8 - (i % 2) * 4, DARKGRAY);
}

/**
 * @brief Build the sprite sheet image
 *
 * @param none
 * @return four frames side by side
 */
static Image sheet_image(void) {
  Image img = GenImageColor(FRAME_W * FRAMES, FRAME_H, BLANK);
  for (int i = 0; i < FRAMES; ++i)
    draw_frame(&img, i);
  return img;
}

/**
 * @brief Upload the sprite sheet and release the CPU copy
 *
 * @param none
 * @return none
 */
static void sheet_load(void) {
  Image img = sheet_image();
  sheet = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Read the movement keys
 *
 * @param none
 * @return direction in {-1, 0, 1} per axis
 */
static Vector2 read_move(void) {
  float x = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  x -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float y = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  y -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  return (Vector2){x, y};
}

/**
 * @brief Play the walk cycle while moving, hold frame 0 while idle
 *
 * @param dt seconds since the last frame
 * @param moving whether the player moved
 * @return none
 */
static void update_anim(float dt, bool moving) {
  if (moving)
    anim_update(&walk, dt);
  else
    anim_start(&walk, FRAMES, FRAME_TIME);
}

/**
 * @brief Move the player inside the window and animate it
 *
 * @param dt seconds since the last frame
 * @param move direction
 * @return none
 */
static void update_player(float dt, Vector2 move) {
  player.x += move.x * SPEED * dt;
  player.y += move.y * SPEED * dt;
  player.x = Clamp(player.x, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y, HALF, SCREEN_H - HALF);
  update_anim(dt, move.x != 0.0f || move.y != 0.0f);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt, read_move());
}

/**
 * @brief Draw the current animation frame at the player position
 *
 * @param none
 * @return none
 */
static void draw_sprite(void) {
  Rectangle src = {(float)(walk.frame * FRAME_W), 0.0f, FRAME_W, FRAME_H};
  Rectangle dst = {player.x - HALF, player.y - HALF, DRAW_SIZE, DRAW_SIZE};
  DrawTexturePro(sheet, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
}

/**
 * @brief Draw the whole sheet with the current frame outlined
 *
 * @param none
 * @return none
 */
static void draw_frames(void) {
  float y = 340.0f, scale = 2.0f;
  DrawTextureEx(sheet, (Vector2){20, y}, 0.0f, scale, LIGHTGRAY);
  Rectangle r = {20 + walk.frame * FRAME_W * scale, y, FRAME_W * scale,
                 FRAME_H * scale};
  DrawRectangleLinesEx(r, 2.0f, MAROON);
}

/**
 * @brief Draw the controls and the frame counter
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("WASD/arrows move - the walk cycle plays while moving", 10, 10, 16,
           GRAY);
  DrawText(TextFormat("frame: %d   fps: %d", walk.frame, GetFPS()), 10, 30, 16,
           DARKGRAY);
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
  draw_sprite();
  draw_frames();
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
 * @brief Set up the player, sheet and animation
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  sheet_load();
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  anim_start(&walk, FRAMES, FRAME_TIME);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x08: Animation");
  SetTargetFPS(60);
  game_init();
  loop();
  UnloadTexture(sheet), CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x08-sprite-animation
make run
```

## Line by line

### `anim_t`

Four numbers and their units, written in the comments: `frame` is an index,
`frame_time` and `timer` are seconds. A struct that mixes units without saying
so is a bug factory.

```
one anim_t:
  frame (4 bytes)  frame_count (4)  frame_time (4)  timer (4)  = 16 bytes
```

### `anim_start`: clamp the inputs

```c
a->frame_count = frames > 0 ? frames : 1;
a->frame_time = frame_time > 0.0f ? frame_time : 1.0f;
```

Two guards, both about division. `anim_update` divides by `frame_time` and takes
`% frame_count`; a zero in either place is undefined behavior (division by zero,
or a modulo by zero). Clamping at setup means every later call can trust the
values. This is the same "validate once at the boundary" idea as the capacity
check in `0x03`.

The ternary `condition ? if_true : if_false` is an expression, so it can sit on
the right of an assignment.

### `anim_update`: the clock

```c
a->timer += dt;
int steps = (int)(a->timer / a->frame_time);
a->timer -= steps * a->frame_time;
a->frame = (a->frame + steps) % a->frame_count;
```

Step by step, with `timer = 0.25` and `frame_time = 0.1`:

- `timer / frame_time` is `2.5`; casting to `int` truncates to `2` - two whole
  frames fit.
- `timer -= 2 * 0.1` leaves `0.05` - the part that did not fill a frame.
- `frame = (frame + 2) % frame_count` advances two pictures, wrapping.

Computing `steps` instead of looping handles a slow frame that skipped several
pictures, and keeping the leftover time prevents drift: over thousands of
frames the animation stays in step with the clock.

`% frame_count` wraps 3 -> 0 for four frames. Without it the index would run
past the sheet and sample transparent pixels - or worse, memory.

The `dt <= 0` guard makes a paused game (`dt = 0`) freeze instead of jumping
backwards.

### `draw_frame` and `sheet_image`

```c
Image img = GenImageColor(FRAME_W * FRAMES, FRAME_H, BLANK);
```

`GenImageColor` allocates a 128x32 CPU image filled with `BLANK` - fully
transparent black (alpha 0). Each frame draws at `x = i * 32` a body rectangle and
two leg rectangles whose heights alternate with `i % 2`, giving the walk its
rhythm. `ImageDrawRectangle(img, x, y, w, h, color)` writes pixels directly,
exactly like the manual painting in `0x07`.

### `sheet_load`

```c
Image img = sheet_image();
sheet = LoadTextureFromImage(img);
UnloadImage(img);
```

`LoadTextureFromImage` copies the image to the GPU. The CPU image is then
unloaded - keeping it would waste memory, since nothing edits it afterwards.
Two allocations, two releases.

### `read_move`

Keys to an axis, as in earlier lessons: `D`/`RIGHT` add, `A`/`LEFT` subtract, and
the same for `y`. Holding opposite keys cancels.

### `update_anim`: a tiny state machine

```c
if (moving)
  anim_update(&walk, dt);
else
  anim_start(&walk, FRAMES, FRAME_TIME);
```

While moving, the cycle advances. While idle, it restarts, which snaps to frame
0. Without the else branch the creature would freeze mid-stride, one leg up,
when you release the keys - the classic "stuck animation" bug.

This shape - choose a state, play its animation - grows into the full state
machine in Part V: idle, walk, attack, pain, death.

### `update_player`

Movement uses `dt`, so speed is in pixels per second. `Clamp` keeps the drawn
sprite inside the window, using `HALF` because the position is the center. Then
`move.x != 0 || move.y != 0` decides whether the walk cycle runs. Comparing
floats to `0.0f` with `!=` is fine here because the values are exactly `-1`,
`0` or `1`, produced by casts from booleans.

### `draw_sprite`: the source rectangle

```c
Rectangle src = {(float)(walk.frame * FRAME_W), 0.0f, FRAME_W, FRAME_H};
```

Frame `n` starts at `x = n * FRAME_W` in the sheet. `y` is 0 because all frames
sit on one row. That rectangle, stretched to `dst`, is one picture of the
animation. `dst` is centered on the player and `DRAW_SIZE` on each side.

### `draw_frames`

Draws the entire sheet scaled 2x and outlines the active frame:

```c
Rectangle r = {20 + walk.frame * FRAME_W * scale, y, FRAME_W * scale,
               FRAME_H * scale};
```

Every factor of `scale` doubles the coordinates, because the sheet is drawn at
2x. Watching the highlight jump is the clearest proof that the timer logic
works.

### `draw`, `loop`, `game_init`, `game_run`

Standard frame, loop, setup and shutdown. `game_init` loads the sheet, places the
player in the center and starts the animation. `game_run` opens the window,
enters the loop and releases the texture and window afterwards.

## Under the hood

- **Animation rate vs display rate.** DOOM ran its game logic at 35 ticks per
  second and tied animation to ticks. We keep the simulation frame-rate
  independent and give each animation its own `frame_time`, which lets the same
  code run a slow walk and a fast attack.
- **Floating point.** `timer` accumulates small floats. After long runs the
  rounding error is tiny, but `timer -= steps * frame_time` against a slowly
  drifting value can produce a `-0.000001` now and then. The `%` wrap still
  works; being aware of drift is what matters for replays and saves.
- **A long frame.** A frame that takes 2 seconds - a breakpoint in lldb -
  advances many frames at once. That is correct for a loop, but it can skip an
  attack animation. Clamping `dt` before updating is the usual defense.
- **The cast truncates.** `(int)(timer / frame_time)` is exact only while the
  quotient is positive. The guard keeps it positive.
- **One texture.** The sprite and the frame strip come from the same sheet, so
  raylib's batch is never flushed between them.
- **Image to texture.** The sheet starts as CPU pixels (`Image`), is uploaded
  once (`Texture2D`), and the CPU copy is freed. Every frame after that samples
  the same texture.

## Testing

`make test` runs `tests/anim_test.c` against the real `anim.c`:

- `anim_start` resets every field
- half a frame does not advance, a full one does
- a large `dt` advances several frames and keeps the remainder
- a full cycle wraps to frame 0
- zero frame count and frame time are clamped, and negative `dt` is ignored

The wrap and catch-up cases are the ones that break naive animation code.

## Experiments and common mistakes

- **Animating while paused.** Pass `dt = 0` and the guard freezes the animation; without the guard, `timer` would never grow but the code would still run.
- **Forgetting to reset when idle.** The sprite freezes mid-stride.
- **Using rendered frames instead of seconds.** Fast displays speed the animation up.
- **Zero `frame_time`.** Division by zero. The setup clamps it, and the clamp is the reason.
- **Index out of range.** `% frame_count` is the only thing keeping `src` inside the sheet.
- **Advancing the animation twice.** Calling `anim_update` in both update and draw doubles the speed.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The legs move while a key is held and freeze on frame 0 when you let go.
- The creature stops at all four window edges.
- The walk cycle lasts 4 * 0.12 = 0.48 s.
- `make test` finishes without an assertion message.

## Exercises

1. Clamp `dt` to 0.1 before `anim_update` and explain which bug it prevents.
2. Add an attack animation with its own `anim_t`, played on a key, then return
   to the walk cycle.
3. Add a `loop` flag: when false, stop on the last frame instead of wrapping.
4. Play the walk cycle backwards with a negative frame step.
5. Turn the two leg rectangles into four frames of a proper pixel-art creature
   in Aseprite, export a sheet, and load it with `LoadTexture`.
6. Spawn three creatures, each with its own `anim_t`, in an array - combine this
   with `0x03`.
7. Rotate the drawn sprite toward its movement direction.
8. Record how many animation frames were skipped during a 2-second stall.

## Answers

1. `dt = fminf(dt, 0.1f)`. It prevents the jump after a stall: the player would move `220 * dt` pixels at once.
2. Keep an `anim_t` per animation and an enum for the current one. Call `anim_start` once when the key goes down, not every frame, or it stays on frame 0.
3. Compute `frame + steps`. If it is past the last frame and `loop` is false, store `frame_count - 1`.
4. C's `%` can be negative, so write `((frame - steps) % n + n) % n`. From frame 1 back by 2 with n = 4: `-1 % 4 = -1`, plus 4 is 3.
5. Keep frames of 32x32 in one row and the code does not change. Load it with `LoadTexture` and check `sheet.width == FRAMES * FRAME_W`.
6. Put the `anim_t` and the position in one struct and update each in a loop. Give each a different start `timer` so they do not step in unison.
7. Pass `atan2f(move.y, move.x) * RAD2DEG` to `DrawTexturePro` and set the origin to the middle of the destination, or it turns around a corner.
8. Each update that advances `steps` frames skips `steps - 1`. A 2-second stall at 0.12 s per frame advances about 16, so about 15 are never shown.

## What you learned

- An animation is a frame index, a frame count, a frame duration and a timer.
- Advancing by `dt` keeps animation speed independent of the display.
- `steps = (int)(timer / frame_time)` handles skipped frames and keeps the
  remainder, and `% frame_count` wraps the cycle.
- Clamping at setup protects against division and modulo by zero.
- A sprite sheet plus a source rectangle draws any frame from one texture.
- A tiny state machine decides which animation plays.

## Next

[Lesson 0x09 - Audio Basics](chapter-0x09-audio-basics.md): loading sounds,
playing them, and the difference between sound effects and music streams.
