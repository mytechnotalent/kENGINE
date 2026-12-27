# Lesson 0x8B - Pickups

> **Before you start:** [Lesson 0x8A - Damage and Armor](chapter-0x8A-damage-and-armor.md)
>
> **Goal:** items that touch back. A pickup is a position, a kind, an amount and a radius; a player is health, armor and ammo. Walking into range applies the item **only when it would give something** - a full player leaves the medkit lying - and the item disappears, optionally respawning on a timer. Collection, caps, the touch radius, one-shot versus respawn are all tested. The demo walks a square over health, armor and ammo.
>
> **Files:** [`lessons/0x8B-pickups/`](../lessons/0x8B-pickups/)

Controls: `WASD` moves, `Space` hurts you for 15, `R` resets, `Esc` exits.

By the end you will be able to explain a pickup as data plus a touch test, why consuming only when useful keeps the world honest, how a respawn timer lives in the taken item, and how the same `player_t` serves any number of items.

## What you need

- Lessons `0x8A` (damage and armor) and `0x4A` (materials) finished
- `clang-format` for the format check

## A pickup is data

```c
typedef struct {
  Vector2 pos;      // Position.
  pick_kind_t kind; // What it gives.
  float amount;     // How much.
  float radius;     // Touch distance.
  float respawn;    // Seconds until it returns, 0 = one-shot.
  float timer;      // Seconds left while taken.
  bool taken;       // Collected right now.
} pickup_t;
```

Everything the item needs is here: where it is, what it gives, how close you must come, and its lifecycle state. There is no pointer into the player and no callback - an item is a value, and the update function is the only thing that knows both sides.

`respawn` and `timer` are the two clocks: the configuration and the countdown. A zero `respawn` means one-shot - the timer never runs and the item stays taken forever.

## Touch, apply, consume

```c
bool pickup_update(pickup_t *p, player_t *pl, Vector2 at, float dt) {
  if (p->taken)
    return tick_respawn(p, dt), false;
  if (!touching(p, at) || !apply(p, pl))
    return false;
  p->taken = true, p->timer = p->respawn;
  return true;
}
```

Read it as four questions in order:

1. **Taken?** Then the only work is counting the respawn down (and the comma expression runs it and reports "nothing collected").
2. **Touching?** `Vector2Distance(pos, at) <= radius` - the radius counts as inside, and the test pins exactly that boundary.
3. **Useful?** `apply` returns whether anything was actually gained.
4. Only then: mark taken, arm the timer, report the collection.

The third question is the subtle rule. A medkit at 100 health does nothing, so it is **not consumed** - the player leaves it for later. The alternative (consume anyway) wastes items and feels bad; the choice is pinned by a test so it stays a choice.

## Caps decide usefulness

```c
static bool gain_health(health_t *h, float amount) {
  if (h->hp >= HEALTH_MAX)
    return false;
  health_heal(h, amount);
  return true;
}
```

The `0x8A` health module already caps its setters - the pickup layer adds only the *question*: is there room? At the cap the answer is no. Ammo does the same against its own cap, and the armor uses the shared `health_t.armor`.

Each gain returns a bool, and `apply` dispatches on the kind:

```c
static bool apply(pickup_t *p, player_t *pl) {
  if (p->kind == PICK_HEALTH)
    return gain_health(&pl->health, p->amount);
  if (p->kind == PICK_ARMOR)
    return gain_armor(&pl->health, p->amount);
  return gain_ammo(pl, (int)p->amount);
}
```

Adding a kind means one enum value and one branch - and the switch is small enough to stay under the house limit.

## Respawn lives in the item

```c
static void tick_respawn(pickup_t *p, float dt) {
  if (p->respawn <= 0.0f)
    return;
  p->timer -= dt;
  if (p->timer <= 0.0f)
    p->taken = false;
}
```

The taken item keeps its timer and clears its own flag when it expires - no external scheduler, no list of respawns. The `respawn <= 0` guard is what makes one-shot items permanent. Next frame, the item is visible and collectable again, with no other change.

This is the same countdown-plus-transition as the weapon states and the movers: a timer in the thing itself.

## The demo

A square moved with `WASD` and kept inside the window, four items: a respawning medkit, a respawning armor pack, a respawning ammo box and a one-shot big medkit. Start at full health: the medkits are ignored until you press `Space` to hurt yourself, then they heal. The circles around respawning items mark them as returning; the HUD prints health, armor and ammo.

## New words

| Word | Meaning |
| --- | --- |
| pickup | an item collected by touch |
| touch radius | how close counts as contact |
| consume | remove the item on collection |
| one-shot | never returns |
| respawn | returning after a timer |
| cap | the maximum a stat can reach |
| useful | a collection that changes something |
| side effect | a change made by a function |

## The code

```
src/
  main.c      <- entry point
  game.c      <- player square and items
  game.h
  pickup.c    <- touch, apply and respawn
  pickup.h
  health.c    <- health and armor, reused from 0x8A
  health.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  pickup_test.c <- health, full leaves, armor, ammo, touch, once, respawn,
                    back, one-shot
```

`health` is the module from `0x8A` and is not repeated here.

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
// src/pickup.h
#ifndef PICKUP_H
#define PICKUP_H

#include "health.h"
#include "raylib.h"
#include <stdbool.h>

// Touch distance of every pickup.
#define PICK_RADIUS 12.0f

/**
 * @brief Kinds of pickup
 */
typedef enum {
  PICK_HEALTH, // Restores health.
  PICK_ARMOR,  // Adds armor.
  PICK_AMMO,   // Adds shells.
  PICK_KINDS,  // Number of kinds.
} pick_kind_t;

/**
 * @brief The things a pickup can touch
 */
typedef struct {
  health_t health; // Health and armor.
  int ammo;        // Shells.
  int ammo_max;    // Shell cap.
} player_t;

/**
 * @brief One item lying in the world
 */
typedef struct {
  Vector2 pos;      // Position.
  pick_kind_t kind; // What it gives.
  float amount;     // How much.
  float radius;     // Touch distance.
  float respawn;    // Seconds until it returns, 0 = one-shot.
  float timer;      // Seconds left while taken.
  bool taken;       // Collected right now.
} pickup_t;

/**
 * @brief Start a player at full health and no armor or ammo
 *
 * @param pl player
 * @param ammo_max shell cap
 * @return none
 */
void player_init(player_t *pl, int ammo_max);

/**
 * @brief Make a pickup
 *
 * @param pos position
 * @param kind what it gives
 * @param amount how much
 * @param respawn seconds until it returns, 0 for one-shot
 * @return pickup
 */
pickup_t pickup_make(Vector2 pos, pick_kind_t kind, float amount,
                     float respawn);

/**
 * @brief Touch test, collection and respawn countdown
 *
 * A pickup is only taken when it would actually give something, so a
 * full player leaves it lying there.
 *
 * @param p pickup
 * @param pl player
 * @param at player position
 * @param dt seconds since the last frame
 * @return true when it was collected this call
 */
bool pickup_update(pickup_t *p, player_t *pl, Vector2 at, float dt);

/**
 * @brief Whether the pickup should be drawn
 *
 * @param p pickup
 * @return true when not taken
 */
bool pickup_visible(const pickup_t *p);

#endif // PICKUP_H
```

```c
// src/pickup.c
#include "pickup.h"
#include "raymath.h"

void player_init(player_t *pl, int ammo_max) {
  health_init(&pl->health, HEALTH_MAX, 0.0f, 0.5f);
  pl->ammo = 0;
  pl->ammo_max = ammo_max;
}

pickup_t pickup_make(Vector2 pos, pick_kind_t kind, float amount,
                     float respawn) {
  return (pickup_t){pos, kind, amount, PICK_RADIUS, respawn, 0.0f, false};
}

/**
 * @brief Heal when there is room
 *
 * @param h health
 * @param amount health
 * @return true when something was gained
 */
static bool gain_health(health_t *h, float amount) {
  if (h->hp >= HEALTH_MAX)
    return false;
  health_heal(h, amount);
  return true;
}

/**
 * @brief Add armor when there is room
 *
 * @param h health
 * @param amount armor
 * @return true when something was gained
 */
static bool gain_armor(health_t *h, float amount) {
  if (h->armor >= ARMOR_MAX)
    return false;
  health_add_armor(h, amount);
  return true;
}

/**
 * @brief Add shells when there is room
 *
 * @param pl player
 * @param amount shells
 * @return true when something was gained
 */
static bool gain_ammo(player_t *pl, int amount) {
  if (pl->ammo >= pl->ammo_max)
    return false;
  pl->ammo += amount;
  if (pl->ammo > pl->ammo_max)
    pl->ammo = pl->ammo_max;
  return true;
}

/**
 * @brief Apply one pickup to the player
 *
 * @param p pickup
 * @param pl player
 * @return true when something was gained
 */
static bool apply(pickup_t *p, player_t *pl) {
  if (p->kind == PICK_HEALTH)
    return gain_health(&pl->health, p->amount);
  if (p->kind == PICK_ARMOR)
    return gain_armor(&pl->health, p->amount);
  return gain_ammo(pl, (int)p->amount);
}

/**
 * @brief Count down a collected pickup's respawn
 *
 * @param p pickup
 * @param dt seconds
 * @return none
 */
static void tick_respawn(pickup_t *p, float dt) {
  if (p->respawn <= 0.0f)
    return;
  p->timer -= dt;
  if (p->timer <= 0.0f)
    p->taken = false;
}

/**
 * @brief Whether a point touches the pickup
 *
 * @param p pickup
 * @param at point
 * @return true within the radius
 */
static bool touching(const pickup_t *p, Vector2 at) {
  return Vector2Distance(p->pos, at) <= p->radius;
}

bool pickup_update(pickup_t *p, player_t *pl, Vector2 at, float dt) {
  if (p->taken)
    return tick_respawn(p, dt), false;
  if (!touching(p, at) || !apply(p, pl))
    return false;
  p->taken = true, p->timer = p->respawn;
  return true;
}

bool pickup_visible(const pickup_t *p) { return !p->taken; }
```

```c
// src/game.c
#include "game.h"
#include "pickup.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Pickups in the demo.
#define N 4

// The player, its position and the pickups.
static player_t pl;
static Vector2 at;
static pickup_t items[N];

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Place the player and the pickups
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player_init(&pl, 50);
  at = (Vector2){100, 200};
  items[0] = pickup_make((Vector2){300, 120}, PICK_HEALTH, 20.0f, 2.0f);
  items[1] = pickup_make((Vector2){300, 300}, PICK_ARMOR, 25.0f, 2.0f);
  items[2] = pickup_make((Vector2){500, 120}, PICK_AMMO, 8.0f, 2.0f);
  items[3] = pickup_make((Vector2){500, 300}, PICK_HEALTH, 50.0f, 0.0f);
}

/**
 * @brief Move the player with the keys, inside the window
 *
 * @param none
 * @return none
 */
static void move_player(void) {
  Vector2 d = {(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
               (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
  at.x = Clamp(at.x + d.x * SPEED * TICK_DT, 8.0f, SCREEN_W - 8.0f);
  at.y = Clamp(at.y + d.y * SPEED * TICK_DT, 8.0f, SCREEN_H - 8.0f);
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    health_damage(&pl.health, 15.0f);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Move and touch every pickup for one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  for (int i = 0; i < N; ++i)
    pickup_update(&items[i], &pl, at, TICK_DT);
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
 * @brief Color for a pickup kind
 *
 * @param kind kind
 * @return color
 */
static Color kind_color(pick_kind_t kind) {
  if (kind == PICK_HEALTH)
    return MAROON;
  return kind == PICK_ARMOR ? DARKBLUE : GOLD;
}

/**
 * @brief Draw one pickup when visible
 *
 * @param p pickup
 * @return none
 */
static void draw_pickup(const pickup_t *p) {
  if (!pickup_visible(p))
    return;
  DrawRectangle((int)p->pos.x - 6, (int)p->pos.y - 6, 12, 12,
                kind_color(p->kind));
  if (p->respawn > 0.0f)
    DrawCircleLines((int)p->pos.x, (int)p->pos.y, 10.0f, LIGHTGRAY);
}

/**
 * @brief Draw every pickup
 *
 * @param none
 * @return none
 */
static void draw_pickups(void) {
  for (int i = 0; i < N; ++i)
    draw_pickup(&items[i]);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)at.x - 8, (int)at.y - 8, 16, 16, ORANGE);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("hp %.0f  armor %.0f  ammo %d", pl.health.hp,
                      pl.health.armor, pl.ammo),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move   Space: hurt 15   R: reset   Esc quit", 10, 30, 16,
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
  draw_player();
  draw_pickups();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8B: Pickups");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x8B-pickups
make run
```

Walk over a medkit at full health: nothing happens, it stays. Press `Space` to hurt yourself, then walk over it: health rises and it vanishes - and returns two seconds later. The big one-shot medkit never returns.

## Line by line

### `pickup_t` and `player_t`

The item's full state and the player's stats - values on both sides, no ownership between them.

### `player_init`

Delegates health and armor to `0x8A` and sets the ammo cap.

### `pickup_make`

One compound literal: position, kind, amount, fixed radius, respawn, no timer, visible.

### The three `gain` helpers

Room check, apply, report - the cap-aware part of collection.

### `apply`

Dispatch on kind. The last branch is ammo by elimination.

### `tick_respawn`

Only respawning items count down; zero clears the taken flag.

### `touching`

A distance against a radius, boundary included.

### `pickup_update`

Taken, touching, useful, consume - the four questions in order.

### `pickup_visible`

What the renderer asks.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Items as values.** The array of `pickup_t` is the whole world's items; no allocation, no pointers, easy to save.
- **Why not consume when full?** Item waste is a design choice: Doom medikits are skipped at full health, while ammo pickups often top up partially. The rule lives in `apply`'s return.
- **Partial pickups.** An ammo box that gives "up to 8" could return how much was taken and only be consumed when empty - a small change to the return type.
- **Bob and glow.** The visual layer can animate `pos` or a phase without touching the logic - `pickup_visible` is all the renderer needs.
- **Pickup radius versus collision.** Touch distance is its own number, often larger than the player's collision radius to feel generous.
- **Respawning loot** is the timer-in-the-item pattern; arena shooters use it for weapon placements too.
- **Events.** The bool return is the collection event - sound, sparkle and HUD flash hang off it.
- **Saving.** The items array serializes field by field with the `0x17` format, including taken and timer.

## Testing

`make test` runs `tests/pickup_test.c` against the real `pickup.c` (with `health.c`):

- a health pack heals a hurt player and disappears
- at full health nothing is collected
- armor rises by its amount, ammo stops at the cap
- out of range misses; exactly at the radius collects
- a taken pickup collects once
- a respawning pickup stays gone until its timer, then returns
- a one-shot pickup stays gone after many frames

The full-health test is the core rule: collection is usefulness, not touch.

## Common mistakes

- **Consuming at full health.** The item is wasted.
- **Forgetting the cap when applying.** Bars overflow.
- **`< radius` instead of `<=`.** The boundary disagrees between logic and tests.
- **Respawning without a guard for `respawn == 0`.** One-shot items come back.
- **Counting the timer while visible.** It only runs when taken.
- **Collecting twice in one frame.** The taken flag is set before returning.
- **Passing the player by pointer into the item struct.** Two owners of one state.
- **Ignoring the collection return.** No sound, no feedback.

## Checkpoint

Before moving on, check that you can say yes to each line:

- At full health the medkits stay where they are.
- After `Space`, walking over a medkit heals you and it disappears.
- The small medkit comes back after its time, the big one never does.
- The square cannot leave the window.

## Exercises

1. Make ammo pickups partially consumable and return how much was taken.
2. Add a bob animation to visible pickups.
3. Add a sparkle particle on collection using the bool return.
4. Add a weapon pickup that adds to the `0x87` arsenal.
5. Add a key pickup that opens a door.
6. Save and load the items array with the `0x17` format.
7. Give each kind a different respawn time and draw the countdown.
8. Add a magnet radius that pulls items toward the player.

## Answers

1. Let `gain_ammo` return how much fitted: `min(amount, cap - ammo)`. Subtract it from the item and mark the item taken when nothing is left.
2. Draw at `pos.y + sinf(time * 4) * 3`. Do not change `pos`, or the touch test moves too.
3. When `pickup_update` returns true, start a burst from `0x7C` at the item.
4. Add `PICK_WEAPON`, keep the slot in `amount`, and call `arsenal_add` in `apply`. Its answer says whether the item was useful.
5. Call `keys_add` in `apply`. `0x8C` and `0x8F` show both sides.
6. Write `kind`, `pos`, `timer` and `taken` for every item. The amounts come from the level.
7. `respawn` is already a field of each item. Draw `timer` as a number at the place of a taken item.
8. When the distance is below 80 but above the radius, move the item toward the player with `Vector2MoveTowards`.

## What you learned

- A pickup is plain data plus a touch test, applied by a function that knows both sides.
- Consuming only when useful keeps the world honest - and the rule belongs in a test.
- Caps decide usefulness, so the `gain` helpers ask before they act.
- Respawn is a timer living inside the taken item.
- A dense array of items is a complete item system.
- The collection return is the event the rest of the game reacts to.

## Next

[Lesson 0x8C - Keys and Locked Doors](chapter-0x8C-keys-and-locked-doors.md): colored keys, locked linedefs and the inventory that remembers what you carry.
