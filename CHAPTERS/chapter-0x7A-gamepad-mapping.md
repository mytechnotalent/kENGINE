# Lesson 0x7A - Gamepad Mapping

> **Before you start:** [Lesson 0x79 - Input Buffer](chapter-0x79-input-buffer.md)
>
> **Goal:** merge many devices into one action set. A binding table says where each action's value comes from - a digital key source, a stick axis or a trigger - and duplicates merge by the larger magnitude. The merge and per-source values are tested; the demo moves a square from WASD and the left stick and fires from Space and the trigger.
>
> **Files:** [`lessons/0x7A-gamepad-mapping/`](../lessons/0x7A-gamepad-mapping/)

Controls: `WASD` or the left stick move, `Space` or the right trigger fires, `Esc` exits.

By the end you will be able to explain action mapping across devices, why merge uses magnitude rather than a sum, how the stick dead zone applies, and how the same actions serve keyboard and pad.

## What you need

- Lessons `0x2F` (input devices) and `0x79` (input buffer) finished
- `clang-format` for the format check

## Many devices, one action set

The game should not care whether "move right" came from `D` or a stick. The layer between raw devices and the game is the **action map**:

```
raw devices -> binding table -> action values -> game
```

- **Raw state** is per frame: a handful of digital sources, the left stick and a trigger.
- **Bindings** say which raw source fills which action.
- **Action values** are the merged result, `-1..1` per action.

`0x0A` built the action table for keys; `0x2F` normalized the stick; this lesson merges them.

```c
typedef struct {
  float keys[MAP_ACTIONS]; // Digital axes or buttons per key source.
  Vector2 stick;         // Left stick, -1..1.
  float trigger;         // Right trigger, -1 released to 1 pressed.
} raw_t;

typedef struct {
  int action; // Action filled.
  src_t src;  // Source kind.
  int key;    // Key index for SRC_KEY.
} binding_t;
```

## Per-source values

```c
float binding_value(const binding_t *b, const raw_t *r, float dead) {
  if (b->src == SRC_KEY)
    return b->key >= 0 && b->key < MAP_ACTIONS ? clamp1(r->keys[b->key]) : 0.0f;
  if (b->src == SRC_TRIGGER)
    return (clamp1(r->trigger) + 1.0f) * 0.5f;
  Vector2 s = stick_deadzone(r->stick.x, r->stick.y, dead);
  return b->src == SRC_STICK_X ? s.x : s.y;
}
```

- **Keys** arrive already shaped as floats (`D - A` gives -1, 0 or 1), clamped to `-1..1` so a malformed source cannot escape the range.
- **Triggers** need a conversion. raylib reports -1 for a released trigger and 1 for a fully pressed one, but an action wants 0 to 1. Add 1 and halve: -1 becomes 0, 0 becomes 0.5, 1 becomes 1. Cutting off the negative numbers instead would ignore the first half of the way.
- **Sticks** go through the radial dead zone from `0x2F`, which removes drift and rescales the remaining range, then the requested component is taken.

Index checks mean a bad key index reads zero rather than memory.

## Merging

Two bindings can target the same action - the keyboard and stick both move right:

```c
float pad_merge(float a, float b) { return fabsf(a) >= fabsf(b) ? a : b; }
```

Larger magnitude wins, keeping its sign. Why not sum?

- A stick at 1.0 plus a key at 1.0 would give 2.0 - outside the action's range, doubling speed.
- Opposite inputs (stick left, key right) would cancel to zero instead of expressing the stronger intent.

Magnitude-merge treats the sources as alternatives: whichever is pushed harder is what the player means. Summing and clamping is the other common choice, better for additive controls like two-stick steering - the exercise.

## Filling the actions

```c
void map_actions(mapped_t *out, const binding_t *bindings, int n,
                 const raw_t *r, float dead) {
  for (int i = 0; i < MAP_ACTIONS; ++i)
    out->value[i] = 0.0f;
  for (int i = 0; i < n; ++i)
    apply(out, &bindings[i], binding_value(&bindings[i], r, dead));
}
```

Clear, then merge every binding. `apply` validates the action index and merges.

The binding table is data:

```c
static const binding_t BINDINGS[] = {{0, SRC_KEY, 0}, {0, SRC_STICK_X, 0},
                                     {1, SRC_KEY, 1}, {1, SRC_STICK_Y, 0},
                                     {2, SRC_KEY, 2}, {2, SRC_TRIGGER, 0}};
```

Two rows per action - one per device - and adding a device is adding rows, not code.

## The demo

The raw state is read from raylib: WASD into key axes, the left stick and right trigger from gamepad 0 when one is available. Actions 0 and 1 move the square, action 2 is "fire" shown as a bar. The bars display the merged values, so pressing `D` and pushing the stick both fill the same bar.

## New words

| Word | Meaning |
| --- | --- |
| action map | bindings from raw sources to logical actions |
| raw state | this frame's device values |
| binding | one action-source pair |
| merge | combining several sources for one action |
| magnitude merge | keep the value farthest from zero |
| dead zone | ignored center of a stick |
| trigger | analog button, 0..1 |
| source kind | key, stick axis or trigger |
| rebinding | changing the table at run time |

## The code

```
src/
  main.c      <- entry point
  game.c      <- raw input, bindings and display
  game.h
  padmap.c    <- per-source values and merging
  padmap.h
  inputdev.c  <- stick dead zone, reused from 0x2F
  inputdev.h
tests/
  padmap_test.c <- key, trigger, stick, merge, actions
```

`inputdev.c/.h` are identical to Lesson `0x2F` and are not repeated here.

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
// src/padmap.h
#ifndef PADMAP_H
#define PADMAP_H

#include "raylib.h"

// Actions and key sources tracked.
#define MAP_ACTIONS 4

/**
 * @brief Raw device state for one frame
 */
typedef struct {
  float keys[MAP_ACTIONS]; // Digital axes or buttons per key source.
  Vector2 stick;           // Left stick, -1..1.
  float trigger;           // Right trigger, -1 released to 1 pressed.
} raw_t;

/**
 * @brief Where an action gets its value
 */
typedef enum {
  SRC_KEY,     // One digital source.
  SRC_STICK_X, // Left stick horizontal.
  SRC_STICK_Y, // Left stick vertical.
  SRC_TRIGGER, // Right trigger.
  SRC_KINDS,   // Number of source kinds.
} src_t;

/**
 * @brief One action source
 */
typedef struct {
  int action; // Action filled.
  src_t src;  // Source kind.
  int key;    // Key index for SRC_KEY.
} binding_t;

/**
 * @brief Final value per action
 */
typedef struct {
  float value[MAP_ACTIONS]; // -1..1
} mapped_t;

/**
 * @brief Larger magnitude of two values, keeping its sign
 *
 * @param a first value
 * @param b second value
 * @return the one farther from zero
 */
float pad_merge(float a, float b);

/**
 * @brief Value produced by one binding
 *
 * @param b binding
 * @param r raw state
 * @param dead stick dead zone
 * @return value, -1..1
 */
float binding_value(const binding_t *b, const raw_t *r, float dead);

/**
 * @brief Fill every action from a binding table
 *
 * Duplicate actions merge by magnitude.
 *
 * @param out mapped values, cleared first
 * @param bindings table
 * @param n bindings
 * @param r raw state
 * @param dead stick dead zone
 * @return none
 */
void map_actions(mapped_t *out, const binding_t *bindings, int n,
                 const raw_t *r, float dead);

#endif // PADMAP_H
```

```c
// src/padmap.c
#include "padmap.h"
#include "inputdev.h"
#include <math.h>

/**
 * @brief Clamp a value to -1..1
 *
 * @param v value
 * @return clamped value
 */
static float clamp1(float v) {
  return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
}

float pad_merge(float a, float b) { return fabsf(a) >= fabsf(b) ? a : b; }

float binding_value(const binding_t *b, const raw_t *r, float dead) {
  if (b->src == SRC_KEY)
    return b->key >= 0 && b->key < MAP_ACTIONS ? clamp1(r->keys[b->key]) : 0.0f;
  if (b->src == SRC_TRIGGER)
    return (clamp1(r->trigger) + 1.0f) * 0.5f;
  Vector2 s = stick_deadzone(r->stick.x, r->stick.y, dead);
  return b->src == SRC_STICK_X ? s.x : s.y;
}

/**
 * @brief Store a value into its action, merging duplicates
 *
 * @param out mapped values
 * @param b binding
 * @param v value
 * @return none
 */
static void apply(mapped_t *out, const binding_t *b, float v) {
  if (b->action < 0 || b->action >= MAP_ACTIONS)
    return;
  out->value[b->action] = pad_merge(out->value[b->action], v);
}

void map_actions(mapped_t *out, const binding_t *bindings, int n,
                 const raw_t *r, float dead) {
  for (int i = 0; i < MAP_ACTIONS; ++i)
    out->value[i] = 0.0f;
  for (int i = 0; i < n; ++i)
    apply(out, &bindings[i], binding_value(&bindings[i], r, dead));
}
```

```c
// src/game.c
#include "game.h"
#include "padmap.h"
#include "raylib.h"
#include "raymath.h"

// Movement speed in pixels per second.
#define SPEED 300.0f
// Dead zone for the stick.
#define DEAD 0.2f
// Square half size.
#define HALF 16.0f

// Every action source.
static const binding_t BINDINGS[] = {{0, SRC_KEY, 0}, {0, SRC_STICK_X, 0},
                                     {1, SRC_KEY, 1}, {1, SRC_STICK_Y, 0},
                                     {2, SRC_KEY, 2}, {2, SRC_TRIGGER, 0}};
// Number of bindings.
#define BIND_N (int)(sizeof(BINDINGS) / sizeof(BINDINGS[0]))

// Raw device state.
static raw_t raw;
// Final action values.
static mapped_t mapped;
// Square center.
static Vector2 square = {400, 200};

/**
 * @brief Read the keyboard into the raw sources
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  raw.keys[0] = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  raw.keys[1] = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  raw.keys[2] = IsKeyDown(KEY_SPACE) ? 1.0f : 0.0f;
}

/**
 * @brief Read the pad's axes into the raw sources
 *
 * @param none
 * @return none
 */
static void read_axes(void) {
  raw.stick.x = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
  raw.stick.y = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);
  raw.trigger = GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_TRIGGER);
}

/**
 * @brief Read the gamepad into the raw sources
 *
 * @param none
 * @return none
 */
static void read_pad(void) {
  raw.stick = (Vector2){0};
  raw.trigger = -1.0f;
  if (IsGamepadAvailable(0))
    read_axes();
}

/**
 * @brief Move the square by the mapped value
 *
 * @param dt seconds
 * @return none
 */
static void move_square(float dt) {
  square.x = Clamp(square.x + mapped.value[0] * SPEED * dt, HALF,
                   (float)SCREEN_W - HALF);
  square.y = Clamp(square.y + mapped.value[1] * SPEED * dt, HALF,
                   (float)SCREEN_H - HALF);
}

/**
 * @brief Merge inputs and move the square
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  read_keys(), read_pad();
  map_actions(&mapped, BINDINGS, BIND_N, &raw, DEAD);
  move_square(dt);
}

/**
 * @brief Draw one action bar
 *
 * @param i action index
 * @param name label
 * @return none
 */
static void draw_bar(int i, const char *name) {
  float v = mapped.value[i];
  DrawText(name, 10, 60 + i * 40, 16, DARKGRAY);
  DrawRectangle(90, 64 + i * 40, (int)(fabsf(v) * 200.0f), 10,
                v < 0.0f ? MAROON : DARKGREEN);
}

/**
 * @brief Draw the action bars
 *
 * @param none
 * @return none
 */
static void draw_bars(void) {
  const char *names[] = {"move x", "move y", "fire"};
  for (int i = 0; i < 3; ++i)
    draw_bar(i, names[i]);
}

/**
 * @brief Draw the moved square
 *
 * @param none
 * @return none
 */
static void draw_square(void) {
  DrawRectangle((int)(square.x - HALF), (int)(square.y - HALF), (int)(2 * HALF),
                (int)(2 * HALF), ORANGE);
}

/**
 * @brief Draw the square and the bars
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_square();
  DrawText("WASD / left stick move   Space / trigger fire", 10, 10, 16, GRAY);
  draw_bars();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7A: Gamepad");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x7A-gamepad-mapping
make run
```

Press `D` and push the stick - the same "move x" bar fills from either, and at full deflection the square moves at the same speed with both. A stick pushed half way moves it more slowly, which a key can not do.

## Line by line

### `raw_t` and `binding_t`

The frame's device values and one row of the mapping table. `mapped_t` is the output.

### `clamp1`

Keeps any source inside the action range.

### `pad_merge`

Magnitude comparison, sign preserved. On a tie the first value stays. With the stick fully left and `D` held, -1 meets 1, and the keyboard wins because its row comes first in the table.

### `binding_value`

The three source kinds: key (bounds-checked, clamped), trigger (from -1..1 to 0..1), stick (dead-zoned vector, then component).

### `apply`

Bounds-check the action and merge into it.

### `map_actions`

Clear and merge every binding. The order of the bindings matters only for ties between opposite values of the same size, such as -1 and 1.

### `read_keys` and `read_pad`

The only raylib-touching code: key states into float axes, and the gamepad's stick and trigger if present. Without a controller the trigger is set to -1, its released position. A 0 there would mean "half pressed" and the player would fire all the time.

### `update`

Read, map, move. The game sees one number per action and does not know which device it came from.

### `draw_bars`

The three action values as bars, the visible proof that both devices feed the same actions.

## Under the hood

- **Input abstraction layers.** Devices -> raw state -> action map -> game, each replaceable. `0x0A` did the key table, `0x2F` the device state, this the merge.
- **Rebinding** changes the table at run time - the bindings are data, so a config file (`0x14`) can own them.
- **Magnitude versus sum.** Alternatives: sum and clamp (additive steering), priority order (last device wins), or per-device axes combined in the game.
- **Prompts by last device.** Track which device produced the last nonzero input and draw `Space` or the trigger glyph accordingly.
- **Analog to digital.** Buttons from analog inputs use thresholds with hysteresis (`0x34`'s idea) to avoid chatter at the boundary.
- **Multiple gamepads.** Source indices grow with the device count; the table rows can name device too.
- **Determinism.** The mapper is pure given the raw state - easy to test, easy to replay (`inputbuf` + recorded raw states).
- **Dead zone choice.** Radial (`0x2F`) is right for sticks; triggers often use a small threshold rather than a dead zone.

## Testing

`make test` runs `tests/padmap_test.c` against the real `padmap.c` (with `inputdev.c`):

- key values pass through clamped, and a bad key index reads zero
- triggers map from `-1..1` to `0..1`, with 0 giving 0.5
- the stick is dead-zoned (inside gives zero) and rescaled (full gives one)
- merging keeps the larger magnitude and its sign
- duplicate bindings merge into one action, and out-of-range actions are ignored

The merge test is the one that pins magnitude-over-sum.

## Common mistakes

- **Summing sources.** Speed doubles; opposite inputs cancel.
- **Forgetting the dead zone.** Stick drift moves the player.
- **Treating a trigger like a button.** Its rest position is -1, not 0.
- **Not clamping trigger or key values.**
- **Indexing keys without bounds checks.**
- **Reading the gamepad without checking availability.**
- **Applying the dead zone per component.** The radial version is the correct one.
- **Hardcoding device checks in the game.** Bind instead.
- **Mixing raw and mapped values in movement.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- Without a controller the `fire` bar is empty until you press `Space`.
- With a controller, the `fire` bar grows smoothly from the very start of the trigger's way.
- `D` and the stick fill the same bar.
- `make test` passes.

## Exercises

1. Add a sum-and-clamp merge mode and compare.
2. Support a second gamepad.
3. Rebind from a config file (`0x14`).
4. Show device glyphs based on the last used device.
5. Add a threshold-with-hysteresis button from an analog trigger.
6. Record raw states and replay them.
7. Add the right stick as a look source.
8. Test on a real controller and report axis conventions.

## Answers

1. Add the values and call `clamp1`. Stick left and key right now cancel to 0.
2. Give `binding_t` a device number and `raw_t` one stick and trigger per device. Fill them in a loop over `IsGamepadAvailable(i)`.
3. Write one line per binding: action, source, key. Parse it into a table that is no longer `const`.
4. After reading, remember the source of the last value that was not at rest. Pick the text from it.
5. Switch on above 0.6 and off below 0.4. In between keep the last state.
6. Write the `raw_t` of each frame to a file. When replaying, read it instead of calling `read_keys` and `read_pad`.
7. Add a second `Vector2` to `raw_t` and the kinds `SRC_LOOK_X` and `SRC_LOOK_Y`, with the same dead zone.
8. Print all axes with `GetGamepadAxisMovement`. Look at the values at rest, and at the sign when you push the stick up: up is negative.

## What you learned

- An action map decouples devices from gameplay.
- A binding is action plus source; duplicates are normal.
- Magnitude merge combines sources without exceeding the range or cancelling opposites.
- Sticks go through the radial dead zone before use; triggers and keys are clamped.
- Bounds checks on action and key indices keep bad data harmless.
- The raw state is read once per frame and mapped purely.

## Next

[Lesson 0x7B - Combo Inputs](chapter-0x7B-combo-inputs.md): sequences of presses within a time window, recognized and buffered.
