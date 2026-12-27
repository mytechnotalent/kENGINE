# Lesson 0x98 - Victory Screen

> **Before you start:** [Lesson 0x97 - Gameplay Milestone](chapter-0x97-gameplay-milestone.md)
>
> **Goal:** a proper ending. When a run is over, a small `result_t` keeps the outcome, the score and the lives, and an end screen shows them and offers another round.
>
> **Files:** [`lessons/0x98-victory-screen/`](../lessons/0x98-victory-screen/)

Controls: as in `0x97`; at the end `Enter` plays again, `T` goes to the title, `Esc` quits.

By the end you will be able to explain why the end screen works with a copy, how to turn a flag into words in one place, how centered text is computed, and why a key hint must match the code.

## What you need

- Lesson `0x97` (gameplay milestone) finished
- `clang-format` for the format check

## A photo of the last moment

The end screen needs three facts: won or lost, the score, the lives left. It could read them from `gamestate_t`. But the next run overwrites that struct. A result is like a photo: the people walk on, the photo stays.

```c
typedef struct {
  bool won;  // Won the run.
  int score; // Final score.
  int lives; // Lives left.
} result_t;

result_t result_from(const gamestate_t *g) {
  result_t r;
  r.won = g->won;
  r.score = g->score;
  r.lives = life_count(&g->life);
  return r;
}
```

A copy like this is called a **snapshot**. It is 12 bytes on a typical 64-bit computer: 1 for the `bool`, 3 unused bytes, and 4 for each `int`. Returning it by value is cheap, and nobody has to free it. In `0x9B` the score in this snapshot goes into the high-score table.

Here is what the test shows, step by step:

| step | `g.score` | `r.score` |
| --- | --- | --- |
| the boss dies | 800 | - |
| `r = result_from(&g)` | 800 | 800 |
| `gamestate_restart(&g)` | 0 | 800 |

## From flag to words

```c
const char *result_title(result_t r) {
  if (r.won)
    return "Victory";
  return "Defeat";
}
```

The words are decided in one function. The end screen here, the milestone in `0x9F` and the tests all ask it, so they can never disagree.

## Centered text

`DrawText` wants the left edge of the text. To center it, measure first:

```c
DrawText(text, (SCREEN_W - MeasureText(text, size)) / 2, y, size, c);
```

If the window is 800 wide and the text 200, then 600 pixels are free. Half of them, 300, go to the left. "Victory" and "Defeat" have different widths, and both end up in the middle.

## Two ways on

`Enter` starts another run at the same difficulty: most players want exactly that. `T` goes to the title, where the difficulty can be changed. The line on the screen says the same thing as the code. An early version printed "Enter restart" during play, where `Enter` did nothing; a hint that lies is worse than no hint.

## New words

| Word | Meaning |
| --- | --- |
| result | the facts about a finished run |
| snapshot | a copy of some values at one moment |
| outcome | won or lost |
| by value | handing over a copy instead of an address |
| centered | with the same free space left and right |
| hint | the line that tells which keys work now |

## The code

```
src/
  main.c        <- entry point
  game.c        <- screens, keys, end screen
  game.h
  result.c      <- the snapshot and its title
  result.h
  gamestate, scene (.c and .h) <- 0x97
  boss, diff, health, hud, life, screen, types (.c and .h) <- earlier lessons
tests/
  result_test.c <- a won run, a lost run, and the copy after a restart
```

These files are copied without a change from earlier lessons, where every line is explained. Only the names are listed here:

| Files | From |
| --- | --- |
| `src/gamestate.h`, `src/gamestate.c` | `0x97`: the run |
| `src/scene.h`, `src/scene.c` | `0x97`: drawing a run |
| `src/health.h`, `src/health.c` | `0x8A`: health, armor, damage |
| `src/types.h`, `src/types.c` | `0x91`: grunt, imp and demon |
| `src/boss.h`, `src/boss.c` | `0x92`: the boss and its phases |
| `src/hud.h`, `src/hud.c` | `0x93`: bars and tint |
| `src/life.h`, `src/life.c` | `0x95`: lives |
| `src/diff.h`, `src/diff.c` | `0x96`: difficulty table |
| `src/screen.h`, `src/screen.c` | `0x94`: the screen stack |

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
// src/result.h
#ifndef RESULT_H
#define RESULT_H

#include "gamestate.h"
#include <stdbool.h>

/**
 * @brief A finished run's result
 */
typedef struct {
  bool won;  // Won the run.
  int score; // Final score.
  int lives; // Lives left.
} result_t;

/**
 * @brief Build a result from a finished run
 *
 * @param g state
 * @return result
 */
result_t result_from(const gamestate_t *g);

/**
 * @brief Title for the result
 *
 * @param r result
 * @return title
 */
const char *result_title(result_t r);

/**
 * @brief Whether the run was won
 *
 * @param r result
 * @return true when won
 */
bool result_won(result_t r);

/**
 * @brief Final score
 *
 * @param r result
 * @return score
 */
int result_score(result_t r);

#endif // RESULT_H
```

```c
// src/result.c
#include "result.h"

result_t result_from(const gamestate_t *g) {
  result_t r;
  r.won = g->won;
  r.score = g->score;
  r.lives = life_count(&g->life);
  return r;
}

const char *result_title(result_t r) {
  if (r.won)
    return "Victory";
  return "Defeat";
}

bool result_won(result_t r) { return r.won; }

int result_score(result_t r) { return r.score; }
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include "result.h"
#include "scene.h"
#include "screen.h"

// The run being played.
static gamestate_t g;
// Which screen is showing, from 0x94.
static screens_t screens;
// Difficulty picked on the title screen.
static difficulty_t choice;

/**
 * @brief Read the movement keys
 *
 * @param none
 * @return direction, -1 to 1 per axis
 */
static Vector2 read_dir(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Start a run at the chosen difficulty
 *
 * @param none
 * @return none
 */
static void start_run(void) {
  gamestate_init(&g, diff_level(&choice));
  screen_replace(&screens, SCREEN_PLAY);
}

/**
 * @brief Move the difficulty choice, wrapping at both ends
 *
 * @param step 1 for the next level, DIFF_COUNT - 1 for the previous
 * @return none
 */
static void choose(int step) {
  int level = ((int)diff_level(&choice) + step) % DIFF_COUNT;
  diff_set(&choice, (diff_t)level);
}

/**
 * @brief Choose a difficulty and start a run
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  if (IsKeyPressed(KEY_RIGHT))
    choose(1);
  if (IsKeyPressed(KEY_LEFT))
    choose(DIFF_COUNT - 1);
  if (IsKeyPressed(KEY_ENTER))
    start_run();
}

/**
 * @brief Play one frame and leave when the run ends
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  gamestate_move(&g, read_dir(), GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    gamestate_fire(&g);
  gamestate_update(&g, GetFrameTime());
  if (gamestate_over(&g))
    screen_replace(&screens, SCREEN_GAMEOVER);
}

/**
 * @brief Restart at the same difficulty, or go back to the title
 *
 * @param none
 * @return none
 */
static void update_gameover(void) {
  if (IsKeyPressed(KEY_ENTER))
    start_run();
  if (IsKeyPressed(KEY_T))
    screen_home(&screens);
}

/**
 * @brief Update only the screen on top
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (screen_top(&screens) == SCREEN_TITLE)
    update_title();
  else if (screen_top(&screens) == SCREEN_PLAY)
    update_play();
  else
    update_gameover();
}

/**
 * @brief Draw the title screen with the chosen difficulty
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  DrawText("kENGINE", 300, 120, 48, MAROON);
  DrawText(TextFormat("< %s >", diff_name(diff_level(&choice))), 345, 200, 24,
           DARKBLUE);
  DrawText("Left/Right difficulty   Enter play   Esc quit", 210, 260, 18, GRAY);
}

/**
 * @brief Draw one centered line of text
 *
 * @param text line
 * @param y top
 * @param size font size
 * @param c color
 * @return none
 */
static void centered(const char *text, int y, int size, Color c) {
  DrawText(text, (SCREEN_W - MeasureText(text, size)) / 2, y, size, c);
}

/**
 * @brief Draw the end screen from the result
 *
 * @param none
 * @return none
 */
static void draw_gameover(void) {
  result_t r = result_from(&g);
  centered(result_title(r), 120, 48, result_won(r) ? DARKGREEN : MAROON);
  centered(TextFormat("score %d", result_score(r)), 190, 24, DARKGRAY);
  centered(TextFormat("lives left %d", r.lives), 220, 24, DARKGRAY);
  centered("Enter: play again   T: title   Esc quit", 270, 18, GRAY);
}

/**
 * @brief Draw the screen on top
 *
 * @param none
 * @return none
 */
static void draw_top(void) {
  if (screen_top(&screens) == SCREEN_TITLE)
    draw_title();
  else
    scene_draw(&g);
  if (screen_top(&screens) == SCREEN_GAMEOVER)
    draw_gameover();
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
  draw_top();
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
 * @brief Show the title screen with normal selected
 *
 * @param none
 * @return none
 */
static void setup(void) {
  screen_init(&screens);
  diff_init(&choice);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x98: Victory");
  setup();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x98-victory-screen
make run
```

Win on easy to see the green "Victory" with 800 points. Then press `Enter`, walk into the demon and wait: after the last life the title is a red "Defeat".

## Line by line

### `result_t` and `result_from`

Three values, copied one by one. The lives come through `life_count`, because `life_t` belongs to `0x95` and may change its insides.

### `result_title`, `result_won` and `result_score`

Small questions with small answers. They take the result by value: a function that gets a copy cannot damage the original.

### `centered`

Measures, subtracts, halves, draws. All four lines of the end screen use it.

### `draw_gameover`

Takes a snapshot, then draws the title at 120, the score at 190, the lives at 220 and the keys at 270. The title is dark green after a win and maroon after a loss, so the outcome is visible before anyone has read a word.

### `update_gameover`

`Enter` calls `start_run`, the same function the title screen uses; `choice` still holds the difficulty. `T` calls `screen_home`, which empties the screen stack down to the title.

### The rest of `game.c`

Unchanged from `0x97`: title, play, and the switch to the game-over screen when `gamestate_over` is true.

## Under the hood

- **The scene stays visible.** `draw_top` draws the finished run and then the end screen over it. Nothing moves, because `gamestate_update` returns at once when the run is over.
- **Value or pointer?** A 12-byte struct fits into two processor registers, so copying it costs next to nothing. `gamestate_t` takes 288 bytes on the same computer and goes by pointer.
- **`const` in the parameter.** `result_from` promises not to change the run. The compiler refuses to build it if it tries.
- **Padding.** The three unused bytes after `won` put `score` on a multiple of 4. They are why a struct must not be written to a file as raw memory; see `0x9C`.
- **String literals live forever.** "Victory" is stored in the program itself, so returning its address is safe.

## Testing

`make test` runs `tests/result_test.c`. It plays real runs:

- a won run gives "Victory", 800 points and 3 lives
- a run with one kill and no lives left gives "Defeat", 100 points and 0 lives
- after `gamestate_restart` the result still says 800 and won

## Common mistakes

- **Keeping a pointer to the run.** After the restart the end screen shows 0 points.
- **Building the title in two places.** One says "Victory", the other "You won".
- **Guessing the x for centered text.** It is right for one word and wrong for the next.
- **Hints for keys that do nothing.** Read the hint and the code side by side.
- **Only a color for the outcome.** Color-blind players need the word as well.

## Checkpoint

Before moving on, check that you can say yes to each line:

- After a win the title is green, says "Victory", and the score is 800.
- After `Enter` the new run has the same difficulty in the top line.
- `T` leads to the title, and the difficulty chosen before is still selected.
- `make test` prints no assertion message.

## Exercises

1. Show how long the run took.
2. Give a rank from C to A.
3. Let the score count up on the screen.
4. Praise a win without a lost life.
5. Center the text vertically too.
6. Store the last five results.
7. Add the difficulty to the snapshot.
8. Explain why the test calls `gamestate_restart`.

## Answers

1. Add `float seconds` to `gamestate_t` and `result_t`, count it in the update, and print `TextFormat("%d:%02d", s / 60, s % 60)` with `s` as an `int`.
2. `score >= 800` and three lives left is A, a win is B, everything else C. Put it in a function `result_rank`, next to the title.
3. Keep a `shown` number, add `800 * dt` each frame, and stop at the real score. It takes one second for 800 points.
4. Compare `r.lives` with `diff_stats(&g.diff)->lives` and draw one more centered line when they are equal.
5. The block runs from 120 to 288, so it is 168 high. Start at `(450 - 168) / 2 = 141` instead of 120 and move all lines by 21.
6. Keep `result_t last[5]` and a counter in `game.c`; write to `last[n++ % 5]` in `update_play` when the run ends.
7. Add `diff_t level`, fill it with `diff_level(&g->diff)`, and show `diff_name(r.level)`.
8. Because it is the event that would destroy the values if the result were a pointer. Without it the test would pass for the wrong design too.

## What you learned

- A snapshot copies the facts that must outlive the run.
- Small structs travel by value.
- One function decides the words for an outcome.
- Centering is free space divided by two.
- Hints and code must say the same.
- A good test destroys the source and checks the copy.

## Next

[Lesson 0x99 - Pause Menu](chapter-0x99-pause-menu.md): stopping time without losing anything.
