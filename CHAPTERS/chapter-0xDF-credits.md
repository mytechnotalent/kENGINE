# Lesson 0xDF - Credits

> **Before you start:** [Lesson 0xDE - Version Number](chapter-0xDE-version-number.md)
>
> **Goal:** after the ending, names move slowly up the screen. That is an old custom, and it answers an honest question: who made this, and with what? We build that screen, connect it to the ending and to the title menu, and let a test watch over what it says. By the end you will be able to scroll text with one number and add a new screen to the game without breaking the old ones.
>
> **Files:** [`lessons/0xDF-credits/`](../lessons/0xDF-credits/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. In the credits, hold `Down` to go faster, and leave with `Enter` or `Escape`.

## What you need

- Lessons `0xC0` to `0xDE` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| credits | the list of the people and tools behind a work |
| scroll | move text across the screen |
| screen height | the height of the window, used here as a unit: 1.0 is the whole window |
| frame time | the seconds since the last picture |
| heading | a line that names the lines below it |
| overlay | a see-through color drawn over a picture |

## Only what is true

Credits are a small promise. Whoever stands there did the work, and whatever stands there was used. So before writing a line we ask how we know it:

| Line | How we know |
| --- | --- |
| Kevin Thomas | the author named at the top of every source file |
| C, clang and make | the `Makefile` |
| raylib | every `#include "raylib.h"` |
| drawn by scripts in Aseprite | drawing scripts like `tiles.lua` from `0xA7` |
| carved by a script in Python | `levels.py` from `0xC0` |
| stored in the file format of Tiled | the maps, which Tiled can open |
| made from waves and noise with SoX | `assets/sfx/build.sh` |
| MIT License | the license at the top of every source file |

The table also shows what does **not** belong there. The pictures were not painted by hand and the sounds were not recorded, so we do not say that. If you give your own version a new picture by a friend, add the friend. If you use somebody's work, read its license first. Many licenses ask for exactly this line.

## One number moves everything

There are 24 lines, but we do not move 24 things. We remember one number: how far the text has moved, measured in screen heights. The place of each line follows from it:

```text
height of line i = 1 + i * 0.055 - scroll
```

0 is the top of the window and 1 is the bottom. At the start `scroll` is 0, so line 0 stands at 1.0, just out of sight below the window. Here are three lines at three moments:

| Line | scroll 0 | scroll 0.5 | scroll 1.2 |
| --- | --- | --- | --- |
| 0, the title | 1.00 | 0.50 | -0.20, gone |
| 3, Kevin Thomas | 1.165, not yet here | 0.665 | -0.035, leaving |
| 23, the last one | 2.265 | 1.765 | 1.065 |

Because the unit is the window and not a pixel, the text looks the same in a small window and on a full screen.

## How long is it?

The text moves 0.08 screen heights per second. The last line starts at 2.265 and must rise above -0.055. That is a way of 2.32, and 2.32 / 0.08 = 29 seconds. With `Down` held it is four times as fast, a little more than 7 seconds.

Half a minute is fine once. Nobody should have to sit through it, so `Enter` and `Escape` leave at any time.

## A new screen in the shell

In `0xCE` all screens became one list and all menus one table. Now that pays off. The new way through the game looks like this:

```text
title menu --"Credits"--+
                        v
last level -> ending -> credits -> title menu
```

It needs one new name in the list, one row in the table, and one small function that says which screen comes after a page. The menu code itself does not change at all.

The new name `SCR_CREDITS` comes **last** in the list, and that matters. `game.c` asks questions such as "is this screen before the intro?" to know whether it is a menu. A page in the wrong place of the list would be treated as a menu without rows.

## The code

```text
src/
  credits.h, credits.c   <- new: the text and its movement
  shell.h, shell.c       <- changed: one screen, one menu row, shell_next
  game.c                 <- changed: updates and draws the credits
changes.txt              <- changed: one line more
tests/
  credits_test.c         <- new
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
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, version in `0xDE` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE` |

```c
// src/credits.h
#ifndef CREDITS_H
#define CREDITS_H

#include <stdbool.h>

/**
 * @brief Text that moves up the screen
 */
typedef struct {
  float scroll; // Way that the text has moved, in screen heights.
} credits_t;

/**
 * @brief Number of lines
 *
 * @param none
 * @return count
 */
int credits_count(void);

/**
 * @brief One line
 *
 * @param i line, 0 to credits_count() - 1
 * @return text, empty for a gap, headings begin with '*'
 */
const char *credits_line(int i);

/**
 * @brief Height of a line on the screen
 *
 * @param c credits
 * @param i line
 * @return 0 at the top, 1 at the bottom, outside of that not visible
 */
float credits_height(const credits_t *c, int i);

/**
 * @brief Move the text
 *
 * @param c credits, all zero at the start
 * @param fast true moves four times as fast
 * @param dt seconds since the last frame
 * @return true when the last line has left the screen
 */
bool credits_tick(credits_t *c, bool fast, float dt);

/**
 * @brief Draw the visible lines over a dark screen
 *
 * @param c credits
 * @return none
 */
void credits_draw(const credits_t *c);

#endif // CREDITS_H
```

```c
// src/credits.c
#include "credits.h"
#include "menu.h"
#include "raylib.h"
#include "version.h"

// Screen heights per second.
#define SPEED 0.08f
// How much faster the text moves while a key is held.
#define FAST 4.0f
// Distance between two lines in screen heights.
#define LINE 0.055f

// The text. A line that begins with '*' is a heading.
static const char *const TEXT[] = {
    "*" VERSION_TITLE,
    "",
    "*Author",
    "Kevin Thomas",
    "",
    "*Built with",
    "C, clang and make",
    "raylib for window, pictures, sound and input",
    "",
    "*Pictures",
    "drawn by scripts in Aseprite",
    "",
    "*Maps",
    "carved by a script in Python",
    "stored in the file format of Tiled",
    "",
    "*Sounds",
    "made from waves and noise with SoX",
    "",
    "*License",
    "MIT License",
    "",
    "",
    "Thank you for playing."};

int credits_count(void) { return (int)(sizeof(TEXT) / sizeof(TEXT[0])); }

const char *credits_line(int i) { return TEXT[i]; }

float credits_height(const credits_t *c, int i) {
  return 1.0f + (float)i * LINE - c->scroll;
}

bool credits_tick(credits_t *c, bool fast, float dt) {
  c->scroll += (fast ? SPEED * FAST : SPEED) * dt;
  return credits_height(c, credits_count() - 1) < -LINE;
}

/**
 * @brief Draw a heading in the middle of the window
 *
 * @param at height, 0 to 1
 * @param text heading without its mark
 * @return none
 */
static void heading(float at, const char *text) {
  int h = GetScreenHeight(), size = h / 22;
  int x = (GetScreenWidth() - MeasureText(text, size)) / 2;
  DrawText(text, x, (int)(at * (float)h), size, GOLD);
}

/**
 * @brief Draw one line
 *
 * @param at height, 0 to 1
 * @param text line
 * @return none
 */
static void draw_line(float at, const char *text) {
  if (text[0] == '*')
    heading(at, text + 1);
  else
    menu_note(at, text);
}

void credits_draw(const credits_t *c) {
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.85f));
  for (int i = 0; i < credits_count(); ++i) {
    float at = credits_height(c, i);
    if (at > -LINE && at < 1.0f)
      draw_line(at, credits_line(i));
  }
}
```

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
  SCR_CREDITS, // Who made the game.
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
 * @brief Screen that follows a page without a menu
 *
 * @param s intro, results, ending or credits
 * @return SCR_PLAY, SCR_CREDITS or SCR_TITLE
 */
screen_t shell_next(screen_t s);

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
                   {"Credits", SCR_CREDITS, CMD_NONE},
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

screen_t shell_next(screen_t s) {
  if (s == SCR_ENDING)
    return SCR_CREDITS;
  return s == SCR_CREDITS ? SCR_TITLE : SCR_PLAY;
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
#include "credits.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "polish_draw.h"
#include "savegame.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "version.h"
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
// Names after the ending.
static credits_t credits;
// Fixed steps.
static ticker_t ticker;
// Shaking, flashes, sparks and footsteps.
static polish_t polish;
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
  polish_volume(settings.value[OPT_VOLUME]);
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
  ticker_init(&ticker, SIM_DT), polish_reset(&polish, &sim);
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
  rng_t chance = sim.rng;
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending), polish_step(&polish, &sim, chance);
  audio_events(sim.events, sim.player.weapon), polish_sound(&polish);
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
 * @brief Move the story or the credits
 *
 * @param press true on the frame Enter went down
 * @return true when the page is over
 */
static bool turn_page(bool press) {
  if (shell.screen == SCR_INTRO)
    return intro_tick(&intro, press, GetFrameTime());
  if (shell.screen != SCR_CREDITS)
    return press;
  return credits_tick(&credits, IsKeyDown(KEY_DOWN), GetFrameTime()) || press ||
         IsKeyPressed(KEY_ESCAPE);
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  if (!turn_page(IsKeyPressed(KEY_ENTER)))
    return;
  screen_t to = shell_next(shell.screen);
  credits = (credits_t){0};
  to == SCR_PLAY ? enter_level() : shell_go(&shell, to);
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
 * @brief Draw the level, the sparks, the HUD and the flashes
 *
 * @param c camera that already shakes
 * @return none
 */
static void draw_level(Camera3D c) {
  BeginMode3D(c);
  world_draw(&sim.level, c.position), sprites_draw(&sim, c.position);
  polish_sparks(&polish);
  EndMode3D();
  hud_draw(&sim);
  polish_flash(&polish);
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
  Camera3D c = view_camera(&sim, last_eye, alpha, angle);
  if (sim.tick > 0 && (shell.playing || shell.screen == SCR_DEAD))
    draw_level(polish_camera(&polish, c));
}

/**
 * @brief Draw a page without a menu
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  if (shell.screen == SCR_INTRO)
    intro_draw(&intro);
  if (shell.screen == SCR_TALLY)
    draw_tally();
  if (shell.screen >= SCR_ENDING)
    shell.screen == SCR_ENDING ? draw_ending() : credits_draw(&credits);
}

/**
 * @brief Draw the menu, story, results or credits of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (shell.screen < SCR_INTRO)
    draw_menu();
  else
    draw_page();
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
  InitWindow(WIDTH, HEIGHT, VERSION_TITLE), SetExitKey(KEY_NULL);
  bool ok = audio_load();
  ok = polish_load() && ok;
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
  hud_unload(), sprites_unload(), world_unload();
  polish_unload(), audio_unload();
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

```c
// tests/credits_test.c
#include "credits.h"
#include "shell.h"
#include "version.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// One frame in seconds.
#define FRAME (1.0f / 60.0f)

/**
 * @brief Whether a text is somewhere in the credits
 *
 * @param text text
 * @return true when a line contains it
 */
static bool named(const char *text) {
  for (int i = 0; i < credits_count(); ++i)
    if (strstr(credits_line(i), text) != NULL)
      return true;
  return false;
}

/**
 * @brief Author, library, tools and version are named
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(named("Kevin Thomas") && named("raylib") && named("MIT License"));
  assert(named("clang") && named("Aseprite") && named("Python"));
  assert(named("Tiled") && named("SoX") && named(VERSION_TEXT));
  assert(!named("LMMS") && !named("usic"));
}

/**
 * @brief Seconds until the credits are over
 *
 * @param fast true while the key is held
 * @return seconds
 */
static float length(bool fast) {
  credits_t c = {0};
  int frames = 1;
  while (!credits_tick(&c, fast, FRAME))
    ++frames;
  return (float)frames * FRAME;
}

/**
 * @brief The text starts below the screen and ends above it
 *
 * @param none
 * @return none
 */
static void test_scroll(void) {
  credits_t c = {0};
  int last = credits_count() - 1;
  assert(credits_height(&c, 0) == 1.0f && credits_height(&c, last) > 2.0f);
  while (!credits_tick(&c, false, FRAME))
    assert(credits_height(&c, last) > -0.1f);
  assert(credits_height(&c, 0) < 0.0f && credits_height(&c, last) < 0.0f);
}

/**
 * @brief The credits take about half a minute, or a quarter of that
 *
 * @param none
 * @return none
 */
static void test_length(void) {
  float slow = length(false), fast = length(true);
  printf("credits: %d lines, %.1f s, %.1f s with the key held\n",
         credits_count(), slow, fast);
  assert(slow > 20.0f && slow < 40.0f);
  assert(fabsf(slow / fast - 4.0f) < 0.05f);
}

/**
 * @brief Press Enter on a row of the title menu
 *
 * @param text text of the row
 * @return screen after that
 */
static screen_t choose(const char *text) {
  shell_t s = {SCR_TITLE, 0, false};
  int count, row;
  const row_t *rows = shell_rows(SCR_TITLE, &count);
  while (s.pick < count - 1 && strcmp(rows[s.pick].text, text) != 0)
    ++s.pick;
  return shell_input(&s, (press_t){.enter = true}, &row), s.screen;
}

/**
 * @brief Both ways into the credits, and the way out
 *
 * @param none
 * @return none
 */
static void test_shell(void) {
  assert(choose("Credits") == SCR_CREDITS);
  assert(shell_next(SCR_ENDING) == SCR_CREDITS);
  assert(shell_next(SCR_CREDITS) == SCR_TITLE);
  assert(shell_next(SCR_INTRO) == SCR_PLAY);
  assert(shell_next(SCR_TALLY) == SCR_PLAY);
}

int main(void) {
  test_names(), test_scroll(), test_length(), test_shell();
  puts("credits: every test passed");
  return 0;
}
```

## Build and run

```sh
make run
make test
make report
```

Choose "Credits" in the title menu. `make test` prints:

```text
credits: 24 lines, 29.0 s, 7.3 s with the key held
credits: every test passed
```

`make report` writes the release notes, now with the line "Credits roll after the ending and from the title menu."

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### The text in `credits.c`

`TEXT` is a list of lines. An empty text is a gap, and a line with `*` in front is a heading. The first line is `"*" VERSION_TITLE`, so the credits always show the right version. That is the idea of `0xDE` at work: nobody has to remember this place.

### `credits_count` and `credits_line`

They hand out the list, so that the test can read it. `sizeof(TEXT) / sizeof(TEXT[0])` counts the lines by itself when you add one.

### `credits_height` and `credits_tick`

`credits_height` is the formula from above. Line 3 at scroll 0.5 gives 1 + 0.165 - 0.5 = 0.665. `credits_tick` moves the text by speed times time. At 60 pictures per second that is 0.08 / 60 = 0.00133 of the window in each picture. It says `true` when the last line is above the window.

### `heading`, `draw_line` and `credits_draw`

`heading` measures the text and puts it in the middle: in a window 1280 wide, a text of 300 begins at (1280 - 300) / 2 = 490. `draw_line` looks at the first letter. `text + 1` is the same text without its first letter. All other lines use `menu_note` from `0xC8`. `credits_draw` first lays an overlay over the window, black with 0.85, and then draws only the lines that can be seen.

### `shell_next` in `shell.c`

Before this lesson the answer stood inside `game.c`: after the ending comes the title, after everything else the next level. With a third case it became a function of its own, and now a test can ask it. Ending leads to credits, credits to the title, story and results to the game.

### `turn_page` and `update_pages` in `game.c`

`turn_page` says whether the current page is over. The story counts its own pages, the credits scroll, and every other page waits for `Enter`. `update_pages` then goes to the next screen. It also sets the credits back to the start, or the second visit would begin where the first one ended.

### `draw_page` and `draw_screen`

`draw_screen` draws a menu for every screen before the intro and a page for the others. While you play, no condition in `draw_page` is true, and nothing is drawn over the game.

## Under the hood

- **Why not count pictures?** A fast screen shows 120 pictures per second and a slow one 60. Speed times frame time gives the same half minute on both.
- **One key, one screen.** The `Enter` that opens the credits must not close them again. `update` handles only one screen per picture, and in the next picture the key is no longer "pressed", only "down".
- **The state is tiny.** `credits_t` holds one number. Starting again means `(credits_t){0}`.
- **The version stays 1.0.0.** Nobody has the game yet. If it were already out, a new screen would make it 1.1.0.

## Testing

`tests/credits_test.c` opens no window. It checks:

- the author, raylib, the tools, the license and the version are named
- the text starts below the window and ends above it
- it takes between 20 and 40 seconds, and a quarter of that with the key held
- "Credits" in the title menu leads there, the ending leads there, and the credits lead to the title

I broke it twice. When the ending led straight to the title again, the test failed. When the name of the author was replaced, it failed as well.

How the text looks is a question for your eyes.

## Common mistakes

- **Naming tools that were not used.** Ask how you know each line.
- **Forgetting somebody.** Write the name down on the day their work comes in.
- **Moving by a fixed amount per picture.** The speed then depends on the screen.
- **No way out.** A player who starts for the tenth time wants to leave.
- **Putting the new screen in the middle of the list.** Comparisons such as `< SCR_INTRO` change their meaning.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The title menu has a row "Credits", and it works.
- After the last level come the results, then the credits, then the title.
- You can calculate how long the text runs from 24 lines, 0.055 and 0.08.
- You added a line of your own, and nothing else had to change.

## Exercises

1. You add four lines. How much longer do the credits run?
2. Where is line 10 at scroll 0.8? Can you see it?
3. Let `Up` move the text backwards, but never below the start.
4. Show the time of the finished run as the first line after the ending.

## Answers

1. 4 times 0.055 is 0.22 of the window, and 0.22 / 0.08 is 2.75 seconds.
2. 1 + 0.55 - 0.8 = 0.75. Yes, in the lower part of the window.
3. Give `credits_tick` a direction instead of `fast`, and use `fmaxf(0.0f, ...)` on `scroll`.
4. The text is no longer fixed, so `credits_draw` needs the run as an argument. Print the line with `TextFormat`, and use the time that `ending.c` already shows.

## What you learned

- Credits name what is true, and you can say how you know it.
- One number can move a whole page of text.
- Screen heights work for every window size.
- A table of screens makes a new screen cheap.
- The end of the game leads back to its beginning.

## Next

[Lesson 0xE0 - Frame Time](chapter-0xE0-frame-time.md): the game is complete, and now we measure how fast it runs.
