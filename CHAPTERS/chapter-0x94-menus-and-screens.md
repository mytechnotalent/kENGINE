# Lesson 0x94 - Menus and Screens

> **Before you start:** [Lesson 0x93 - HUD and Status Bar](chapter-0x93-hud-and-status-bar.md)
>
> **Goal:** the game's flow. A screen stack holds the title, play, pause and game-over screens; pushing pauses, popping resumes, replacing swaps. The stack, its guards and its has-query are all tested. The demo walks through title, play, pause and game over.
>
> **Files:** [`lessons/0x94-menus-and-screens/`](../lessons/0x94-menus-and-screens/)

Controls: `Enter` on title plays, `P` pauses, `G` ends the game, `Enter` on pause resumes, `Q` quits to title, `Enter` on game over returns to title, `Esc` exits.

By the end you will be able to explain a screen as a state, why a stack beats a single enum, how push and pop model overlays, and why the top screen is the one that updates and draws.

## What you need

- Lessons `0x93` (HUD) and `0x27` (UI widgets) finished
- `clang-format` for the format check

## A screen is a state

The whole game is a tiny state machine at the top level:

```
TITLE --Enter--> PLAY --P--> PAUSE (overlay)
                   |          |
                   | Enter <--+
                   v
               GAMEOVER --Enter--> TITLE
```

A single enum would work for the simple case. The reason to use a **stack** instead is overlays: pausing pushes a screen on top of play, and popping returns to play with its state intact. The play screen never stops existing while paused - it is only not on top.

## The stack

```c
typedef struct {
  screen_kind_t stack[SCREEN_MAX]; // Screens.
  int depth;                      // Number of screens.
} screens_t;
```

Fixed array, a depth counter. The same pool pattern as particles and weapons - no allocation, bounded memory.

- `screen_init` seeds the stack with the title screen at depth 1.
- `depth == 0` is the empty state, mapped to title in `screen_top` so a mismanaged stack degrades gracefully instead of crashing.

## Push, pop, replace

```c
bool screen_push(screens_t *s, screen_kind_t k) {
  if (!valid(k) || s->depth >= SCREEN_MAX)
    return false;
  s->stack[s->depth++] = k;
  return true;
}
```

- **Push** adds a screen on top. It fails on an invalid kind or a full stack - the guard keeps the array in bounds.
- **Pop** removes the top, but never the last screen: `depth <= 1` is refused so the stack is never empty.
- **Replace** swaps the top screen in place - used for transitions where the old screen should not come back (title to play, play to game over).

The three operations cover most flows: push for overlays, pop for dismissals, replace for transitions. One case is left: quitting from the pause screen.

```c
void screen_home(screens_t *s) { screen_init(s); }
```

While paused the stack is `[PLAY, PAUSE]`, depth 2. Replacing the top with the title would give `[PLAY, TITLE]`, and the next game starts at `[PLAY, PLAY]`. Every quit would leave one more screen behind, and after seven of them the stack of eight is full: `P` stops working. `screen_home` throws the whole pile away and starts again with `[TITLE]`.

## The top screen is the active one

```c
screen_kind_t screen_top(const screens_t *s) {
  if (s->depth == 0)
    return SCREEN_TITLE;
  return s->stack[s->depth - 1];
}
```

The game loop calls `screen_top` and dispatches to the matching update and draw. Only the top screen updates; paused play is frozen because pause is on top of it. Drawing follows the same rule with one exception: when pause is on top, the screen below it is drawn first.

## The pause overlay

```c
static void draw_pause(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.5f));
  DrawText("PAUSED", 320, 120, 36, RAYWHITE);
  DrawText("Enter: resume   Q: quit to title", 230, 260, 18, RAYWHITE);
}

static void draw_stack(void) {
  screen_kind_t top = screen_top(&screens);
  if (top == SCREEN_PAUSE)
    draw_kind(screen_below(&screens));
  draw_kind(top);
}
```

`screen_below` returns the screen under the top one, here the play screen. It is drawn first; then the pause screen covers it with a rectangle that is half black and half see-through. Because the stack remembers play underneath, resuming is a pop and the game continues exactly where it stopped - no state to save and restore.

## Presence check

```c
bool screen_has(const screens_t *s, screen_kind_t k) {
  return find(s, k);
}
```

`screen_has` asks whether a kind is anywhere on the stack - useful for "is the game paused right now" without tracking a separate bool. The same bitmask idea as `0x8C`'s keys, but over a small array.

## The demo

Title screen: `Enter` plays. Play screen: a square, `P` to pause and `G` to end the game. Pause: `Enter` resumes, `Q` quits to title. Game over: `Enter` returns to title. The stack keeps play alive under pause, so resuming is instant.

## New words

| Word | Meaning |
| --- | --- |
| screen | a full-screen state of the game |
| stack | screens piled on top of each other |
| push | add a screen on top |
| pop | remove the top screen |
| replace | swap the top screen |
| overlay | a screen drawn on top of another |
| top | the active screen |
| depth | how many screens are on the stack |
| dispatch | call the right function for the current state |

## The code

```
src/
  main.c      <- entry point
  game.c      <- title, play, pause, game over
  game.h
  screen.c    <- the stack
  screen.h
tests/
  screen_test.c <- push, pop, replace, home, below, full, invalid, has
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
// src/screen.h
#ifndef SCREEN_HH
#define SCREEN_HH

#include <stdbool.h>

// Maximum depth of the screen stack.
#define SCREEN_MAX 8

/**
 * @brief Kinds of screen
 */
typedef enum {
  SCREEN_TITLE,    // Title screen.
  SCREEN_PLAY,     // Gameplay.
  SCREEN_PAUSE,    // Pause overlay.
  SCREEN_GAMEOVER, // Game over.
  SCREEN_COUNT,    // Number of kinds.
} screen_kind_t;

/**
 * @brief A stack of screens
 */
typedef struct {
  screen_kind_t stack[SCREEN_MAX]; // Screens.
  int depth;                       // Number of screens.
} screens_t;

/**
 * @brief Start with the title screen
 *
 * @param s screens
 * @return none
 */
void screen_init(screens_t *s);

/**
 * @brief Push a screen onto the stack
 *
 * @param s screens
 * @param k kind
 * @return true when pushed
 */
bool screen_push(screens_t *s, screen_kind_t k);

/**
 * @brief Pop the top screen
 *
 * @param s screens
 * @return true when popped
 */
bool screen_pop(screens_t *s);

/**
 * @brief Replace the top screen
 *
 * @param s screens
 * @param k kind
 * @return true when replaced
 */
bool screen_replace(screens_t *s, screen_kind_t k);

/**
 * @brief Drop every screen and go back to a single title screen
 *
 * @param s screens
 * @return none
 */
void screen_home(screens_t *s);

/**
 * @brief The screen under the top one
 *
 * @param s screens
 * @return kind, or SCREEN_COUNT when nothing is underneath
 */
screen_kind_t screen_below(const screens_t *s);

/**
 * @brief The top screen, or SCREEN_TITLE when empty
 *
 * @param s screens
 * @return kind
 */
screen_kind_t screen_top(const screens_t *s);

/**
 * @brief Whether a kind is on the stack
 *
 * @param s screens
 * @param k kind
 * @return true when present
 */
bool screen_has(const screens_t *s, screen_kind_t k);

#endif // SCREEN_HH
```

```c
// src/screen.c
#include "screen.h"

void screen_init(screens_t *s) {
  s->stack[0] = SCREEN_TITLE;
  s->depth = 1;
}

/**
 * @brief Whether a screen kind is valid
 *
 * @param k kind
 * @return true when in range
 */
static bool valid(screen_kind_t k) { return k >= 0 && k < SCREEN_COUNT; }

bool screen_push(screens_t *s, screen_kind_t k) {
  if (!valid(k) || s->depth >= SCREEN_MAX)
    return false;
  s->stack[s->depth++] = k;
  return true;
}

bool screen_pop(screens_t *s) {
  if (s->depth <= 1)
    return false;
  --s->depth;
  return true;
}

bool screen_replace(screens_t *s, screen_kind_t k) {
  if (!valid(k) || s->depth == 0)
    return false;
  s->stack[s->depth - 1] = k;
  return true;
}

void screen_home(screens_t *s) { screen_init(s); }

screen_kind_t screen_below(const screens_t *s) {
  if (s->depth < 2)
    return SCREEN_COUNT;
  return s->stack[s->depth - 2];
}

screen_kind_t screen_top(const screens_t *s) {
  if (s->depth == 0)
    return SCREEN_TITLE;
  return s->stack[s->depth - 1];
}

/**
 * @brief Search the stack for a kind
 *
 * @param s screens
 * @param k kind
 * @return true when present
 */
static bool find(const screens_t *s, screen_kind_t k) {
  for (int i = 0; i < s->depth; ++i)
    if (s->stack[i] == k)
      return true;
  return false;
}

bool screen_has(const screens_t *s, screen_kind_t k) { return find(s, k); }
```

```c
// src/game.c
#include "game.h"
#include "screen.h"
#include "raylib.h"

// The screen stack.
static screens_t screens;

/**
 * @brief Draw the title screen
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  DrawText("kENGINE", 280, 180, 48, MAROON);
  DrawText("Press Enter to play", 290, 260, 20, GRAY);
}

/**
 * @brief Draw the play screen
 *
 * @param none
 * @return none
 */
static void draw_play(void) {
  DrawRectangle(380, 200, 40, 40, MAROON);
  DrawText("P pause   G game over   Esc quit", 230, 320, 18, GRAY);
}

/**
 * @brief Draw the pause overlay on top of whatever is already drawn
 *
 * @param none
 * @return none
 */
static void draw_pause(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.5f));
  DrawText("PAUSED", 320, 120, 36, RAYWHITE);
  DrawText("Enter: resume   Q: quit to title", 230, 260, 18, RAYWHITE);
}

/**
 * @brief Draw the game over screen
 *
 * @param none
 * @return none
 */
static void draw_gameover(void) {
  DrawText("GAME OVER", 260, 180, 48, MAROON);
  DrawText("Enter: title", 310, 260, 20, GRAY);
}

/**
 * @brief Draw one kind of screen
 *
 * @param k kind
 * @return none
 */
static void draw_kind(screen_kind_t k) {
  static void (*const DRAW[SCREEN_COUNT])(void) = {draw_title, draw_play,
                                                   draw_pause, draw_gameover};
  if (k < SCREEN_COUNT)
    DRAW[k]();
}

/**
 * @brief Draw the top screen, and under a pause the screen below it
 *
 * @param none
 * @return none
 */
static void draw_stack(void) {
  screen_kind_t top = screen_top(&screens);
  if (top == SCREEN_PAUSE)
    draw_kind(screen_below(&screens));
  draw_kind(top);
}

/**
 * @brief Update the title screen
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  if (IsKeyPressed(KEY_ENTER))
    screen_replace(&screens, SCREEN_PLAY);
}

/**
 * @brief Update the play screen
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  if (IsKeyPressed(KEY_P))
    screen_push(&screens, SCREEN_PAUSE);
  else if (IsKeyPressed(KEY_G))
    screen_replace(&screens, SCREEN_GAMEOVER);
}

/**
 * @brief Update the pause screen
 *
 * @param none
 * @return none
 */
static void update_pause(void) {
  if (IsKeyPressed(KEY_ENTER))
    screen_pop(&screens);
  else if (IsKeyPressed(KEY_Q))
    screen_home(&screens);
}

/**
 * @brief Update the game over screen
 *
 * @param none
 * @return none
 */
static void update_gameover(void) {
  if (IsKeyPressed(KEY_ENTER))
    screen_home(&screens);
}

/**
 * @brief Update only the top screen
 *
 * @param none
 * @return none
 */
static void update(void) {
  static void (*const UPDATE[SCREEN_COUNT])(void) = {
      update_title, update_play, update_pause, update_gameover};
  UPDATE[screen_top(&screens)]();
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
  draw_stack();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x94: Menus");
  screen_init(&screens);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x94-menus-and-screens
make run
```

Title screen. `Enter` plays. `P` pauses over the play screen; `Enter` resumes exactly where you were. `G` goes to game over; `Enter` returns to title. `Q` from pause quits to title.

## Line by line

### `screen_kind_t`

The four screens plus the count sentinel.

### `screens_t`

Fixed array and depth. The pool pattern again.

### `screen_init`

Title on the stack at depth 1.

### `valid`

The kind range check.

### `screen_push`

Guard, write, increment.

### `screen_pop`

Never below 1.

### `screen_replace`

Guard, overwrite the top.

### `screen_home`

Back to a single title screen, whatever was on the stack.

### `screen_below`

The screen under the top. With fewer than two screens there is none, and it returns `SCREEN_COUNT`, which is not a real kind.

### `screen_top`

Empty maps to title.

### `find` and `screen_has`

The linear search.

### The demo

Each screen has one update and one draw function. `UPDATE` and `DRAW` are arrays of pointers to those functions, in the same order as the enum: `UPDATE[SCREEN_PAUSE]` is `update_pause`. Calling `UPDATE[screen_top(&screens)]()` picks the right one without a chain of `if`. `draw_kind` first checks that the kind is a real one, because `screen_below` may answer `SCREEN_COUNT`.

## Under the hood

- **Push versus replace.** Push keeps the old screen alive for resuming; replace discards it. Choosing wrong either piles up old screens or loses state.
- **The pause overlay.** Drawing play first, then a translucent pause, is what makes pause feel like an overlay instead of a new screen.
- **Game state lives in the play screen.** Pausing does not freeze the update because play is not on top - the stack handles the freeze for free.
- **Save on quit.** A quit-to-title from pause should save the play state first; the stack does not do that, the update function does.
- **Transitions.** A fade between screens is a timer in the transition, not a new screen - or a fifth "transition" screen that pops itself.
- **Input routing.** Only the top screen reads input; a paused game does not process player movement.
- **Audio.** Music keeps playing under pause, or ducks - the audio mixer from `0x2C` handles the volume.
- **Modal dialogs.** A confirm dialog is one more pushed screen.

## Testing

`make test` runs `tests/screen_test.c` against the real `screen.c`:

- init starts on title at depth 1
- push adds a screen on top
- pop removes the top
- the title cannot be popped
- replace changes the top without changing depth
- replacing an empty stack fails
- a full stack refuses more screens
- invalid kinds are refused
- a pushed screen is found on the stack
- twenty rounds of play, pause and quit always end at depth 1
- the screen below a pause is the play screen, and below the title there is none

The pop-floor test is the one that pins the "never empty" invariant.

## Common mistakes

- **Popping to an empty stack.** The guard exists.
- **Pushing an invalid kind.** The guard exists.
- **Drawing every screen.** Only the top (and the overlay under it) should draw.
- **Updating every screen.** Only the top updates.
- **Storing game state in the screen enum.** The enum is identity, not data.
- **Forgetting to reset on title.** Stale state carries into the next run.
- **Quitting with replace.** The screen under the pause stays on the stack; go home instead.
- **Replace when you meant push.** The old screen is gone.
- **Push when you meant replace.** The old screen leaks back on pop.

## Checkpoint

Before moving on, check that you can say yes to each line:

- While paused, the square of the play screen is still visible, but darker.
- After pausing and quitting with `Q` ten times, `P` still pauses.
- Change `screen_home` to `screen_replace(&screens, SCREEN_TITLE)` in `update_pause` and repeat: after a few rounds `P` stops working. Change it back.
- `make test` prints no assertion message.

## Exercises

1. Add a fade between screens with a timer.
2. Add a confirm dialog as a pushed screen.
3. Save the play state when quitting to title.
4. Add a settings screen reachable from title and pause.
5. Add a loading screen between title and play.
6. Track the time spent on each screen.
7. Add a second overlay that stacks on pause.
8. Draw the pause screen as a small box instead of a full overlay.

## Answers

1. Keep `float fade = 0.3f` after each change, subtract `GetFrameTime()`, and draw a black rectangle over everything with alpha `fade / 0.3`.
2. Add `SCREEN_CONFIRM`. `Q` pushes it; `Y` calls `screen_home`, `N` calls `screen_pop`. Draw the two screens below it first.
3. In `update_pause`, call your save function before `screen_home`. The stack does not know what a game is, so it cannot do it for you.
4. Add `SCREEN_SETTINGS` and push it from both. A pop returns to the right place by itself, because the stack remembers where you came from.
5. Replace the title with `SCREEN_LOADING`, load one asset per frame in its update, then replace it with `SCREEN_PLAY`.
6. Add `float seconds[SCREEN_COUNT]` and, each frame, `seconds[screen_top(&screens)] += GetFrameTime()`.
7. Push it on top of the pause. In `draw_stack`, loop from the lowest screen you want to see up to the top instead of drawing only two.
8. Replace the full rectangle with `DrawRectangle(200, 90, 400, 220, Fade(BLACK, 0.8f))`.

## What you learned

- The game's flow is a stack of screens.
- Push, pop and replace cover overlays and transitions.
- Only the top screen updates and draws.
- The stack's guards keep it from going empty or overflowing.
- Pausing is pushing; resuming is popping.
- Presence checks replace separate boolean flags.

## Next

[Lesson 0x95 - Death and Restart](chapter-0x95-death-and-restart.md): the loop's end - dying, the game-over screen and starting again.
