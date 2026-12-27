# Lesson 0x15 - Game States

> **Before you start:** [Lesson 0x14 - Config and Command Line](chapter-0x14-config-and-command-line.md)
>
> **Goal:** structure a game as a stack of states - title, playing, paused, game over - where each state has its own update and draw behavior stored in a table of function pointers.
>
> **Files:** [`lessons/0x15-game-states/`](../lessons/0x15-game-states/)

Controls: `Enter` starts, `WASD` moves, `P` pauses and resumes, `K` ends the
game, `Enter` returns to the title, `Esc` exits.

By the end you will be able to explain what a game state is, why a stack beats
a pile of `if`s, what a function pointer is, how to call one from a struct, and
why an enter callback should fire once per transition.

## What you need

- Lesson `0x14` finished
- `clang-format` for the format check

## What a game state is

A **state** is one mode of the game with its own rules for what to update and
what to draw:

| State | Update | Draw |
| --- | --- | --- |
| title | wait for Enter | logo and prompt |
| play | move the player, read pause and die | the world |
| pause | wait for P | the world dimmed and "PAUSED" |
| over | wait for Enter | "GAME OVER" |

The naive version is one big loop full of flags:

```c
if (paused) { ... } else if (over) { ... } else { ... }
```

Every new screen adds another flag and another branch, and combinations multiply. The state machine makes the mode explicit: exactly one state is active, and it owns the behavior.

## Why a stack

A **stack** is last in, first out - like a pile of plates. Pushing adds on top; popping removes the top and reveals what was underneath.

That matches how screens behave:

```
push PAUSE:            pop PAUSE:
+-------------+        +-------------+
|   PAUSE     |        |             |
+-------------+        +-------------+
|   PLAY      |        |   PLAY      |  <- back exactly where you were
+-------------+        +-------------+
```

Pausing does not destroy the play state; it covers it. Resuming pops the overlay and the game continues. A single `switch` on an enum can model exclusive screens, but a stack models *layered* screens - pause, inventory, dialogue, menus - naturally.

Only the top state updates, so the world stands still while the game is paused. All states on the stack draw, bottom first, so the pause screen appears on top of the frozen world.

## Function pointers

So far functions have been called by name:

```c
draw_title();
```

But a function also has an **address** in memory, like a variable does. A
**function pointer** stores that address and calls whatever it points to:

```c
void (*draw)(void);   // pointer to a function taking nothing, returning void
draw = title_draw;    // store the address
draw();               // call through the pointer
```

Read the declaration inside out: `draw` is a pointer (`*draw`), to a function
taking `void`, returning `void`. The parentheses around `*draw` are required:
`void *draw(void)` would mean a function returning a `void *`.

A struct can hold function pointers as members:

```c
typedef struct {
  void (*enter)(void);
  void (*update)(float dt);
  void (*draw)(void);
} state_def_t;
```

and `s->update(dt)` calls whichever function the member points to. The behavior is now *data*: a table row decides what runs.

## A table indexed by enum

```c
static const state_def_t DEFS[STATE_COUNT] = {
    [STATE_TITLE] = {NULL, title_update, title_draw},
    [STATE_PLAY] = {play_enter, play_update, play_draw},
    [STATE_PAUSE] = {NULL, pause_update, pause_draw},
    [STATE_OVER] = {NULL, over_update, over_draw},
};
```

The `[STATE_TITLE] =` syntax is a **designated initializer**: it sets the element at that index and leaves the rest zeroed. The enum value *is* the array index, so a state id finds its behavior in one lookup. Adding a state means one enum entry and one row.

`NULL` means "there is no such callback" - the title has no enter work; the caller checks before calling.

## Entering once per transition

An `enter` callback should run when a state is newly pushed, not every frame:

```c
static void enter_if_new(void) {
  int id = states_entered(&stack);
  if (id >= 0 && DEFS[id].enter)
    DEFS[id].enter();
}
```

The stack keeps a flag, `fresh`. A push raises it, a pop lowers it, and `states_entered` reports the new state once and lowers it again:

| event | top afterwards | `states_entered` | what happens |
| --- | --- | --- | --- |
| push PLAY | PLAY | PLAY | the player is centered |
| next frame | PLAY | -1 | nothing |
| push PAUSE | PAUSE | PAUSE | no enter callback |
| pop | PLAY | -1 | nothing: you resume where you were |

The last row is the important one. A tempting shortcut is to run `enter` whenever the top is different from last time. After a pop the top *is* different, so that version would send the player back to the center each time you resume.

The transition code does not need to remember to call `enter`, which is why this pattern is hard to get wrong.

The `(void)dt;` lines in some callbacks exist because the function-pointer type fixes the signature: every update takes a float, even the ones that ignore it. Casting to `void` silences the unused-parameter warning without changing the type.

## New words

| Word | Meaning |
| --- | --- |
| state | one mode of the game with its own behavior |
| state machine | code that switches between named modes |
| stack | last-in, first-out container |
| push / pop | add on top / remove the top |
| function pointer | a variable holding a function's address |
| callback | a function passed for someone else to call |
| designated initializer | `[index] = value` in a table |
| overlay | a state layered on top of another |
| transition | changing the active state |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the states and their behavior
  game.h
  states.c    <- the state stack
  states.h
tests/
  states_test.c <- push, pop, LIFO, invalid, capacity, enter once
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
// src/states.h
#ifndef STATES_H
#define STATES_H

#include <stdbool.h>

// Maximum stack depth.
#define STATES_MAX 8

/**
 * @brief Game screens
 */
typedef enum {
  STATE_TITLE, // Title screen.
  STATE_PLAY,  // Playing.
  STATE_PAUSE, // Paused overlay.
  STATE_OVER,  // Game over.
  STATE_COUNT, // Number of states.
} state_id_t;

/**
 * @brief Stack of active states, bottom first
 */
typedef struct {
  state_id_t ids[STATES_MAX]; // States from bottom to top.
  int count;                  // Depth.
  bool fresh;                 // The top was pushed and not yet entered.
} state_stack_t;

/**
 * @brief Empty the stack
 *
 * @param s stack
 * @return none
 */
void states_init(state_stack_t *s);

/**
 * @brief Push a state on top
 *
 * @param s stack
 * @param id state, ignored when out of range
 * @return true when pushed
 */
bool states_push(state_stack_t *s, state_id_t id);

/**
 * @brief Remove the top state
 *
 * @param s stack
 * @return true when something was removed
 */
bool states_pop(state_stack_t *s);

/**
 * @brief State on top
 *
 * @param s stack
 * @return state id, or -1 when the stack is empty
 */
int states_top(const state_stack_t *s);

/**
 * @brief State that was pushed since the last call, reported once
 *
 * @param s stack
 * @return state id to enter, or -1 when nothing new is on top
 */
int states_entered(state_stack_t *s);

/**
 * @brief Depth of the stack
 *
 * @param s stack
 * @return number of states
 */
int states_depth(const state_stack_t *s);

#endif // STATES_H
```

```c
// src/states.c
#include "states.h"

void states_init(state_stack_t *s) { s->count = 0, s->fresh = false; }

bool states_push(state_stack_t *s, state_id_t id) {
  if (id < 0 || id >= STATE_COUNT || s->count >= STATES_MAX)
    return false;
  s->ids[s->count++] = id;
  s->fresh = true;
  return true;
}

bool states_pop(state_stack_t *s) {
  if (s->count == 0)
    return false;
  --s->count;
  s->fresh = false;
  return true;
}

int states_top(const state_stack_t *s) {
  if (s->count == 0)
    return -1;
  return (int)s->ids[s->count - 1];
}

int states_entered(state_stack_t *s) {
  if (!s->fresh)
    return -1;
  s->fresh = false;
  return states_top(s);
}

int states_depth(const state_stack_t *s) { return s->count; }
```

```c
// src/game.c
#include "game.h"
#include "states.h"
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 260.0f

/**
 * @brief Callbacks for one state
 */
typedef struct {
  void (*enter)(void);      // Called once after a push.
  void (*update)(float dt); // Called every frame on top.
  void (*draw)(void);       // Called every frame, bottom state first.
} state_def_t;

// Active state stack.
static state_stack_t stack;
// Player center in screen pixels.
static Vector2 player;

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
 * @brief Replace the top state
 *
 * @param id new state
 * @return none
 */
static void go(state_id_t id) {
  states_pop(&stack);
  states_push(&stack, id);
}

/**
 * @brief Title screen: wait for Enter
 *
 * @param dt seconds since the last frame, unused
 * @return none
 */
static void title_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_ENTER))
    go(STATE_PLAY);
}

/**
 * @brief Draw the title screen
 *
 * @param none
 * @return none
 */
static void title_draw(void) {
  DrawText("kENGINE", 300, 140, 60, MAROON);
  DrawText("press Enter to play", 300, 220, 20, DARKGRAY);
}

/**
 * @brief Enter the play state with a fresh player
 *
 * @param none
 * @return none
 */
static void play_enter(void) { reset_player(); }

/**
 * @brief Move the player with the keys, inside the window
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  player.x = Clamp(player.x + dx * SPEED * dt, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y + dy * SPEED * dt, HALF, SCREEN_H - HALF);
}

/**
 * @brief Playing: move, pause or die
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void play_update(float dt) {
  move_player(dt);
  if (IsKeyPressed(KEY_P))
    states_push(&stack, STATE_PAUSE);
  else if (IsKeyPressed(KEY_K))
    go(STATE_OVER);
}

/**
 * @brief Draw the play state
 *
 * @param none
 * @return none
 */
static void play_draw(void) {
  DrawRectangle((int)(player.x - HALF), (int)(player.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
  DrawText("WASD move   P pause   K die", 10, 10, 16, GRAY);
}

/**
 * @brief Paused: wait for P
 *
 * @param dt seconds since the last frame, unused
 * @return none
 */
static void pause_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_P))
    states_pop(&stack);
}

/**
 * @brief Draw the pause overlay
 *
 * @param none
 * @return none
 */
static void pause_draw(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){255, 255, 255, 200});
  DrawText("PAUSED", 340, 200, 40, MAROON);
  DrawText("press P to resume", 310, 250, 20, DARKGRAY);
}

/**
 * @brief Game over: wait for Enter
 *
 * @param dt seconds since the last frame, unused
 * @return none
 */
static void over_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_ENTER))
    go(STATE_TITLE);
}

/**
 * @brief Draw the game over screen
 *
 * @param none
 * @return none
 */
static void over_draw(void) {
  DrawText("GAME OVER", 300, 180, 50, RED);
  DrawText("press Enter for the title", 290, 250, 20, DARKGRAY);
}

// Behavior of each state, indexed by state_id_t.
static const state_def_t DEFS[STATE_COUNT] = {
    [STATE_TITLE] = {NULL, title_update, title_draw},
    [STATE_PLAY] = {play_enter, play_update, play_draw},
    [STATE_PAUSE] = {NULL, pause_update, pause_draw},
    [STATE_OVER] = {NULL, over_update, over_draw},
};

/**
 * @brief Behavior of the state on top
 *
 * @param none
 * @return definition, or NULL when the stack is empty
 */
static const state_def_t *current(void) {
  int id = states_top(&stack);
  return id >= 0 ? &DEFS[id] : NULL;
}

/**
 * @brief Run the enter callback of a newly pushed state
 *
 * @param none
 * @return none
 */
static void enter_if_new(void) {
  int id = states_entered(&stack);
  if (id >= 0 && DEFS[id].enter)
    DEFS[id].enter();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  const state_def_t *s = current();
  if (s && s->update)
    s->update(GetFrameTime());
  enter_if_new();
}

/**
 * @brief Draw every state on the stack, bottom first
 *
 * @param none
 * @return none
 */
static void draw_states(void) {
  for (int i = 0; i < states_depth(&stack); ++i) {
    const state_def_t *s = &DEFS[stack.ids[i]];
    if (s->draw)
      s->draw();
  }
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
  draw_states();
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
 * @brief Start the title state
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  states_init(&stack);
  states_push(&stack, STATE_TITLE);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x15: States");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x15-game-states
make run
```

## Line by line

### `state_id_t`

An enum of screen ids plus `STATE_COUNT` as the sentinel. Because the values are `0..3`, they index `DEFS` directly.

### `state_stack_t`

A fixed array of ids, a count and the `fresh` flag. `ids[0]` is the bottom, `ids[count-1]` the top. Capacity is `STATES_MAX`, checked on push.

### `states_push`

```c
if (id < 0 || id >= STATE_COUNT || s->count >= STATES_MAX)
  return false;
s->ids[s->count++] = id;
s->fresh = true;
return true;
```

Two guards - valid id, room - then store and grow. `s->count++` uses the old value as the index and increments afterwards. `fresh` notes that this state has not been entered yet.

### `states_pop`

Refuses an empty stack, otherwise decrements and lowers `fresh`: the state that comes back to the top was entered long ago. Note that it does not clear the old slot: the count defines what is live, exactly like `0x03`'s entity array.

### `states_top`

Returns `-1` for an empty stack - a sentinel the caller checks. The cast from enum to `int` avoids a signed/unsigned comparison warning.

### `states_entered`

```c
if (!s->fresh)
  return -1;
s->fresh = false;
return states_top(s);
```

Asking also answers "done": the flag goes down, so the second call returns -1. That is what makes the enter callback run once.

### `state_def_t`: the function-pointer struct

Three members, each a pointer to a function with a specific signature. `enter` takes nothing, `update` takes a float, `draw` takes nothing. The signatures are the contract: a callback with the wrong shape will not compile.

### `go`: replace the top

```c
states_pop(&stack);
states_push(&stack, id);
```

Pop then push. If the stack held one state, it is briefly empty and then has the new one. The game calls update and draw only after the transition, so the top is always valid.

### The callbacks

- `title_update` reads Enter and calls `go(STATE_PLAY)`.
- `title_draw` paints the logo and prompt.
- `play_enter` resets the player - it runs once per game, thanks to `enter_if_new`.
- `move_player` reads the keys, applies `dt` and clamps inside the window.
- `play_update` moves, pushes `PAUSE` on P, or replaces with `OVER` on K. The `else` matters: with both keys in the same frame, `go` would replace the pause state it finds on top and leave PLAY underneath forever.
- `pause_update` pops on P - back to play.
- `over_update` replaces with `TITLE` on Enter.
- Each `_draw` paints its screen.

The `(void)dt;` lines mark parameters required by the signature but unused.

### `DEFS`: behavior as data

Designated initializers fill the table by enum value. `NULL` marks absent callbacks. Reading `DEFS[id]` is O(1) and adding a state is one row.

### `current`

Returns the definition for the top state, or `NULL` if the stack is empty. The caller checks.

### `enter_if_new`

Asks the stack for a newly pushed state and runs its `enter` callback if there is one. `update` calls it after the state's own update, so a state is entered in the same frame it was pushed, before it is drawn.

### `update` and `draw`

`update` fetches the current definition, checks the callback for `NULL`, and passes it `GetFrameTime()`. `draw` wraps `draw_states` in `BeginDrawing`/`EndDrawing`. `draw_states` walks the stack from `ids[0]` up. While paused that draws PLAY first and PAUSE second, and the pause screen begins with a rectangle over the whole window that is white with alpha 200 of 255: 78% white, 22% world. That is the dimming.

## Under the hood

- **Function pointers are code addresses.** A function pointer holds the address of the first instruction; calling it is an indirect jump. The struct is a table of such addresses - the same idea as a C++ vtable, written by hand.
- **`NULL` callbacks.** Calling through a `NULL` function pointer jumps to address 0 and crashes, which is why every call site checks first.
- **Stack vs switch.** A `switch (state)` is a jump table and often faster, but it centralizes every state's code. The function-pointer table spreads behavior across small functions and makes adding a state local. Both are state machines; the stack adds layered transitions.
- **Designated initializers** are C99. Missing elements are zero-initialized, so `DEFS` entries without a callback are `NULL` automatically.
- **The stack is only data.** `state_stack_t` is 40 bytes: 8 enum ints (32 bytes), the count (4), the flag (1) and 3 bytes of padding. Push and pop are O(1).
- **Enum signedness.** C picks an underlying type that fits every value; all non-negative values can make it unsigned, which is why comparing with an `int` warns. `states_top` returns `int` to sidestep it.
- **State persistence.** Pausing pushes without destroying the play state; `player` lives in a static and popping does not run `enter`, so resuming continues exactly where you were. That is the stack's real advantage.

## Testing

`make test` runs `tests/states_test.c` against the real `states.c`:

- an empty stack has depth 0 and top -1
- push makes the id the top
- three pushes and one pop give LIFO order
- popping empty reports failure
- out-of-range ids are refused
- the stack stops at `STATES_MAX`
- a pushed state is reported for entry once
- popping back to PLAY after a pause does not enter it again

The LIFO and resume tests are the important ones: together they prove that a pause covers play and gives it back untouched.

## Common mistakes

- **Calling a `NULL` callback.** Check before calling.
- **Entering every frame, or on every change.** The first freezes the player in the center; the second resets it when you resume. Enter once per push.
- **Forgetting to pop.** The stack grows until capacity and the old state never resumes.
- **Indexing `DEFS` with an invalid id.** Guard the top value.
- **Mismatched callback signatures.** The compiler rejects them - one good thing about function pointers.
- **Updating every state in the stack.** The world would keep moving behind the pause screen. Draw all, update the top.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `P` pauses, the picture stays visible but dimmed, and `P` again continues at the same place.
- `K` ends the game and `Enter` leads back to the title.
- A new game starts from the beginning; resuming does not.
- `make test` finishes without an assertion message.

## Exercises

1. Add a `bool opaque` field to `state_def_t` and start drawing at the topmost opaque state, so a full-screen state hides what is below without paying to draw it.
2. Add an inventory state pushed with I and popped with I.
3. Add a confirm dialog state that returns to whichever state pushed it.
4. Play a sound on each transition.
5. Replace the stack with a single enum and a `switch`, then compare code size and clarity.
6. Add a `leave` callback called on pop, and use it to stop music.
7. Animate the title screen using its `dt`.
8. Write a test that pushes and pops 100 times and checks the depth returns to its start.

## Answers

1. Search from the top down for the first opaque state, then draw from there upwards.
2. It behaves like the pause state: push on `I`, and pop on `I` inside the new state's own update.
3. Pop is enough. The stack remembers who was below, so the dialog does not need to know.
4. Compare the top before and after the update and play the sound if it changed. The stack module stays free of audio.
5. The `switch` is shorter for two or three states. It has no memory of the previous state, so pause must store by hand where to return.
6. Call it before the state is removed. Resetting the whole stack should call it for every state on it.
7. Add up `dt` and use `sinf(time * 3) * 5` as an offset for the title's y position.
8. Push and pop in a loop, and check `states_depth` at the end. Also push more than `STATES_MAX` times and check that it returns `false`.

## What you learned

- A game is a set of states, each with its own update and draw behavior.
- A stack models layered screens: push to overlay, pop to return.
- Function pointers store behavior in data, and a table indexed by enum selects it.
- Designated initializers fill sparse tables cleanly.
- An `enter` callback should run once per push, and not when a pop uncovers a state.
- `(void)param;` acknowledges parameters fixed by a callback signature.

## Next

[Lesson 0x16 - Scene Management](chapter-0x16-scene-management.md): scenes that
own entities, assets and lifetime, and switching between them.
