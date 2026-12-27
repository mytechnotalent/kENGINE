# Lesson 0x9E - Full Game Loop

> **Before you start:** [Lesson 0x9D - Load Game](chapter-0x9D-load-game.md)
>
> **Goal:** one shell around the whole game: title, play, pause, options, high scores and the end of a run. Every way from one screen to another is a function that first checks whether it is allowed.
>
> **Files:** [`lessons/0x9E-full-game-loop/`](../lessons/0x9E-full-game-loop/)

Controls: title: `Enter` play, `O` options, `H` scores. Play: `WASD` move, `Space` fire, `P` pause, `G` give up. Pause: `P` resume, `O`, `H`, `T` title. Options: `D` difficulty, `B` back. End: `Enter` play again, `T` title. `Esc` quits everywhere.

By the end you will be able to explain what a state machine is, why each transition checks where it starts from, how options opened from a pause find their way back, and how the same shell runs under a keyboard or under a test.

## What you need

- Lessons `0x99` (pause), `0x9A` (options) and `0x9B` (high score) finished
- `clang-format` for the format check

## One phase at a time

A game is always in exactly one **phase**. Arrows show the allowed ways between them:

```
  TITLE     --Enter-->            PLAY       a new run
  PLAY      --P-->                PAUSE
  PAUSE     --P-->                PLAY       the same run
  PLAY      --won, lost or G-->   GAMEOVER
  GAMEOVER  --Enter-->            PLAY       a new run
  GAMEOVER  --T-->                TITLE
  PAUSE     --T-->                TITLE
  TITLE     --O or H-->           OPTIONS or HIGHSCORE   --B-->  TITLE
  PAUSE     --O or H-->           OPTIONS or HIGHSCORE   --B-->  PAUSE
```

Such a list is a **state machine**: a few states, and a list of ways between them. A traffic light is one, too: green, yellow, red, and never from green straight to red.

## Transitions with a guard

```c
void shell_pause(shell_t *s) {
  if (s->phase != SHELL_PLAY)
    return;
  gamestate_pause(&s->game);
  s->phase = SHELL_PAUSE;
}
```

The first line is the arrow in the list: pause starts at PLAY and nowhere else. A call from another phase does nothing. Without such guards the high-score screen could be "paused", and "resume" would drop the player into a run that never began.

| Function | allowed from | leads to |
| --- | --- | --- |
| `shell_start` | title, game over | play, with a new run |
| `shell_pause` | play | pause |
| `shell_resume` | pause | play, the same run |
| `shell_finish` | play | game over, score recorded |
| `shell_title` | pause, game over | title |
| `shell_options`, `shell_highscore` | title, pause | that screen |
| `shell_back` | options, high scores | where it was opened |

With the guards inside, the key code becomes very short. It passes every key on, and the shell ignores what makes no sense.

## Back to where?

Options can be opened from the title and from a pause. "Back" must lead to the right one, so the shell remembers it:

```c
static void open_screen(shell_t *s, shell_phase_t p) {
  if (!in_either(s, SHELL_TITLE, SHELL_PAUSE))
    return;
  s->back = s->phase;
  s->phase = p;
}
```

One remembered phase is enough here, because options cannot open another screen. If screens could open screens without limit, you would need the stack from `0x94`.

## The shell plays the game

The shell does not only name phases. It owns the run, the options and the score table, and it moves the game forward:

```c
static void step_run(shell_t *s, shell_input_t in, float dt) {
  gamestate_move(&s->game, in.dir, dt);
  if (in.fire)
    gamestate_fire(&s->game);
  gamestate_update(&s->game, dt);
  if (gamestate_over(&s->game))
    shell_finish(s);
}
```

`shell_input_t` says *what the player wants*: a direction and "fire". It does not say which key was pressed. The keyboard fills it in the program, a test fills it by hand, and in `0x9F` a small robot fills it and plays the whole game.

## New words

| Word | Meaning |
| --- | --- |
| phase | what the program is doing right now |
| state machine | states and the allowed ways between them |
| transition | one such way |
| guard | the check at the start of a transition |
| shell | the part around the game: menus, start and end |
| intent | what the player wants, without saying which key |
| function pointer | a variable that holds the address of a function |

## The code

```
src/
  main.c        <- entry point
  game.c        <- keys in, pictures out
  game.h
  shell.c       <- phases, transitions, and the pieces they own
  shell.h
  gamestate (.c and .h) <- 0x99
  scene (.c and .h)     <- 0x97
  options, highscore (.c and .h) <- 0x9A, 0x9B
  boss, diff, health, hud, life, types (.c and .h) <- earlier lessons
tests/
  shell_test.c  <- every guard, options, pause, end of a run
```

These files are copied without a change from earlier lessons, where every line is explained. Only the names are listed here:

| Files | From |
| --- | --- |
| `src/gamestate.h`, `src/gamestate.c` | `0x99`: the run with its pause flag |
| `src/scene.h`, `src/scene.c` | `0x97`: drawing a run |
| `src/options.h`, `src/options.c` | `0x9A`: settings |
| `src/highscore.h`, `src/highscore.c` | `0x9B`: the score table |
| `src/health.h`, `src/health.c` | `0x8A`: health, armor, damage |
| `src/types.h`, `src/types.c` | `0x91`: grunt, imp and demon |
| `src/boss.h`, `src/boss.c` | `0x92`: the boss and its phases |
| `src/hud.h`, `src/hud.c` | `0x93`: bars and tint |
| `src/life.h`, `src/life.c` | `0x95`: lives |
| `src/diff.h`, `src/diff.c` | `0x96`: difficulty table |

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
// src/shell.h
#ifndef SHELL_H
#define SHELL_H

#include "gamestate.h"
#include "highscore.h"
#include "options.h"

/**
 * @brief Phases of the game
 */
typedef enum {
  SHELL_TITLE,     // Title screen.
  SHELL_PLAY,      // Gameplay.
  SHELL_PAUSE,     // Pause overlay.
  SHELL_GAMEOVER,  // The run has ended.
  SHELL_OPTIONS,   // Options screen.
  SHELL_HIGHSCORE, // High-score screen.
  SHELL_COUNT,     // Number of phases.
} shell_phase_t;

/**
 * @brief What the player wants this frame
 */
typedef struct {
  Vector2 dir; // Walking direction, -1 to 1 per axis.
  bool fire;   // Fire one shell.
} shell_input_t;

/**
 * @brief The whole game: one phase and every subsystem
 */
typedef struct {
  shell_phase_t phase; // Current phase.
  shell_phase_t back;  // Phase that opened options or scores.
  gamestate_t game;    // The run.
  options_t options;   // Settings.
  highscores_t scores; // Best runs since the program started.
} shell_t;

/**
 * @brief Start on the title with default settings and an empty table
 *
 * @param s shell
 * @return none
 */
void shell_init(shell_t *s);

/**
 * @brief Start a run at the chosen difficulty, from the title or after a run
 *
 * @param s shell
 * @return none
 */
void shell_start(shell_t *s);

/**
 * @brief Pause, from play only
 *
 * @param s shell
 * @return none
 */
void shell_pause(shell_t *s);

/**
 * @brief Resume, from pause only
 *
 * @param s shell
 * @return none
 */
void shell_resume(shell_t *s);

/**
 * @brief End the run and record its score, from play only
 *
 * @param s shell
 * @return none
 */
void shell_finish(shell_t *s);

/**
 * @brief Go to the title, from pause or after a run
 *
 * @param s shell
 * @return none
 */
void shell_title(shell_t *s);

/**
 * @brief Open the options, from the title or pause
 *
 * @param s shell
 * @return none
 */
void shell_options(shell_t *s);

/**
 * @brief Open the high scores, from the title or pause
 *
 * @param s shell
 * @return none
 */
void shell_highscore(shell_t *s);

/**
 * @brief Leave options or scores for the phase that opened them
 *
 * @param s shell
 * @return none
 */
void shell_back(shell_t *s);

/**
 * @brief Advance the run by one frame, in play only
 *
 * @param s shell
 * @param in what the player wants
 * @param dt seconds
 * @return none
 */
void shell_update(shell_t *s, shell_input_t in, float dt);

/**
 * @brief Current phase
 *
 * @param s shell
 * @return phase
 */
shell_phase_t shell_phase(const shell_t *s);

/**
 * @brief Name of a phase
 *
 * @param p phase
 * @return name, or "unknown"
 */
const char *shell_phase_name(shell_phase_t p);

#endif // SHELL_H
```

```c
// src/shell.c
#include "shell.h"

void shell_init(shell_t *s) {
  *s = (shell_t){0};
  options_init(&s->options);
  highscore_init(&s->scores);
  gamestate_init(&s->game, DIFF_NORMAL);
}

/**
 * @brief Whether the shell is in one of two phases
 *
 * @param s shell
 * @param a first phase
 * @param b second phase
 * @return true when in either
 */
static bool in_either(const shell_t *s, shell_phase_t a, shell_phase_t b) {
  return s->phase == a || s->phase == b;
}

void shell_start(shell_t *s) {
  if (!in_either(s, SHELL_TITLE, SHELL_GAMEOVER))
    return;
  gamestate_init(&s->game, (diff_t)options_difficulty(&s->options));
  s->phase = SHELL_PLAY;
}

void shell_pause(shell_t *s) {
  if (s->phase != SHELL_PLAY)
    return;
  gamestate_pause(&s->game);
  s->phase = SHELL_PAUSE;
}

void shell_resume(shell_t *s) {
  if (s->phase != SHELL_PAUSE)
    return;
  gamestate_resume(&s->game);
  s->phase = SHELL_PLAY;
}

void shell_finish(shell_t *s) {
  if (s->phase != SHELL_PLAY)
    return;
  if (s->game.score > 0)
    highscore_add(&s->scores, "YOU", s->game.score);
  s->phase = SHELL_GAMEOVER;
}

void shell_title(shell_t *s) {
  if (in_either(s, SHELL_PAUSE, SHELL_GAMEOVER))
    s->phase = SHELL_TITLE;
}

/**
 * @brief Open a screen and remember where it was opened
 *
 * @param s shell
 * @param p phase to open
 * @return none
 */
static void open_screen(shell_t *s, shell_phase_t p) {
  if (!in_either(s, SHELL_TITLE, SHELL_PAUSE))
    return;
  s->back = s->phase;
  s->phase = p;
}

void shell_options(shell_t *s) { open_screen(s, SHELL_OPTIONS); }

void shell_highscore(shell_t *s) { open_screen(s, SHELL_HIGHSCORE); }

void shell_back(shell_t *s) {
  if (in_either(s, SHELL_OPTIONS, SHELL_HIGHSCORE))
    s->phase = s->back;
}

/**
 * @brief Move, fire, advance and check for the end
 *
 * @param s shell
 * @param in what the player wants
 * @param dt seconds
 * @return none
 */
static void step_run(shell_t *s, shell_input_t in, float dt) {
  gamestate_move(&s->game, in.dir, dt);
  if (in.fire)
    gamestate_fire(&s->game);
  gamestate_update(&s->game, dt);
  if (gamestate_over(&s->game))
    shell_finish(s);
}

void shell_update(shell_t *s, shell_input_t in, float dt) {
  if (s->phase == SHELL_PLAY)
    step_run(s, in, dt);
}

shell_phase_t shell_phase(const shell_t *s) { return s->phase; }

const char *shell_phase_name(shell_phase_t p) {
  static const char *names[] = {"title",    "play",    "pause",
                                "gameover", "options", "highscore"};
  if ((int)p < 0 || p >= SHELL_COUNT)
    return "unknown";
  return names[p];
}
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include "scene.h"
#include "shell.h"

// The whole game.
static shell_t sh;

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
 * @brief Run a transition when its key goes down
 *
 * @param key raylib key
 * @param go transition
 * @return none
 */
static void on_key(int key, void (*go)(shell_t *)) {
  if (IsKeyPressed(key))
    go(&sh);
}

/**
 * @brief Read the keys that move between phases; the shell ignores the ones
 * that make no sense
 *
 * @param none
 * @return none
 */
static void read_transitions(void) {
  on_key(KEY_ENTER, shell_start);
  on_key(KEY_G, shell_finish);
  on_key(KEY_T, shell_title);
  on_key(KEY_O, shell_options);
  on_key(KEY_H, shell_highscore);
  on_key(KEY_B, shell_back);
}

/**
 * @brief Read P: pause while playing, resume while paused
 *
 * @param none
 * @return none
 */
static void read_pause(void) {
  if (!IsKeyPressed(KEY_P))
    return;
  if (shell_phase(&sh) == SHELL_PLAY)
    shell_pause(&sh);
  else
    shell_resume(&sh);
}

/**
 * @brief Read the option keys, on the options screen only
 *
 * @param none
 * @return none
 */
static void read_options(void) {
  if (shell_phase(&sh) != SHELL_OPTIONS)
    return;
  if (IsKeyPressed(KEY_D))
    options_next_difficulty(&sh.options);
}

/**
 * @brief Read every key and advance the game
 *
 * @param none
 * @return none
 */
static void update(void) {
  shell_input_t in = {read_dir(), IsKeyPressed(KEY_SPACE)};
  read_transitions();
  read_pause();
  read_options();
  shell_update(&sh, in, GetFrameTime());
}

/**
 * @brief Name of the chosen difficulty
 *
 * @param none
 * @return text for the menus
 */
static const char *level_name(void) {
  return diff_name((diff_t)options_difficulty(&sh.options));
}

/**
 * @brief Draw the title
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  DrawText("kENGINE", 300, 120, 48, MAROON);
  DrawText(TextFormat("difficulty: %s", level_name()), 310, 200, 20, DARKGRAY);
}

/**
 * @brief Draw the options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  DrawText("Options", 320, 80, 36, MAROON);
  DrawText(TextFormat("difficulty   %s", level_name()), 290, 170, 20, DARKGRAY);
}

/**
 * @brief Draw the high-score table
 *
 * @param none
 * @return none
 */
static void draw_scores(void) {
  DrawText("High scores", 290, 80, 36, MAROON);
  for (int i = 0; i < highscore_count(&sh.scores); ++i)
    DrawText(TextFormat("%d.  %s  %d", i + 1, highscore_name(&sh.scores, i),
                        highscore_score(&sh.scores, i)),
             310, 150 + 30 * i, 20, DARKGRAY);
}

/**
 * @brief Dim the scene and write a line across it
 *
 * @param text line
 * @return none
 */
static void draw_banner(const char *text) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(RAYWHITE, 0.6f));
  DrawText(text, (SCREEN_W - MeasureText(text, 40)) / 2, 160, 40, MAROON);
}

/**
 * @brief Draw how the run ended
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  draw_banner(sh.game.won ? "Victory" : "Defeat");
}

/**
 * @brief Draw the frozen run with the pause banner
 *
 * @param none
 * @return none
 */
static void draw_paused(void) {
  scene_draw(&sh.game);
  draw_banner("Paused");
}

/**
 * @brief Draw the finished run with its result
 *
 * @param none
 * @return none
 */
static void draw_finished(void) {
  scene_draw(&sh.game);
  draw_result();
}

/**
 * @brief Draw the running game
 *
 * @param none
 * @return none
 */
static void draw_play(void) { scene_draw(&sh.game); }

/**
 * @brief Draw the current phase from a table with one function per phase
 *
 * @param none
 * @return none
 */
static void draw_phase(void) {
  static void (*const DRAW[SHELL_COUNT])(void) = {draw_title,   draw_play,
                                                  draw_paused,  draw_finished,
                                                  draw_options, draw_scores};
  DRAW[shell_phase(&sh)]();
}

// The keys that work in each phase.
static const char *const HINTS[SHELL_COUNT] = {
    "Enter play   O options   H scores   Esc quit",
    "WASD move   Space fire   P pause   G give up",
    "P resume   O options   H scores   T title",
    "Enter play again   T title   Esc quit",
    "D difficulty   B back",
    "B back"};

/**
 * @brief Draw the keys that work in this phase
 *
 * @param none
 * @return none
 */
static void draw_hints(void) {
  DrawText(HINTS[shell_phase(&sh)], 260, 420, 16, MAROON);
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
  draw_phase();
  draw_hints();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9E: Full Loop");
  shell_init(&sh);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x9E-full-game-loop
make run
```

Open the options with `O`, choose Hard with `D`, go back with `B`, and play. Pause with `P`, look at the scores with `H`, come back with `B` and `P`: the fight goes on where it stopped. After the run its score is in the table.

## Line by line

### `shell_t`

The phase, the phase to go back to, and three finished modules. The whole program needs one variable, `sh`.

### `shell_init`

Zero everything, then let each module set its start values. `SHELL_TITLE` is the first name in the enum and therefore 0, so the zeroed shell already stands on the title.

### `in_either`

"Is the phase A or B?" Four of the transitions need this question.

### `shell_start`

Creates a run at the difficulty from the options. The cast `(diff_t)` turns the plain number into the enum of `0x96`. The guard matters: `Enter` during a pause would otherwise throw away the run.

### `shell_pause` and `shell_resume`

Change two things that belong together: the phase, which decides what is drawn, and the pause flag of the run, which guarantees that nothing moves.

### `shell_finish`

Records the score and shows the end. A score of 0 is not worth a row. Because of the guard it works once: the second call finds the phase GAMEOVER and leaves, so no run is listed twice.

### `shell_update` and `step_run`

Only PLAY moves the game. The order is move, fire, update, check for the end.

### `shell_phase_name`

Text for messages and tests. The names stand in the same order as the enum, and a number outside the enum gives "unknown".

### `on_key`

```c
static void on_key(int key, void (*go)(shell_t *)) {
  if (IsKeyPressed(key))
    go(&sh);
}
```

`go` is a function pointer: the function to call when the key goes down. `on_key(KEY_T, shell_title)` reads almost like a sentence. All transitions have the same shape, so all of them fit.

### `read_pause`

`P` has two meanings: pause while playing, resume otherwise. It chooses one of the two calls. With two `on_key` lines, the first would pause and the second would resume in the same frame.

### `read_options`

`D` changes the difficulty, but only on the options screen; during play `D` walks to the right. The new difficulty counts from the next run on. A run that is paused keeps its own.

### `draw_phase`

`DRAW` is an array with one drawing function per phase, in the order of the enum. `DRAW[shell_phase(&sh)]()` picks and calls the right one.

### `draw_banner`, `draw_paused` and `draw_finished`

Draw the run, cover it with a light, 60 percent rectangle, and write one line over it.

### `HINTS` and `draw_hints`

One line of help per phase, next to each other in one array. If you add a key, you see at once which line needs it.

## Under the hood

- **Phase or stack?** A stack (`0x94`) fits menus of any depth. A phase with a guard fits a fixed list like the one above, and it can be tested arrow by arrow.
- **How many wrong calls are there?** Six phases times eight transitions are 48 pairs. Only 13 are allowed; the guards refuse the other 35.
- **One owner.** Nothing in the shell is global. A test can create two shells and play them side by side.
- **The table lives in memory.** Close the program, and the scores are gone. Saving a run follows in `0x9F`.
- **Adding a phase.** One name in the enum, one row each in `names`, `DRAW` and `HINTS`, one transition with a guard. `SHELL_COUNT` sizes the last two arrays.

## Testing

`make test` runs `tests/shell_test.c`:

- the shell starts on the title, and starting gives a run with 0 points
- starting again during play or pause does not touch the run
- a difficulty chosen in the options reaches the enemies: the grunt has 112 hp on hard
- a paused run ignores the direction keys for a whole second, and moves after resuming
- options opened from a pause lead back to the same paused run
- during play, options, scores, title and back are refused; on the title, pause, resume and finish are
- the last life ends the run, and its score is listed exactly once
- a run without points is not listed
- every phase has a name

## Common mistakes

- **Setting `phase` from outside.** The guards are skipped, and a pause flag stays set.
- **Checking the phase in the key code.** Every new key repeats the check, and one of them is forgotten.
- **Changing the phase, but not the pause flag.** After resuming, nothing moves.
- **A fixed target for "back".** Options opened from a pause end on the title, and the run is lost.
- **Recording the score on the end screen.** It is added 60 times per second.
- **A shell that only counts screens.** It must own and move the game, or the phases mean nothing.

## Checkpoint

Before moving on, check that you can say yes to each line:

- During a pause, `Enter` does nothing.
- Options opened from a pause and closed with `B` lead back to the pause, not to the title.
- After three runs with points the table has three rows in the right order.
- Remove the guard from `shell_start`: `make test` fails. Put it back.

## Exercises

1. Ask before giving up a run.
2. Add a credits screen.
3. Write down all 13 allowed pairs.
4. Test all 48 pairs in a loop.
5. Return to the title after 30 seconds without a key.
6. Fade between phases.
7. Pause when the window loses the focus.
8. Use the volume from the options.

## Answers

1. Add `SHELL_CONFIRM`. `G` opens it from play; `Y` calls `shell_finish`, `N` goes back. `shell_finish` must then also be allowed from there.
2. Follow the list in "Adding a phase", and open it with `open_screen(s, SHELL_CREDITS)`.
3. Start 2, pause 1, resume 1, finish 1, title 2, options 2, high scores 2, back 2: together 13.
4. Put the eight functions into an array. For each phase and function: set the phase, call, compare with a table of expected phases.
5. Add up `dt` on the end screen, set it to 0 on `GetKeyPressed() != 0`, and call `shell_title` at 30.
6. When the phase changes, set a timer to 0.3 and draw a white rectangle with alpha `timer / 0.3` over everything.
7. `if (!IsWindowFocused()) shell_pause(&sh);`. The guard makes it harmless in every other phase.
8. Add the two volume keys to `read_options` and call `SetMasterVolume(options_volume(&sh.options))`.

## What you learned

- A game is a small state machine around a big one.
- Each transition checks where it starts from.
- With the guards inside, the key code needs no knowledge.
- Going back means remembering where you came from.
- Input is what the player wants, not which key was pressed.
- One struct owns everything, so tests can run the whole shell.

## Next

[Lesson 0x9F - Gameplay Milestone](chapter-0x9F-gameplay-milestone.md): saving, continuing, and a robot that plays the game to the end.
