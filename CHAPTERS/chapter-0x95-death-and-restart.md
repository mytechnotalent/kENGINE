# Lesson 0x95 - Death and Restart

> **Before you start:** [Lesson 0x94 - Menus and Screens](chapter-0x94-menus-and-screens.md)
>
> **Goal:** the loop's end. A life counter starts with three lives; losing the last one sets a game-over flag; resetting restores the starting lives. The counter, the floor at zero and the reset are all tested. The demo shows lives as circles and a game-over screen on the last loss.
>
> **Files:** [`lessons/0x95-death-and-restart/`](../lessons/0x95-death-and-restart/)

Controls: `Space` loses a life, `R` restarts, `Esc` exits.

By the end you will be able to explain why death is a flag and not a state, how restart resets every field of the game, and why the life counter is its own module.

## What you need

- Lessons `0x94` (menus) and `0x8A` (damage) finished
- `clang-format` for the format check

## Death as a flag

```c
typedef struct {
  int lives;    // Lives left.
  bool over;    // Game over.
} life_t;
```

Two fields: how many lives are left, and whether the game is over. The game-over screen reads `life_over`; the update reads it to stop simulating. Keeping the flag separate from the count means a game with zero lives but "not over yet" (a continue screen) is expressible.

```c
bool life_lose(life_t *l) {
  if (l->over)
    return false;
  --l->lives;
  l->over = l->lives <= 0;
  return true;
}
```

- The guard refuses to lose a life once the game is over - no negative lives, no double game-over.
- The flag is set when lives reach zero, not after.
- The return reports whether a life was actually lost, for sound and feedback.

## Clamping at init

```c
void life_init(life_t *l, int lives) {
  l->lives = lives < 0 ? 0 : (lives > LIVES_MAX ? LIVES_MAX : lives);
  l->over = l->lives == 0;
}
```

Negative lives become zero and immediately game over; more than the cap becomes the cap. The constructor sanitizes, so the invariants hold no matter the caller.

## Reset is init

```c
void life_reset(life_t *l, int lives) { life_init(l, lives); }
```

Restarting is not a special operation - it is re-initialization. The demo's `reset` calls `life_reset` with `START_LIVES`, which is 3. This demo has no world yet; in `0x97` the same idea rebuilds enemies and pickups too.

## The demo

Lives as maroon circles at the top. `Space` removes one; at zero the game-over screen appears. `R` restores three lives and returns to play. The counter never goes below zero.

## New words

| Word | Meaning |
| --- | --- |
| life | one chance to play |
| game over | the state with zero lives |
| restart | begin again from the start |
| continue | spend a credit to keep going |
| clamp | force into a range |
| terminal | a state with no way back except reset |
| overlay | the game-over screen drawn on top |

## The code

```
src/
  main.c      <- entry point
  game.c      <- lives, game over and restart
  game.h
  life.c      <- the counter
  life.h
tests/
  life_test.c <- init, lose, game over, lose over, reset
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
// src/life.h
#ifndef LIFE_H
#define LIFE_H

#include <stdbool.h>

// Maximum number of lives.
#define LIVES_MAX 9

/**
 * @brief The life counter and game-over flag
 */
typedef struct {
  int lives; // Lives left.
  bool over; // Game over.
} life_t;

/**
 * @brief Start with the given lives
 *
 * @param l life
 * @param lives starting lives
 * @return none
 */
void life_init(life_t *l, int lives);

/**
 * @brief Lose a life, setting game over at zero
 *
 * @param l life
 * @return true when a life was lost
 */
bool life_lose(life_t *l);

/**
 * @brief Whether the game is over
 *
 * @param l life
 * @return true at zero lives
 */
bool life_over(const life_t *l);

/**
 * @brief Reset to the starting lives
 *
 * @param l life
 * @param lives starting lives
 * @return none
 */
void life_reset(life_t *l, int lives);

/**
 * @brief Lives left
 *
 * @param l life
 * @return count
 */
int life_count(const life_t *l);

#endif // LIFE_H
```

```c
// src/life.c
#include "life.h"

void life_init(life_t *l, int lives) {
  l->lives = lives < 0 ? 0 : (lives > LIVES_MAX ? LIVES_MAX : lives);
  l->over = l->lives == 0;
}

bool life_lose(life_t *l) {
  if (l->over)
    return false;
  --l->lives;
  l->over = l->lives <= 0;
  return true;
}

bool life_over(const life_t *l) { return l->over; }

void life_reset(life_t *l, int lives) { life_init(l, lives); }

int life_count(const life_t *l) { return l->lives; }
```

```c
// src/game.c
#include "game.h"
#include "life.h"
#include "raylib.h"

// Lives at the start of a game.
#define START_LIVES 3

// The life counter.
static life_t life;

/**
 * @brief Reset the player and the life counter
 *
 * @param none
 * @return none
 */
static void reset(void) { life_reset(&life, START_LIVES); }

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    life_lose(&life);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Read keys and update
 *
 * @param none
 * @return none
 */
static void update(void) { read_keys(); }

/**
 * @brief Draw the life counter
 *
 * @param none
 * @return none
 */
static void draw_lives(void) {
  for (int i = 0; i < life_count(&life); ++i)
    DrawCircle(20 + i * 24, 20, 8.0f, MAROON);
}

/**
 * @brief Draw the game over screen
 *
 * @param none
 * @return none
 */
static void draw_over(void) {
  DrawText("GAME OVER", 260, 180, 48, MAROON);
  DrawText("R: restart   Esc quit", 260, 260, 20, GRAY);
}

/**
 * @brief Draw the playing screen
 *
 * @param none
 * @return none
 */
static void draw_play(void) {
  DrawRectangle(380, 200, 40, 40, MAROON);
  draw_lives();
  DrawText("Space: lose a life   R: reset   Esc quit", 170, 320, 18, GRAY);
}

/**
 * @brief Draw the game over or the playing screen
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  if (life_over(&life))
    draw_over();
  else
    draw_play();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x95: Death");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x95-death-and-restart
make run
```

Three lives. `Space` removes one. At zero the game-over screen appears. `R` restores three and returns to play.

## Line by line

### `life_t`

Lives and the over flag.

### `life_init`

Clamp to 0 to 9 and set the flag. `life_init(&l, -5)` gives zero lives and a game that is already over.

### `life_lose`

Guard, decrement, set the flag, report.

### `life_over`

The query.

### `life_reset`

Delegates to init.

### `life_count`

The count.

### The demo

`reset` rebuilds the counter with `START_LIVES`, `read_keys` maps keys, `draw_lives` renders the circles, and `draw` switches between play and game over.

## Under the hood

- **Restart is init.** No separate reset logic - the same function builds the initial state and rebuilds it.
- **Game over as a flag.** A flag is simpler than a screen state for a single-purpose demo; `0x94`'s stack is the full version.
- **Continues.** A continue spends a credit and calls `life_reset` with one life; the game state stays, only the counter resets.
- **High scores.** The score is captured at death, before reset, so it is not lost.
- **Save files.** The life count and the over flag serialize with the `0x17` format.
- **Death animation.** The player's death plays before the game-over screen - a timer, the same countdown shape.
- **Difficulty.** Lives per difficulty is a number in a table, like `0x91`'s stats.

## Testing

`make test` runs `tests/life_test.c` against the real `life.c`:

- init clamps to 0 to 9 and sets game over at zero, also for a negative count
- losing a life counts down
- losing the last life ends the game
- losing at game over is refused
- reset restores the starting lives

The game-over test is the core: zero lives is terminal.

## Common mistakes

- **Negative lives.** The clamp exists.
- **Losing past zero.** The guard exists.
- **Forgetting to reset the world on restart.** Stale state carries over.
- **Using a state enum for a counter.** A flag and a count are simpler.
- **Not capping lives.** Pickups overflow the counter.
- **Restarting without clearing the over flag.** The game stays over.
- **Hard-coding three lives.** A constant or a setting.
- **Drawing lives before resetting.** The first frame shows the old count.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Three presses of `Space` lead from three circles to the game-over screen, and a fourth changes nothing.
- `R` brings three circles back, from play and from game over.
- Change `START_LIVES` to 12, rebuild, and nine circles appear: the cap works.
- `make test` prints no assertion message.

## Exercises

1. Add a continue that spends a credit.
2. Add a high-score capture at death.
3. Add a death animation before game over.
4. Make lives per difficulty a table entry.
5. Add a continue countdown timer.
6. Save and load the life counter with the `0x17` format.
7. Add a death sound and a game-over sound.
8. Add a credits screen after game over.

## Answers

1. Keep an `int credits`. When the game is over and `C` goes down with credits left, subtract one and call `life_reset(&life, 1)`. Score and world stay as they are.
2. In the branch where `life_lose` makes `life_over` true, compare the score with the best one before anything is reset.
3. Set a timer to 1 second on the last loss, draw the falling player while it runs, and show the game-over screen when it reaches 0.
4. `0x96` does it: its table has a `lives` column with 5, 3 and 2. Pass that number to `life_init`.
5. Start at 10 seconds, subtract `dt`, draw `(int)timer + 1`, and go to the title at 0.
6. Write `lives` as one 32-bit value. The flag does not need saving: it is true exactly when `lives` is 0. `0x9C` builds this file.
7. `life_lose` returns whether a life was lost. Play the death sound when it does, and the other one when `life_over` is true as well.
8. Add a screen kind to the `0x94` stack and replace the game-over screen with it.

## What you learned

- Death is a flag plus a counter, not a separate state machine.
- Resetting is re-initialization.
- Constructors that clamp keep invariants.
- Guards prevent losing past zero.
- The same module serves play, death and restart.
- Life count as a number, not a state.

## Next

[Lesson 0x96 - Difficulty Settings](chapter-0x96-difficulty-settings.md): easy, normal and hard - a table of multipliers that scales the whole game.
