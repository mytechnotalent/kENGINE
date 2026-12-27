# Lesson 0x7B - Combo Inputs

> **Before you start:** [Lesson 0x7A - Gamepad Mapping](chapter-0x7A-gamepad-mapping.md)
>
> **Goal:** recognize sequences of presses within a time window. Recent actions live in a small history that is forgotten after a pause; a combo matches when its steps are the **newest suffix** of that history. The history, expiry and matching are tested; the demo types J/K/L and lights up the combo each sequence completes.
>
> **Files:** [`lessons/0x7B-combo-inputs/`](../lessons/0x7B-combo-inputs/)

Controls: `J`, `K`, `L` press actions, `Esc` exits.

By the end you will be able to explain combo input, suffix matching versus subsequence matching, the time window, definition priority, and how fighting games build on the same idea.

## What you need

- Lessons `0x7A` (gamepad mapping) and `0x79` (input buffer) finished
- `clang-format` for the format check

## Sequences, not single presses

A combo is an ordered sequence of actions pressed close together:

```
J, K        -> fireball
K, L        -> uppercut
J, J, J     -> triple
```

Two things make it a combo rather than a set:

- **Order** - `K, J` is not `J, K`.
- **Window** - the presses must be recent. A `J` from ten seconds ago followed by a `K` now is not a fireball.

This is the fighting-game input problem, in miniature: quarter-circle motions, chain combos and cancel windows are the same machinery with more steps and more rules.

## The history

```c
typedef struct {
  int history[COMBO_LEN]; // Recent actions, oldest first.
  float left;             // Seconds left for the next press.
  int count;              // Stored.
} combo_state_t;
```

- **Push:** append and set the timer back to the full window; when full, shift left and drop the oldest.
- **Age:** subtract `dt` from the timer. When it reaches zero, the pause was too long and the whole history is dropped.

The window limits each **pause**, not the whole combo. Press `J`, `J`, `J` with 0.25 seconds in between: each pause is below 0.4, so the triple counts, although the three presses take 0.5 seconds together. If every press had its own fixed deadline, the first `J` would be gone at 0.4 seconds and long combos would be nearly impossible.

This is related to the buffer from `0x79`, but there every press has its own life, and here all of them share one. The window is deliberately generous (0.4 s) - humans are slow.

## Matching

```c
static bool suffix_matches(const combo_state_t *s, const combo_def_t *d) {
  if (s->count < d->len)
    return false;
  for (int i = 0; i < d->len; ++i)
    if (s->history[s->count - d->len + i] != d->steps[i])
      return false;
  return true;
}
```

The definition's steps must equal the last `len` history entries, in order.

Why the **suffix** and not "contains as a subsequence"? Because a combo is about what you did most recently. If `J, K` matched anywhere in the history, a `K` pressed much later - after other actions - would still fire the fireball, which feels wrong and lets mashing produce combos. The suffix rule means every step must be part of the most recent run.

## Priority

```c
int combo_match(const combo_def_t *defs, int n, const combo_state_t *s) {
  for (int d = 0; d < n; ++d)
    if (suffix_matches(s, &defs[d]))
      return d;
  return -1;
}
```

First match wins, so the table order is the priority. A game lists longer or more specific combos first: `J, J, J` before `J, J`, or a super before a special. Our table is ordered by intent, and the tests pin "first definition wins".

## Expiry breaks stale combos

A pause longer than the window empties the history, so an interrupted sequence cannot complete:

```
J .... (0.5 s later) K   -> the J expired, no fireball
```

The expiry test in the suite is exactly this: press `J`, wait past the window, press `K`, expect no match.

## Capacity

The history holds `COMBO_LEN` presses. A longer combo needs a bigger ring - the definition and the history must agree on the maximum length, or matching silently fails for the long ones.

## The demo

Three action keys, the history drawn as boxes whose fill shows the time left for the next press, and the four combo definitions with the matched one highlighted. Press `J K` quickly and fireball lights; wait too long and it does not.

## New words

| Word | Meaning |
| --- | --- |
| combo | ordered sequence of actions in a window |
| suffix match | the sequence is the newest part of history |
| subsequence | ordered but possibly skipped elements |
| input window | maximum time between presses |
| leniency | how generous the window is |
| motion input | stick directions as combo steps |
| cancel window | when one move may chain into another |
| input display | showing recent actions for debugging |
| negative edge | matching on release as well as press |

## The code

```
src/
  main.c      <- entry point
  game.c      <- actions, definitions and display
  game.h
  combo.c     <- history, expiry and matching
  combo.h
tests/
  combo_test.c <- init, overflow, age, match, priority, pauses, expiry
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
// src/combo.h
#ifndef COMBO_H
#define COMBO_H

#include <stdbool.h>

// Maximum combo definitions.
#define COMBO_MAX 4
// Maximum steps in a combo and in the history.
#define COMBO_LEN 4
// Longest pause between two presses in seconds.
#define COMBO_WINDOW 0.4f

/**
 * @brief One named action sequence
 */
typedef struct {
  int steps[COMBO_LEN]; // Action sequence.
  int len;              // Steps.
  const char *name;     // Display name.
} combo_def_t;

/**
 * @brief Recent actions and the time left to continue
 */
typedef struct {
  int history[COMBO_LEN]; // Recent actions, oldest first.
  float left;             // Seconds left for the next press.
  int count;              // Stored.
} combo_state_t;

/**
 * @brief Empty the history
 *
 * @param s state
 * @return none
 */
void combo_init(combo_state_t *s);

/**
 * @brief Record a press, dropping the oldest when full
 *
 * @param s state
 * @param action action id
 * @return none
 */
void combo_push(combo_state_t *s, int action);

/**
 * @brief Age the window and forget everything when it runs out
 *
 * @param s state
 * @param dt seconds since the last frame
 * @return none
 */
void combo_age(combo_state_t *s, float dt);

/**
 * @brief Find the first combo ending at the newest press
 *
 * @param defs combo definitions
 * @param n count
 * @param s state
 * @return definition index, or -1
 */
int combo_match(const combo_def_t *defs, int n, const combo_state_t *s);

#endif // COMBO_H
```

```c
// src/combo.c
#include "combo.h"

void combo_init(combo_state_t *s) { s->count = 0, s->left = 0.0f; }

/**
 * @brief Drop the oldest press
 *
 * @param s state, not empty
 * @return none
 */
static void shift_left(combo_state_t *s) {
  --s->count;
  for (int i = 0; i < s->count; ++i)
    s->history[i] = s->history[i + 1];
}

void combo_push(combo_state_t *s, int action) {
  if (s->count == COMBO_LEN)
    shift_left(s);
  s->history[s->count++] = action;
  s->left = COMBO_WINDOW;
}

void combo_age(combo_state_t *s, float dt) {
  s->left -= dt;
  if (s->left <= 0.0f)
    s->count = 0;
}

/**
 * @brief Whether the history ends with a definition's steps
 *
 * @param s state
 * @param d definition
 * @return true on a match
 */
static bool suffix_matches(const combo_state_t *s, const combo_def_t *d) {
  if (s->count < d->len)
    return false;
  for (int i = 0; i < d->len; ++i)
    if (s->history[s->count - d->len + i] != d->steps[i])
      return false;
  return true;
}

int combo_match(const combo_def_t *defs, int n, const combo_state_t *s) {
  for (int d = 0; d < n; ++d)
    if (suffix_matches(s, &defs[d]))
      return d;
  return -1;
}
```

```c
// src/game.c
#include "game.h"
#include "combo.h"
#include "raylib.h"

// Actions.
#define ACT_J 1
#define ACT_K 2
#define ACT_L 3

// The combo definitions.
static const combo_def_t DEFS[] = {{{ACT_J, ACT_K}, 2, "fireball"},
                                   {{ACT_K, ACT_L}, 2, "uppercut"},
                                   {{ACT_J, ACT_J, ACT_J}, 3, "triple"},
                                   {{ACT_L, ACT_K, ACT_J}, 3, "secret"}};
// Number of definitions.
#define DEF_N (int)(sizeof(DEFS) / sizeof(DEFS[0]))

// Recent actions.
static combo_state_t buf;
// The matching definition, -1 for none.
static int match = -1;

/**
 * @brief Push the pressed action keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_J))
    combo_push(&buf, ACT_J);
  if (IsKeyPressed(KEY_K))
    combo_push(&buf, ACT_K);
  if (IsKeyPressed(KEY_L))
    combo_push(&buf, ACT_L);
}

/**
 * @brief Read the action keys and age the window
 *
 * @param none
 * @return none
 */
static void update(void) {
  combo_age(&buf, GetFrameTime());
  read_keys();
  match = combo_match(DEFS, DEF_N, &buf);
}

/**
 * @brief Draw the three action keys
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  DrawRectangle(20, 60, 40, 40, LIGHTGRAY);
  DrawRectangle(70, 60, 40, 40, LIGHTGRAY);
  DrawRectangle(120, 60, 40, 40, LIGHTGRAY);
  DrawText("J", 34, 70, 20, DARKGRAY);
  DrawText("K", 84, 70, 20, DARKGRAY);
  DrawText("L", 134, 70, 20, DARKGRAY);
}

/**
 * @brief Draw one history entry
 *
 * @param i entry index
 * @return none
 */
static void draw_entry(int i) {
  int x = 20 + i * 60;
  DrawRectangle(x, 140, 50, 20, (Color){220, 220, 235, 255});
  DrawRectangle(x, 140, (int)(buf.left / COMBO_WINDOW * 50.0f), 20, MAROON);
  DrawText(TextFormat("%d", buf.history[i]), x + 20, 170, 16, DARKGRAY);
}

/**
 * @brief Draw the history with each press's remaining window
 *
 * @param none
 * @return none
 */
static void draw_history(void) {
  for (int i = 0; i < buf.count; ++i)
    draw_entry(i);
}

/**
 * @brief Draw the combo list, the matched one highlighted
 *
 * @param none
 * @return none
 */
static void draw_combos(void) {
  for (int i = 0; i < DEF_N; ++i)
    DrawText(TextFormat("%s (%d)", DEFS[i].name, DEFS[i].len), 20, 220 + i * 24,
             18, i == match ? MAROON : GRAY);
}

/**
 * @brief Draw the three panels
 *
 * @param none
 * @return none
 */
static void draw_panels(void) {
  draw_keys();
  draw_history();
  draw_combos();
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
  draw_panels();
  DrawText("Press J, K, L in sequence   Esc quit", 10, 10, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7B: Combos");
  combo_init(&buf);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x7B-combo-inputs
make run
```

Type `J` then `K` quickly: fireball highlights. Pause a second and try again: the window expired, so nothing highlights.

## Line by line

### `combo_def_t` and `combo_state_t`

Definitions are fixed sequences with names; state is the recent history with one timer.

### `combo_init`

Empty history.

### `shift_left`

Drop the first element by moving all others one slot left. The ring-free version of the queue from `0x2B`.

### `combo_push`

Drop the oldest when full, append, restart the timer.

### `combo_age`

Subtract `dt`. At zero, forget the history.

### `suffix_matches`

Length check, then compare the definition's steps against the tail of the history in order.

### `combo_match`

First matching definition wins, so table order is priority.

### The demo

`update` ages, pushes on press edges, re-matches. `draw_keys`, `draw_history` (bars for the time left), and `draw_combos` (highlight on match) make the state visible.

## Under the hood

- **Motion inputs.** Quarter-circle punches are stick directions as steps - the same sequence matcher with a bigger history and leniency windows.
- **Cancel windows.** A move may only chain into another during part of its animation - the match is gated by animation state, not only time.
- **Negative edge.** Some games count button *releases* as inputs, so each step can match on down or up.
- **Input display.** The history row is exactly the debug display fighting games show in training mode.
- **Determinism.** Matching is a pure function of history and time - replayable if inputs are recorded (`0x79`).
- **Combo trees.** Many games define combos as branches depending on state (grounded, hitstun) - the table gains conditions.
- **Leniency.** Larger windows are more forgiving but let sloppy input trigger moves.
- **Subsequence versus suffix.** Some games allow "any time since the last action", some require contiguity; ours is the stricter contiguity.

## Testing

`make test` runs `tests/combo_test.c` against the real `combo.c`:

- an empty history matches nothing
- overflow drops the oldest press
- the history expires after the window
- matching uses the newest suffix (`1,2` matches `ab`, then `1,2,3` matches `bc`)
- when both `1,1` and `1,1,1` match, the one listed first wins, in either order
- three presses with pauses of 0.25 seconds complete a triple
- an expired first press breaks an old combo

The suffix test is the important one: a subsequence matcher would pass the first case and fail the third.

## Common mistakes

- **Matching anywhere in the history** instead of the suffix.
- **No time window.** Old presses complete combos.
- **Not aging the history.** The timer never runs out.
- **Letting the window cover the whole combo.** Long combos then need superhuman fingers.
- **Wrong definition order.** A short combo shadows a longer one.
- **History shorter than the longest combo.**
- **Ignoring the press edge.** Holding a key floods the history.
- **Matching on held state instead of presses.**
- **Not clearing the history on a miss or hit.** Stale prefixes linger (an exercise: consume on match).

## Checkpoint

Before moving on, check that you can say yes to each line:

- `J` then `K` lights `fireball`.
- `J`, `J`, `J` in a steady rhythm lights `triple`, also when it takes a little longer than 0.4 seconds in total.
- After a pause the boxes disappear, and a single `K` lights nothing.
- `make test` passes.

## Exercises

1. Consume the matched steps so one press cannot serve two combos.
2. Add stick directions as steps.
3. Add a combo tree gated by grounded/hitstun.
4. Support negative-edge steps.
5. Draw the sequence of each definition as icons.
6. Add a leniency multiplier for the window.
7. Record and replay the input history.
8. Match the longest combo when several match.

## Answers

1. After a match call `combo_init`. Every press then belongs to one combo at most.
2. When the stick enters a direction, push an id such as 10 for down or 11 for right. Push only on the change, not on every frame.
3. Add an `int state` to each definition and let `combo_match` skip rows whose state is not the current one.
4. Use separate ids for releases, for example action plus 100, and push them on `IsKeyReleased`.
5. Loop over `steps` and draw one small box with J, K or L for each.
6. Store the window in `combo_state_t` and set it to `COMBO_WINDOW * leniency` when starting.
7. Store the action and the time of every push. When replaying, call `combo_age` with the difference between two times and then `combo_push`.
8. Look at all definitions and keep the matching one with the largest `len`. The order in the table then no longer matters.

## What you learned

- Combos are ordered action sequences within a time window.
- The history is a bounded queue of recent presses with one timer, restarted by every press.
- Matching is on the newest suffix, not any subsequence.
- Expiry breaks stale sequences, and table order is priority.
- Capacity must cover the longest combo.
- The same machinery extends to motion inputs, cancel windows and negative edges.

## Next

[Lesson 0x7C - Particle Emitters](chapter-0x7C-particle-emitters.md): shaping how particles leave a source.
