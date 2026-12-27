# Lesson 0x8C - Keys and Locked Doors

> **Before you start:** [Lesson 0x8B - Pickups](chapter-0x8B-pickups.md)
>
> **Goal:** gates for the level. A key is one bit in a bitmask; a locked door is a map line (DOOM calls it a linedef) that only opens when its key is carried. The bit packing, the open test and the "the key stays after use" rule are all tested. The demo walks a square through three doors - one unlocked, one red-locked, one blue-locked - collecting colored keys along the way.
>
> **Files:** [`lessons/0x8C-keys-and-locked-doors/`](../lessons/0x8C-keys-and-locked-doors/)

Controls: `WASD` moves into doors, `R` resets, `Esc` exits.

By the end you will be able to explain a key inventory as a bitmask, why a key is not consumed on use, how a door's locked state is a single enum plus a bool, and why the open test is a pure function of the door and the keys.

## What you need

- Lessons `0x8A` (damage and armor) and `0x6A` (doors) finished
- `clang-format` for the format check

## Keys as bits

```c
typedef struct {
  unsigned keys; // Bit set per carried key.
} keys_t;
```

One unsigned integer holds every key in the game. A kind maps to a bit:

```c
static unsigned bit(key_kind_t key) {
  if (key <= KEY_NONE || key >= KEY_KINDS)
    return 0;
  return 1u << (unsigned)key;
}
```

- `KEY_RED` is bit 1, `KEY_BLUE` bit 2, `KEY_YELLOW` bit 3. The bit for `KEY_NONE` is deliberately zero, so "no key" is "no bit set" - the empty inventory and the unlocked door share one value.
- `1u << key` is a left shift: the 1 moves left by the key's number. Shifts are the whole trick - a key is a bit, and a key set is a number.
- Out-of-range kinds return 0, so a bad key is a no-op instead of a bit past the end of the mask. The guard is the same shape as every array bounds check in the book.

Pickup and test:

```c
bool keys_add(keys_t *k, key_kind_t key) {
  unsigned b = bit(key);
  if (b == 0 || (k->keys & b))
    return false;
  k->keys |= b;
  return true;
}
```

- `&` tests a bit, `|` sets it. The two operators are the entire key inventory.
- The return reports whether the key was *new* - the event a pickup sound or a HUD flash wants. A duplicate pickup is a no-op.

## Carrying is not spending

```c
bool keys_has(const keys_t *k, key_kind_t key) {
  unsigned b = bit(key);
  return b != 0 && (k->keys & b) != 0;
}
```

A key is **not consumed** when it opens a door. Carrying it means it can open every door of that color in the level - the same key, forever. That is a design choice (Doom's, and most games'), and the test pins it: two red doors both open with one red key.

The alternative - consume on use - is a different game (one-shot keys, escape rooms) and would be a different `door_try`.

## A door is a kind plus a bool

```c
typedef struct {
  key_kind_t need; // Key required, KEY_NONE for unlocked.
  bool open;       // Already open.
} door_t;
```

Two fields, two questions:

- `need` says which key - or `KEY_NONE` for an unlocked door. No separate "locked" flag; the need *is* the lock.
- `open` remembers whether it has been opened. An open door reports false from `door_try` - there is nothing to open again, and the caller does not double-trigger its effects.

```c
bool door_try(door_t *d, const keys_t *k) {
  if (d->open)
    return false;
  if (d->need != KEY_NONE && !keys_has(k, d->need))
    return false;
  d->open = true;
  return true;
}
```

Three lines of rules: already open, missing key, otherwise open and report. An unlocked door is `need == KEY_NONE`, which passes the guard automatically.

## Testing the pure pieces

`keys_t` and `door_t` are plain values with no window, no physics and no globals, so the tests sweep every case:

- an empty inventory carries nothing
- a key is carried once; the second pickup is refused
- kinds are independent bits
- `KEY_NONE` and out-of-range kinds are refused and never held
- an unlocked door opens once
- a locked door refuses without its key and opens with it
- the key stays held after opening one door, so a second door opens too

The last test is the design rule: non-consumption is a fact about the game, and a test makes it one.

## The demo

A room divided by three walls. Each wall has one doorway, and in each doorway stands a door: an unlocked gray one, a red-locked one and a blue-locked one. Three keys lie around. Walk into a door's rectangle: if it is unlocked or you carry its key, it turns green and opens; otherwise it stays its color and stays shut. Walk over a key and it is added to the held row at the top. `R` resets everything.

The walls make the doors matter. `room_wall` answers whether a point is solid: outside the room, or inside a wall column but not in its doorway. The first column starts at x = 160 and is 18 wide, and its doorway goes from y = 180 to 260. The point (165, 100) is therefore solid, and (165, 200) is not: there only the door decides.

## New words

| Word | Meaning |
| --- | --- |
| key | a bit in the carried set |
| bitmask | an integer whose bits each mean something |
| bit shift | moving a 1 left to pick its position |
| AND / OR | the operators that test and set bits |
| consume | spend a key on use - this game does not |
| locked | needs a key to open |
| linedef | in a 3D map, the line that is a door |
| pure function | output depends only on its inputs |

## The code

```
src/
  main.c      <- entry point
  game.c      <- doors, keys and the square
  game.h
  locks.c     <- the bitmask and the door test
  locks.h
  room.c      <- walls and doorways
  room.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  locks_test.c <- init, add, independent, guards, unlocked, locked, kept,
                  gate walls, room edge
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
// src/locks.h
#ifndef LOCKS_H
#define LOCKS_H

#include <stdbool.h>

/**
 * @brief Colors of key
 */
typedef enum {
  KEY_NONE,   // No key needed.
  KEY_RED,    // Red key.
  KEY_BLUE,   // Blue key.
  KEY_YELLOW, // Yellow key.
  KEY_KINDS,  // Number of key kinds.
} key_kind_t;

/**
 * @brief The keys carried, one bit per kind
 */
typedef struct {
  unsigned keys; // Bit set per carried key.
} keys_t;

/**
 * @brief A lock on a door
 */
typedef struct {
  key_kind_t need; // Key required, KEY_NONE for unlocked.
  bool open;       // Already open.
} door_t;

/**
 * @brief Carry nothing
 *
 * @param k keys
 * @return none
 */
void keys_init(keys_t *k);

/**
 * @brief Pick up a key
 *
 * @param k keys
 * @param key kind, KEY_NONE and out-of-range are refused
 * @return true when it was new
 */
bool keys_add(keys_t *k, key_kind_t key);

/**
 * @brief Whether a key is carried
 *
 * @param k keys
 * @param key kind
 * @return true when carried
 */
bool keys_has(const keys_t *k, key_kind_t key);

/**
 * @brief Try to open a door
 *
 * An unlocked door always opens; a locked one opens when its key is
 * carried. An open door reports false - there is nothing to open.
 *
 * @param d door
 * @param k keys
 * @return true when it opened now
 */
bool door_try(door_t *d, const keys_t *k);

#endif // LOCKS_H
```

```c
// src/locks.c
#include "locks.h"

void keys_init(keys_t *k) { k->keys = 0; }

/**
 * @brief Bit for a key kind
 *
 * @param key kind
 * @return bit, 0 for none or invalid
 */
static unsigned bit(key_kind_t key) {
  if (key <= KEY_NONE || key >= KEY_KINDS)
    return 0;
  return 1u << (unsigned)key;
}

bool keys_add(keys_t *k, key_kind_t key) {
  unsigned b = bit(key);
  if (b == 0 || (k->keys & b))
    return false;
  k->keys |= b;
  return true;
}

bool keys_has(const keys_t *k, key_kind_t key) {
  unsigned b = bit(key);
  return b != 0 && (k->keys & b) != 0;
}

bool door_try(door_t *d, const keys_t *k) {
  if (d->open)
    return false;
  if (d->need != KEY_NONE && !keys_has(k, d->need))
    return false;
  d->open = true;
  return true;
}
```

```c
// src/room.h
#ifndef ROOM_H
#define ROOM_H

#include "raylib.h"
#include <stdbool.h>

// Room edges in pixels.
#define ROOM_LEFT 20
#define ROOM_TOP 50
#define ROOM_WIDTH 760
#define ROOM_HEIGHT 380
// Gate column width, and the doorway inside it.
#define GATE_W 18
#define GATE_TOP 180
#define GATE_H 80

/**
 * @brief The doorway of a gate column
 *
 * @param x left edge of the column
 * @return rectangle the door fills
 */
Rectangle room_door(float x);

/**
 * @brief Whether a point is outside the room or inside a gate wall
 *
 * @param gates left edge of every gate column
 * @param n number of gates
 * @param p point in pixels
 * @return true when solid, a doorway is never solid here
 */
bool room_wall(const float *gates, int n, Vector2 p);

#endif // ROOM_H
```

```c
// src/room.c
#include "room.h"

Rectangle room_door(float x) {
  return (Rectangle){x, GATE_TOP, GATE_W, GATE_H};
}

/**
 * @brief Whether a point is in a gate column but not in its doorway
 *
 * @param x left edge of the column
 * @param p point in pixels
 * @return true inside the wall part
 */
static bool in_gate(float x, Vector2 p) {
  Rectangle column = {x, ROOM_TOP, GATE_W, ROOM_HEIGHT};
  return CheckCollisionPointRec(p, column) &&
         !CheckCollisionPointRec(p, room_door(x));
}

bool room_wall(const float *gates, int n, Vector2 p) {
  Rectangle room = {ROOM_LEFT, ROOM_TOP, ROOM_WIDTH, ROOM_HEIGHT};
  bool solid = !CheckCollisionPointRec(p, room);
  for (int i = 0; i < n; ++i)
    solid = solid || in_gate(gates[i], p);
  return solid;
}
```

```c
// src/game.c
#include "game.h"
#include "locks.h"
#include "room.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Doors and keys in the demo.
#define DOORS 3
#define KEY_N 3
// Left edge of each gate column.
static const float GATES[DOORS] = {160.0f, 330.0f, 520.0f};

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief A door with a place in the world
 */
typedef struct {
  door_t door;   // Lock state.
  Rectangle box; // Where it stands.
} door_ent_t;

/**
 * @brief A key lying in the world
 */
typedef struct {
  Vector2 pos;     // Position.
  key_kind_t kind; // Color.
  bool taken;      // Picked up.
} key_ent_t;

// The player and what it carries.
static Vector2 at;
static keys_t held;
// World items.
static door_ent_t doors[DOORS];
static key_ent_t items[KEY_N];

/**
 * @brief Place the doors
 *
 * @param none
 * @return none
 */
static void place_doors(void) {
  doors[0] = (door_ent_t){{KEY_NONE, false}, room_door(GATES[0])};
  doors[1] = (door_ent_t){{KEY_RED, false}, room_door(GATES[1])};
  doors[2] = (door_ent_t){{KEY_BLUE, false}, room_door(GATES[2])};
}

/**
 * @brief Place the keys
 *
 * @param none
 * @return none
 */
static void place_keys(void) {
  items[0] = (key_ent_t){{120, 80}, KEY_RED, false};
  items[1] = (key_ent_t){{300, 360}, KEY_BLUE, false};
  items[2] = (key_ent_t){{620, 80}, KEY_YELLOW, false};
}

/**
 * @brief Place the player, doors and keys
 *
 * @param none
 * @return none
 */
static void reset(void) {
  at = (Vector2){60, 220};
  keys_init(&held);
  place_doors();
  place_keys();
}

/**
 * @brief Whether a wall or a closed door blocks a point
 *
 * @param p position
 * @return true when blocked
 */
static bool blocked(Vector2 p) {
  bool solid = room_wall(GATES, DOORS, p);
  for (int i = 0; i < DOORS; ++i)
    solid = solid ||
            (!doors[i].door.open && CheckCollisionPointRec(p, doors[i].box));
  return solid;
}

/**
 * @brief Try the closed door under a point
 *
 * @param p point
 * @return none
 */
static void try_door_at(Vector2 p) {
  for (int i = 0; i < DOORS; ++i)
    if (CheckCollisionPointRec(p, doors[i].box))
      door_try(&doors[i].door, &held);
}

/**
 * @brief Compute the next position
 *
 * @param d direction
 * @param dt seconds
 * @return next position
 */
static Vector2 next_pos(Vector2 d, float dt) {
  return Vector2Add(at, Vector2Scale(d, SPEED * dt));
}

/**
 * @brief Read the direction keys
 *
 * @param none
 * @return direction
 */
static Vector2 read_dir(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Move the player, bumping into doors
 *
 * @param dt seconds
 * @return none
 */
static void move_player(float dt) {
  Vector2 next = next_pos(read_dir(), dt);
  if (blocked(next))
    try_door_at(next);
  else
    at = next;
}

/**
 * @brief Pick up keys the player stands on
 *
 * @param none
 * @return none
 */
static void collect(void) {
  for (int i = 0; i < KEY_N; ++i)
    if (!items[i].taken && Vector2Distance(items[i].pos, at) < 12.0f) {
      keys_add(&held, items[i].kind);
      items[i].taken = true;
    }
}

/**
 * @brief Restart the room on R
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Move and collect for one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player(TICK_DT);
  collect();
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
 * @brief Color of a key kind
 *
 * @param kind key kind
 * @return color, gray when no key is needed
 */
static Color key_color(key_kind_t kind) {
  static const Color colors[KEY_KINDS] = {GRAY, RED, BLUE, GOLD};
  return colors[kind];
}

/**
 * @brief Draw one door
 *
 * @param i door index
 * @return none
 */
static void draw_door(int i) {
  door_t d = doors[i].door;
  Rectangle r = doors[i].box;
  Color c = d.open ? GREEN : key_color(d.need);
  DrawRectangleRec(r, d.open ? Fade(GREEN, 0.3f) : Fade(c, 0.5f));
  DrawRectangleLinesEx(r, 2.0f, c);
}

/**
 * @brief Draw the wall above and below one doorway
 *
 * @param x left edge of the gate column
 * @return none
 */
static void draw_gate(float x) {
  int below = GATE_TOP + GATE_H;
  DrawRectangle((int)x, ROOM_TOP, GATE_W, GATE_TOP - ROOM_TOP, DARKGRAY);
  DrawRectangle((int)x, below, GATE_W, ROOM_TOP + ROOM_HEIGHT - below,
                DARKGRAY);
}

/**
 * @brief Draw the room, the gates and their doors
 *
 * @param none
 * @return none
 */
static void draw_doors(void) {
  DrawRectangleLines(ROOM_LEFT, ROOM_TOP, ROOM_WIDTH, ROOM_HEIGHT, DARKGRAY);
  for (int i = 0; i < DOORS; ++i) {
    draw_gate(GATES[i]);
    draw_door(i);
  }
}

/**
 * @brief Draw the keys still lying around
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  for (int i = 0; i < KEY_N; ++i)
    if (!items[i].taken)
      DrawRectangle((int)items[i].pos.x - 5, (int)items[i].pos.y - 5, 10, 10,
                    key_color(items[i].kind));
}

/**
 * @brief Draw the held keys and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("held:", 10, 10, 16, DARKGRAY);
  for (key_kind_t k = KEY_RED; k < KEY_KINDS; ++k)
    if (keys_has(&held, k))
      DrawRectangle(60 + k * 20, 12, 12, 12, key_color(k));
  DrawText("WASD into doors   R: reset   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw the doors, keys and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_doors();
  draw_keys();
  DrawRectangle((int)at.x - 8, (int)at.y - 8, 16, 16, ORANGE);
  draw_hud();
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8C: Keys");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x8C-keys-and-locked-doors
make run
```

Walk into the red door without the key: it stays red and blocks you. Collect the red key, walk in again: it opens green and stays open. The blue door needs the blue key; the yellow key has no door at all. There is no way around: the walls reach from the top of the room to the bottom.

## Line by line

### `key_kind_t`

The kinds plus the count sentinel. `KEY_NONE` is zero on purpose, so "no key" and "no bit" are the same value.

### `keys_t`

One integer - the whole inventory.

### `bit`

The kind-to-bit mapping, with the bounds guard.

### `keys_init`

Zero the mask.

### `keys_add`

Test the bit, set it, report newness.

### `keys_has`

Test the bit.

### `room_door` and `room_wall`

The rectangle of a doorway, and the solid test for the room and its wall columns.

### `door_t`

Need and open - the lock and its memory.

### `door_try`

Open, missing-key and already-open rules.

### The demo

`reset` builds the world, `blocked` asks `room_wall` and then the closed doors, `try_door_at` attempts the one under the player, `collect` turns touched keys into bits, `key_color` and `draw_door` render it, and the HUD shows the held set.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Bitmasks scale.** Eight key kinds fit in a byte, thirty-two in an integer - DOOM itself uses an array of booleans, `cards[NUMCARDS]`, one per key. Both work; the bitmask is smaller and can be saved as one number.
- **Non-consuming keys** make backtracking through a level possible; consume-on-use is a different game.
- **Locked doors as linedefs.** In a 3D map the door is a line with a key property; the same `door_try` decides whether the player passes.
- **Save state.** The mask serializes as one integer in the `0x17` format, alongside the open flags of every door.
- **One key, many doors** is the reason the key is not consumed - the puzzle is finding it, not spending it.
- **Colored rendering.** The door's color is the key it needs, so the player reads the lock without a label.
- **Tests as design.** "The key stays held after opening" is a game rule that a test makes permanent.

## Testing

`make test` runs `tests/locks_test.c` against the real `locks.c` and `room.c`:

- a new inventory carries nothing
- a key is carried once; the second pickup is refused
- kinds are independent bits
- none and invalid kinds are refused and never held
- an unlocked door opens once
- a locked door refuses without its key and opens with it
- the key stays held after opening, so a second door opens too
- a wall column is solid at every height except its doorway, and the room has no gap at its edge

The kept-key test is the design rule: non-consumption is a fact about the game.

## Common mistakes

- **`KEY_NONE` not zero.** The empty inventory and the unlocked door no longer line up.
- **Consuming the key on use.** One door per key.
- **Forgetting the bounds guard in `bit`.** A bad kind sets an arbitrary bit.
- **`doors[i].door.open` versus `doors[i].open`.** The state is nested; keep the path straight.
- **Double-triggering effects** on an already-open door - the `open` bool prevents it.
- **Using `==` on a bitmask.** Use `&` to test a bit.
- **`1 << key` with a plain int.** Shifts on signed ints are risky; use `1u`.
- **Not clamping the key index.** Out-of-range kinds corrupt the mask.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The gray door opens when you walk into it.
- The red door stays shut until you have found the red key.
- You cannot walk around a door.
- Opening the red door does not remove the red key from the top row.

## Exercises

1. Pack the held keys into a single `unsigned` and print its bits.
2. Add a consume-on-use mode and a test for it.
3. Add a fourth color and a door that needs two keys.
4. Save and load the key mask and door flags with the `0x17` format.
5. Make the door animate its opening with `0x86`.
6. Add a locked chest that needs a key and drops a pickup.
7. Add a key that is consumed and one that is not, side by side.
8. Draw the key on the door so the lock is readable.

## Answers

1. The keys already are one `unsigned`. Print `(keys >> i) & 1` for i from 3 down to 0; red and blue together give 0110.
2. Add `bool consume` to `door_t`, and after opening clear the bit: `k->keys &= ~bit(need)`. The test opens one red door and expects the second to stay shut.
3. Let the door store a mask of needed bits and open when `(keys & need) == need`.
4. Write `keys` as one number and one flag per door. On load, clear bits that belong to no key.
5. Give the door an `open_amount` from 0 to 1 that grows with a timer, and draw the door shorter by that share. It stops blocking at 1.
6. Use a `door_t` for the lock and place a `pickup_t` when `door_try` returns true.
7. With the field from answer 2, a red door that consumes and a blue one that does not can stand next to each other.
8. Draw a small square in `key_color(need)` in the middle of the door, and nothing for `KEY_NONE`.

## What you learned

- A small inventory of kinds is a bitmask: one bit per kind, tested and set with `&` and `|`.
- A key kind maps to a bit by shifting `1u`.
- Carrying is not spending - non-consumption is a design rule worth pinning.
- A door is a kind plus an open flag; the test is a pure function.
- Bounds on the kind keep the mask from corrupting.
- Bitmasks serialize as one integer.

## Next

[Lesson 0x8D - Enemy State Machine](chapter-0x8D-enemy-state-machine.md): the first enemy - an entity with states, sight and a transition table, the start of block 19.
