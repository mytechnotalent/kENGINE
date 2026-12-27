# Lesson 0x9F - Gameplay Milestone

> **Before you start:** [Lesson 0x9E - Full Game Loop](chapter-0x9E-full-game-loop.md)
>
> **Goal:** the end of Part 5: a game you can start, win, lose, save, close and continue. Nothing is a stand-in any more. To prove it, a small robot plays from the title to victory on all three difficulties, and another player who never fires loses.
>
> **Files:** [`lessons/0x9F-gameplay-milestone/`](../lessons/0x9F-gameplay-milestone/)

Controls: title: `Enter` play, `C` continue, `O` options, `H` scores. Play: `WASD` move, `Space` fire, `P` pause, `G` give up. Pause: `P` resume, `K` save, `O`, `H`, `T` title. Options: `D` difficulty, `F` fullscreen, `B` back. End: `Enter` play again, `T` title. `Esc` quits everywhere.

By the end you will be able to explain what "finished" means for a milestone, how saving and loading fit into the state machine, what a save must contain for a fair restart, and how a robot player tests a whole game in a fraction of a second.

## What you need

- Lessons `0x97` through `0x9E` finished
- `clang-format` for the format check

## What was missing

`0x9E` can do everything except remember. This lesson adds the save file, the result screen and fullscreen to the shell:

| Piece | From | New here |
| --- | --- | --- |
| rules of the run | `0x97`, `0x99` | - |
| end of a run | `0x98` | score and lives on the end screen |
| options | `0x9A` | `F` for fullscreen |
| score table | `0x9B` | - |
| save file | `0x9C`, `0x9D` | save from a pause, continue from the title |
| phases | `0x9E` | two new functions |

## Saving is a transition, too

When may a run be saved? During a fight it would be unfair: save, try, load, try again. So saving is allowed only during a pause, and continuing only from the title. Both checks stand inside the shell, next to the others:

```c
bool shell_save(const shell_t *s, const char *path) {
  if (s->phase != SHELL_PAUSE)
    return false;
  save_t d = {s->game.score, 1, life_count(&s->game.life)};
  return save_write(path, &d);
}
```

The file holds score, level and lives. There is one level so far, so the level is always 1. Everything else starts fresh: `shell_continue` begins a new run at the difficulty from the options and then puts score and lives into it. The enemies stand at the start again. This is a **checkpoint save**: it remembers what you have earned, not where everybody stands. A complete picture of the world needs the chunks `WRLD` and `ENTS` and comes with the full game.

If the file is missing or damaged, `shell_continue` returns the status from `0x9D`, the phase stays TITLE, and the player reads why.

## A robot plays the game

You could play the game after every change, three times, to see if it can still be won. A computer does it faster. All it needs is a player:

```c
static shell_input_t bot(const gamestate_t *g, int frame) {
  Vector2 d = Vector2Subtract(target(g), g->player);
  float len = Vector2Length(d);
  float go = len > 190.0f ? 1.0f : (len < 170.0f ? -1.0f : 0.0f);
  return (shell_input_t){Vector2Scale(d, go), frame % 30 == 0};
}
```

The robot looks at the next target. Farther than 190 pixels: walk toward it. Closer than 170: walk away. In between: stand. Shots reach 200, so it can always hit from there. It fires every 30th frame, twice per second. A program that plays a game is called a **bot**.

The bot uses only `shell_update`, the same door as the keyboard. It cannot cheat. This is what `make test` prints:

```
Easy   Victory   6 s  score 800  lives 5  shells 18
Normal Victory  10 s  score 800  lives 3  shells 10
Hard   Victory  14 s  score 800  lives 2  shells 2
```

The seconds are game time. 14 seconds are 840 frames, and the computer runs them in a fraction of a second, because nothing is drawn and nobody waits.

Compare the shells with the table in `0x97`: 30 at the start minus 12, 20 and 28 gives 18, 10 and 2. The bot never misses, so on hard a human needs the crate.

## New words

| Word | Meaning |
| --- | --- |
| milestone | the point where a part of the work is complete and usable |
| bot | a program that plays |
| checkpoint save | a save of what was earned, not of the exact moment |
| headless | without a window |
| end-to-end test | a test from the first step to the last |
| regression | something that worked before and is broken now |

## The code

```
src/
  main.c        <- entry point
  game.c        <- keys in, pictures out
  game.h
  shell.c       <- 0x9E plus save and continue
  shell.h
  gamestate (.c and .h) <- 0x99
  scene, result (.c and .h) <- 0x97, 0x98
  options, highscore (.c and .h) <- 0x9A, 0x9B
  save, load (.c and .h) <- 0x9C, 0x9D
  boss, diff, health, hud, life, types (.c and .h) <- earlier lessons
tests/
  milestone_test.c <- the bot, a defeat, save and continue
```

These files are copied without a change from earlier lessons, where every line is explained. Only the names are listed here:

| Files | From |
| --- | --- |
| `src/gamestate.h`, `src/gamestate.c` | `0x99`: the run with its pause flag |
| `src/scene.h`, `src/scene.c` | `0x97`: drawing a run |
| `src/result.h`, `src/result.c` | `0x98`: the end of a run |
| `src/options.h`, `src/options.c` | `0x9A`: settings |
| `src/highscore.h`, `src/highscore.c` | `0x9B`: the score table |
| `src/save.h`, `src/save.c` | `0x9C`: the KENG file |
| `src/load.h`, `src/load.c` | `0x9D`: status and range checks |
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
#include "load.h"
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
 * @brief Save score, level and lives, from pause only
 *
 * @param s shell
 * @param path file path
 * @return true when the file was written
 */
bool shell_save(const shell_t *s, const char *path);

/**
 * @brief Start a run from a save, from the title only
 *
 * @param s shell
 * @param path file path
 * @return LOAD_OK when a run started
 */
load_status_t shell_continue(shell_t *s, const char *path);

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

bool shell_save(const shell_t *s, const char *path) {
  if (s->phase != SHELL_PAUSE)
    return false;
  save_t d = {s->game.score, 1, life_count(&s->game.life)};
  return save_write(path, &d);
}

/**
 * @brief Start a run and put the saved values into it
 *
 * @param s shell
 * @param d saved values
 * @return none
 */
static void start_from(shell_t *s, const save_t *d) {
  shell_start(s);
  s->game.score = d->score;
  life_init(&s->game.life, d->lives);
}

load_status_t shell_continue(shell_t *s, const char *path) {
  save_t d;
  load_defaults(&d);
  load_status_t status = load_game(&d, path);
  if (s->phase == SHELL_TITLE && status == LOAD_OK)
    start_from(s, &d);
  return status;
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
#include "result.h"
#include "scene.h"
#include "shell.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"

// The whole game.
static shell_t sh;
// Result of the last save or load.
static const char *msg = "";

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
  if (IsKeyPressed(KEY_F))
    options_toggle_fullscreen(&sh.options), ToggleFullscreen();
}

/**
 * @brief Read the save key while paused and the continue key on the title
 *
 * @param none
 * @return none
 */
static void read_files(void) {
  if (IsKeyPressed(KEY_K) && shell_phase(&sh) == SHELL_PAUSE)
    msg = shell_save(&sh, SAVE_PATH) ? "saved" : "save failed";
  if (IsKeyPressed(KEY_C) && shell_phase(&sh) == SHELL_TITLE)
    msg = load_status_name(shell_continue(&sh, SAVE_PATH));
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
  read_files();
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
  DrawText(options_fullscreen(&sh.options) ? "fullscreen   on"
                                           : "fullscreen   off",
           290, 200, 20, DARKGRAY);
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
 * @brief Draw how the run ended, from the result in 0x98
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  result_t r = result_from(&sh.game);
  draw_banner(result_title(r));
  DrawText(TextFormat("score %d   lives left %d", result_score(r), r.lives),
           290, 220, 20, DARKGRAY);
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
    "Enter play   C continue   O options   H scores   Esc quit",
    "WASD move   Space fire   P pause   G give up",
    "P resume   K save   O options   H scores   T title",
    "Enter play again   T title   Esc quit",
    "D difficulty   F fullscreen   B back",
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
  DrawText(msg, 260, 395, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9F: Milestone");
  shell_init(&sh);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

The bot lives in the test:

```c
// tests/milestone_test.c
#include "result.h"
#include "shell.h"
#include <assert.h>
#include <raymath.h>
#include <stdio.h>
#include <string.h>

// One frame at 60 per second, and the frames in five minutes.
#define DT (1.0f / 60.0f)
#define LIMIT (60 * 60 * 5)
// Path used by the save tests.
#define PATH "build/t.sav"

/**
 * @brief Where the bot wants to shoot: the first living enemy, then the boss
 *
 * @param g run
 * @return position
 */
static Vector2 target(const gamestate_t *g) {
  for (int i = 0; i < ENEMIES; ++i)
    if (!typed_dead(&g->enemies[i]))
      return g->enemies[i].pos;
  return g->boss.pos;
}

/**
 * @brief Bot: walk within 190 pixels, back off inside 170, fire twice a second
 *
 * @param g run
 * @param frame frame number
 * @return input for the shell
 */
static shell_input_t bot(const gamestate_t *g, int frame) {
  Vector2 d = Vector2Subtract(target(g), g->player);
  float len = Vector2Length(d);
  float go = len > 190.0f ? 1.0f : (len < 170.0f ? -1.0f : 0.0f);
  return (shell_input_t){Vector2Scale(d, go), frame % 30 == 0};
}

/**
 * @brief Let the bot play until the run ends
 *
 * @param s shell
 * @param level difficulty
 * @return frames played
 */
static int play_through(shell_t *s, int level) {
  int frame = 0;
  shell_init(s);
  options_set_difficulty(&s->options, level), shell_start(s);
  for (; shell_phase(s) == SHELL_PLAY && frame < LIMIT; ++frame)
    shell_update(s, bot(&s->game, frame), DT);
  return frame;
}

/**
 * @brief Print one line about a finished run
 *
 * @param s shell
 * @param frames frames played
 * @return none
 */
static void report(const shell_t *s, int frames) {
  result_t r = result_from(&s->game);
  printf("%-6s %-7s %3d s  score %d  lives %d  shells %d\n",
         diff_name(diff_level(&s->game.diff)), result_title(r), frames / 60,
         r.score, r.lives, s->game.ammo);
}

/**
 * @brief The bot wins and its score reaches the table
 *
 * @param level difficulty
 * @return none
 */
static void check_victory(int level) {
  shell_t s;
  int frames = play_through(&s, level);
  report(&s, frames);
  assert(shell_phase(&s) == SHELL_GAMEOVER);
  assert(result_won(result_from(&s.game)));
  assert(highscore_score(&s.scores, 0) == 800);
}

/**
 * @brief A player who walks into the imp and never fires loses
 *
 * @param none
 * @return none
 */
static void test_defeat(void) {
  shell_t s;
  shell_init(&s), shell_start(&s);
  for (int i = 0; i < LIMIT && shell_phase(&s) == SHELL_PLAY; ++i)
    shell_update(&s, (shell_input_t){{1, 0.2f}, false}, DT);
  assert(shell_phase(&s) == SHELL_GAMEOVER);
  assert(strcmp(result_title(result_from(&s.game)), "Defeat") == 0);
}

/**
 * @brief Pause and save a run with some points and one life
 *
 * @param s shell
 * @return none
 */
static void save_run(shell_t *s) {
  shell_init(s), shell_start(s);
  assert(!shell_save(s, PATH));
  s->game.score = 300, s->game.life.lives = 1;
  shell_pause(s);
  assert(shell_save(s, PATH));
}

/**
 * @brief Continue brings back score and lives in a new session
 *
 * @param none
 * @return none
 */
static void test_continue(void) {
  shell_t s;
  save_run(&s);
  shell_init(&s);
  assert(shell_continue(&s, PATH) == LOAD_OK);
  assert(shell_phase(&s) == SHELL_PLAY && s.game.score == 300);
  assert(life_count(&s.game.life) == 1);
}

/**
 * @brief Without a save, continue stays on the title
 *
 * @param none
 * @return none
 */
static void test_continue_missing(void) {
  shell_t s;
  shell_init(&s);
  assert(shell_continue(&s, "build/nothing.sav") == LOAD_MISSING);
  assert(shell_phase(&s) == SHELL_TITLE);
}

int main(void) {
  check_victory(DIFF_EASY);
  check_victory(DIFF_NORMAL);
  check_victory(DIFF_HARD);
  test_defeat(), test_continue(), test_continue_missing();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x9F-gameplay-milestone
make run
```

Play, kill the demon, pause with `P` and save with `K`. Close the window, start again and press `C`: your 100 points and your lives are back. The file is `kengine.sav` in the lesson folder.

## Line by line

Only what is new since `0x9E` is explained here.

### `shell_save`

Collects three values and hands them to `save_write`. It takes a `const shell_t *`: saving does not change the game. The answer is false both in the wrong phase and on a full disk.

### `start_from`

Starts a normal run and then replaces the score and the lives. `shell_start` is reused, so everything it sets up is right without a second copy of the code.

### `shell_continue`

`load_defaults` fills `d` first, so it never holds random values. Then `load_game` reads and checks. Only from the title and only with `LOAD_OK` does a run begin. The status is returned in every case.

### `read_files`

`K` saves during a pause, `C` continues on the title. The phase is asked here once more, for the message only: pressing `C` in a fight should not print anything.

### `read_options`

`F` switches the setting and the window together.

### `draw_result`

Takes the snapshot of `0x98` and shows title, score and lives.

### The test: `target`

The first living enemy, and the boss when none is left.

### The test: `play_through`

Sets the difficulty, starts, and calls the bot and `shell_update` until the phase is no longer PLAY. `LIMIT` is five minutes of game time. If a change ever makes the game impossible to finish, the loop still ends and the test fails instead of running forever.

### The test: `report` and `check_victory`

One printed line per run, then the assertions: game over, won, and 800 points at the top of the score table.

### The test: `test_defeat`

Walks to the right without firing. The enemies take all three lives, and the title is "Defeat".

### The test: `save_run`, `test_continue` and `test_continue_missing`

Saving during play is refused. After a pause it works. Then `shell_init` plays the role of a restarted program, and `shell_continue` brings back 300 points and one life. Without a file the shell stays on the title.

## Under the hood

- **Same input, same game.** No random numbers and a fixed `dt` of 1/60: the bot's run is identical every time. If one of the three printed lines changes, a rule has changed.
- **What the bot does not see.** Colors, text and sound. Somebody still has to look at the game.
- **A loophole.** Save with 700 points, continue, and earn the first 300 again. A checkpoint save that keeps the score but revives the enemies allows this. The full game saves the dead enemies as well.
- **How much is new?** Two functions in the shell, two keys and a message. Everything else was built and tested in the lessons before. That is what modules are for.
- **The size of a session.** `shell_t` holds the run, the options and the table in one block of a few hundred bytes. There is no `malloc` in the whole game.

## Testing

`make test` runs `tests/milestone_test.c`:

- the bot wins on easy, normal and hard, and 800 points reach the table
- a player who never fires loses all lives and sees "Defeat"
- saving is refused during play and works during a pause
- a new session continues with the saved score and lives
- without a save, continuing reports `LOAD_MISSING` and stays on the title

The modules have their own tests in their own lessons. This one checks that they work together.

## Common mistakes

- **Calling it a milestone when parts are stand-ins.** Play from start to end, or let a bot do it.
- **A test loop without a limit.** An endless game means a test that never ends.
- **A bot that changes the state directly.** It proves nothing about the game a player gets.
- **Saving in the middle of a fight.** Decide when it is allowed, and check it in one place.
- **A second "new run" for continuing.** The two versions drift apart; start normally and change what was saved.
- **Two places for the difficulty.** The options hold it, the run gets a copy at the start, and nobody else has one.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make test` prints exactly the three lines shown above.
- `C` without a save shows "no save file" and stays on the title.
- After saving, closing and continuing, score and lives are the same as before.
- Set `LOAD_LIVES_MAX`, `HIT` or `REACH` to another value and watch which test notices. Put it back.

## Exercises

1. Let the bot collect the crate first.
2. Make the bot fire only half as often.
3. Save which enemies are dead.
4. Save the difficulty.
5. Print the whole run of the bot.
6. Find the weakest player who still wins.
7. Test two sessions side by side.
8. Keep the scores between sessions.

## Answers

1. While `item_taken[2]` is false, use the position of the crate as the target and go to a distance of 0. On hard it then ends with `30 + 8 - 28 = 10` shells.
2. Use `frame % 60 == 0`. The number of shells stays the same, since a shot in reach always hits and one out of reach is refused. Only the time grows, and with it the damage the bot takes.
3. Add a chunk `ENTS` with one byte per enemy, and set `hp` to 0 for the dead ones after `shell_start`. This closes the loophole.
4. Another value in the file, set with `options_set_difficulty` before `shell_start` in `start_from`.
5. Print the position every 60 frames. You can follow its path on paper with the map in `0x97`.
6. Run the bot with a shot every 60, 120 and 240 frames and print the lives. That is how balance is measured.
7. Create `shell_t a, b;`, let only `a` play, and check that `b` is still on the title.
8. Write the table as a chunk `HIGH`, as in exercise 5 of `0x9C`, when a run ends, and read it in `game_run`.

## What you learned

- A milestone is something you can use from start to end.
- Saving and continuing are transitions with guards like all others.
- A save needs a decision: what is kept, and when is it allowed?
- A bot that uses the same input as a player tests the whole game.
- Fixed steps make a run repeatable.
- Good modules make the last step small.

## Next

[Lesson 0xA0 - Palette](chapter-0xA0-palette.md): Part 6 begins. The circles and squares get real pictures, and all pictures share 64 colors.
