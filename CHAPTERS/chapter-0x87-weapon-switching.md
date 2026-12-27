# Lesson 0x87 - Weapon Switching

> **Before you start:** [Lesson 0x86 - Reload Animation](chapter-0x86-reload-animation.md)
>
> **Goal:** hold more than one gun. An arsenal is an array of weapons plus an active index: number keys select a slot, `Q` cycles through what you own, and every weapon keeps its own ammo and timers while holstered. Switching and per-weapon state are tested; the demo carries a pistol and a shotgun whose counters live on independently.
>
> **Files:** [`lessons/0x87-weapon-switching/`](../lessons/0x87-weapon-switching/)

Controls: `1`/`2` select, `Q` cycles, `Space` fires, `R` reloads, `Esc` exits.

By the end you will be able to explain an inventory as sparse slots over a fixed array, why ownership is a separate bit from the weapon data, how cycling is a ring search, and why holstered weapons keep ticking.

## What you need

- Lessons `0x81` (weapon base) and `0x86` (reload animation) finished
- `clang-format` for the format check

## An arsenal is slots, not a list

```c
typedef struct {
  weapon_t slots[ARSENAL_MAX]; // Weapons.
  bool owned[ARSENAL_MAX];     // Slots in the inventory.
  int active;                 // Selected slot, -1 when empty.
} arsenal_t;
```

Three fields, three jobs:

- `slots` holds the weapons - fixed storage, no allocation, the pool pattern again.
- `owned` says which slots hold something. The array is **sparse**: slot 2 can hold the pistol while slots 0 and 1 are empty, because a game may reserve slot 1 for the shotgun you have not found yet.
- `active` is the selection, and `-1` is the honest empty state - no valid index exists yet. Sentinels beat "it happens to be 0".

Keeping ownership separate from the weapon means adding and removing are one bool, and the weapon in a slot is untouched by either. Removing a weapon is clearing the bit - the stale data is invisible.

## Adding and selecting with guards

```c
bool arsenal_add(arsenal_t *a, int slot, const weapon_t *w) {
  if (!free_slot(a, slot))
    return false;
  a->slots[slot] = *w;
  a->owned[slot] = true;
  activate_first(a, slot);
  return true;
}
```

- `free_slot` checks the range **and** the ownership bit in one expression - the same combined guard as `blocked` in `0x80`.
- The weapon is **copied** in (`*w`), so the caller's local can go away.
- `activate_first` makes the first added weapon active: an arsenal with something in it should never have `active == -1`.

Selection is the same shape:

```c
bool arsenal_select(arsenal_t *a, int slot) {
  if (slot < 0 || slot >= ARSENAL_MAX || !a->owned[slot])
    return false;
  a->active = slot;
  return true;
}
```

Selecting an unowned slot fails and leaves the old selection - pressing `2` before finding the shotgun does nothing instead of selecting an empty gun.

## Cycling is a ring search

```c
static int next_owned(const arsenal_t *a, int from) {
  for (int i = 1; i <= ARSENAL_MAX; ++i) {
    int s = (from + i) % ARSENAL_MAX;
    if (a->owned[s])
      return s;
  }
  return -1;
}
```

Starting one past the current slot, walk up to a full lap with the modulo wrap, and take the first owned slot. The ring from `0x7E` again - this time searching instead of storing. One owned weapon means the search finds itself; none means `-1` and the caller keeps the old selection.

## Every gun keeps its own clock

```c
void arsenal_update(arsenal_t *a, float dt) {
  for (int i = 0; i < ARSENAL_MAX; ++i)
    if (a->owned[i])
      weapon_update(&a->slots[i], dt);
}
```

Holstered weapons keep ticking, so a reload finishes while you are holding something else - switch back and the magazine is full. That is a design choice, pinned by the test: the alternative (only the active weapon updates) freezes a reload mid-animation when you switch, which usually feels broken.

Because each `weapon_t` is its own complete state machine from `0x81`, independence is free: fire the pistol three times, switch to the shotgun, fire it, switch back - the pistol still remembers its three missing rounds.

## The demo

Two weapons in slots 0 and 1, colored by slot, with the HUD drawing one box per owned slot and its live ammo. Fire the pistol, switch, fire the shotgun, switch back: the counters are exactly where you left them. `Q` cycles and proves the wrap with two slots.

## New words

| Word | Meaning |
| --- | --- |
| arsenal | the collection of weapons you own |
| slot | a fixed position in the collection |
| sparse | some positions empty |
| active | the selected slot |
| sentinel | an out-of-range value marking "none", like -1 |
| ownership bit | the flag saying a slot holds something |
| cycle | move to the next owned item, wrapping |
| holstered | owned but not active |
| ring search | scanning a circular range with modulo |

## The code

```
src/
  main.c      <- entry point
  game.c      <- slots, colors and HUD
  game.h
  arsenal.c   <- slots, selection and cycling
  arsenal.h
  weapon.c    <- the state machine, reused from 0x81
  weapon.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  arsenal_test.c <- init, add, rejects, select, state, background, cycle
```

`weapon` is the module from `0x81` and is not repeated here.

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
// src/arsenal.h
#ifndef ARSENAL_H
#define ARSENAL_H

#include "weapon.h"
#include <stdbool.h>

// Slots in the arsenal.
#define ARSENAL_MAX 4

/**
 * @brief Owned weapons and the active one
 */
typedef struct {
  weapon_t slots[ARSENAL_MAX]; // Weapons.
  bool owned[ARSENAL_MAX];     // Slots in the inventory.
  int active;                  // Selected slot, -1 when empty.
} arsenal_t;

/**
 * @brief Empty the arsenal
 *
 * @param a arsenal
 * @return none
 */
void arsenal_init(arsenal_t *a);

/**
 * @brief Put a weapon in a free slot, activating it if it is the first
 *
 * @param a arsenal
 * @param slot 0..ARSENAL_MAX-1
 * @param w weapon to copy in
 * @return true when added
 */
bool arsenal_add(arsenal_t *a, int slot, const weapon_t *w);

/**
 * @brief Select an owned slot
 *
 * @param a arsenal
 * @param slot 0..ARSENAL_MAX-1
 * @return true when selected
 */
bool arsenal_select(arsenal_t *a, int slot);

/**
 * @brief Select the next owned slot, wrapping around
 *
 * @param a arsenal
 * @return none
 */
void arsenal_next(arsenal_t *a);

/**
 * @brief The selected weapon
 *
 * @param a arsenal
 * @return weapon, NULL when nothing is owned
 */
weapon_t *arsenal_active(arsenal_t *a);

/**
 * @brief Advance every owned weapon's timers
 *
 * Holstered weapons keep ticking, so a reload finishes while you
 * switch away.
 *
 * @param a arsenal
 * @param dt seconds since the last frame
 * @return none
 */
void arsenal_update(arsenal_t *a, float dt);

/**
 * @brief Number of owned weapons
 *
 * @param a arsenal
 * @return count
 */
int arsenal_owned(const arsenal_t *a);

#endif // ARSENAL_H
```

```c
// src/arsenal.c
#include "arsenal.h"
#include <stddef.h>

void arsenal_init(arsenal_t *a) {
  for (int i = 0; i < ARSENAL_MAX; ++i)
    a->owned[i] = false;
  a->active = -1;
}

/**
 * @brief Whether a slot can take a weapon
 *
 * @param a arsenal
 * @param slot slot index
 * @return true when free and in range
 */
static bool free_slot(const arsenal_t *a, int slot) {
  return slot >= 0 && slot < ARSENAL_MAX && !a->owned[slot];
}

/**
 * @brief Make a slot active when nothing is yet
 *
 * @param a arsenal
 * @param slot slot index
 * @return none
 */
static void activate_first(arsenal_t *a, int slot) {
  if (a->active < 0)
    a->active = slot;
}

bool arsenal_add(arsenal_t *a, int slot, const weapon_t *w) {
  if (!free_slot(a, slot))
    return false;
  a->slots[slot] = *w;
  a->owned[slot] = true;
  activate_first(a, slot);
  return true;
}

bool arsenal_select(arsenal_t *a, int slot) {
  if (slot < 0 || slot >= ARSENAL_MAX || !a->owned[slot])
    return false;
  a->active = slot;
  return true;
}

/**
 * @brief Next owned slot after a starting slot, wrapping
 *
 * @param a arsenal
 * @param from slot to start after
 * @return slot, -1 when nothing is owned
 */
static int next_owned(const arsenal_t *a, int from) {
  for (int i = 1; i <= ARSENAL_MAX; ++i) {
    int s = (from + i) % ARSENAL_MAX;
    if (a->owned[s])
      return s;
  }
  return -1;
}

void arsenal_next(arsenal_t *a) {
  int s = next_owned(a, a->active);
  if (s >= 0)
    a->active = s;
}

weapon_t *arsenal_active(arsenal_t *a) {
  if (a->active < 0)
    return NULL;
  return &a->slots[a->active];
}

void arsenal_update(arsenal_t *a, float dt) {
  for (int i = 0; i < ARSENAL_MAX; ++i)
    if (a->owned[i])
      weapon_update(&a->slots[i], dt);
}

int arsenal_owned(const arsenal_t *a) {
  int n = 0;
  for (int i = 0; i < ARSENAL_MAX; ++i)
    n += a->owned[i];
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "arsenal.h"
#include "ticker.h"
#include "raylib.h"
#include "weapon.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Anchor height of the gun above the bottom.
#define GUN_Y (SCREEN_H - 60)
// HUD slot geometry.
#define SLOT_W 180
#define SLOT_Y 60

// The arsenal.
static arsenal_t arsenal;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Number keys select a slot and Q cycles
 *
 * @param none
 * @return none
 */
static void read_switch(void) {
  if (IsKeyPressed(KEY_ONE))
    arsenal_select(&arsenal, 0);
  if (IsKeyPressed(KEY_TWO))
    arsenal_select(&arsenal, 1);
  if (IsKeyPressed(KEY_Q))
    arsenal_next(&arsenal);
}

/**
 * @brief Fire and reload keys on the active weapon
 *
 * @param none
 * @return none
 */
static void read_actions(void) {
  weapon_t *w = arsenal_active(&arsenal);
  if (w && IsKeyPressed(KEY_SPACE))
    weapon_fire(w);
  if (w && IsKeyPressed(KEY_R))
    weapon_reload(w);
}

/**
 * @brief Switch, act and tick every weapon
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_switch();
  read_actions();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    arsenal_update(&arsenal, TICK_DT);
}

/**
 * @brief Draw the gun's body and barrel
 *
 * @param p anchor position
 * @param c body color
 * @return none
 */
static void draw_body(Vector2 p, Color c) {
  DrawRectangle((int)p.x - 40, (int)p.y, 80, 30, c);
  DrawRectangle((int)p.x - 6, (int)p.y - 26, 12, 26, c);
}

/**
 * @brief Draw the muzzle flash while firing
 *
 * @param p anchor position
 * @return none
 */
static void draw_flash(Vector2 p) {
  if (arsenal_active(&arsenal)->state == WEAPON_FIRING)
    DrawCircle((int)p.x, (int)p.y - 32, 6.0f, YELLOW);
}

/**
 * @brief Draw the active gun in its slot's color
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  if (arsenal.active < 0)
    return;
  Color c = arsenal.active == 0 ? MAROON : DARKGREEN;
  Vector2 p = {SCREEN_W / 2.0f, GUN_Y};
  draw_body(p, c);
  draw_flash(p);
}

/**
 * @brief Draw one owned slot box with its ammo
 *
 * @param i slot index
 * @return none
 */
static void draw_slot(int i) {
  Color c = i == arsenal.active ? MAROON : LIGHTGRAY;
  int x = 10 + i * SLOT_W;
  DrawRectangle(x, SLOT_Y, SLOT_W - 10, 40, c);
  DrawText(TextFormat("%d  ammo %d", i + 1, weapon_ammo(&arsenal.slots[i])),
           x + 8, SLOT_Y + 12, 16, RAYWHITE);
}

/**
 * @brief Draw one box per owned slot
 *
 * @param none
 * @return none
 */
static void draw_slots(void) {
  for (int i = 0; i < ARSENAL_MAX; ++i)
    if (arsenal.owned[i])
      draw_slot(i);
}

/**
 * @brief Draw the slots and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_slots();
  DrawText("1/2 select  Q cycle  Space fire  R reload  Esc quit", 10, 10, 16,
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

/**
 * @brief Fill the arsenal with two weapons
 *
 * @param none
 * @return none
 */
static void setup(void) {
  weapon_t pistol, shotgun;
  arsenal_init(&arsenal);
  weapon_init(&pistol, 12, 0.15f, 1.0f);
  weapon_init(&shotgun, 6, 0.7f, 1.6f);
  arsenal_add(&arsenal, 0, &pistol);
  arsenal_add(&arsenal, 1, &shotgun);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x87: Switching");
  setup();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x87-weapon-switching
make run
```

Fire the pistol a few times, press `2`, empty the shotgun, press `1`: the pistol's counter is exactly where you left it. `R` reloads the active gun, and its reload keeps running if you switch away mid-reload.

## Line by line

### `arsenal_t`

Fixed slots, ownership bits, one active index. Sparse storage with a sentinel empty state.

### `arsenal_init`

Clear every bit, no selection.

### `free_slot`

Range and ownership in one boolean - the guard both `add` and selection rely on.

### `activate_first`

The invariant "non-empty means active" is restored after every add.

### `arsenal_add`

Guard, copy, own, activate. Eight lines that define the inventory's add rule.

### `arsenal_select`

Guard, set. A refused selection changes nothing.

### `next_owned`

The ring search: one lap at most, wrap by modulo, first owned wins.

### `arsenal_next`

Apply the search result only when it found something.

### `arsenal_active`

The sentinel guard, then a pointer to the slot. Callers get `NULL`, not slot `-1`.

### `arsenal_update`

Tick every owned weapon - the rule that holstered guns keep living.

### `arsenal_owned`

Count the bits.

### The demo

`read_switch` maps number keys and `Q` to the arsenal, `read_actions` applies fire/reload to whichever gun is active, and the HUD draws a box per owned slot from the arsenal's own data.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Sparse slots versus a packed list.** Slots preserve weapon identity across the game (pistol is always slot 0); a packed list needs bookkeeping on removal. Slots win when the set is small and stable.
- **Ownership as bits.** A bitmask would compress `owned` to one integer - the flag technique `0x1B` uses for tile flips, and `0x8C` for keys.
- **Cycling versus direct keys.** Direct keys are fast when the mapping is remembered; cycling is discoverable. Games offer both, as this demo does.
- **Background ticking.** Whether holstered guns finish reloads is a game rule; the test makes it a decision instead of an accident.
- **Switch delay.** Real games add a short raise animation before the new gun can fire - a per-switch timer, the same cooldown shape as `0x81`.
- **The active pointer's lifetime.** `arsenal_active` returns an interior pointer - valid until the arsenal itself moves. Copying the weapon out instead would be safer if the arsenal could be reallocated; a static array cannot.
- **Persistence.** Saving the arsenal is saving each owned weapon's ammo and state plus the active index - the tagged save from `0x17` takes it field by field.
- **Pickups.** A weapon pickup in the style of `0x8B` is `arsenal_add` plus a sound; the inventory rule already exists.

## Testing

`make test` runs `tests/arsenal_test.c` against the real `arsenal.c` (with `weapon.c`):

- a new arsenal is empty with no active weapon
- the first add activates; duplicate, negative and too-large slots are refused
- owned slots select, unowned and out-of-range ones are refused without changing the selection
- switching away and back preserves each gun's ammo
- holstered weapons finish their cooldown in the background
- cycling visits owned slots in order and wraps around

The state tests are the heart: they would fail for any implementation that reset a weapon on switch.

## Common mistakes

- **`active = 0` as the empty state.** Slot 0 may be empty; use `-1`.
- **Packed assumptions on a sparse array.** Guard the ownership bit everywhere.
- **Cycling past a lap.** The modulo ring bounds the search.
- **Resetting a weapon on switch.** Each slot owns its state.
- **Updating only the active weapon while a reload runs.** The reload freezes mid-animation.
- **Returning `&slots[-1]`.** The sentinel must be guarded.
- **Adding to an occupied slot silently.** Return the failure.
- **Forgetting to activate the first weapon.** An owned arsenal with nothing selected.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `2` switches to the shotgun and `1` back, and each count is where you left it.
- `Q` goes around the two guns.
- Empty one gun, press `R`, switch away, wait, and switch back: it is full.
- `make test` ends without an assertion message.

## Exercises

1. Pack `owned` into a bitmask.
2. Add a raise animation with a switch cooldown.
3. Add weapon dropping: clear the bit and re-activate.
4. Cycle backward with another key.
5. Save and load the arsenal through the `0x17` format.
6. Add a third weapon and different switch keys.
7. Auto-switch to the next gun when one runs dry.
8. Show the active weapon's state (firing/reloading) in its HUD box.

## Answers

1. Use `unsigned owned`. Test a slot with `owned & (1u << slot)`, set it with `|=` and clear it with `&= ~(1u << slot)`.
2. Set a `raise` timer in `arsenal_select` and refuse to fire while it is above 0. Count it down in `arsenal_update`.
3. Clear the bit of the active slot and call `next_owned`. Its answer becomes the new `active`, and -1 is right when nothing is left.
4. Use `(from - i + ARSENAL_MAX) % ARSENAL_MAX`. Adding the size first keeps the number from going below 0.
5. Write `active` and, for every owned slot, the slot number, ammo, state and timer. On load, start from `arsenal_init` and check each slot number.
6. Add a third `weapon_t` in slot 2 and `KEY_THREE`. Neither `arsenal_add` nor `arsenal_next` changes.
7. After a shot, if the active `ammo` is 0, step through the slots and select the first owned one with ammo.
8. Print a short name from an array indexed by `slots[i].state`.

## What you learned

- An inventory of a few items is a sparse array plus ownership bits plus a selection.
- Sentinels (`-1`, `NULL`) give "nothing selected" a real value.
- Guards keep refused operations side-effect free.
- Cycling is a bounded ring search.
- Per-slot state means every weapon keeps its own machine - switching is only changing an index.
- Whether holstered weapons tick is a design rule worth pinning with a test.

## Next

[Lesson 0x88 - Hitscan](chapter-0x88-hitscan.md): the pellets and tracers stop being decoration - cast the shot into the world and find what it hits, opening block 18.
