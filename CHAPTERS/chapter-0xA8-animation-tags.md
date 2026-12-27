# Lesson 0xA8 - Animation Tags

> **Before you start:** [Lesson 0xA7 - Aseprite Pipeline Milestone](chapter-0xA7-aseprite-pipeline-milestone.md)
>
> **Goal:** play a tag. An animation player turns a named range of frames and a clock into "which frame do I draw now", and it knows when a one-time animation is over.
>
> **Files:** [`lessons/0xA8-animation-tags/`](../lessons/0xA8-animation-tags/)

Controls: `1` idle, `2` walk, `3` hurt (plays once), `Space` stop, `Esc` quit.

By the end you will be able to explain an animation as a clock plus a tag, compute the frame for any moment by hand, and say why a looping tag and a one-shot tag end differently.

## What you need

- Lesson `0xA2` (enemy sheet) finished
- `clang-format` for the format check

## A flip book with a clock

A **sprite sheet** is one picture with many small drawings on it, like a page of stamps. A **tag** gives a name to a run of neighbouring stamps: "walk is stamps 4 to 7, shown 12 times per second". You met both in Lesson `0x73`.

What the sheet cannot tell you is what time it is. That is the job of this lesson. The player `anim_t` holds a clock in seconds, and every frame of the game adds the time that has passed. To know the picture, ask the sheet: "for this tag, at this time, which stamp?"

The demo sheet has 12 cells of 32x32 pixels in 3 rows. The little figure on it is drawn by code when the program starts. It is a stand-in, not a file from Aseprite, so the lesson has no picture file to load.

| Key | Tag | Cells | Speed | Length | Ends? |
| --- | --- | --- | --- | --- | --- |
| `1` | idle | 0-3 | 4 per second | 4 / 4 = 1.00 s | loops |
| `2` | walk | 4-7 | 12 per second | 4 / 12 = 0.33 s | loops |
| `3` | hurt | 8-11 | 8 per second | 4 / 8 = 0.50 s | plays once |

## Two ways to reach the end

A walk goes round and round: after its last picture comes the first one again. This is a **loop**. Being hurt happens once: after the last picture the animation is *over*, and the game wants to know that, for example to give control back to the player. This is a **one-shot** animation.

So the player must do two different things when its clock passes the length of the tag. A loop starts the clock over. A one-shot stops the clock on the last picture and reports "not playing any more".

## New words

| Word | Meaning |
| --- | --- |
| animation | frames shown over time |
| tag | a named frame range |
| play | start advancing time |
| stop | pause and reset time |
| elapsed | time since play started |
| frame | the current cell |
| loop | repeat the tag |
| one-shot | an animation that plays once and stops |
| length | seconds one pass of a tag takes: cells divided by speed |
| remainder | what is left after taking away whole passes |

## The code

```text
src/
  main.c   <- entry point
  game.h   <- window size and game_run
  anim.h   <- An animation player for sheet tags
  anim.c   <- An animation player for sheet tags
  sheet.h  <- Header for sprite sheet metadata
  sheet.c  <- Sprite sheet metadata
  game.c   <- the demo window
tests/anim_test.c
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

#include "sheet.h"
#include <stdbool.h>

/**
 * @brief An animation player
 */
typedef struct {
  const sheet_t *sheet; // Source sheet.
  int tag;              // Tag index.
  float time;           // Elapsed time.
  bool playing;         // Playing flag.
} anim_t;

/**
 * @brief Start an animation
 *
 * @param a anim
 * @param s sheet
 * @param tag tag index
 * @return none
 */
void anim_init(anim_t *a, const sheet_t *s, int tag);

/**
 * @brief Play the animation
 *
 * @param a anim
 * @return none
 */
void anim_play(anim_t *a);

/**
 * @brief Stop the animation
 *
 * @param a anim
 * @return none
 */
void anim_stop(anim_t *a);

/**
 * @brief Advance time, stopping a one-shot tag on its last frame
 *
 * @param a anim
 * @param dt seconds
 * @return none
 */
void anim_update(anim_t *a, float dt);

/**
 * @brief How long a tag lasts
 *
 * @param s sheet, may be NULL
 * @param tag tag index
 * @return seconds for one pass, or 0 when the tag cannot play
 */
float anim_length(const sheet_t *s, int tag);

/**
 * @brief Current frame
 *
 * @param a anim
 * @return frame index
 */
int anim_frame(const anim_t *a);

/**
 * @brief Whether it is playing
 *
 * @param a anim
 * @return true when playing
 */
bool anim_playing(const anim_t *a);

#endif // ANIM_H
```

```c
// src/anim.c
#include "anim.h"
#include <math.h>
#include <stddef.h>

void anim_init(anim_t *a, const sheet_t *s, int tag) {
  a->sheet = s;
  a->tag = tag;
  a->time = 0.0f;
  a->playing = false;
}

void anim_play(anim_t *a) { a->playing = true; }

void anim_stop(anim_t *a) {
  a->playing = false;
  a->time = 0.0f;
}

float anim_length(const sheet_t *s, int tag) {
  if (s == NULL || tag < 0 || tag >= s->tag_count || s->tags[tag].fps <= 0.0f)
    return 0.0f;
  return (float)s->tags[tag].count / s->tags[tag].fps;
}

/**
 * @brief Keep the time inside one pass of the tag
 *
 * @param a anim with a positive length
 * @param length seconds for one pass
 * @return none
 */
static void end_pass(anim_t *a, float length) {
  if (a->sheet->tags[a->tag].loop) {
    a->time = fmodf(a->time, length);
    return;
  }
  a->time = length;
  a->playing = false;
}

void anim_update(anim_t *a, float dt) {
  if (!a->playing)
    return;
  a->time += dt;
  float length = anim_length(a->sheet, a->tag);
  if (length > 0.0f && a->time >= length)
    end_pass(a, length);
}

int anim_frame(const anim_t *a) {
  if (a->sheet == NULL)
    return 0;
  return sheet_frame(a->sheet, a->tag, a->time);
}

bool anim_playing(const anim_t *a) { return a->playing; }
```

```c
// src/sheet.h
#ifndef SHEET_H
#define SHEET_H

#include "raylib.h"
#include <stdbool.h>

// Maximum tags and name length.
#define TAG_MAX 4
#define TAG_NAME 16

/**
 * @brief A named range of frames
 */
typedef struct {
  char name[TAG_NAME]; // Tag name.
  int first;           // First frame.
  int count;           // Frames.
  float fps;           // Frames per second.
  bool loop;           // Repeat or stop at the end.
} tag_t;

/**
 * @brief A sprite sheet and its tags
 */
typedef struct {
  int frame_w, frame_h; // Cell size.
  int columns;          // Cells per row.
  int count;            // Cells.
  tag_t tags[TAG_MAX];  // Tags.
  int tag_count;        // Tags defined.
} sheet_t;

/**
 * @brief Describe a sheet
 *
 * @param s sheet
 * @param frame_w cell width
 * @param frame_h cell height
 * @param columns cells per row, at least 1
 * @param count cells
 * @return none
 */
void sheet_init(sheet_t *s, int frame_w, int frame_h, int columns, int count);

/**
 * @brief Add a named tag
 *
 * @param s sheet
 * @param name tag name
 * @param first first frame
 * @param count frames
 * @param fps playback rate
 * @param loop repeat or stop
 * @return tag index, or -1 when full or invalid
 */
int sheet_add_tag(sheet_t *s, const char *name, int first, int count, float fps,
                  bool loop);

/**
 * @brief Source rectangle of one frame
 *
 * @param s sheet
 * @param frame frame index
 * @return rectangle, empty when out of range
 */
Rectangle sheet_rect(const sheet_t *s, int frame);

/**
 * @brief Find a tag by name
 *
 * @param s sheet
 * @param name tag name
 * @return index, or -1
 */
int sheet_find(const sheet_t *s, const char *name);

/**
 * @brief Frame shown by a tag at a time
 *
 * @param s sheet
 * @param tag tag index
 * @param time seconds since the tag started
 * @return absolute frame index
 */
int sheet_frame(const sheet_t *s, int tag, float time);

#endif // SHEET_H
```

```c
// src/sheet.c
#include "sheet.h"
#include <stdio.h>
#include <string.h>

void sheet_init(sheet_t *s, int frame_w, int frame_h, int columns, int count) {
  s->frame_w = frame_w, s->frame_h = frame_h;
  s->columns = columns > 0 ? columns : 1;
  s->count = count;
  s->tag_count = 0;
}

/**
 * @brief Fill one tag, copying the name
 *
 * @param t tag
 * @param name tag name
 * @param first first frame
 * @param count frames
 * @param fps playback rate
 * @param loop repeat or stop
 * @return none
 */
static void set_tag(tag_t *t, const char *name, int first, int count, float fps,
                    bool loop) {
  *t = (tag_t){"", first, count, fps, loop};
  snprintf(t->name, TAG_NAME, "%s", name);
}

/**
 * @brief Whether a frame range lies inside the sheet
 *
 * @param s sheet
 * @param first first frame
 * @param count frames
 * @return true when every frame exists
 */
static bool in_sheet(const sheet_t *s, int first, int count) {
  return first >= 0 && count > 0 && count <= s->count - first;
}

int sheet_add_tag(sheet_t *s, const char *name, int first, int count, float fps,
                  bool loop) {
  if (s->tag_count >= TAG_MAX || name == NULL || !in_sheet(s, first, count))
    return -1;
  set_tag(&s->tags[s->tag_count], name, first, count, fps, loop);
  return s->tag_count++;
}

Rectangle sheet_rect(const sheet_t *s, int frame) {
  if (frame < 0 || frame >= s->count)
    return (Rectangle){0};
  int x = frame % s->columns, y = frame / s->columns;
  return (Rectangle){(float)(x * s->frame_w), (float)(y * s->frame_h),
                     (float)s->frame_w, (float)s->frame_h};
}

int sheet_find(const sheet_t *s, const char *name) {
  for (int i = 0; i < s->tag_count; ++i)
    if (strcmp(s->tags[i].name, name) == 0)
      return i;
  return -1;
}

/**
 * @brief Frame offset within a tag, wrapping or clamping
 *
 * @param t tag
 * @param n elapsed frame count
 * @return offset in 0..count-1
 */
static int wrap_frame(const tag_t *t, int n) {
  if (t->loop)
    return n % t->count;
  return n < t->count ? n : t->count - 1;
}

int sheet_frame(const sheet_t *s, int tag, float time) {
  if (tag < 0 || tag >= s->tag_count || s->tags[tag].fps <= 0.0f)
    return 0;
  const tag_t *t = &s->tags[tag];
  return t->first + wrap_frame(t, time > 0.0f ? (int)(time * t->fps) : 0);
}
```

```c
// src/game.c
#include "anim.h"
#include "game.h"
#include "raylib.h"
#include "sheet.h"

// Title shown at the top of the window.
#define TITLE "Animation Tags"
// Key help shown at the bottom.
#define KEYS "1 idle  2 walk  3 hurt (once)  Space stop  Esc quit"

// Side of one cell in pixels.
#define CELL 32
// Cells per row, one row per tag.
#define COLUMNS 4
// Size on screen compared with the sheet.
#define ZOOM 5

// The sheet, its picture and the animation.
static sheet_t sh;
static Texture2D tex;
static anim_t an;

/**
 * @brief Paint one 32x32 figure whose feet move with the frame
 *
 * @param img sheet image
 * @param i cell index
 * @return none
 */
static void paint_cell(Image *img, int i) {
  static const Color colors[] = {SKYBLUE, LIME, ORANGE};
  int x = i % COLUMNS * CELL, y = i / COLUMNS * CELL, step = i % COLUMNS;
  int lift = i / COLUMNS == 1 ? step % 2 * 3 : step / 2;
  ImageDrawRectangle(img, x + 10, y + 6 + lift, 12, 16, colors[i / COLUMNS]);
  ImageDrawRectangle(img, x + 9 + step, y + 22 + lift, 4, 8 - lift, DARKGRAY);
  ImageDrawRectangle(img, x + 19 - step, y + 22 + lift, 4, 8 - lift, DARKGRAY);
}

/**
 * @brief Build the sheet picture in memory
 *
 * @param none
 * @return none
 */
static void paint_sheet(void) {
  Image img = GenImageColor(COLUMNS * CELL, 3 * CELL, BLANK);
  for (int i = 0; i < 3 * COLUMNS; ++i)
    paint_cell(&img, i);
  tex = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Start a tag from its first frame
 *
 * @param tag tag index
 * @return none
 */
static void start(int tag) {
  anim_init(&an, &sh, tag);
  anim_play(&an);
}

/**
 * @brief Describe the sheet and start the idle tag
 *
 * @param none
 * @return none
 */
static void setup(void) {
  paint_sheet();
  sheet_init(&sh, CELL, CELL, COLUMNS, 3 * COLUMNS);
  sheet_add_tag(&sh, "idle", 0, 4, 4.0f, true);
  sheet_add_tag(&sh, "walk", 4, 4, 12.0f, true);
  sheet_add_tag(&sh, "hurt", 8, 4, 8.0f, false);
  start(0);
}

/**
 * @brief Read the keys and advance the animation
 *
 * @param none
 * @return none
 */
static void update(void) {
  for (int tag = 0; tag < sh.tag_count; ++tag)
    if (IsKeyPressed(KEY_ONE + tag))
      start(tag);
  if (IsKeyPressed(KEY_SPACE))
    anim_stop(&an);
  anim_update(&an, GetFrameTime());
}

/**
 * @brief Draw the whole sheet with a box around the current frame
 *
 * @param src rectangle of the current frame
 * @return none
 */
static void draw_sheet(Rectangle src) {
  DrawTextureEx(tex, (Vector2){440, 110}, 0.0f, 2.0f, WHITE);
  DrawRectangleLines(440, 110, tex.width * 2, tex.height * 2, LIGHTGRAY);
  DrawRectangleLinesEx((Rectangle){440 + src.x * 2, 110 + src.y * 2,
                                   src.width * 2, src.height * 2},
                       2, MAROON);
}

/**
 * @brief Draw the tag, frame and time
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  const char *name = sh.tags[an.tag].name;
  const char *state = anim_playing(&an) ? "playing" : "stopped";
  DrawText(TextFormat("%s  frame %d", name, anim_frame(&an)), 40, 340, 20,
           DARKGRAY);
  DrawText(TextFormat("%s  time %.2f s", state, an.time), 40, 370, 20, GRAY);
}

/**
 * @brief Draw the current frame large, the sheet and the status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  Rectangle src = sheet_rect(&sh, anim_frame(&an));
  Rectangle dst = {120, 120, CELL * ZOOM, CELL * ZOOM};
  DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
  draw_sheet(src);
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
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA8");
  setup();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xA8-animation-tags
make run
```

You see the current frame large on the left and the whole sheet on the right, with a red box around the frame in use. Press `3`: the box runs through the bottom row once, the text changes to `stopped`, and the time stays at 0.50 s. Press `2`: the box circles in the middle row for as long as you like.

## Line by line

### `anim_init`, `anim_play` and `anim_stop`

```c
void anim_init(anim_t *a, const sheet_t *s, int tag) {
  a->sheet = s;
  a->tag = tag;
  a->time = 0.0f;
  a->playing = false;
}
```

The player remembers *which* sheet and *which* tag, sets its clock to 0 seconds and waits. `const sheet_t *` is a pointer: the player looks at the sheet but does not own a copy, so the sheet must stay alive as long as the player does.

```c
void anim_stop(anim_t *a) {
  a->playing = false;
  a->time = 0.0f;
}
```

Stopping also turns the clock back to 0, so the next play starts at the first picture and not in the middle.

### `anim_length`

```c
float anim_length(const sheet_t *s, int tag) {
  if (s == NULL || tag < 0 || tag >= s->tag_count || s->tags[tag].fps <= 0.0f)
    return 0.0f;
  return (float)s->tags[tag].count / s->tags[tag].fps;
}
```

The first two lines refuse questions without an answer: no sheet, a tag number that does not exist, or a speed of 0, which would mean dividing by zero. The answer is then 0 seconds. Otherwise 4 cells at 8 per second take 4 / 8 = 0.5 seconds. `(float)` turns the whole number 4 into 4.0 so the division keeps its fraction.

### `anim_update`

```c
void anim_update(anim_t *a, float dt) {
  if (!a->playing)
    return;
  a->time += dt;
  float length = anim_length(a->sheet, a->tag);
  if (length > 0.0f && a->time >= length)
    end_pass(a, length);
}
```

`dt` is the time since the last game frame, about 0.0167 seconds at 60 frames per second. A stopped player leaves at once. A playing one moves its clock and asks whether the clock has passed the end of the tag. The check `length > 0.0f` protects against the "no answer" value from above.

### `end_pass`

```c
static void end_pass(anim_t *a, float length) {
  if (a->sheet->tags[a->tag].loop) {
    a->time = fmodf(a->time, length);
    return;
  }
  a->time = length;
  a->playing = false;
}
```

For a loop, `fmodf` keeps the **remainder**. Say `walk` takes 0.33 s and the clock reads 0.35 s: one whole pass is over and 0.02 s of the next one has gone by. `fmodf(0.35, 0.33)` is 0.02. Setting the clock to 0 instead would throw those 0.02 s away on every pass, and the walk would run slightly slow.

For a one-shot, the clock is set to exactly the length and `playing` becomes `false`. The clock is not reset, because the last picture must stay on screen.

### `anim_frame`

```c
int anim_frame(const anim_t *a) {
  if (a->sheet == NULL)
    return 0;
  return sheet_frame(a->sheet, a->tag, a->time);
}
```

The sheet does the arithmetic. For `hurt` at 0.30 s it computes 0.30 x 8 = 2.4, cuts it to 2, and adds the first cell, 8: cell 10. At 0.50 s it gets 4, but the tag has only pictures 0 to 3, so a one-shot is held at 3: cell 11.

### The demo

```c
static void paint_cell(Image *img, int i) {
  static const Color colors[] = {SKYBLUE, LIME, ORANGE};
  int x = i % COLUMNS * CELL, y = i / COLUMNS * CELL, step = i % COLUMNS;
  int lift = i / COLUMNS == 1 ? step % 2 * 3 : step / 2;
  ImageDrawRectangle(img, x + 10, y + 6 + lift, 12, 16, colors[i / COLUMNS]);
  ImageDrawRectangle(img, x + 9 + step, y + 22 + lift, 4, 8 - lift, DARKGRAY);
  ImageDrawRectangle(img, x + 19 - step, y + 22 + lift, 4, 8 - lift, DARKGRAY);
}
```

`paint_cell` draws one figure into an `Image`, a picture in ordinary memory. Cell 6 has `x = 6 % 4 * 32 = 64` and `y = 6 / 4 * 32 = 32`: third column, second row. `step` moves the two feet apart so you can see the frames change.

```c
static void paint_sheet(void) {
  Image img = GenImageColor(COLUMNS * CELL, 3 * CELL, BLANK);
  for (int i = 0; i < 3 * COLUMNS; ++i)
    paint_cell(&img, i);
  tex = LoadTextureFromImage(img);
  UnloadImage(img);
}
```

All 12 cells are painted, then `LoadTextureFromImage` copies the picture to the graphics card, where drawing is fast. The copy in ordinary memory is no longer needed and is released.

```c
static void draw_body(void) {
  Rectangle src = sheet_rect(&sh, anim_frame(&an));
  Rectangle dst = {120, 120, CELL * ZOOM, CELL * ZOOM};
  DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
  draw_sheet(src);
  draw_status();
}
```

`sheet_rect` gives the 32x32 piece of the sheet for the current cell. `DrawTexturePro` copies that piece (`src`) into a larger rectangle on screen (`dst`), five times as big.

## Under the hood

- **Why keep the clock small?** A `float` has about 7 digits. After a day of adding up seconds, the clock would read around 86400 and steps of 0.0167 would lose accuracy. Because a loop keeps only the remainder, the clock of `walk` never passes 0.33.
- **Time, not frame counting.** Adding 1 per game frame would make the animation twice as fast on a 120 Hz screen. Adding seconds gives the same speed on every machine.
- **A long pause.** If the program hangs for 5 seconds, `dt` is 5. The remainder still lands inside the tag, and a one-shot still ends exactly on its last picture.
- **`fmodf`** lives in the C math library. On macOS it is always available; on Linux the raylib link flags bring it in with `-lm`.
- **Texture filtering** is raylib's default, nearest pixel, so the enlarged figure keeps its sharp squares.

## Testing

`make test` runs `tests/anim_test.c`. It opens no window, because the player never touches the screen:

- a new player is stopped on the first cell, play and stop change the flag
- time advances the frame, and a player without a sheet answers frame 0
- a tag of 4 cells at 8 per second is 0.5 s long
- a one-shot updated by 5 seconds has stopped and shows its last cell
- a loop updated by 0.55 s still plays and shows its first cell again
- after 100 updates the clock of a loop is still below its length

The one-shot test is the one that caught a real mistake: an earlier version of this module kept saying "playing" forever.

## Common mistakes

- **Tracking frames instead of time.** Durations are lost.
- **No reset on stop.** Replay starts mid-tag.
- **Updating while stopped.** Time drifts.
- **Animation math in game code.** Rules scatter.
- **No null guard.** A missing sheet crashes.
- **Hard-coded frame counts.** Tags cannot change.
- **Mixing anim and renderer.** The module grows.
- **No tests.** Playback breaks silently.

## Checkpoint

1. Run `make test`. It prints the compile line and no error.
2. Run `make run` and press `3`. The status must end as `stopped  time 0.50 s` on `frame 11`.
3. Press `2` and wait ten seconds. The time must never go above 0.33 s.
4. Change the speed of `walk` in `setup` from `12.0f` to `2.0f` and run again. One round now takes 2 seconds.

## Exercises

1. Without running anything: which cell does `walk` show at 0.20 s?
2. Add `anim_pause` that stops the clock without turning it back, so play continues from the same picture.
3. Add a `speed` field so 0.5 plays at half speed.
4. When `hurt` ends, start `idle` automatically in the demo.
5. Add a "ping-pong" tag that plays forward and then backward.

## Answers

1. 0.20 x 12 = 2.4, cut to 2, plus the first cell 4: cell 6.
2. Set only `playing` to `false` and leave `time` alone. `anim_play` already continues from the stored time.
3. Add `float speed;`, set it to `1.0f` in `anim_init` and write `a->time += dt * a->speed;` in `anim_update`.
4. In `update`, after `anim_update`: if `an.tag == 2 && !anim_playing(&an)`, call `start(0)`.
5. A pass of 4 cells becomes 0 1 2 3 2 1, so 6 steps long. For step `n` from 0 to 5, use `n` when it is below 4 and `6 - n` otherwise.

## What you learned

- An animation is a clock plus a tag.
- The length of a tag is its cell count divided by its speed.
- A loop keeps the remainder, so no time is lost.
- A one-shot stops on its last picture and says so.
- Stop turns the clock back, end of a one-shot does not.
- The sheet turns time into a cell, the player owns the time.

## Next

[Lesson 0xA9 - Sheet Packing](chapter-0xA9-sheet-packing.md): place many pictures of different sizes on one sheet without overlap.
