# Lesson 0x8A - Damage and Armor

> **Before you start:** [Lesson 0x89 - Projectiles](chapter-0x89-projectiles.md)
>
> **Goal:** give a hit a value. Damage arrives as one number and splits between armor and health: the armor takes a configured fraction (wearing down as it does), the rest comes out of health, and nothing goes below zero. Overkill, short armor, caps and healing are all tested. The demo shows two bars taking hits and pickups.
>
> **Files:** [`lessons/0x8A-damage-and-armor/`](../lessons/0x8A-damage-and-armor/)

Controls: `Space` takes a 12-point hit, `H` heals 10, `A` adds 25 armor, `R` resets, `Esc` exits.

By the end you will be able to explain the armor split, why the absorbed share is limited by armor left, how overkill is clamped, and why a damage function returns the health actually lost.

## What you need

- Lessons `0x89` (projectiles) and `0x5A` (movers) finished
- `clang-format` for the format check

## The armor split

```c
static float absorb_hit(health_t *h, float amount) {
  float absorbed = fminf(h->armor, amount * h->absorb);
  h->armor -= absorbed;
  return absorbed;
}

float health_damage(health_t *h, float amount) {
  if (amount <= 0.0f)
    return 0.0f;
  float absorbed = absorb_hit(h, amount);
  float lost = fminf(h->hp, amount - absorbed);
  h->hp -= lost;
  return lost;
}
```

Three rules, each one line:

- **The armor's share is `amount * absorb`** - with `absorb = 0.5`, half of every hit goes to armor.
- **But only as much as the armor has left**: `fminf(h->armor, ...)`. Armor is a resource that runs out; when it does, the remainder falls through to health.
- **Health loss is `amount - absorbed`, capped by health left**: `fminf(h->hp, ...)` keeps the value from going negative on a killing blow.

Work an example: health 100, armor 100, absorb 0.5, hit for 20. Armor absorbs 10 (armor 90), health loses 10 (health 90). Hit again with armor 5: armor absorbs 5, health loses 15.

## Why return the lost health

The function reports how much health the hit actually took - not the requested damage. A caller needs the real number for a hit sound's volume, a damage number floating up, a death check, or a screen flash. On an overkill hit against 30 health with 500 damage, the return is 30, and that is the honest number to display.

The return value also makes the function easy to test: every test asserts both the state change and the reported number, so a function that changes state but lies about it fails.

## Clamping and caps

- Damage clamps at the low end: zero and negative amounts are ignored - healing has its own function.
- Health floors at zero because the loss is limited by `h->hp` before subtraction.
- Armor floors at zero for the same reason.
- Healing and armor pickups stop at the caps - `fminf(HEALTH_MAX, h->hp + amount)` - so no amount of healing exceeds full.

```c
void health_heal(health_t *h, float amount) {
  if (amount <= 0.0f)
    return;
  h->hp = fminf(HEALTH_MAX, h->hp + amount);
}
```

## Init as a clamp

```c
void health_init(health_t *h, float hp, float armor, float absorb) {
  h->hp = clampf(hp, 0.0f, HEALTH_MAX);
  h->armor = clampf(armor, 0.0f, ARMOR_MAX);
  h->absorb = clampf(absorb, 0.0f, 1.0f);
}
```

Every entry point clamps, so the struct's invariants - `0 <= hp <= max`, a fraction in `0..1` - hold no matter what the caller passes. Constructors that accept garbage but sanitize it are how invariants survive contact with real code.

## The demo

Two bars - health and armor - with the absorb fraction printed. Space hits for 12 and the background flashes red for a moment (`ColorLerp` mixes white and red; at full flash it is 30 percent red), H heals, A adds armor, R resets to 100 health and 50 armor at 50 percent absorption. Hit until the armor bar empties: the same 12-point hit starts costing more health once the armor is gone, and the printed numbers show the split.

## New words

| Word | Meaning |
| --- | --- |
| absorb | the armor's share of a hit |
| overkill | damage beyond what is left |
| clamp | force into a range |
| invariant | a property that always holds |
| resource | something spent by use, like armor |
| fallthrough | the remainder reaching health |
| cap | the maximum value |
| honest return | reporting what happened, not what was asked |

## The code

```
src/
  main.c      <- entry point
  game.c      <- bars, hits and pickups
  game.h
  health.c    <- the split and the caps
  health.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  health_test.c <- init, no armor, armor, short armor, overkill, ignored,
                    caps, fraction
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
// src/health.h
#ifndef HEALTH_H
#define HEALTH_H

#include <stdbool.h>

// Caps for health and armor.
#define HEALTH_MAX 100.0f
#define ARMOR_MAX 100.0f

/**
 * @brief Health and the armor that absorbs part of each hit
 */
typedef struct {
  float hp;     // Health left.
  float armor;  // Armor left.
  float absorb; // Fraction of damage armor takes, 0..1.
} health_t;

/**
 * @brief Start at the given values, clamped to the caps
 *
 * @param h health
 * @param hp health
 * @param armor armor
 * @param absorb fraction the armor takes
 * @return none
 */
void health_init(health_t *h, float hp, float armor, float absorb);

/**
 * @brief Apply a hit, armor first
 *
 * @param h health
 * @param amount damage
 * @return health actually lost
 */
float health_damage(health_t *h, float amount);

/**
 * @brief Restore health up to the cap
 *
 * @param h health
 * @param amount health gained
 * @return none
 */
void health_heal(health_t *h, float amount);

/**
 * @brief Pick up armor up to the cap
 *
 * @param h health
 * @param amount armor gained
 * @return none
 */
void health_add_armor(health_t *h, float amount);

/**
 * @brief Health as a fraction of its cap
 *
 * @param h health
 * @return 0..1
 */
float health_fraction(const health_t *h);

/**
 * @brief Whether health has run out
 *
 * @param h health
 * @return true at zero
 */
bool health_dead(const health_t *h);

#endif // HEALTH_H
```

```c
// src/health.c
#include "health.h"
#include <math.h>

/**
 * @brief Clamp a value between two limits
 *
 * @param v value
 * @param lo lowest
 * @param hi highest
 * @return clamped value
 */
static float clampf(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

void health_init(health_t *h, float hp, float armor, float absorb) {
  h->hp = clampf(hp, 0.0f, HEALTH_MAX);
  h->armor = clampf(armor, 0.0f, ARMOR_MAX);
  h->absorb = clampf(absorb, 0.0f, 1.0f);
}

/**
 * @brief Armor share of a hit, limited by armor left
 *
 * @param h health
 * @param amount damage
 * @return absorbed damage
 */
static float absorb_hit(health_t *h, float amount) {
  float absorbed = fminf(h->armor, amount * h->absorb);
  h->armor -= absorbed;
  return absorbed;
}

float health_damage(health_t *h, float amount) {
  if (amount <= 0.0f)
    return 0.0f;
  float absorbed = absorb_hit(h, amount);
  float lost = fminf(h->hp, amount - absorbed);
  h->hp -= lost;
  return lost;
}

void health_heal(health_t *h, float amount) {
  if (amount <= 0.0f)
    return;
  h->hp = fminf(HEALTH_MAX, h->hp + amount);
}

void health_add_armor(health_t *h, float amount) {
  if (amount <= 0.0f)
    return;
  h->armor = fminf(ARMOR_MAX, h->armor + amount);
}

float health_fraction(const health_t *h) { return h->hp / HEALTH_MAX; }

bool health_dead(const health_t *h) { return h->hp <= 0.0f; }
```

```c
// src/game.c
#include "game.h"
#include "health.h"
#include "ticker.h"
#include "raylib.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Bar geometry.
#define BAR_X 60
#define BAR_W 400
#define HP_Y 160
#define AR_Y 210
#define BAR_H 26
// Test hit and pickups.
#define HIT 12.0f
#define MED 10.0f
#define ARM 25.0f

// The health and a hit flash.
static health_t health;
static float flash;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Reset to full health with some armor
 *
 * @param none
 * @return none
 */
static void reset(void) {
  health_init(&health, 100.0f, 50.0f, 0.5f);
  flash = 0.0f;
}

/**
 * @brief Take a test hit with a flash
 *
 * @param none
 * @return none
 */
static void hit(void) {
  health_damage(&health, HIT);
  flash = 1.0f;
}

/**
 * @brief Read the hit and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    hit();
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Read the pickup keys
 *
 * @param none
 * @return none
 */
static void read_pickups(void) {
  if (IsKeyPressed(KEY_H))
    health_heal(&health, MED);
  if (IsKeyPressed(KEY_A))
    health_add_armor(&health, ARM);
}

/**
 * @brief Read the keys and fade the flash in fixed steps
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  read_pickups();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    flash = fmaxf(0.0f, flash - TICK_DT * 3.0f);
}

/**
 * @brief Draw one bar with a fill fraction
 *
 * @param y top
 * @param value current
 * @param max cap
 * @param c fill color
 * @return none
 */
static void bar(int y, float value, float max, Color c) {
  DrawRectangleLines(BAR_X, y, BAR_W, BAR_H, DARKGRAY);
  DrawRectangle(BAR_X + 2, y + 2, (int)((BAR_W - 4) * value / max), BAR_H - 4,
                c);
}

/**
 * @brief Draw the two bars
 *
 * @param none
 * @return none
 */
static void draw_bars(void) {
  DrawText("Health", BAR_X, HP_Y - 22, 18, DARKGRAY);
  DrawText("Armor", BAR_X, AR_Y - 22, 18, DARKGRAY);
  bar(HP_Y, health.hp, HEALTH_MAX, MAROON);
  bar(AR_Y, health.armor, ARMOR_MAX, DARKBLUE);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("hp %.0f  armor %.0f  absorb %.0f%%  %s", health.hp,
                      health.armor, health.absorb * 100.0f,
                      health_dead(&health) ? "dead" : "alive"),
           60, 280, 18, DARKGRAY);
  DrawText("Space: hit 12   H: heal 10   A: armor 25   R: reset  Esc quit", 60,
           330, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(ColorLerp(RAYWHITE, RED, flash * 0.3f));
  draw_bars();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8A: Health");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x8A-damage-and-armor
make run
```

Press `Space` repeatedly: the health bar drops a little and the armor bar drops too, until the armor is gone - then health drops faster. `A` refills armor and the split returns. `H` tops health back up, capped at full.

## Line by line

### `health_t`

Three floats: health, armor and the split fraction. No pointers, no hidden state.

### `clampf`

The range helper every setter uses.

### `health_init`

All three fields clamped, so the invariants hold from the start.

### `absorb_hit`

The split: the wanted share against what the armor has, subtracted and returned.

### `health_damage`

Ignore non-damage, absorb, cap the loss by health left, subtract, report. Eight lines that are the whole rule.

### `health_heal` and `health_add_armor`

Guarded and capped - pickups can never overflow.

### `health_fraction` and `health_dead`

The two questions the HUD and the game ask.

### The demo

`reset` builds a known state, `hit` applies damage and the flash, `read_keys`/`read_pickups` map keys, `bar` draws any value against its cap, and the HUD prints the numbers the split produces.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Armor as a resource.** Wearing down by the absorbed amount makes armor a second health pool with a discount rate - the Doom model. Other games make armor a percentage reduction that never wears out, or a shield that regenerates; the split function is where that choice lives.
- **Difficulty and damage types.** Multiplying `amount` before the split, or giving each damage type its own absorb fraction, is a table lookup away.
- **Overkill and death.** The honest return feeds death handling: `if (health_dead(&h)) ...` after applying the hit.
- **Invulnerability** is a timer checked before `health_damage` - the function stays dumb.
- **UI feedback.** The absorbed-versus-lost split can color the damage number differently, or flash the armor bar when it took the hit.
- **Save formats.** Three floats serialize with the `0x17` tagged format like anything else.
- **Enemies use the same struct.** An enemy's health is the same `health_t` - armor included, if you want armored ones - so the player's damage code is the enemy's death code.
- **Float caps versus integer units.** Games often store health in integers to keep the HUD exact; the math is identical.

## Testing

`make test` runs `tests/health_test.c` against the real `health.c`:

- init clamps out-of-range values to the caps
- with no armor the whole hit comes from health
- with armor the hit splits and the armor wears down
- short armor absorbs what it has and the rest hits health
- overkill floors both at zero and reports only the health lost
- zero and negative damage change nothing
- healing and armor stop at their caps
- the fraction tracks health and death follows it

The overkill test is the one that pins the floors: a naive subtraction would leave negative health behind.

## Common mistakes

- **Subtracting the full damage from health even with armor.** The split is the point.
- **Ignoring the armor limit.** Armor absorbs more than it has and goes negative.
- **Not flooring health at zero.** Death checks flip at the wrong moment.
- **Returning the requested damage.** The caller shows a lie on overkill.
- **Healing past the cap.** Bars overflow their width.
- **Negative amounts treated as damage.** They would heal.
- **Clamping in one setter but not the constructor.** Invariants leak.
- **A zero `absorb` division elsewhere.** The fraction is already in `0..1`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With armor, one hit takes 6 from each bar.
- Without armor, one hit takes 12 from health.
- The background flashes red on each hit.
- No bar grows past its frame, however often you press `H` or `A`.

## Exercises

1. Add per-damage-type absorb fractions.
2. Add a brief invulnerability timer after each hit.
3. Color the health bar by the fraction.
4. Add armor that regenerates after a delay.
5. Make an enemy use the same `health_t` and die at zero.
6. Serialize and reload the health with the `0x17` format.
7. Add a "damage number" that floats up with the absorbed and lost split.
8. Play a different sound when armor absorbs versus health.

## Answers

1. Pass a damage type and read the fraction from an array: `amount * ABSORB[type]`.
2. Keep a `safe` timer. Ignore the hit while it is above 0, and set it to 0.5 after a hit that cost health.
3. Use `ColorLerp(RED, GREEN, health_fraction(&h))`.
4. Set a delay of 3 seconds on every hit and count it down. At 0, call `health_add_armor(&h, 10 * dt)`.
5. Give the enemy a `health_t` with armor 0, call `health_damage` for each shot and ask `health_dead`.
6. Write the three floats with a tag for each. After loading, pass them through `health_init`, which repairs values out of range.
7. The return value is the lost part; `amount - lost` is what the armor took, unless the hit was larger than the health left.
8. Compare the armor before and after the hit. If it fell, play the metal sound.

## What you learned

- A hit splits between two resources: armor first, limited by what it has, then health.
- Every subtraction is capped by what is left, so nothing goes negative.
- Reporting the actual effect is more useful than echoing the request.
- Constructors that clamp keep invariants no matter the caller.
- Pickups cap, damage floors - both are one `fminf`.
- The same struct serves the player and every enemy.

## Next

[Lesson 0x8B - Pickups](chapter-0x8B-pickups.md): items you walk over - health, armor and ammo crates that respect their caps and disappear once collected.
