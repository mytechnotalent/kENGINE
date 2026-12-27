# Lesson 0xA3 - Weapons

> **Before you start:** [Lesson 0xA2 - Enemy Sheet](chapter-0xA2-enemy-sheet.md)
>
> **Goal:** the weapon at the bottom of the screen. A shotgun with four large frames: at rest, flash, kick, settle. Its picture is computed from the cooldown, so it can never show "ready" while it is not.
>
> **Files:** [`lessons/0xA3-weapons/`](../lessons/0xA3-weapons/)

Controls: `Space` fire, `Esc` quit.

By the end you will be able to explain how one number drives both the rule and the picture, why the firing signal lasts for one frame only, why the order of update and fire matters, and where a weapon belongs on the screen.

## What you need

- Lesson `0xA2` (enemy sheet) finished
- Lesson `0x81` (weapon framework) for the idea of a cooldown
- `clang-format` for the format check

## Four large pictures

`assets/shotgun.png` is one row of four frames, each 512 x 256 pixels:

| Frame | Picture |
| --- | --- |
| 0 | at rest |
| 1 | flash, gun pushed down 44 pixels |
| 2 | 28 pixels down, no flash |
| 3 | 12 pixels down, almost back |

The frame stands at the bottom of the screen, in the middle: `x = (800 - 512) / 2 = 144` and `y = 450 - 256 = 194`. The hand runs off the lower edge, so it looks like your own.

## One clock for rule and picture

The shotgun fires twice per second. After a shot the **cooldown** is 0.5 seconds and runs down to 0. During that time it cannot fire. During that time the picture moves, too. So why have two clocks?

```c
int weapon_frame(const weapon_t *w) {
  int last = w->frame_count - 1;
  if (weapon_ready(w) || last == 0)
    return 0;
  float done = 1.0f - w->cooldown * w->fire_rate;
  int frame = 1 + (int)(done * (float)last);
  return frame > last ? last : frame;
}
```

`done` tells how much of the cooldown is over, from 0 to 1. Three frames share it:

| time after the shot | cooldown | `done` | `1 + (int)(done * 3)` |
| --- | --- | --- | --- |
| 0.00 s | 0.50 | 0.00 | 1 |
| 0.11 s | 0.39 | 0.22 | 1 |
| 0.22 s | 0.28 | 0.44 | 2 |
| 0.33 s | 0.17 | 0.66 | 2 |
| 0.44 s | 0.06 | 0.88 | 3 |
| 0.55 s | 0.00 | ready | 0 |

An earlier version kept a separate frame counter that moved one step per *shot*. The gun showed the flash until the next shot, and never came back to rest. Now the frame is not stored at all. It is computed from the cooldown when somebody asks, so the two cannot disagree.

## A signal for one frame

Other parts want to know "was a shot fired *now*?": the sound, the damage, the flash of light. `firing` answers that. It becomes true in `weapon_fire` and false in the next `weapon_update`.

That makes the order in the game important:

```c
static void update(void) {
  weapon_update(&w, GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    weapon_fire(&w);
  if (w.firing)
    ++shots;
}
```

First time passes, then the trigger is read. The other way around, the update would clear the signal in the same frame in which it was set, and nobody would ever see it. If the signal stayed on for the whole cooldown, one shot would be counted 30 times.

## New words

| Word | Meaning |
| --- | --- |
| cooldown | the time until the next shot |
| fire rate | shots per second; 1 divided by it is the cooldown |
| recoil | the kick that pushes the gun back |
| muzzle flash | the light at the end of the barrel |
| derived value | a value computed from another one instead of being stored |
| signal | a flag that is true for one frame |

## The code

```
assets/
  kengine.gpl      <- the palette from 0xA0
  pix.lua          <- drawing helpers from 0xA1
  shotgun.lua      <- draws the shotgun
  shotgun.aseprite <- 4 frames
  shotgun.png      <- the strip the game loads
src/
  main.c           <- entry point
  game.c           <- trigger and drawing
  game.h
  weapon.c         <- cooldown, signal, frame
  weapon.h
tests/
  weapon_test.c    <- the whole animation, refused shots, the image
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
// src/weapon.h
#ifndef WEAPON_H
#define WEAPON_H

#include <stdbool.h>

/**
 * @brief Weapon state: the frame follows from the cooldown
 */
typedef struct {
  int frame_count; // Frames in the sheet, frame 0 at rest.
  float fire_rate; // Shots per second.
  float cooldown;  // Seconds until ready.
  bool firing;     // True from a shot until the next update.
} weapon_t;

/**
 * @brief Set up a weapon, ready to fire
 *
 * @param w weapon
 * @param frames frames in the sheet, at least 1
 * @param rate shots per second, above 0
 * @return none
 */
void weapon_init(weapon_t *w, int frames, float rate);

/**
 * @brief Fire when ready
 *
 * @param w weapon
 * @return true when a shot was fired
 */
bool weapon_fire(weapon_t *w);

/**
 * @brief Let time pass and end the firing signal
 *
 * @param w weapon
 * @param dt seconds
 * @return none
 */
void weapon_update(weapon_t *w, float dt);

/**
 * @brief Frame to draw
 *
 * @param w weapon
 * @return 0 at rest, then 1 to the last frame during the cooldown
 */
int weapon_frame(const weapon_t *w);

/**
 * @brief Whether the weapon can fire
 *
 * @param w weapon
 * @return true when the cooldown is over
 */
bool weapon_ready(const weapon_t *w);

#endif // WEAPON_H
```

```c
// src/weapon.c
#include "weapon.h"

void weapon_init(weapon_t *w, int frames, float rate) {
  w->frame_count = frames > 0 ? frames : 1;
  w->fire_rate = rate > 0.0f ? rate : 1.0f;
  w->cooldown = 0.0f;
  w->firing = false;
}

bool weapon_fire(weapon_t *w) {
  if (!weapon_ready(w))
    return false;
  w->cooldown = 1.0f / w->fire_rate;
  w->firing = true;
  return true;
}

void weapon_update(weapon_t *w, float dt) {
  w->firing = false;
  w->cooldown -= dt;
  if (w->cooldown < 0.0f)
    w->cooldown = 0.0f;
}

int weapon_frame(const weapon_t *w) {
  int last = w->frame_count - 1;
  if (weapon_ready(w) || last == 0)
    return 0;
  float done = 1.0f - w->cooldown * w->fire_rate;
  int frame = 1 + (int)(done * (float)last);
  return frame > last ? last : frame;
}

bool weapon_ready(const weapon_t *w) { return w->cooldown <= 0.0f; }
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include "weapon.h"

// Frame size of assets/shotgun.png, 4 frames in one row.
#define FRAME_W 512
#define FRAME_H 256

// The weapon.
static weapon_t w;
// The sheet image.
static Texture2D tex;
// Shots fired.
static int shots;

/**
 * @brief Let time pass first, then fire, so the shot is visible this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  weapon_update(&w, GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    weapon_fire(&w);
  if (w.firing)
    ++shots;
}

/**
 * @brief Draw the current frame at the bottom center of the screen
 *
 * @param none
 * @return none
 */
static void draw_weapon(void) {
  Rectangle from = {(float)(weapon_frame(&w) * FRAME_W), 0, FRAME_W, FRAME_H};
  Vector2 at = {(SCREEN_W - FRAME_W) / 2.0f, SCREEN_H - FRAME_H};
  DrawTextureRec(tex, from, at, WHITE);
}

/**
 * @brief Draw the state in numbers
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  DrawText(TextFormat("frame %d", weapon_frame(&w)), 20, 80, 20, DARKGRAY);
  DrawText(TextFormat("shots %d", shots), 20, 110, 20, DARKGRAY);
  DrawText(weapon_ready(&w) ? "ready" : "cooldown", 20, 140, 20, DARKGRAY);
  DrawText("Space fire   Esc quit", 20, 400, 16, GRAY);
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
  DrawText("Weapon", 20, 30, 36, MAROON);
  draw_weapon();
  draw_status();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA3: Weapons");
  tex = LoadTexture("assets/shotgun.png");
  weapon_init(&w, 4, 2.0f), SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
```

The art is finished and lies in `assets/`, so you do not need Aseprite to run the lesson. With Aseprite installed, `make art` draws it again:

```sh
make art
```

`-b` means batch: Aseprite works without opening a window. On another system give the path yourself: `make art ASEPRITE=aseprite`.

## Build and run

```sh
cd lessons/0xA3-weapons
make run
```

Press `Space`: flash, kick, and the gun settles. Press it quickly several times: the counter rises at most twice per second. Under the counter you read "cooldown" exactly as long as the picture moves.

## Line by line

### `weapon_t`

There is no `frame` in it. What can be computed is not stored.

### `weapon_init`

Refuses nonsense: fewer than one frame becomes one, and a fire rate of 0 becomes 1, because the cooldown is `1 / rate`.

### `weapon_fire`

Not ready: answer false and touch nothing. Ready: start the cooldown, set the signal, answer true. An earlier version cleared `firing` when a shot was refused. A second press in the same frame then erased a real shot.

### `weapon_update`

Clears the signal, runs the cooldown down and stops it at 0. A single long frame cannot make it negative.

### `weapon_frame`

Explained above. The last line guards the end: when almost no cooldown is left, rounding could give frame 4, which does not exist.

### `weapon_ready`

One question, one place. Fire, frame and the text on the screen all ask it.

### `draw_weapon`

The source rectangle starts at `frame * 512`. `DrawTextureRec` draws at the original size.

## Under the hood

- **Pixels at their size.** A 512-pixel picture on an 800-pixel window is not scaled. In a larger window you scale by whole numbers, so every pixel stays a square.
- **`float` and the last moment.** After five steps of 0.1 the cooldown may be 0.00000003 instead of 0. The guard in `weapon_frame` shows frame 3 for one more picture, and nobody notices. The test uses steps of 0.11 to stay away from this edge.
- **More than one shot per frame.** A machine gun with 100 shots per second fires more often than the screen changes. Then a counter `shots` has to replace the signal.
- **Bobbing.** While walking, move the gun by `sin(time * 8) * 6` pixels. It is drawn only; the rules do not know about it.
- **Two versions in this book.** `0x81` has weapons with ammunition and switching. This one handles the picture only.

## Testing

`make test` runs `tests/weapon_test.c`:

- a new weapon is ready, silent and shows frame 0
- steps of 0.11 seconds show 1, 1, 2, 2, 3, 0
- the signal is on after the shot and off after the next update, although the cooldown still runs
- a refused shot changes neither the signal nor the cooldown
- a weapon with nonsense settings still works
- the PNG is 2048 x 256

## Common mistakes

- **One frame per shot.** The gun stays in the middle of its kick.
- **Update after the trigger.** The signal is cleared before anybody saw it.
- **A signal for the whole cooldown.** One shot sounds 30 times.
- **Storing the frame and the cooldown.** One of them is changed and the other forgotten.
- **A gap below the gun.** The picture must reach the lower edge in every frame, the kicked ones included.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Half a second after a shot the gun is at rest again.
- Holding `Space` fires once, because `IsKeyPressed` reports the key only when it goes down.
- Exchange the first two steps in `update`: the shot counter stays at 0. Put them back.
- `make test` prints no assertion message.

## Exercises

1. Compute the frame 0.2 seconds after a shot.
2. Fire as long as the key is held.
3. Play a sound.
4. Show the flash for a shorter time.
5. Let the gun bob while walking.
6. Draw a pistol.
7. Light up the room.
8. Scale for a large window.

## Answers

1. The cooldown is 0.3, `done = 1 - 0.3 * 2 = 0.4`, `1 + (int)(0.4 * 3) = 1 + 1 = 2`.
2. Use `IsKeyDown`. The cooldown keeps the rate at two shots per second.
3. When `w.firing` is true, call `PlaySound`. It plays once per shot, because the signal lasts one frame.
4. Give the frames different shares: frame 1 while `done < 0.15`, frame 2 below 0.6, then frame 3.
5. Add `(int)(sinf((float)GetTime() * 8.0f) * 6.0f)` to y, plus 6 so that no gap opens below.
6. Copy `shotgun.lua`, draw one barrel, export `pistol.png` and use `weapon_init(&w, 4, 4.0f)`.
7. While `weapon_frame(&w) == 1`, draw a yellow rectangle with an alpha of 0.15 over the whole screen, below the gun.
8. `int k = GetScreenHeight() / 450;` and `DrawTexturePro` with a target of `512 * k` by `256 * k`.

## What you learned

- One clock is enough for the rule and the picture.
- Computed values cannot disagree with their source.
- A signal is true for exactly one frame, and the order of the calls decides who sees it.
- A refused action changes nothing.
- A weapon picture stands at the bottom center and runs off the edge.

## Next

[Lesson 0xA4 - HUD](chapter-0xA4-hud.md): real icons, and a layout that a test can check.
