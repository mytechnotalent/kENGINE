# Lesson 0x0A - Input Mapping

> **Before you start:** [Lesson 0x09 - Audio Basics](chapter-0x09-audio-basics.md)
>
> **Goal:** stop hardcoding keys. Turn raw keyboard input into named actions - `ACTION_UP`, `ACTION_LEFT` - stored in a table that can be rebound at run time, and keep the mapping logic pure enough to test without a window.
>
> **Files:** [`lessons/0x0A-input-mapping/`](../lessons/0x0A-input-mapping/)

Controls: `WASD` move the square. `Tab` selects an action, `Enter` starts
rebinding, and the next printable key becomes the new binding. `Esc` exits.

By the end you will be able to explain what an enum is, why a binding table is
an array, the difference between a key being held and being pressed, and how a
small state machine implements rebinding.

## What you need

- Lesson `0x09` finished
- `clang-format` for the format check

## Why map input at all

The direct approach from earlier lessons:

```c
if (IsKeyDown(KEY_W))
  player.y -= speed;
if (IsKeyDown(KEY_A))
  player.x -= speed;
```

It works, and it is a dead end:

- The key is spread through the game code. To change it you edit many places.
- Rebinding is impossible without editing and recompiling.
- Supporting arrows, `ZQSD` or a gamepad means duplicating every check.
- The game code says "W", when it means "move up". Those are different ideas.

The fix is an **indirection**: keys are bound to **actions**, and the game asks
about actions.

```
physical key        action            game code
KEY_W ----------> ACTION_UP -----> player.y -= speed
KEY_UP ---------> ACTION_UP          (another key, same action)
KEY_S ----------> ACTION_DOWN ---> player.y += speed
```

Now the game never mentions a key, and the table can change while it runs.

## The enum

```c
typedef enum {
  ACTION_UP,    // Move up.
  ACTION_DOWN,  // Move down.
  ACTION_LEFT,  // Move left.
  ACTION_RIGHT, // Move right.
  ACTION_COUNT, // Number of actions, not an action itself.
} action_t;
```

An **enum** ("enumeration") is a list of named integer constants. The compiler
gives the first name `0`, the next `1`, and so on:

```
ACTION_UP    = 0
ACTION_DOWN  = 1
ACTION_LEFT  = 2
ACTION_RIGHT = 3
ACTION_COUNT = 4
```

`ACTION_COUNT` is a sentinel: it is the number of real actions, and it is not
itself an action. Loops use it as the limit, and arrays use it as their size.
Adding a new action before it automatically grows both.

`action_t` is the type's name, from `typedef`. Under the hood it is a whole
number, which matters: C lets you cast any integer to an enum, even an invalid one:

```c
action_t bad = (action_t)99;  // legal to write, meaningless
```

That is why every function that takes an `action_t` checks its range.

## The binding table

```c
static int bindings[ACTION_COUNT];
```

An array with one slot per action. Action `i`'s key is `bindings[i]`. Because
the enum values are `0..3`, they work directly as indices - a common and
deliberate C pattern.

```
bindings:
index:    0 (UP)   1 (DOWN)   2 (LEFT)   3 (RIGHT)
        +---------+----------+----------+----------+
        |  KEY_W  |  KEY_S   |  KEY_A   |  KEY_D   |
        +---------+----------+----------+----------+
```

The defaults live in `action_reset`:

```c
static const int defaults[ACTION_COUNT] = {KEY_W, KEY_S, KEY_A, KEY_D};
```

`static const` means the table is created once, never changed, and private to
the function's translation unit.

## Key codes

raylib represents every key as an integer, `KEY_A`, `KEY_LEFT`, `KEY_ENTER` and
so on. For printable characters the values match ASCII: `KEY_A` is 65, `KEY_ONE`
is 49, `KEY_SPACE` is 32. Special keys (arrows, function keys) get larger codes.

`GetKeyName(key)` asks the operating system for a key's text, which is how the
HUD shows `up: w`. Some keys have no text: for `KEY_SPACE` it returns `NULL`, and
printing `NULL` with `%s` is a bug. `action_key_text` fills those gaps.

## Held versus pressed

Two different questions:

```c
IsKeyDown(key)     // is it held right now? true every frame
IsKeyPressed(key)  // did it go down this frame? true once
```

Movement uses *held*: the square moves as long as you hold the key. Rebinding
and selection use *pressed*: one action per press, not sixty per second.

```
key:    up   down down down down   up
IsKeyDown:   0    1    1    1    1     0
IsKeyPressed:0    1    0    0    0     0
```

## The rebinding flow

Two pieces of state:

```c
static action_t selected;  // which action the user chose
static bool waiting;       // true while we want a new key
```

The flow:

1. `Tab` cycles `selected` through the actions.
2. `Enter` sets `waiting = true`.
3. On the next frame, the first printable key pressed is bound to `selected`,
   and `waiting` goes back to false.

While `waiting` is true the player does not move - the update function chooses one path or the other. That is a tiny **state machine**: two states, and input decides which one runs.

Why scan printable keys instead of reading the key queue? If `Enter` were read
from the queue as "the next key", it would bind itself immediately after
starting the rebind. Scanning ASCII 32-126 ignores `Enter` (code 257), the
arrows and other special keys, so a rebind always waits for a printable key.
The limitation - special keys cannot be bound yet - is an exercise.

## New words

| Word | Meaning |
| --- | --- |
| action | a named thing the player can do, independent of keys |
| binding | the key assigned to an action |
| enum | named integer constants grouped as a type |
| sentinel | a special value marking a limit, such as `ACTION_COUNT` |
| key code | raylib's integer for one physical key |
| held / level | true for as long as the key is down |
| pressed / edge | true only on the frame the key goes down |
| state machine | code that switches between named states |
| rebinding | changing which key triggers an action at run time |

## The code

```
src/
  main.c      <- entry point
  game.c      <- player, selection and rebinding
  game.h
  action.c    <- the action enum and binding table
  action.h
  input.c     <- raylib queries
  input.h
  shape.c     <- player and action list
  shape.h
tests/
  action_test.c <- defaults, bind, invalid, reset, labels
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
// src/action.h
#ifndef ACTION_H
#define ACTION_H

/**
 * @brief One named thing the player can do
 */
typedef enum {
  ACTION_UP,    // Move up.
  ACTION_DOWN,  // Move down.
  ACTION_LEFT,  // Move left.
  ACTION_RIGHT, // Move right.
  ACTION_COUNT, // Number of actions, not an action itself.
} action_t;

/**
 * @brief Restore the default bindings
 *
 * @param none
 * @return none
 */
void action_reset(void);

/**
 * @brief Bind a key to an action
 *
 * @param action action, ignored when out of range
 * @param key raylib key code
 * @return none
 */
void action_bind(action_t action, int key);

/**
 * @brief Key bound to an action
 *
 * @param action action
 * @return raylib key code, or -1 when the action is out of range
 */
int action_key(action_t action);

/**
 * @brief Short display name of an action
 *
 * @param action action
 * @return name, or "?" when the action is out of range
 */
const char *action_label(action_t action);

/**
 * @brief Text to show for a bound key
 *
 * @param key raylib key code
 * @param name name from the system, may be NULL
 * @return name, "space" for the space bar, or "?" when there is no name
 */
const char *action_key_text(int key, const char *name);

#endif // ACTION_H
```

```c
// src/action.c
#include "action.h"
#include "raylib.h"
#include <stddef.h>

// Key bound to each action.
static int bindings[ACTION_COUNT];

void action_reset(void) {
  static const int defaults[ACTION_COUNT] = {KEY_W, KEY_S, KEY_A, KEY_D};
  for (int i = 0; i < ACTION_COUNT; ++i)
    bindings[i] = defaults[i];
}

void action_bind(action_t action, int key) {
  if (action < 0 || action >= ACTION_COUNT)
    return;
  bindings[action] = key;
}

int action_key(action_t action) {
  if (action < 0 || action >= ACTION_COUNT)
    return -1;
  return bindings[action];
}

const char *action_label(action_t action) {
  static const char *labels[ACTION_COUNT] = {"up", "down", "left", "right"};
  if (action < 0 || action >= ACTION_COUNT)
    return "?";
  return labels[action];
}

const char *action_key_text(int key, const char *name) {
  if (key == KEY_SPACE)
    return "space";
  return name != NULL && name[0] != '\0' ? name : "?";
}
```

```c
// src/input.h
#ifndef INPUT_H
#define INPUT_H

#include "action.h"
#include <stdbool.h>

/**
 * @brief Whether an action's key is held
 *
 * @param action action
 * @return true while held
 */
bool input_down(action_t action);

/**
 * @brief First printable key pressed this frame
 *
 * @param none
 * @return key code, or 0 when none was pressed
 */
int input_pressed_key(void);

#endif // INPUT_H
```

```c
// src/input.c
#include "input.h"
#include "raylib.h"

bool input_down(action_t action) {
  int key = action_key(action);
  return key >= 0 && IsKeyDown(key);
}

int input_pressed_key(void) {
  for (int k = 32; k <= 126; ++k)
    if (IsKeyPressed(k))
      return k;
  return 0;
}
```

```c
// src/shape.h
#ifndef SHAPE_H
#define SHAPE_H

#include "action.h"
#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Draw the player square
 *
 * @param pos center in screen pixels
 * @param size side in pixels
 * @param color fill color
 * @return none
 */
void shape_player(Vector2 pos, float size, Color color);

/**
 * @brief Draw the action list
 *
 * @param selected highlighted action
 * @param waiting true while a new key is expected
 * @return none
 */
void shape_actions(action_t selected, bool waiting);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raylib.h"

void shape_player(Vector2 pos, float size, Color color) {
  Rectangle r = {pos.x - size / 2.0f, pos.y - size / 2.0f, size, size};
  DrawRectangleRec(r, color);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

/**
 * @brief Draw one action row
 *
 * @param action row action
 * @param selected highlighted action
 * @return none
 */
static void draw_action(action_t action, action_t selected) {
  Color c = (action == selected) ? MAROON : DARKGRAY;
  const char *label = action_label(action);
  int code = action_key(action);
  const char *key = action_key_text(code, GetKeyName(code));
  DrawText(TextFormat("%s: %s", label, key), 10, 40 + (int)action * 20, 16, c);
}

void shape_actions(action_t selected, bool waiting) {
  for (int i = 0; i < ACTION_COUNT; ++i)
    draw_action((action_t)i, selected);
  if (waiting)
    DrawText("press a key", 10, 40 + ACTION_COUNT * 20, 16, MAROON);
}
```

```c
// src/game.c
#include "game.h"
#include "action.h"
#include "input.h"
#include "shape.h"
#include "raylib.h"
#include "raymath.h"

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 360.0f

// Player center in screen pixels.
static Vector2 player;
// Action being rebound.
static action_t selected;
// Waiting for the new key.
static bool waiting;

/**
 * @brief Center the player on screen
 *
 * @param none
 * @return none
 */
static void reset_player(void) {
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
}

/**
 * @brief Move the player from the bound actions
 *
 * @param none
 * @return none
 */
static void update_player(void) {
  float dx = (float)(input_down(ACTION_RIGHT) - input_down(ACTION_LEFT));
  float dy = (float)(input_down(ACTION_DOWN) - input_down(ACTION_UP));
  float step = SPEED * GetFrameTime();
  player.x = Clamp(player.x + dx * step, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y + dy * step, HALF, SCREEN_H - HALF);
}

/**
 * @brief Cycle the selected action and start a rebind
 *
 * @param none
 * @return none
 */
static void update_select(void) {
  if (IsKeyPressed(KEY_TAB))
    selected = (action_t)((selected + 1) % ACTION_COUNT);
  if (IsKeyPressed(KEY_ENTER))
    waiting = true;
}

/**
 * @brief Bind the next printable key to the selected action
 *
 * @param none
 * @return none
 */
static void update_bind(void) {
  int key = input_pressed_key();
  if (key != 0)
    action_bind(selected, key), waiting = false;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_select();
  if (waiting)
    update_bind();
  else
    update_player();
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
  shape_player(player, PLAYER_SIZE, MAROON);
  shape_actions(selected, waiting);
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
 * @brief Set up the bindings, the player and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  SetTargetFPS(60);
  action_reset();
  reset_player();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0A: Input");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x0A-input-mapping
make run
```

Move with WASD. Press `Tab`, then `Enter`, then a new letter: the binding changes
and the square responds to the new key.

## Line by line

### `action_t`: an enum

```c
typedef enum {
  ACTION_UP,
  ...
  ACTION_COUNT,
} action_t;
```

Named integers starting at 0. `ACTION_COUNT` is a sentinel equal to the number
of actions. Because an enum is a number underneath, `(action_t)99` is possible, and
every function that takes one guards its range.

### `bindings`

```c
static int bindings[ACTION_COUNT];
```

One key per action, indexed by the enum. `static` makes it private to
`action.c`, and it is zero-initialized - but zero is not a valid key, so
`action_reset` must run before any query. `game_init` does that once at startup.

### `action_reset`

```c
static const int defaults[ACTION_COUNT] = {KEY_W, KEY_S, KEY_A, KEY_D};
for (int i = 0; i < ACTION_COUNT; ++i)
  bindings[i] = defaults[i];
```

The defaults table is local and read-only. The loop copies it into the live
table. Copying matters: the table must be modifiable, the defaults must not.

### `action_bind` and `action_key`

```c
if (action < 0 || action >= ACTION_COUNT)
  return;
bindings[action] = key;
```

The guard turns an invalid enum into a no-op. Without it, `bindings[99]` would
write outside the array - the buffer overflow from `0x03`.

`action_key` returns `-1` for invalid actions, a sentinel the caller can check.

### `action_label`

```c
static const char *labels[ACTION_COUNT] = {"up", "down", "left", "right"};
```

Parallel to the enum: index 0 is "up", and so on. Returns `"?"` for invalid
actions so display code never dereferences a missing string.

### `input_down`

```c
int key = action_key(action);
return key >= 0 && IsKeyDown(key);
```

Ask the table for the key, check it is valid, then ask raylib. Short-circuit
`&&`: if the key is `-1`, `IsKeyDown` is never called with a nonsense code.

### `input_pressed_key`

```c
for (int k = 32; k <= 126; ++k)
  if (IsKeyPressed(k))
    return k;
return 0;
```

Scans printable ASCII (space through `~`) and returns the first key pressed this
frame. `0` means none. The range excludes `Enter`, `Tab` and the arrows, which
is exactly what the rebinding flow wants.

### `draw_action`

```c
Color c = (action == selected) ? MAROON : DARKGRAY;
const char *label = action_label(action);
int code = action_key(action);
const char *key = action_key_text(code, GetKeyName(code));
```

The selected action is highlighted, and `GetKeyName` turns the key code into
text. `action_key_text` then guarantees something printable: bind an action to
the space bar and the system name is `NULL`, so the row reads `up: space`.
`TextFormat` builds the row.

### `update_player`

```c
float dx = (float)(input_down(ACTION_RIGHT) - input_down(ACTION_LEFT));
```

`input_down` returns a `bool`. Subtracting two booleans promotes them to `int`:
right is `1 - 0 = 1`, left is `0 - 1 = -1`, both is `0`. Cast to `float` for the
multiplication. `step` is `SPEED * GetFrameTime()`, the distance for this frame:
360 pixels per second times 1/60 second is 6 pixels. Then `Clamp` keeps the square inside the window.

### `update_select` and `update_bind`

`update_select` uses the *pressed* edge for `Tab` and `Enter`, so one press does one thing. `update_bind` reads the next printable key and binds it, clearing `waiting` with the comma operator.

### `update`

```c
update_select();
if (waiting)
  update_bind();
else
  update_player();
```

The state machine in three lines: selecting always runs, and then either we are
waiting for a key or we are playing.

## Under the hood

- **Enums are integers.** `action_t` is 4 bytes, the same as an `int`. C lets the
  compiler choose the exact type; clang picks `unsigned int` here because no value
  is negative. The names exist only for the programmer and the debugger.
- **Array indexing is the mapping.** `bindings[ACTION_UP]` is
  `*(bindings + 0)`. The enum value is the offset. This is why action values
  must stay dense from zero - a gap would waste slots, and a value past the end
  would read memory.
- **Key codes are raylib's normalization** of platform events. On macOS, GLFW
  receives Cocoa key events, and raylib maps them to its own `KEY_*` constants.
  Printable keys coincide with ASCII, which the scan relies on.
- **Input is a state machine too.** Each key has down, pressed, released and up
  states, refreshed by `PollInputEvents` inside `EndDrawing`. `IsKeyDown` reads
  the level, `IsKeyPressed` the rising edge.
- **Real engines bind many keys per action** (a list per action), support
  gamepads and mice, and save the table to a config file. This lesson's single
  key per action is the smallest version of the same idea.
- **The pure/impure split.** `action.c` never calls raylib functions (only key
  constants), so it can be tested headlessly. `input.c` touches the keyboard,
  so it cannot.

## Testing

`make test` runs `tests/action_test.c` against the real `action.c`:

- defaults are WASD in order
- rebinding one action leaves the others alone
- an out-of-range action is ignored and returns `-1`
- `action_reset` restores every default
- labels are the expected short names
- every bound key has text to show, including the space bar

The invalid-action test is the one that protects the array indexing.

## Experiments and common mistakes

- **Forgetting `action_reset`.** Bindings are zero, and key 0 is not a key.
- **Using `IsKeyDown` for a menu.** The action repeats every frame.
- **Binding `Enter` through the queue.** It binds itself; the printable scan avoids it.
- **Indexing with an invalid enum.** Guard every public function.
- **Comparing signed and unsigned types.** `int i` against an enum can warn; use the enum type consistently.
- **Rebinding while playing.** The state machine avoids moving and rebinding at once.

## Checkpoint

Before moving on, check that you can say yes to each line:

- After rebinding, the new key moves the square and the old one does nothing.
- While the game waits for a key, the square does not move.
- The label shows the letter you chose.
- `make test` finishes without an assertion message.

## Exercises

1. Allow special keys to be bound by draining raylib's key queue instead of scanning ASCII.
2. Show a "waiting" hint that blinks while `waiting` is true.
3. Save the bindings to a text file and load them at startup.
4. Add an `ACTION_RESET` and use it to recenter the player.
5. Support two keys per action with an array of two bindings.
6. Add gamepad support through `IsGamepadButtonDown`.
7. Draw the current binding as a keycap instead of text.
8. Reset the bindings with a dedicated key and add it to the HUD.

## Answers

1. `GetKeyPressed()` returns key codes, arrows included, one per call until it returns 0. Skip `KEY_TAB` and `KEY_ENTER`, or you can lock yourself out of rebinding.
2. Draw the hint only while `(int)(GetTime() * 2) % 2 == 0`.
3. Write one `action=key` line per binding and pass each number to `action_bind`. Lesson `0x12` reads files and `0x14` has a complete settings parser.
4. Add it before `ACTION_COUNT` and give it a default key. The table grows by itself, because its size is `ACTION_COUNT`.
5. Use `bindings[ACTION_COUNT][2]`. An action is down if either key is down.
6. Combine both with `||` in `input_down`. Check `IsGamepadAvailable(0)` first.
7. Draw a rounded rectangle with `DrawRectangleRounded` and center the letter in it with `MeasureText`.
8. Call `action_reset`. Pick a key that cannot be bound, such as `KEY_F1`, or a rebind could take it away.

## What you learned

- An action is a named intent; a binding connects a key to it.
- Enums are named integers and work as array indices.
- A binding table is one array, and rebinding is one assignment.
- Held and pressed are different questions.
- A two-state machine (`waiting` or not) drives rebinding.
- Keeping mapping logic free of raylib makes it testable.

## Next

[Lesson 0x0B - Fixed Timestep](chapter-0x0B-fixed-timestep.md): why variable
`dt` breaks physics, and how an accumulator makes simulation deterministic.
