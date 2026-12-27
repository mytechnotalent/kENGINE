# Lesson 0x93 - HUD and Status Bar

> **Before you start:** [Lesson 0x92 - Boss Fight](chapter-0x92-boss-fight.md)
>
> **Goal:** the player's readout. A status bar shows health, armor and ammo; a crosshair gives aim; a low-health tint darkens the screen. The tint curve, the bar geometry and the player's numbers are tested; the demo walks a square over gray shapes.
>
> **Files:** [`lessons/0x93-hud-and-status-bar/`](../lessons/0x93-hud-and-status-bar/)

Controls: `WASD` move, `Space` hurt 12, `H` heal 10, `G` armor 25, `F` 5 shells, `Esc` exits.

By the end you will be able to explain why the HUD is presentation over state, how a value becomes a bar width, how a tint curve maps health to a multiplier, and how a crosshair is four arms plus a dot.

## What you need

- Lessons `0x8A` (damage and armor) and `0x27` (UI widgets) finished
- `clang-format` for the format check

## State, then presentation

```c
typedef struct {
  float hp;     // Health.
  float armor;  // Armor.
  int ammo;     // Shells.
  int ammo_max; // Shell cap.
} status_t;
```

The HUD module knows nothing about the game. It receives a `status_t` and draws it. That separation is the whole point: the same `hud_status` draws the player's bar in the game, a teammate's bar in a multiplayer list, or a dummy in a test harness. The game holds the state; the HUD only reads it.

## The status bar

```c
void hud_status(const status_t *s, int x, int y) {
  DrawRectangle(x, y, HUD_W, HUD_HH, Fade(BLACK, 0.5f));
  DrawRectangleLines(x, y, HUD_W, HUD_HH, LIGHTGRAY);
  bar("HP", s->hp, x + HUD_PAD, y + 4, MAROON);
  bar("AR", s->armor, x + HUD_PAD, y + 24, DARKBLUE);
  draw_ammo(s, x + HUD_PAD, y + 46);
}
```

First a dark, half-transparent box and its outline, then two bars, then the ammo line. The frame is 240 pixels wide and 68 high. How wide is a bar?

```c
int hud_bar_width(float value, float full) {
  float frac = full > 0.0f ? Clamp(value / full, 0.0f, 1.0f) : 0.0f;
  return (int)((HUD_W - 2 * HUD_PAD) * frac);
}
```

Dividing by the cap turns any value into a fraction from 0 to 1. The space inside the frame is `240 - 2 * 4 = 232` pixels, so:

| health | fraction | bar width |
| --- | --- | --- |
| 100 | 1.0 | 232 |
| 50 | 0.5 | 116 |
| 0 | 0.0 | 0 |
| 150 | 1.5, clamped to 1.0 | 232 |

The clamp matters: without it a value over the cap would paint past the frame. The label is drawn after the bar, on top of it, so "HP" stays readable.

## The crosshair

```c
static void arm(const crosshair_t *c, Vector2 center, Vector2 dir) {
  Vector2 a = Vector2Add(center, Vector2Scale(dir, c->gap));
  Vector2 b = Vector2Add(center, Vector2Scale(dir, c->gap + c->size));
  DrawLineEx(a, b, c->thick, RED);
}

void hud_crosshair(const crosshair_t *c, int cx, int cy) {
  Vector2 center = {(float)cx, (float)cy};
  arm(c, center, (Vector2){-1, 0});
  arm(c, center, (Vector2){1, 0});
  arm(c, center, (Vector2){0, -1});
  arm(c, center, (Vector2){0, 1});
  DrawCircle(cx, cy, 1.5f, RED);
}
```

Four arms, one per direction, plus a center dot. `dir` points left, right, up or down and has length 1. With a gap of 4 and a size of 10, the right arm of a crosshair at (400, 225) runs from x = 404 to x = 414. The gap keeps the arms from crossing the center, which would hide the aim point. The color is red because the background is nearly white; a white crosshair would be invisible there.

## The low-health tint

```c
float hud_health_tint(float hp) {
  if (hp <= 25.0f)
    return 0.4f;
  if (hp <= 50.0f)
    return 0.7f;
  return 1.0f;
}
```

A step function mapping health to a screen multiplier: 1.0 above 50, 0.7 above 25 and up to 50, 0.4 at 25 and below. `hud_shade` applies it to a color:

```c
Color hud_shade(Color c, float k) {
  k = Clamp(k, 0.0f, 1.0f);
  return (Color){(unsigned char)(c.r * k), (unsigned char)(c.g * k),
                 (unsigned char)(c.b * k), c.a};
}
```

A gray of 200 with a tint of 0.7 becomes `200 * 0.7 = 140`, a darker gray. Alpha stays as it is. The demo shades the background and the gray shapes, and leaves the player and the HUD at full brightness so they stay readable. A smooth curve would be `0x24`'s lerp; steps are cheaper and read as "danger" more clearly.

## The player's numbers

Someone has to change the values the HUD shows. That is `player.c`: a position, a `status_t`, and one function per event. Every function keeps its value between 0 and the cap:

```c
void player_add_ammo(player_t *p, int shells) {
  int total = p->status.ammo + shells;
  p->status.ammo = total > p->status.ammo_max ? p->status.ammo_max : total;
}
```

With 28 shells and a cap of 30, picking up 5 gives 30, not 33. The clamp sits in the function that changes the number, so no key, pickup or enemy can forget it.

## The demo

A square moved with `WASD` over a gray world, with the status bar at the bottom left and a crosshair at the center. `Space` hurts, `H` heals, `G` adds armor, `F` adds shells. Armor is on `G` because `A` already walks left. Watch the bars and the tint respond.

## New words

| Word | Meaning |
| --- | --- |
| HUD | heads-up display |
| status bar | the health/armor/ammo readout |
| crosshair | the aim marker at the center |
| arm | one line of the crosshair |
| tint | a color multiplier applied to the screen |
| presentation | drawing, separate from state |
| fraction | value divided by its cap, 0..1 |
| gap | the empty space at the center of a crosshair |

## The code

```
src/
  main.c      <- entry point
  game.c      <- keys and drawing
  game.h
  player.c    <- position, health, armor and ammo, all kept in range
  player.h
  hud.c       <- status bar, crosshair and tint
  hud.h
tests/
  hud_test.c  <- tint, shade, bar width and the player's limits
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
// src/hud.h
#ifndef HUD_H
#define HUD_H

#include "raylib.h"

// Status bar size and the padding inside its frame, in pixels.
#define HUD_W 240
#define HUD_HH 68
#define HUD_PAD 4
// Health and armor value that fills a bar.
#define HUD_FULL 100.0f

/**
 * @brief Player status for the HUD
 */
typedef struct {
  float hp;     // Health.
  float armor;  // Armor.
  int ammo;     // Shells.
  int ammo_max; // Shell cap.
} status_t;

/**
 * @brief A crosshair
 */
typedef struct {
  float size;  // Arm length.
  float gap;   // Gap from center.
  float thick; // Line thickness.
} crosshair_t;

/**
 * @brief Width of a bar for a value, always inside the frame
 *
 * @param value current value
 * @param full value that fills the bar
 * @return width in pixels, 0 to HUD_W minus the padding
 */
int hud_bar_width(float value, float full);

/**
 * @brief Draw the status bar
 *
 * @param s status
 * @param x left
 * @param y top
 * @return none
 */
void hud_status(const status_t *s, int x, int y);

/**
 * @brief Draw a crosshair
 *
 * @param c crosshair
 * @param cx center x
 * @param cy center y
 * @return none
 */
void hud_crosshair(const crosshair_t *c, int cx, int cy);

/**
 * @brief Brightness of the world for a health value
 *
 * @param hp health
 * @return 1 when healthy, 0.7 at 50 or below, 0.4 at 25 or below
 */
float hud_health_tint(float hp);

/**
 * @brief Multiply a color by a brightness
 *
 * @param c color
 * @param k brightness, 0 to 1
 * @return darker color with the same alpha
 */
Color hud_shade(Color c, float k);

#endif // HUD_H
```

```c
// src/hud.c
#include "hud.h"
#include "raymath.h"

int hud_bar_width(float value, float full) {
  float frac = full > 0.0f ? Clamp(value / full, 0.0f, 1.0f) : 0.0f;
  return (int)((HUD_W - 2 * HUD_PAD) * frac);
}

/**
 * @brief Draw one bar with its label on top
 *
 * @param label text
 * @param value current value
 * @param x bar left
 * @param y bar top
 * @param c bar color
 * @return none
 */
static void bar(const char *label, float value, int x, int y, Color c) {
  DrawRectangle(x, y, hud_bar_width(value, HUD_FULL), 16, c);
  DrawText(label, x + 4, y + 2, 14, RAYWHITE);
}

/**
 * @brief Draw the ammo line
 *
 * @param s status
 * @param x left
 * @param y top
 * @return none
 */
static void draw_ammo(const status_t *s, int x, int y) {
  DrawText(TextFormat("ammo %d / %d", s->ammo, s->ammo_max), x + 4, y, 16,
           RAYWHITE);
}

void hud_status(const status_t *s, int x, int y) {
  DrawRectangle(x, y, HUD_W, HUD_HH, Fade(BLACK, 0.5f));
  DrawRectangleLines(x, y, HUD_W, HUD_HH, LIGHTGRAY);
  bar("HP", s->hp, x + HUD_PAD, y + 4, MAROON);
  bar("AR", s->armor, x + HUD_PAD, y + 24, DARKBLUE);
  draw_ammo(s, x + HUD_PAD, y + 46);
}

/**
 * @brief Draw one arm of the crosshair
 *
 * @param c crosshair
 * @param center middle of the screen
 * @param dir unit direction of the arm
 * @return none
 */
static void arm(const crosshair_t *c, Vector2 center, Vector2 dir) {
  Vector2 a = Vector2Add(center, Vector2Scale(dir, c->gap));
  Vector2 b = Vector2Add(center, Vector2Scale(dir, c->gap + c->size));
  DrawLineEx(a, b, c->thick, RED);
}

void hud_crosshair(const crosshair_t *c, int cx, int cy) {
  Vector2 center = {(float)cx, (float)cy};
  arm(c, center, (Vector2){-1, 0});
  arm(c, center, (Vector2){1, 0});
  arm(c, center, (Vector2){0, -1});
  arm(c, center, (Vector2){0, 1});
  DrawCircle(cx, cy, 1.5f, RED);
}

float hud_health_tint(float hp) {
  if (hp <= 25.0f)
    return 0.4f;
  if (hp <= 50.0f)
    return 0.7f;
  return 1.0f;
}

Color hud_shade(Color c, float k) {
  k = Clamp(k, 0.0f, 1.0f);
  return (Color){(unsigned char)(c.r * k), (unsigned char)(c.g * k),
                 (unsigned char)(c.b * k), c.a};
}
```

```c
// src/player.h
#ifndef PLAYER_H
#define PLAYER_H

#include "hud.h"

// Side of the player square in pixels.
#define PLAYER_SIZE 12.0f

/**
 * @brief The player: a place in the world and the values the HUD shows
 */
typedef struct {
  Vector2 pos;     // Top-left corner.
  status_t status; // Health, armor and ammo.
} player_t;

/**
 * @brief Start a player
 *
 * @param p player
 * @param pos starting corner
 * @return none
 */
void player_init(player_t *p, Vector2 pos);

/**
 * @brief Walk, staying inside the window
 *
 * @param p player
 * @param dir keys held, -1 to 1 per axis
 * @param dt seconds
 * @return none
 */
void player_move(player_t *p, Vector2 dir, float dt);

/**
 * @brief Lose health, never below zero
 *
 * @param p player
 * @param amount health lost
 * @return none
 */
void player_hurt(player_t *p, float amount);

/**
 * @brief Gain health up to the cap
 *
 * @param p player
 * @param amount health gained
 * @return none
 */
void player_heal(player_t *p, float amount);

/**
 * @brief Gain armor up to the cap
 *
 * @param p player
 * @param amount armor gained
 * @return none
 */
void player_add_armor(player_t *p, float amount);

/**
 * @brief Gain shells up to the cap
 *
 * @param p player
 * @param shells shells gained
 * @return none
 */
void player_add_ammo(player_t *p, int shells);

#endif // PLAYER_H
```

```c
// src/player.c
#include "player.h"
#include "game.h"
#include "raymath.h"

// Player speed in pixels per second.
#define SPEED 200.0f

void player_init(player_t *p, Vector2 pos) {
  p->pos = pos;
  p->status = (status_t){100.0f, 50.0f, 8, 30};
}

void player_move(player_t *p, Vector2 dir, float dt) {
  Vector2 step = Vector2Scale(Vector2Normalize(dir), SPEED * dt);
  p->pos.x = Clamp(p->pos.x + step.x, 0.0f, SCREEN_W - PLAYER_SIZE);
  p->pos.y = Clamp(p->pos.y + step.y, 0.0f, SCREEN_H - PLAYER_SIZE);
}

void player_hurt(player_t *p, float amount) {
  p->status.hp = Clamp(p->status.hp - amount, 0.0f, HUD_FULL);
}

void player_heal(player_t *p, float amount) {
  p->status.hp = Clamp(p->status.hp + amount, 0.0f, HUD_FULL);
}

void player_add_armor(player_t *p, float amount) {
  p->status.armor = Clamp(p->status.armor + amount, 0.0f, HUD_FULL);
}

void player_add_ammo(player_t *p, int shells) {
  int total = p->status.ammo + shells;
  p->status.ammo = total > p->status.ammo_max ? p->status.ammo_max : total;
}
```

```c
// src/game.c
#include "game.h"
#include "hud.h"
#include "player.h"
#include "raylib.h"

// The player.
static player_t player;

/**
 * @brief Read the movement keys
 *
 * @param none
 * @return direction, -1 to 1 per axis
 */
static Vector2 read_dir(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Read the damage and pickup keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    player_hurt(&player, 12.0f);
  if (IsKeyPressed(KEY_H))
    player_heal(&player, 10.0f);
  if (IsKeyPressed(KEY_G))
    player_add_armor(&player, 25.0f);
}

/**
 * @brief Read the ammo key
 *
 * @param none
 * @return none
 */
static void read_ammo(void) {
  if (IsKeyPressed(KEY_F))
    player_add_ammo(&player, 5);
}

/**
 * @brief Move and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  player_move(&player, read_dir(), GetFrameTime());
  read_keys();
  read_ammo();
}

/**
 * @brief Draw the world, darker when health is low
 *
 * @param k brightness, 0 to 1
 * @return none
 */
static void draw_world(float k) {
  ClearBackground(hud_shade(RAYWHITE, k));
  DrawCircle(200, 150, 30.0f, hud_shade(LIGHTGRAY, k));
  DrawCircle(600, 300, 40.0f, hud_shade(LIGHTGRAY, k));
  DrawRectangleV(player.pos, (Vector2){PLAYER_SIZE, PLAYER_SIZE}, DARKBLUE);
}

/**
 * @brief Draw the status bar and crosshair at full brightness
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  crosshair_t cross = {10.0f, 4.0f, 2.0f};
  hud_status(&player.status, 10, SCREEN_H - HUD_HH - 10);
  hud_crosshair(&cross, SCREEN_W / 2, SCREEN_H / 2);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  draw_world(hud_health_tint(player.status.hp));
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x93: HUD");
  player_init(&player, (Vector2){400, 225});
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x93-hud-and-status-bar
make run
```

Walk around, hurt yourself, watch the screen darken and the bars drop. Heal and the tint returns to full.

## Line by line

### `status_t` and `crosshair_t`

Plain values. The HUD reads them; it never owns them.

### `hud_bar_width` and `bar`

`hud_bar_width` turns a value into pixels, from 0 to 232. The check `full > 0` avoids a division by zero. `bar` fills that many pixels, 16 high, and writes the label over it.

### `draw_ammo`

One line of text, for example `ammo 8 / 30`.

### `hud_status`

Frame, two bars, ammo line. The bars start at rows 4 and 24 and the text at row 46, so all three fit in the 68 pixels.

### `arm`

One line of the crosshair, given a direction.

### `hud_crosshair`

Four arms plus the center dot.

### `hud_health_tint`

The step function mapping health to brightness. The limits use `<=`, so exactly 25 is already the darkest step.

### `hud_shade`

Multiplies red, green and blue by the tint. The clamp keeps the result between black and the original color.

### `player_init` and `player_move`

A player starts with 100 health, 50 armor and 8 of 30 shells. `player_move` gives the direction length 1 (so diagonals are not faster), scales it to 200 pixels per second, and clamps the square to the window: its left edge stays between 0 and `800 - 12 = 788`.

### `player_hurt`, `player_heal`, `player_add_armor`, `player_add_ammo`

Add or subtract, then clamp.

### The demo

`read_dir` turns four keys into a direction: `D` minus `A` is 1, 0 or -1. `read_keys` and `read_ammo` call the player functions. `draw_world` shades the background and `draw_hud` places the readout last, on top of everything.

## Under the hood

- **Presentation is not state.** The HUD module has no globals and no window state; it draws what it is given. That is what makes it testable and reusable.
- **Fraction bars.** Dividing by the cap turns any stat into a width; the same code draws health, armor, stamina or a boss bar.
- **Tint versus overlay.** Multiplying the clear color is cheap; a full-screen overlay texture is heavier but can carry a vignette.
- **Crosshair customization.** Size, gap and thickness are data, so a settings menu can change them without code.
- **Dynamic crosshair.** The gap can grow with spread (from `0x82`) so the player reads accuracy.
- **Accessibility.** A "no crosshair" or "big crosshair" option scales these numbers.
- **Layering.** The HUD draws last, over everything, at native resolution - the `0x25` render target rule.
- **Localization.** Labels like "HP" are the one place strings live; the rest of the HUD is numbers.

## Testing

`make test` runs `tests/hud_test.c` against the real `hud.c` and `player.c`:

- the tint is 1.0 at 50.1, 0.7 at 50 and 25.1, and 0.4 at 25 and 0
- shading by 0.5 halves red, green and blue and leaves alpha alone
- a full bar is 232 pixels, half is 116, and values outside 0 to 100 never leave the frame
- hurting, healing and armor stop at 0 and 100
- 28 shells plus 5 give 30
- the player stops at every edge of the window

What the tests cannot see is the look: run the demo for that.

## Common mistakes

- **Drawing the HUD before the world.** It ends up behind everything.
- **Hard-coding the cap in the bar.** Divide by the cap, then clamp.
- **One key for two actions.** If `A` walks left and also adds armor, walking left makes you invincible.
- **A crosshair with no gap.** The arms cross and obscure the aim.
- **Tint as a branch on a boolean.** Steps read better as a curve.
- **Globals in the HUD module.** It stops being reusable.
- **Drawing text with a fixed color on a tinted background.** Contrast breaks.
- **Scaling the crosshair with resolution.** It should stay in pixels.
- **Forgetting the center dot.** The aim point disappears.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Four presses of `Space` bring health to 52 and the screen is still bright; the fifth brings 40 and it darkens.
- Holding `A` walks left and the armor bar does not move.
- Pressing `F` five times stops the counter at `30 / 30`.
- No bar ever leaves its frame, and the square never leaves the window.

## Exercises

1. Add a stamina bar and a fourth color.
2. Make the crosshair gap grow with weapon spread.
3. Replace the step tint with a smooth lerp.
4. Add a compass or minimap in the corner.
5. Add a damage flash that fades over time.
6. Make the bar colors data-driven per stat.
7. Add an accessibility toggle for a larger crosshair.
8. Draw the HUD into a separate render target.

## Answers

1. Add `float stamina` to `status_t`, raise `HUD_HH` by 20 and call `bar("ST", s->stamina, x + HUD_PAD, y + 44, DARKGREEN)`; move the ammo line to row 66.
2. Build the crosshair with `gap = 4 + spread * 100`. A spread of 0.05 gives a gap of 9 pixels.
3. Return `Lerp(0.4f, 1.0f, Clamp(hp / 50.0f, 0.0f, 1.0f))`. At 25 health that is 0.7.
4. Draw a small square and place the player at `map_x + pos.x / 800 * map_w`; for a compass, draw `N` at an x that depends on the view angle.
5. Keep a `flash` timer: set it to 0.2 in `player_hurt`, subtract `dt` each frame, and draw a red rectangle over the screen with alpha `flash / 0.2 * 0.5`.
6. Make an array of `{label, color}` rows and loop over it, one row per bar.
7. Keep a `crosshair_t` for each choice, for example `{10, 4, 2}` and `{20, 8, 4}`, and switch with a key.
8. Draw into a `RenderTexture2D` of 240x68 and draw its texture each frame. Its height is flipped, so use a source rectangle with height -68. Redraw it only when a value changes.

## What you learned

- The HUD is presentation over state: it receives values, it does not own them.
- A bar is a fraction of a width, drawn the same way for any stat.
- A crosshair is four arms plus a dot, each arm a directed line.
- A tint curve maps a stat to a screen multiplier.
- Keeping the HUD module free of globals makes it reusable and testable.
- Layering and resolution rules keep the readout crisp.

## Next

[Lesson 0x94 - Menus and Screens](chapter-0x94-menus-and-screens.md): the title screen, the pause menu and the game-over screen - states for the whole game.
