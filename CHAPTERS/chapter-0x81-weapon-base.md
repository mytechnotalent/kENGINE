# Lesson 0x81 - Weapon Base

> **Before you start:** [Lesson 0x80 - Player Controller](chapter-0x80-player-controller.md)
>
> **Goal:** give a weapon its own rules. A weapon is a small state machine: it is ready, it is cooling down between shots, or it is reloading. Ammo, a cooldown timer and a reload timer drive those states, and every transition is tested. The demo draws a gun at the bottom of the screen that fires on the trigger and reloads on `R`.
>
> **Files:** [`lessons/0x81-weapon-base/`](../lessons/0x81-weapon-base/)

Controls: `Space` or left click fires, `R` reloads, `Esc` exits.

By the end you will be able to explain why a weapon is a state machine, how one timer field serves both the cooldown and the reload, what the return value of a fire attempt is for, and how the drawing code reads state without owning it.

## What you need

- Lesson `0x80` (player controller) finished
- `clang-format` for the format check

## Why a state machine

A weapon is not one thing at one moment - it is a small set of modes with rules about which mode can follow which:

```
READY --fire--> FIRING --timer--> READY
READY --reload--> RELOADING --timer--> READY
```

- In **READY** you can fire or reload.
- In **FIRING** you cannot fire again until the cooldown ends.
- In **RELOADING** you cannot fire at all, and the magazine refills when the timer ends.

Writing those rules as `if` statements scattered through the input, sound and drawing code would be a mess. Writing them as an enum plus one update function keeps every rule in one place, and that place can be tested with no window.

```c
typedef enum {
  WEAPON_READY,     // Can fire.
  WEAPON_FIRING,    // Between shots.
  WEAPON_RELOADING, // Refilling.
  WEAPON_STATES,    // Number of states
} weapon_state_t;
```

The trailing `WEAPON_STATES` is a trick: it equals the number of real states, so arrays of state names or per-state data can be sized by it and stay correct when a state is added.

## The weapon's data

```c
typedef struct {
  int ammo;             // Rounds loaded.
  int mag;              // Magazine size.
  float fire_time;      // Seconds between shots.
  float reload_time;    // Seconds to reload.
  float timer;          // Seconds left in the current state.
  weapon_state_t state; // Current state.
} weapon_t;
```

Notice that **one** `timer` serves both waiting states. Only one state is active at a time, so only one timer is ever needed - the state field says what the timer means. That is a common state-machine economy: share storage between states that cannot happen together.

`mag` is both the capacity and the value `ammo` refills to, so a weapon's magazine size is a property of the weapon, not a constant.

## Firing

```c
bool weapon_fire(weapon_t *w) {
  if (w->state != WEAPON_READY || w->ammo <= 0)
    return false;
  w->ammo--;
  w->timer = w->fire_time;
  w->state = WEAPON_FIRING;
  return true;
}
```

The guard is the whole rule set: only from READY, only with ammo. On success it spends a round, arms the cooldown and switches state.

Why return `bool`? The caller needs to know whether the trigger *did* something - to play a sound, flash the muzzle, or apply recoil. `if (trigger && weapon_fire(&gun)) kick = 1.0f;` reads as "if the trigger was pressed and a shot happened, kick". A function that changes state and also reports whether it did is doing its caller one favor instead of two calls.

## Reloading

```c
void weapon_reload(weapon_t *w) {
  if (w->state == WEAPON_RELOADING || w->ammo >= w->mag)
    return;
  w->timer = w->reload_time;
  w->state = WEAPON_RELOADING;
}
```

Two early outs: no double reloading, and no reload when the magazine is full. Anything else starts one. Reloading from FIRING is allowed and *cancels the cooldown* - pressing `R` right after a shot starts the longer reload instead of waiting out the short cooldown. That is a design choice, and the test pins it so it stays a choice instead of drifting into an accident.

## Ticking the timer

```c
static void finish(weapon_t *w) {
  if (w->state == WEAPON_RELOADING)
    w->ammo = w->mag;
  w->state = WEAPON_READY;
  w->timer = 0.0f;
}

void weapon_update(weapon_t *w, float dt) {
  if (w->state == WEAPON_READY)
    return;
  w->timer -= dt;
  if (w->timer <= 0.0f)
    finish(w);
}
```

`weapon_update` runs once per fixed step with the step time. When the active state's timer reaches zero, `finish` does whatever that state owes: a reload fills the magazine, and both waiting states become READY.

Two details worth noticing:

- READY returns early - there is no timer to tick when nothing is pending.
- The reload's refill lives in `finish`, keyed on the state, so the same countdown serves the cooldown with no refill and the reload with one.

## Drawing reads, it does not decide

```c
static void draw_gun(void) {
  ...
  if (gun.state == WEAPON_FIRING)
    DrawCircle(cx, y - 34, 6.0f + kick * 10.0f, YELLOW);
}
```

The muzzle flash appears because the state is FIRING - the drawing code asks the weapon what it is doing instead of tracking its own "did I fire" flag. The HUD does the same for the state name and the reload bar:

```c
static void draw_reload_bar(void) {
  if (gun.state != WEAPON_RELOADING)
    return;
  float done = 1.0f - gun.timer / gun.reload_time;
  DrawRectangle(10, 52, (int)(200 * done), 6, MAROON);
}
```

`timer / reload_time` is the fraction of the reload *left*, so `1 - that` is the fraction done - the same normalized-progress trick as a cooldown ring in any action game.

## The demo

The gun is a maroon rectangle with a barrel and a muzzle flash, kicked upward on each shot and sinking back down. The top edge is `SCREEN_H - GUN_H - kick * KICK_PX`: y grows downward on the screen, so subtracting moves the gun up, 12 pixels at full kick.

```c
kick = fmaxf(0.0f, kick - TICK_DT * KICK_DECAY);
```

The HUD shows ammo, magazine, state name and the reload bar. Fire eight times with `Space`, then press `R` and watch the bar fill - the gun refuses to fire until it is done.

## New words

| Word | Meaning |
| --- | --- |
| state machine | a set of states with rules for moving between them |
| state | one mode of an object at a time |
| transition | a change from one state to another |
| cooldown | the wait between shots |
| magazine | rounds loaded in the weapon |
| ammo | rounds currently available |
| muzzle flash | the visual burst when a shot happens |
| recoil | the visual kick of the weapon |
| progress fraction | done over total, 0 to 1 |
| early out | returning before doing the work when a rule says no |

## The code

```
src/
  main.c      <- entry point
  game.c      <- gun, muzzle flash and HUD
  game.h
  weapon.c    <- the state machine
  weapon.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  weapon_test.c <- init, fire, empty, reload, reload rules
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
 * @brief States of a weapon
 */
typedef enum {
  WEAPON_READY,     // Can fire.
  WEAPON_FIRING,    // Between shots.
  WEAPON_RELOADING, // Refilling.
  WEAPON_STATES,    // Number of states
} weapon_state_t;

/**
 * @brief Weapon state
 */
typedef struct {
  int ammo;             // Rounds loaded.
  int mag;              // Magazine size.
  float fire_time;      // Seconds between shots.
  float reload_time;    // Seconds to reload.
  float timer;          // Seconds left in the current state.
  weapon_state_t state; // Current state.
} weapon_t;

/**
 * @brief Fill the magazine and get ready
 *
 * @param w weapon
 * @param mag magazine size
 * @param fire_time seconds between shots
 * @param reload_time seconds to reload
 * @return none
 */
void weapon_init(weapon_t *w, int mag, float fire_time, float reload_time);

/**
 * @brief Try to fire one round
 *
 * @param w weapon
 * @return true when a shot happened
 */
bool weapon_fire(weapon_t *w);

/**
 * @brief Start a reload when there is room and it is not running
 *
 * @param w weapon
 * @return none
 */
void weapon_reload(weapon_t *w);

/**
 * @brief Advance the cooldown or reload
 *
 * @param w weapon
 * @param dt seconds since the last frame
 * @return none
 */
void weapon_update(weapon_t *w, float dt);

/**
 * @brief Rounds loaded
 *
 * @param w weapon
 * @return ammo
 */
int weapon_ammo(const weapon_t *w);

#endif // WEAPON_H
```

```c
// src/weapon.c
#include "weapon.h"

void weapon_init(weapon_t *w, int mag, float fire_time, float reload_time) {
  w->ammo = mag;
  w->mag = mag;
  w->fire_time = fire_time;
  w->reload_time = reload_time;
  w->timer = 0.0f;
  w->state = WEAPON_READY;
}

bool weapon_fire(weapon_t *w) {
  if (w->state != WEAPON_READY || w->ammo <= 0)
    return false;
  w->ammo--;
  w->timer = w->fire_time;
  w->state = WEAPON_FIRING;
  return true;
}

void weapon_reload(weapon_t *w) {
  if (w->state == WEAPON_RELOADING || w->ammo >= w->mag)
    return;
  w->timer = w->reload_time;
  w->state = WEAPON_RELOADING;
}

/**
 * @brief End the current state when its timer runs out
 *
 * @param w weapon
 * @return none
 */
static void finish(weapon_t *w) {
  if (w->state == WEAPON_RELOADING)
    w->ammo = w->mag;
  w->state = WEAPON_READY;
  w->timer = 0.0f;
}

void weapon_update(weapon_t *w, float dt) {
  if (w->state == WEAPON_READY)
    return;
  w->timer -= dt;
  if (w->timer <= 0.0f)
    finish(w);
}

int weapon_ammo(const weapon_t *w) { return w->ammo; }
```

```c
// src/game.c
#include "game.h"
#include "ticker.h"
#include "raylib.h"
#include "weapon.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Magazine size and timings.
#define MAG 8
#define FIRE_TIME 0.18f
#define RELOAD_TIME 1.2f
// Gun drawing size in pixels.
#define GUN_W 120
#define GUN_H 40
// How far a shot lifts the gun, in pixels.
#define KICK_PX 12
// Recoil decay per second.
#define KICK_DECAY 8.0f

// The weapon.
static weapon_t gun;
// Recoil amount, 1 right after a shot.
static float kick;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Read the trigger and reload keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  bool trigger = IsKeyDown(KEY_SPACE) || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  if (trigger && weapon_fire(&gun))
    kick = 1.0f;
  if (IsKeyPressed(KEY_R))
    weapon_reload(&gun);
}

/**
 * @brief Advance the weapon and decay the recoil one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  weapon_update(&gun, TICK_DT);
  kick = fmaxf(0.0f, kick - TICK_DT * KICK_DECAY);
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw the gun body and the muzzle flash
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  int cx = SCREEN_W / 2, left = cx - GUN_W / 2;
  int y = SCREEN_H - GUN_H - (int)(kick * KICK_PX);
  DrawRectangle(left, y, GUN_W, GUN_H + KICK_PX, MAROON);
  DrawRectangle(cx - 10, y - 28, 20, 28, MAROON);
  if (gun.state == WEAPON_FIRING)
    DrawCircle(cx, y - 34, 6.0f + kick * 10.0f, YELLOW);
}

/**
 * @brief Draw the ammo, the state and the reload bar
 *
 * @param none
 * @return none
 */
/**
 * @brief Draw the reload progress bar while reloading
 *
 * @param none
 * @return none
 */
static void draw_reload_bar(void) {
  if (gun.state != WEAPON_RELOADING)
    return;
  float done = 1.0f - gun.timer / gun.reload_time;
  DrawRectangle(10, 52, (int)(200 * done), 6, MAROON);
}

/**
 * @brief Draw the ammo, the state and the reload bar
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"ready", "firing", "reloading"};
  DrawText(TextFormat("ammo %d / %d  %s", weapon_ammo(&gun), gun.mag,
                      names[gun.state]),
           10, 10, 16, DARKGRAY);
  DrawText("Space / click fire  R reload  Esc quit", 10, 30, 16, GRAY);
  draw_reload_bar();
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
  draw_gun();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x81: Weapon");
  weapon_init(&gun, MAG, FIRE_TIME, RELOAD_TIME);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x81-weapon-base
make run
```

Tap `Space` to fire - the flash and kick show each shot and the counter drops. Hold it down and the gun keeps firing, but the cooldown limits you to the fire rate. Empty it, press `R`, watch the bar, and fire again.

## Line by line

### `weapon_state_t`

The three modes plus the count sentinel. The comments name what each mode *means*, which is the documentation a state machine needs most.

### `weapon_t`

Ammo, capacity, two timings, the shared timer and the state. Everything a weapon knows about itself.

### `weapon_init`

Full magazine, configured timings, zero timer, READY. The invariant "ammo never exceeds mag" starts here.

### `weapon_fire`

The guard, the spend, the cooldown, the state, the report. Five lines that are the firing rules.

### `weapon_reload`

Early outs for an already-running reload and a full magazine; anything else arms the reload timer.

### `finish`

The state's debt: a reload refills, and everything returns to READY with a cleared timer.

### `weapon_update`

Early out when ready, tick, finish at zero. The only clock in the module.

### `weapon_ammo`

A read-only accessor so the HUD never peeks at the struct field through a path that could change.

### The demo

`read_keys` turns held keys and the mouse into fire attempts and `R` into a reload, `tick` advances the weapon and decays the recoil, `draw_gun` draws the body and flash from the state, `draw_hud` shows the numbers and the reload bar, and the rest is the frame.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Timers as state.** Each waiting state is "a timer and a thing to do when it ends". The shared `timer` plus a `finish` switch is the smallest version of that pattern.
- **Events from booleans.** `weapon_fire` returning true is an edge event - exactly the "pressed" signal that sound and effects want, generated by the rule that knows the shot happened.
- **Automatic reload.** When firing empty returns false, the caller can call `weapon_reload` - or the weapon can reload itself in `weapon_fire` when ammo hits zero. The book keeps the rule explicit in one place.
- **Burst and automatic fire.** A per-frame "trigger held" check plus the cooldown gives automatic fire for free; a "pressed" check gives semi-automatic.
- **Multiple weapons.** An array of `weapon_t` plus an index for the active one; switching is state, not new code.
- **Data-driven stats.** `fire_time`, `reload_time` and `mag` already are data - a table of them describes a shotgun, a pistol or a plasma rifle with no code change.
- **Animation coupling.** The FIRING state's timer can drive the gun sprite's frames: the state machine decides, the animation follows.
- **The same machine elsewhere.** Health packs, doors (`0x6A`), lifts and enemies all have modes with timers and guards - the enum plus update plus finish shape recurs through the whole engine.

## Testing

`make test` runs `tests/weapon_test.c` against the real `weapon.c`:

- init fills the magazine and starts ready
- a shot consumes a round and returns true, a second immediate shot returns false, and one after the cooldown works
- an empty magazine refuses to fire
- a reload blocks firing, refills only after its full time, and returns to ready
- reloading a full magazine does nothing, a reload cancels the cooldown, and calling reload during a reload does not restart its timer

The last test is the interesting one: it pins three separate rules - the full-magazine early out, that reload interrupts FIRING, and that a second reload keeps the first one's remaining time.

## Common mistakes

- **Firing without checking the state.** The gun shoots during the cooldown or the reload.
- **Not checking ammo.** Negative rounds.
- **Resetting the timer on every update.** Cooldown that never ends.
- **Refilling ammo when the reload starts.** The magazine should fill when it finishes.
- **Restarting a running reload.** The timer jumps back to full.
- **Letting the HUD keep its own state copy.** Two sources of truth that drift apart.
- **Hard-coding the magazine in the refill.** Use `w->mag`.
- **Forgetting `timer = 0` on finish.** Stale negative time leaking into the next state.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Holding `Space` fires shot after shot at a steady pace until the magazine is empty.
- The gun jumps up on each shot and sinks back.
- Pressing `R` fills the bar, and the ammo count changes only when the bar is full.
- `Space` does nothing while the bar is moving.

## Exercises

1. Auto-reload when firing the last round.
2. Add a "burst" mode that fires three rounds per trigger.
3. Drive the gun sprite's animation frames from the FIRING timer.
4. Add spread and pellet count for a shotgun.
5. Add an array of weapons and a switch key.
6. Make the stats load from a table instead of `#define`s.
7. Add a `weapon_can_fire` query and use it to grey the HUD.
8. Add a jam state that needs `R` twice to clear.

## Answers

1. After a successful `weapon_fire`, call `weapon_reload` when `ammo` is 0. The reload replaces the cooldown, which the tests allow.
2. Add an `int burst` counter. A press sets it to 3; each step tries `weapon_fire` while it is above 0 and subtracts one on success.
3. The done fraction is `1 - timer / fire_time`. Multiply by the number of frames, cut to an integer and stop at the last frame.
4. `0x83` does this: sample one random angle per pellet on every successful shot.
5. Keep `weapon_t guns[N]` and an `active` index, and update all guns every step. `0x87` builds exactly this.
6. Make a `const` array of rows `{mag, fire_time, reload_time}` and pass one row to `weapon_init`.
7. Return `w->state == WEAPON_READY && w->ammo > 0`, and pick the text color from the answer.
8. Add a `WEAPON_JAMMED` state and an `int clears`. `R` in that state adds one, and at 2 the state returns to READY. Fire and reload must both refuse while jammed.

## What you learned

- A weapon is a state machine: states, transitions and timers.
- One timer field can serve several states because only one is active at a time.
- A fire attempt reports whether it happened, giving the caller an event.
- Reload rules are guards: not while reloading, not when full.
- Drawing reads the state; it does not keep a copy.
- The enum-plus-update-plus-finish shape recurs across the whole engine.

## Next

[Lesson 0x82 - Pistol](chapter-0x82-pistol.md): the first real gun - the base's rules with a sprite, animation and a shot that leaves the barrel.
