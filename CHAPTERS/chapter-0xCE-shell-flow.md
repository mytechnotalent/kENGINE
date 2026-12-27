# Lesson 0xCE - Shell Flow

> **Before you start:** [Lesson 0xCD - End Screen](chapter-0xCD-end-screen.md)
>
> **Goal:** all menus come from one table. Title, difficulty, load, save, options, keys, pause and defeat are rows of data, and one short function walks through them. By the end you will be able to describe a flow of screens as a table, and test it without opening a window.
>
> **Files:** [`lessons/0xCE-shell-flow/`](../lessons/0xCE-shell-flow/)

Controls: `Up` and `Down` move, `Enter` chooses, `Escape` goes back, `Left` and `Right` change options. In a level `Escape` opens the pause menu.

## What you need

- Lesson `0xCD` finished: every screen exists, written by hand
- Lesson `0x16`: scenes
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| shell | everything around the game itself: menus, story, results |
| flow | which screen leads to which |
| state machine | a thing that is in one state at a time and changes by fixed rules |
| command | a small message that says what should be done |
| parent | the screen that Escape leads to |
| data-driven | the behavior stands in a table, not in the code |

## What was wrong

Nothing was broken. But count what `0xCD` needs for its menus: a function to update each screen, one to draw it, one to act on the picked row, and two function tables. `game.c` had 41 functions. A pause menu and a choice of difficulty would add at least four more, and all of them would look alike.

When functions look alike, the difference between them is data. So we write down the difference and keep one function. `game.c` now has 27 functions, and the new `shell.c` has 7, although there are more menus than before.

## A row knows three things

| Part | Question | Example |
| --- | --- | --- |
| text | What does the player read? | "Hard" |
| to | Which screen comes next? | `SCR_INTRO` |
| command | What must the game do? | `CMD_NEW` |

Here are two menus of the table:

```c
[SCR_SKILL] = {{"Easy", SCR_INTRO, CMD_NEW},
               {"Normal", SCR_INTRO, CMD_NEW},
               {"Hard", SCR_INTRO, CMD_NEW}},
[SCR_DEAD] = {{"Try again", SCR_PLAY, CMD_RETRY},
              {"Load game", SCR_LOAD, CMD_NONE},
              {"Leave game", SCR_TITLE, CMD_NONE}},
```

"Hard" is row 2 of its menu. The command `CMD_NEW` arrives together with the row number, and 2 is the number of the hard difficulty. No text is compared anywhere.

Some rows lead to their own screen, such as "Slot 1". Then the screen stays and only the command counts.

## The shell asks, the game acts

The shell does not know files, sounds or levels. It returns a command, and `game.c` carries it out:

```text
keys --> shell_input --> command and row --> game.c
              |
        screen and pick change
```

This separation is the reason why the whole flow can be tested. The test presses keys and looks at commands. It needs no window, no sound and no level.

## The way back

`Escape` needs no entry in the table. Three rules are enough:

| Current screen | Escape leads to |
| --- | --- |
| keys | options |
| pause | the game |
| any other menu | pause if a game is running, otherwise the title |

The third rule needs a memory: `playing`. Options can be opened from the title and from a pause, and `Escape` must lead back to the right one. The value becomes true when the game starts, and false at the title and after a defeat. Other screens do not touch it. So it survives the way pause, options, keys, options, pause.

## The code

```text
src/
  shell.h, shell.c   <- new: the table and the way through it
  game.c             <- changed: one menu function instead of many
tests/
  shell_test.c       <- new
```

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

```c
// src/shell.h
#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>

// Most rows in one menu.
#define ROWS_MAX 10

/**
 * @brief Screens
 */
typedef enum {
  SCR_TITLE,   // First menu.
  SCR_SKILL,   // Choice of difficulty.
  SCR_LOAD,    // Slots to load.
  SCR_SAVE,    // Slots to save.
  SCR_OPTIONS, // Options.
  SCR_KEYS,    // Keys.
  SCR_PAUSE,   // Menu over a stopped game.
  SCR_DEAD,    // The player lost.
  SCR_INTRO,   // Story.
  SCR_PLAY,    // The game.
  SCR_TALLY,   // Results of a level.
  SCR_ENDING,  // Results of the run.
  SCR_COUNT,   // Number of screens.
} screen_t;

/**
 * @brief Work the game must do after an input
 */
typedef enum {
  CMD_NONE,   // Nothing.
  CMD_NEW,    // Start a run, the row is the difficulty.
  CMD_LOAD,   // Load the slot of the row.
  CMD_SAVE,   // Save to the slot of the row.
  CMD_RETRY,  // Start the level again.
  CMD_CHANGE, // Change the option of the row by step.
  CMD_BIND,   // Wait for a new key for the row.
  CMD_QUIT,   // Close the program.
} command_t;

/**
 * @brief Menu keys pressed on one frame
 */
typedef struct {
  int move;   // 1 down, -1 up.
  int step;   // 1 right, -1 left.
  bool enter; // Confirm.
  bool back;  // Go back.
} press_t;

/**
 * @brief One row of a menu
 */
typedef struct {
  const char *text;  // Text, NULL ends the menu.
  screen_t to;       // Screen after Enter.
  command_t command; // Work after Enter.
} row_t;

/**
 * @brief Current screen and row
 */
typedef struct {
  screen_t screen; // Current screen.
  int pick;        // Current row.
  bool playing;    // A game is running behind the menus.
} shell_t;

/**
 * @brief Go to a screen and pick its first row
 *
 * @param s shell
 * @param to screen
 * @return none
 */
void shell_go(shell_t *s, screen_t to);

/**
 * @brief Handle one frame of input on a menu screen
 *
 * @param s shell
 * @param p keys
 * @param row receives the row the command belongs to
 * @return command for the game
 */
command_t shell_input(shell_t *s, press_t p, int *row);

/**
 * @brief Rows of a screen
 *
 * @param s screen
 * @param count receives the number of rows, 0 for screens without a menu
 * @return first row
 */
const row_t *shell_rows(screen_t s, int *count);

/**
 * @brief Title of a screen
 *
 * @param s screen
 * @return text, empty for screens without a menu
 */
const char *shell_title(screen_t s);

#endif // SHELL_H
```

```c
// src/shell.c
#include "shell.h"
#include "menu.h"
#include <stddef.h>

// Rows of every menu screen.
static const row_t ROWS[SCR_COUNT][ROWS_MAX + 1] = {
    [SCR_TITLE] = {{"New game", SCR_SKILL, CMD_NONE},
                   {"Load game", SCR_LOAD, CMD_NONE},
                   {"Options", SCR_OPTIONS, CMD_NONE},
                   {"Quit", SCR_TITLE, CMD_QUIT}},
    [SCR_SKILL] = {{"Easy", SCR_INTRO, CMD_NEW},
                   {"Normal", SCR_INTRO, CMD_NEW},
                   {"Hard", SCR_INTRO, CMD_NEW}},
    [SCR_LOAD] = {{"Slot 1", SCR_LOAD, CMD_LOAD},
                  {"Slot 2", SCR_LOAD, CMD_LOAD},
                  {"Slot 3", SCR_LOAD, CMD_LOAD}},
    [SCR_SAVE] = {{"Slot 1", SCR_SAVE, CMD_SAVE},
                  {"Slot 2", SCR_SAVE, CMD_SAVE},
                  {"Slot 3", SCR_SAVE, CMD_SAVE}},
    [SCR_OPTIONS] = {{"Volume", SCR_OPTIONS, CMD_NONE},
                     {"Mouse speed", SCR_OPTIONS, CMD_NONE},
                     {"View angle", SCR_OPTIONS, CMD_NONE},
                     {"Fullscreen", SCR_OPTIONS, CMD_NONE},
                     {"Keys", SCR_KEYS, CMD_NONE}},
    [SCR_KEYS] = {{"Forward", SCR_KEYS, CMD_BIND},
                  {"Backward", SCR_KEYS, CMD_BIND},
                  {"Step left", SCR_KEYS, CMD_BIND},
                  {"Step right", SCR_KEYS, CMD_BIND},
                  {"Turn left", SCR_KEYS, CMD_BIND},
                  {"Turn right", SCR_KEYS, CMD_BIND},
                  {"Fire", SCR_KEYS, CMD_BIND},
                  {"Use", SCR_KEYS, CMD_BIND}},
    [SCR_PAUSE] = {{"Resume", SCR_PLAY, CMD_NONE},
                   {"Save game", SCR_SAVE, CMD_NONE},
                   {"Load game", SCR_LOAD, CMD_NONE},
                   {"Options", SCR_OPTIONS, CMD_NONE},
                   {"Leave game", SCR_TITLE, CMD_NONE}},
    [SCR_DEAD] = {{"Try again", SCR_PLAY, CMD_RETRY},
                  {"Load game", SCR_LOAD, CMD_NONE},
                  {"Leave game", SCR_TITLE, CMD_NONE}},
};
// Titles of the menu screens.
static const char *const TITLES[SCR_COUNT] = {
    [SCR_TITLE] = "kENGINE",   [SCR_SKILL] = "How brave?",
    [SCR_LOAD] = "Load game",  [SCR_SAVE] = "Save game",
    [SCR_OPTIONS] = "Options", [SCR_KEYS] = "Keys",
    [SCR_PAUSE] = "Paused",    [SCR_DEAD] = "You died"};

const row_t *shell_rows(screen_t s, int *count) {
  *count = 0;
  while (ROWS[s][*count].text != NULL)
    ++*count;
  return ROWS[s];
}

const char *shell_title(screen_t s) {
  return TITLES[s] == NULL ? "" : TITLES[s];
}

void shell_go(shell_t *s, screen_t to) {
  s->screen = to, s->pick = 0;
  if (to == SCR_PLAY || to == SCR_TITLE || to == SCR_DEAD)
    s->playing = to == SCR_PLAY;
}

/**
 * @brief Screen that Escape leads to
 *
 * @param s shell
 * @return screen
 */
static screen_t parent(const shell_t *s) {
  if (s->screen == SCR_KEYS)
    return SCR_OPTIONS;
  if (s->screen == SCR_PAUSE)
    return SCR_PLAY;
  return s->playing ? SCR_PAUSE : SCR_TITLE;
}

/**
 * @brief Follow the picked row
 *
 * @param s shell
 * @param r row
 * @return command of the row
 */
static command_t follow(shell_t *s, const row_t *r) {
  if (r->to != s->screen)
    shell_go(s, r->to);
  return r->command;
}

/**
 * @brief Whether the left and right keys change an option
 *
 * @param s shell
 * @param p keys
 * @return CMD_CHANGE or CMD_NONE
 */
static command_t change(const shell_t *s, press_t p) {
  return s->screen == SCR_OPTIONS && p.step != 0 ? CMD_CHANGE : CMD_NONE;
}

command_t shell_input(shell_t *s, press_t p, int *row) {
  int count;
  const row_t *rows = shell_rows(s->screen, &count);
  *row = s->pick = menu_move(s->pick, count, p.move);
  if (p.back)
    shell_go(s, parent(s));
  return p.enter && !p.back ? follow(s, &rows[s->pick]) : change(s, p);
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "binds.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "savegame.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Menus.
static shell_t shell;
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// Story.
static intro_t intro;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// True while the keys screen waits for a key.
static bool waiting;
// False after the player chose to quit.
static bool running;
// Line below the menus.
static const char *note = "";

/**
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
  if (IsWindowFullscreen() != (settings.value[OPT_FULLSCREEN] == 1))
    ToggleFullscreen();
  settings_save(&settings, SETTINGS_FILE);
}

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), note = "";
  shell_go(&shell, SCR_PLAY);
}

/**
 * @brief Load the current level of the run and play it
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  running = flow_enter(&flow, &sim);
  resume();
}

/**
 * @brief Load or save the slot of a row
 *
 * @param command CMD_LOAD or CMD_SAVE
 * @param row slot number
 * @return none
 */
static void use_slot(command_t command, int row) {
  if (command == CMD_SAVE)
    note = save_write(save_path(row), &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(save_path(row), &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Do what a menu row asks for when it concerns the level in play
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  if (command == CMD_RETRY)
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, row);
}

/**
 * @brief Do what a menu row asks for when it concerns the program
 *
 * @param command command
 * @param row row it belongs to
 * @param step direction of a change
 * @return none
 */
static void execute(command_t command, int row, int step) {
  if (command == CMD_NEW)
    flow_new(&flow, row), intro = (intro_t){0};
  if (command == CMD_CHANGE && row < OPT_COUNT)
    settings_change(&settings, (option_t)row, step), apply_settings();
  waiting = command == CMD_BIND, running = running && command != CMD_QUIT;
}

/**
 * @brief Read the menu keys
 *
 * @param none
 * @return keys pressed on this frame
 */
static press_t read_press(void) {
  return (press_t){IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP),
                   IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT),
                   IsKeyPressed(KEY_ENTER), IsKeyPressed(KEY_ESCAPE)};
}

/**
 * @brief Give the picked action the next key that goes down
 *
 * @param none
 * @return none
 */
static void update_binding(void) {
  int key = GetKeyPressed();
  if (key == 0)
    return;
  if (key != KEY_ESCAPE)
    binds_set(&binds, (action_t)shell.pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update a menu screen
 *
 * @param none
 * @return none
 */
static void update_menu(void) {
  int row;
  press_t p = read_press();
  command_t command = shell_input(&shell, p, &row);
  if (p.move != 0 || p.step != 0 || p.enter || p.back)
    audio_click(), note = "";
  execute(command, row, p.step), execute_level(command, row);
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = binds_read(&binds, settings.value[OPT_SENSITIVITY], GetFrameTime());
  c.turn += pending.turn, c.tilt += pending.tilt;
  c.use = c.use || pending.use;
  c.weapon = c.weapon != 0 ? c.weapon : pending.weapon;
  pending = c;
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending);
  audio_events(sim.events, sim.player.weapon);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Leave the level when it is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_DEAD)
    shell_go(&shell, SCR_DEAD);
  if (sim.status == SIM_DONE)
    shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
}

/**
 * @brief Update the running game
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  if (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())
    shell_go(&shell, SCR_PAUSE);
  check_end();
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  bool next = IsKeyPressed(KEY_ENTER);
  if (shell.screen == SCR_INTRO)
    next = intro_tick(&intro, next, GetFrameTime());
  if (next)
    shell.screen == SCR_ENDING ? shell_go(&shell, SCR_TITLE) : enter_level();
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (shell.screen < SCR_INTRO)
    waiting ? update_binding() : update_menu();
  else
    shell.screen == SCR_PLAY ? update_play() : update_pages();
}

/**
 * @brief Text on the right side of a menu row
 *
 * @param row row number
 * @return value, empty for rows without one
 */
static const char *row_value(int row) {
  if (shell.screen == SCR_OPTIONS && row < OPT_COUNT)
    return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
  if (shell.screen == SCR_KEYS)
    return waiting && row == shell.pick ? "press a key"
                                        : binds_key(binds.key[row]);
  return "";
}

/**
 * @brief Draw a menu
 *
 * @param none
 * @return none
 */
static void draw_menu(void) {
  int count;
  const row_t *rows = shell_rows(shell.screen, &count);
  menu_title(shell_title(shell.screen));
  for (int i = 0; i < count; ++i)
    menu_row(i, rows[i].text, row_value(i), i == shell.pick);
  menu_note(0.92f, note);
}

/**
 * @brief Draw the results of a level
 *
 * @param none
 * @return none
 */
static void draw_tally(void) {
  ending_draw(CAMPAIGN[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", CAMPAIGN[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  ending_draw("The keep is dark again", &flow.total, flow.ticks);
  menu_note(0.8f, TextFormat("Rank: %s", ending_rank(&flow.total)));
}

/**
 * @brief Draw the level behind the menus while a run is going on
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = shell.screen == SCR_PLAY ? ticker_alpha(&ticker) : 1.0f;
  if (sim.tick > 0 && (shell.playing || shell.screen == SCR_DEAD))
    view_draw(&sim, view_camera(&sim, last_eye, alpha, angle));
}

/**
 * @brief Draw the menu, story or results of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (shell.screen < SCR_INTRO)
    draw_menu();
  if (shell.screen == SCR_INTRO)
    intro_draw(&intro);
  if (shell.screen > SCR_PLAY)
    shell.screen == SCR_ENDING ? draw_ending() : draw_tally();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_game();
  draw_screen();
  EndDrawing();
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = shell.screen == SCR_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Read the options and keys, or use the start values
 *
 * @param none
 * @return none
 */
static void load_options(void) {
  settings_reset(&settings), settings_load(&settings, SETTINGS_FILE);
  binds_reset(&binds), binds_load(&binds, KEYS_FILE);
  apply_settings();
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, "kENGINE"), SetExitKey(KEY_NULL);
  bool ok = audio_load();
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  return load_options(), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload(), audio_unload();
  CloseWindow();
}

int game_run(void) {
  bool ok = running = start();
  shell_go(&shell, SCR_TITLE);
  while (running && !WindowShouldClose())
    update(), update_cursor(), draw();
  stop();
  return ok ? 0 : 1;
}
```

## Build and run

```sh
make        # builds kengine
make run    # starts it
make test   # runs the tests, no window
```

New in the game: a choice of difficulty before the story, a real pause menu, and three choices after a defeat.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### shell.c

- `ROWS` is the table: one line of up to 10 rows per screen, plus one place that stays empty. Everything that is not named is zero, so the text after the last row is `NULL`. That marks the end. Screens without a menu have no rows at all.
- `TITLES` holds the large texts.
- `shell_rows` counts until it meets `NULL` and returns the first row.
- `shell_title` returns an empty text for screens without a title.
- `shell_go` changes the screen, puts the pick on row 0 and updates `playing` for the three screens that matter.
- `parent` is the table of ways back.
- `follow` goes to the screen of the row, if it is another one, and returns the command. "Slot 1" keeps its screen, so the pick stays where it is.
- `change` returns `CMD_CHANGE` for left and right, on the options screen only.
- `shell_input` is one frame of a menu. It moves the pick, stores the row number for the caller, follows `Escape` or `Enter`, and returns the command. `Escape` wins when both go down together.

### game.c, what is new

- `read_press` collects the four menu inputs of a frame in one `press_t`.
- `update_menu` replaces the update functions of all menus. It reads the keys, asks the shell, clicks if something was pressed, and carries out the command.
- `execute` handles commands that concern the program: new run, option, key, quit. `waiting` becomes true only by `CMD_BIND`.
- `execute_level` handles those that concern the level: try again, load, save. `use_slot` does the loading and saving with a note, as in `0xCC`.
- `row_value` gives the text of the second column: a number for options, a key name for keys, nothing for the others.
- `draw_menu` replaces the drawing functions of all menus.

### game.c, what changed

- `resume` and `check_end` change the screen with `shell_go`.
- `update_play` opens the pause and no longer the title.
- `update` and `draw_screen` compare the screen number. The `enum` is ordered: menus first, then story, game and results. So `shell.screen < SCR_INTRO` means "a menu".
- `draw_game` also asks for `sim.tick > 0`, so nothing is drawn before the first step.
- The list of screens, the title rows, `open_screen`, `pressed`, `move_pick` and both function tables are gone.

The rest, from `collect_input` to `stop`, is unchanged.

## Under the hood

A state machine has states, inputs and rules. Here the states are 12 screens, the inputs are the menu keys and events such as "level won", and the rules are the table and `parent`. Machines like this are everywhere: a traffic light, a washing machine, a network connection. What makes them pleasant is that you can list everything they can do.

Where is the table in memory? Each row has a text address of 8 bytes and two numbers of 4 bytes, 16 bytes together. 12 screens x 11 places x 16 bytes are 2,112 bytes. Many places are empty. A list of different lengths would save perhaps 1,500 bytes and need more code. That is a bad trade.

The table is `const`: nobody can change it while the program runs. All that changes is `shell_t` with its screen, pick and flag.

## Testing

`make test` prints:

```text
shell: 8 menus from one table, every one reachable: ok
```

- **The tables agree.** The options screen has one row per option plus "Keys", the keys screen one row per action, load and save one per slot. If somebody adds an option and forgets the row, this test fails.
- **Everything is reachable.** Starting at the title, the test marks every screen that marked rows lead to. Three rounds find everything up to the keys. "Save game" must not be found from the title, because there is nothing to save. From the pause it is found.
- **The ways.** New game on hard, quit, back from the keys, options opened from both sides, leaving, losing, trying again.

We removed the rule "keys lead back to the options". The test stopped with:

```text
Assertion failed: (back(&s) == SCR_OPTIONS && back(&s) == SCR_TITLE), function test_back
```

The real program ran in a hidden window through all menus, with a save, a defeat that we forced, and a load, to the ending and out through "Quit".

## Common mistakes

- **Rows and numbers that do not match.** The row number is the option, the action, the slot or the difficulty. Change the order in one place and it is wrong in the other.
- **Letting the shell load files.** Then it cannot be tested alone.
- **Too small a table.** `ROWS_MAX` is 10. With 11 rows there would be no empty place left to mark the end, and the count would run on into the next menu.
- **Forgetting the flag.** Without `playing`, options opened in a pause would lead back to the title, and the level would be lost.

## Checkpoint

You are done when

- all eight menus work,
- `Escape` in the options leads back to where you came from,
- "Try again" starts the level with what you carried into it,
- `make test` prints the line above.

## Exercises

1. Add a row "Try again" to the pause menu. How many lines of code change?
2. After a defeat, open "Load game" and press `Escape`. Where do you land? Is that what you expect? Repair it.
3. How many bytes would the table need with 20 screens?
4. Draw the flow on paper: one circle per screen, one arrow per row.

## Answers

1. One line in the table: `{"Try again", SCR_PLAY, CMD_RETRY}`. But look at the test: it counts on the place of the rows in the pause menu, so its row numbers must change, too.
2. You land on the title, not on "You died", because after a defeat `playing` is false and `parent` knows only two answers. To repair it, let `shell_t` remember a third fact, for example `bool dead`, set in `shell_go`, and let `parent` return `SCR_DEAD` when it is true.
3. 20 x 11 x 16 = 3,520 bytes.
4. Compare your drawing with the table. The arrows to pause, defeat and results come from `game.c`, not from rows.

## What you learned

- When functions look alike, put their difference into a table.
- Commands separate the decision from the work.
- One flag remembers whether a game is running behind the menus.
- A table can be tested completely, because you can list it.

## Next

All parts are there. The next lesson plays them from the first screen to the last: [0xCF - Shell Milestone](chapter-0xCF-shell-milestone.md).
