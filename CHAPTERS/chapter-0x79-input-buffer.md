# Lesson 0x79 - Input Buffer

> **Before you start:** [Lesson 0x78 - Camera Follow](chapter-0x78-camera-follow.md)
>
> **Goal:** stop losing presses. Buffer recent inputs with short lifetimes and consume them when the action becomes possible - the jump buffer and coyote time that make platforming feel responsive. The buffer ring is tested; the demo jumps with a cooldown, a buffer and a ledge.
>
> **Files:** [`lessons/0x79-input-buffer/`](../lessons/0x79-input-buffer/)

Controls: `A`/`D` move, `Space` jumps, `Esc` exits.

By the end you will be able to explain why buffering exists, how a ring of expiring presses works, what jump buffering and coyote time forgive, and where else buffers appear.

## What you need

- Lessons `0x78` (camera follow) and `0x68` (body physics) finished
- `clang-format` for the format check

## The felt problem

A player presses jump a few frames before landing. The game checks `grounded && jump`, sees airborne, and drops the press. Nothing is technically wrong - and the player says "it ignored me".

The same happens during an attack animation, a dash cooldown, or a landing transition. Human timing is sloppy; a rigid check punishes it.

The fix is to remember the press for a short window and try again:

```
press -> buffer (0.15 s) -> each frame: if action possible and buffer has it, do it
```

That is a **buffer**: recent intent with an expiry.

## The two classic forgives

- **Jump buffer:** a jump pressed moments before landing still jumps on the first grounded frame.
- **Coyote time:** a jump pressed moments after walking off a ledge still works, for a short grace period - named after the cartoon coyote who hangs in the air.

Both come from the same buffer plus timers, and both are what makes a platformer feel good rather than precise-to-a-fault.

## The ring

```c
typedef struct {
  int action; // Action id.
  float time; // Seconds remaining.
} buf_item_t;

typedef struct {
  buf_item_t items[BUF_MAX]; // Ring slots.
  int head;                 // Oldest.
  int count;                // Stored.
} inputbuf_t;
```

- **Push:** append at `head + count`, refuse when full or invalid.
- **Age:** subtract `dt` from every item, then remove expired ones.
- **Consume:** find the oldest press of an action and remove it, preserving order.
- **Time:** the newest remaining time for an action, for UI.

The aging is the subtle part: items have their own lifetimes, so an older item can outlive a newer one. Removing only from the head would miss expired items in the middle, so aging scans and removes any expired entry (from the back, so indices stay valid).

Removal shifts the entries after it left one slot - an order-preserving delete in a ring, O(n) for n at most 8.

## Consuming

```c
bool buf_consume(inputbuf_t *b, int action) {
  for (int i = 0; i < b->count; ++i)
    if (b->items[(b->head + i) % BUF_MAX].action == action)
      return remove_at(b, i), true;
  return false;
}
```

Oldest first: if the player mashed twice, the earlier press is used first. Consuming removes exactly one, so a second press stays buffered for the next opportunity.

## The demo

A body with gravity (`0x68`), a floor that drops at x = 500, a 0.5-second jump cooldown, a 0.15-second buffer and 0.1-second coyote time.

- Press `Space` during the cooldown or a few frames before landing: it is buffered and fires at the first allowed frame.
- Walk off the ledge and press within 0.1 s: still jumps.
- The HUD shows the body state, time since airborne, cooldown, and a bar for the buffered press's remaining life.

Try mashing jump: one press becomes one jump, and the extra presses expire.

## New words

| Word | Meaning |
| --- | --- |
| input buffer | recent presses with expiry |
| jump buffer | forgiving a jump pressed too early |
| coyote time | forgiving a jump pressed moments after leaving ground |
| cooldown | lockout after an action |
| expiry | time after which a press is dropped |
| ring | fixed array with head and count |
| consume | take one matching press |
| order-preserving removal | deleting without disturbing the rest |
| action id | the logical input name |

## The code

```
src/
  main.c      <- entry point
  game.c      <- player, jump rules and display
  game.h
  inputbuf.c  <- ring of expiring presses
  inputbuf.h
  body.c      <- gravity and clamping, reused from 0x68
  body.h
tests/
  inputbuf_test.c <- init, push, age, mixed, consume, full, time
```

`body.c/.h` are identical to Lesson `0x68` and are not repeated here.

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
// src/inputbuf.h
#ifndef INPUTBUF_H
#define INPUTBUF_H

#include <stdbool.h>

// Maximum buffered presses.
#define BUF_MAX 8

/**
 * @brief One buffered press
 */
typedef struct {
  int action; // Action id.
  float time; // Seconds remaining.
} buf_item_t;

/**
 * @brief A ring of recent presses
 */
typedef struct {
  buf_item_t items[BUF_MAX]; // Ring slots.
  int head;                  // Oldest.
  int count;                 // Stored.
} inputbuf_t;

/**
 * @brief Empty the buffer
 *
 * @param b buffer
 * @return none
 */
void buf_init(inputbuf_t *b);

/**
 * @brief Record a press
 *
 * @param b buffer
 * @param action action id
 * @param lifetime seconds it stays valid
 * @return false when full or invalid
 */
bool buf_push(inputbuf_t *b, int action, float lifetime);

/**
 * @brief Age every press and drop the expired ones
 *
 * @param b buffer
 * @param dt seconds since the last frame
 * @return none
 */
void buf_age(inputbuf_t *b, float dt);

/**
 * @brief Whether an action is buffered
 *
 * @param b buffer
 * @param action action id
 * @return true when present
 */
bool buf_has(const inputbuf_t *b, int action);

/**
 * @brief Remove the oldest press of an action
 *
 * @param b buffer
 * @param action action id
 * @return true when one was removed
 */
bool buf_consume(inputbuf_t *b, int action);

/**
 * @brief Remaining time of the newest press of an action
 *
 * @param b buffer
 * @param action action id
 * @return seconds, 0 when absent
 */
float buf_time(const inputbuf_t *b, int action);

#endif // INPUTBUF_H
```

```c
// src/inputbuf.c
#include "inputbuf.h"

void buf_init(inputbuf_t *b) {
  b->head = 0;
  b->count = 0;
}

bool buf_push(inputbuf_t *b, int action, float lifetime) {
  if (b->count >= BUF_MAX || action < 0 || lifetime <= 0.0f)
    return false;
  b->items[(b->head + b->count) % BUF_MAX] = (buf_item_t){action, lifetime};
  ++b->count;
  return true;
}

/**
 * @brief Remove the item at a logical index, keeping order
 *
 * @param b buffer
 * @param i index from the oldest
 * @return none
 */
static void remove_at(inputbuf_t *b, int i) {
  for (int k = i; k < b->count - 1; ++k)
    b->items[(b->head + k) % BUF_MAX] = b->items[(b->head + k + 1) % BUF_MAX];
  --b->count;
}

void buf_age(inputbuf_t *b, float dt) {
  for (int i = 0; i < b->count; ++i)
    b->items[(b->head + i) % BUF_MAX].time -= dt;
  for (int i = b->count - 1; i >= 0; --i)
    if (b->items[(b->head + i) % BUF_MAX].time <= 0.0f)
      remove_at(b, i);
}

bool buf_has(const inputbuf_t *b, int action) {
  for (int i = 0; i < b->count; ++i)
    if (b->items[(b->head + i) % BUF_MAX].action == action)
      return true;
  return false;
}

/**
 * @brief Remove the item at a logical index, keeping order
 *
 * @param b buffer
 * @param i index from the oldest
 * @return none
 */

bool buf_consume(inputbuf_t *b, int action) {
  for (int i = 0; i < b->count; ++i)
    if (b->items[(b->head + i) % BUF_MAX].action == action)
      return remove_at(b, i), true;
  return false;
}

float buf_time(const inputbuf_t *b, int action) {
  for (int i = b->count - 1; i >= 0; --i)
    if (b->items[(b->head + i) % BUF_MAX].action == action)
      return b->items[(b->head + i) % BUF_MAX].time;
  return 0.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "body.h"
#include "inputbuf.h"
#include "raylib.h"
#include "raymath.h"

// World scale.
#define SCALE 60.0f
// Ground line.
#define GROUND ((float)SCREEN_H - 20.0f)
// Player.
#define HALF 10.0f
#define SPEED 260.0f
#define COYOTE 0.1f
#define COOLDOWN 0.5f
#define BUFFER 0.15f
#define JUMP_SPEED 8.0f
// The buffered action.
#define ACT_JUMP 1

// Player position and physics.
static float px = 100.0f;
static body_t body = {1.0f, 0.0f, false};
// Buffered presses.
static inputbuf_t buf;
// Seconds airborne and cooldown left.
static float air, cooldown;

/**
 * @brief Floor height at a position, a ledge at x = 500
 *
 * @param x position
 * @return height
 */
static float floor_at(float x) { return x < 500.0f ? 1.0f : 0.0f; }

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Move the player and record jumps
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  px = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (IsKeyPressed(KEY_SPACE))
    buf_push(&buf, ACT_JUMP, BUFFER);
}

/**
 * @brief Age the coyote timer and the cooldown
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void age_jump(float dt) {
  air = body.grounded ? 0.0f : air + dt;
  cooldown = cooldown > 0.0f ? cooldown - dt : 0.0f;
}

/**
 * @brief Jump when the buffer, coyote time and cooldown allow
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_jump(float dt) {
  age_jump(dt);
  if (!body.grounded && air >= COYOTE)
    return;
  if (cooldown > 0.0f || !buf_consume(&buf, ACT_JUMP))
    return;
  body.vz = JUMP_SPEED, body.grounded = false, cooldown = COOLDOWN;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  buf_age(&buf, dt);
  update_player(dt);
  body_step(&body, (bounds_t){floor_at(px), 5.0f}, dt);
  update_jump(dt);
}

/**
 * @brief Draw one floor slab
 *
 * @param x left
 * @param w width
 * @param h height
 * @return none
 */
static void slab(float x, float w, float h) {
  DrawRectangle((int)x, (int)screen_y(h), (int)w, 20, DARKGREEN);
}

/**
 * @brief Draw the two floor levels and the step
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  slab(0.0f, 500.0f, 1.0f);
  slab(500.0f, (float)SCREEN_W - 500.0f, 0.0f);
  DrawLine(500, (int)screen_y(1.0f), 500, (int)screen_y(0.0f), DARKGREEN);
}

/**
 * @brief Draw the player
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(px - HALF), (int)screen_y(body.z + BODY_HEIGHT),
                (int)(2 * HALF), (int)(BODY_HEIGHT * SCALE), MAROON);
}

/**
 * @brief Draw the state and a buffer bar
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("z %.2f  %s  air %.2f  cd %.2f", body.z,
                      body.grounded ? "ground" : "air", air, cooldown),
           10, 10, 16, DARKGRAY);
  DrawRectangle(10, 40, (int)(buf_time(&buf, ACT_JUMP) / BUFFER * 120.0f), 8,
                MAROON);
  DrawText("Space jump  A/D move  Esc quit", 10, 60, 16, GRAY);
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
  draw_world();
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x79: Input Buffer");
  buf_init(&buf);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x79-input-buffer
make run
```

Jump off the ledge while pressing `Space` a moment too late - it still jumps (coyote). Press `Space` during the cooldown - it fires as soon as the cooldown ends (buffer).

## Line by line

### `buf_item_t` and `inputbuf_t`

An action and its remaining life, in a ring with a head and a count - the same ring as `0x13` and `0x2B`.

### `buf_push`

Capacity and validity checks, write at `head + count`, increment.

### `remove_at`

Shift the following entries left, decrement. Order is preserved so "oldest first" still holds.

### `buf_age`

Decrement everything, then remove expired entries from the back so earlier indices stay valid. The back-to-front scan is what handles a newer short-lived press expiring before an older long-lived one.

### `buf_has`

Linear search by action.

### `buf_consume`

The oldest matching press is removed and reported - one press per call, so mashing leaves extras for later.

### `buf_time`

Newest remaining time for an action, for the HUD bar.

### `floor_at`

A step function: floor 1 until x = 500, then 0 - a ledge.

### `update_player`

Move and, on the press edge, push the jump action.

### `age_jump`

Coyote timer (reset on ground) and cooldown.

### `update_jump`

The rule in two exits: too long airborne, or cooling down / nothing buffered. If neither, spend the buffer and jump.

### `update`

Age the buffer, move, step the body (gravity and floor/ceiling from `0x68`), then the jump rule.

### The draw functions

Floor slabs, the player at its feet height, and the state with the buffer bar.

## Under the hood

- **Jump buffer and coyote time** are the two most common forgiveness mechanics; both are a timer plus a buffer check.
- **Fighting games** buffer motion inputs for tens of milliseconds so quarter-circles register during recovery frames - the same ring with sequences instead of single actions.
- **Action mapping** (`0x0A`) turns keys into action ids; the buffer stores actions, not keys, so rebinding is unaffected.
- **Countdowns versus timestamps:** storing remaining time is simple; storing press timestamps and subtracting is equivalent and avoids drift with variable `dt`.
- **Determinism** with fixed steps (`0x0B`): the buffer ages per tick, so replays reproduce exactly.
- **Buffer size** trades generosity for memory - eight is plenty for a platformer, hundreds for a combo system.
- **Event queue versus input buffer:** the queue (`0x2B`) carries every event for systems; the buffer keeps recent intent with expiry for the controller.
- **Consuming at the right moment** is the design: consume when the action happens, not when the key is pressed.

## Testing

`make test` runs `tests/inputbuf_test.c` against the real `inputbuf.c`:

- init is empty
- pushes record, invalid ones are refused
- items expire after their lifetime
- a newer short press expires before an older long one
- consuming removes one and keeps the others
- the buffer stops at capacity
- the newest remaining time is reported

The mixed-lifetime test is the important one: it fails if aging only checks the head.

## Common mistakes

- **Dropping only from the head.** Mixed lifetimes expire out of order.
- **No expiry.** Presses fire much later, unexpectedly.
- **Consuming all matching presses.** One action per press.
- **Storing keys instead of actions.**
- **Buffering forever.** The lifetime is the whole point.
- **Checking the buffer before the cooldown.** You consume a press that cannot act yet.
- **Frame-counted lifetimes.** Use seconds.
- **Removing from the front without shifting.** The ring's order breaks.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The red bar appears on every press of `Space` and shrinks in a moment.
- A press shortly before the landing makes the player jump at the landing.
- A press shortly after walking off the ledge at x = 500 still jumps.
- `make test` passes.

## Exercises

1. Buffer a dash and an attack too.
2. Visualize the buffer's contents as slots.
3. Add a combo buffer that matches sequences.
4. Make the buffer size configurable from a map property.
5. Add a press-edge display to compare with the raw key.
6. Buffer the mouse as well as the keyboard.
7. Test with a fixed timestep for determinism.
8. Measure how often the buffer rescued a press during play.

## Answers

1. Give each its own id, such as 2 and 3, push them on their keys, and call `buf_consume` where the dash or attack may start.
2. Loop from 0 to `count` over `items[(head + i) % BUF_MAX]` and draw a box with the action number and a bar for the time.
3. Lesson `0x7B` builds this.
4. The array keeps `BUF_MAX` places. Add a field `limit` and refuse a push when `count` reaches it. Read the limit from the map and clamp it to `1..BUF_MAX`.
5. Draw one lamp for `IsKeyDown(KEY_SPACE)` and one for `IsKeyPressed(KEY_SPACE)`. The second is lit for a single frame.
6. Call `buf_push` with an attack id when `IsMouseButtonPressed` is true. The buffer does not care where a press comes from.
7. Read the keys once per frame and run `buf_age`, `body_step` and `update_jump` with 1/60 per tick. The same presses at the same ticks give the same jumps.
8. Compare the remaining time when a press is consumed with `BUFFER`. When it is smaller, the press waited, so count it as rescued.

## What you learned

- Presses in narrow timing windows are lost without buffering.
- A buffer is a ring of recent presses with lifetimes, consumed when actions become possible.
- Jump buffering and coyote time are the classic pair.
- Aging must remove any expired item, not only the oldest.
- Consuming removes one oldest match and preserves order.
- Buffering stores actions, not keys, and lives beside cooldowns and input mapping.
- The same structure scales to combos and motion inputs.

## Next

[Lesson 0x7A - Gamepad Mapping](chapter-0x7A-gamepad-mapping.md): sticks, triggers and buttons mapped into the same actions.
