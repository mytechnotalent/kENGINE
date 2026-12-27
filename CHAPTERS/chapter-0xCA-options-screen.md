# Lesson 0xCA - Options Screen

> **Before you start:** [Lesson 0xC9 - Title Menu](chapter-0xC9-title-menu.md)
>
> **Goal:** volume, mouse speed, view angle and fullscreen can be changed in the game, and the program remembers them the next time it starts. By the end you will be able to keep options in one table, write them to a text file, and read that file safely even when a person has edited it.
>
> **Files:** [`lessons/0xCA-options-screen/`](../lessons/0xCA-options-screen/)

Controls: options: `Up` and `Down` move, `Left` and `Right` change the value, `Escape` goes back. Everything else is as in `0xC9`.

## What you need

- Lesson `0xC9` finished: the pick and the rows
- Lesson `0x12`: opening and closing files
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| option | a value the player may change |
| sensitivity | how far the view turns for one pixel of mouse movement |
| field of view | how wide the camera sees, as an angle in degrees |
| settings file | a small text file with one option per line |
| start value | the value before the player changes anything |
| function table | an array whose entries are functions |

## One table instead of four special cases

Each option has a name, a smallest value, a largest value and a start value. These facts stand in one table:

| Name | Smallest | Largest | Start | Meaning |
| --- | --- | --- | --- | --- |
| volume | 0 | 10 | 7 | loudness of all sounds |
| sensitivity | 1 | 20 | 8 | mouse speed |
| view | 10 | 20 | 14 | field of view in steps of 5 degrees |
| fullscreen | 0 | 1 | 0 | 1 is on |

All four are whole numbers. That makes the code short: one function changes any option, one loop writes all of them, one loop reads them. A fifth option is one more line in the table.

Whole numbers also avoid odd values on the screen. The game needs real units, so it converts at the last moment:

- view 14 becomes 14 x 5 = 70 degrees.
- sensitivity 8 becomes 8 x 0.0003 = 0.0024 radians per pixel. A mouse movement of 100 pixels turns 0.24 radians, about 14 degrees. With sensitivity 20 the same movement turns 0.6 radians, about 34 degrees.

## A file that people can read

After every change the program writes `settings.cfg` next to itself. This is the file after we moved the volume up four times, the sensitivity down once and the view up twice:

```text
volume 10
sensitivity 7
view 16
fullscreen 0
```

Four steps up from 7 would be 11, but the largest volume is 10. The value stops at the limit.

Why text and not raw bytes? A player can open this file, understand it and repair it. For four numbers the size does not matter. The saved games in `0xCC` are different: thousands of numbers that nobody edits by hand.

## Never trust a file

A file can be old, half written, or edited by somebody who wanted a volume of 900. Three rules make reading safe:

1. **Start with good values.** First every option gets its start value. Whatever the file does not mention stays good.
2. **Ignore what you do not know.** A line with an unknown name is skipped. So an older program can read the file of a newer one.
3. **Limit every number.** The file and the arrow keys use the same function `set`, and that function never lets a bad value through.

| Line in the file | Result |
| --- | --- |
| `view 900` | 20, the largest view |
| `volume -3` | 0 |
| `volumes 3` | ignored, no such name |
| `volume loud` | ignored, no number |
| file missing | start values |

## Two function tables

With seven screens a chain of `if` grows long, and it hides a trap: if `Enter` opens the options, and the next `if` then finds the options current, one key press is handled twice in the same frame. An array of functions solves both. Entry number `screen` is the function for that screen, and exactly one is called per frame.

## The code

```text
src/
  settings.h, settings.c  <- new: the options and their file
  game.c                  <- changed: options screen, function tables
tests/
  settings_test.c         <- new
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
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

```c
// src/settings.h
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>

/**
 * @brief Rows of the options screen
 */
typedef enum {
  OPT_VOLUME,      // Sound volume, 0 to 10.
  OPT_SENSITIVITY, // Mouse speed, 1 to 20.
  OPT_VIEW,        // Field of view in steps of 5 degrees, 10 to 20.
  OPT_FULLSCREEN,  // 0 or 1.
  OPT_COUNT,       // Number of options.
} option_t;

/**
 * @brief All options as whole numbers
 */
typedef struct {
  int value[OPT_COUNT]; // Indexed by option_t.
} settings_t;

/**
 * @brief Name, limits and start value of one option
 */
typedef struct {
  const char *name; // Name in the file and on the screen.
  int min, max;     // Limits.
  int start;        // Start value.
} option_def_t;

/**
 * @brief Table of options, indexed by option_t
 */
extern const option_def_t OPTIONS[OPT_COUNT];

/**
 * @brief Set every option to its start value
 *
 * @param s settings
 * @return none
 */
void settings_reset(settings_t *s);

/**
 * @brief Change one option by a number of steps, stopping at its limits
 *
 * @param s settings
 * @param o option
 * @param steps steps, negative to lower
 * @return none
 */
void settings_change(settings_t *s, option_t o, int steps);

/**
 * @brief Write the settings as text, one "name value" per line
 *
 * @param s settings
 * @param path file
 * @return true on success
 */
bool settings_save(const settings_t *s, const char *path);

/**
 * @brief Read settings, ignoring unknown names and limiting every value
 *
 * @param s settings, options missing in the file keep their value
 * @param path file
 * @return false when the file cannot be opened
 */
bool settings_load(settings_t *s, const char *path);

#endif // SETTINGS_H
```

```c
// src/settings.c
#include "settings.h"
#include <stdio.h>
#include <string.h>

const option_def_t OPTIONS[OPT_COUNT] = {
    {"volume", 0, 10, 7},
    {"sensitivity", 1, 20, 8},
    {"view", 10, 20, 14},
    {"fullscreen", 0, 1, 0},
};

void settings_reset(settings_t *s) {
  for (int i = 0; i < OPT_COUNT; ++i)
    s->value[i] = OPTIONS[i].start;
}

/**
 * @brief Set an option, limited to its range
 *
 * @param s settings
 * @param o option
 * @param v wanted value
 * @return none
 */
static void set(settings_t *s, int o, long v) {
  v = v < OPTIONS[o].min ? OPTIONS[o].min : v;
  s->value[o] = (int)(v > OPTIONS[o].max ? OPTIONS[o].max : v);
}

void settings_change(settings_t *s, option_t o, int steps) {
  set(s, o, (long)s->value[o] + steps);
}

bool settings_save(const settings_t *s, const char *path) {
  FILE *f = fopen(path, "w");
  for (int i = 0; f != NULL && i < OPT_COUNT; ++i)
    fprintf(f, "%s %d\n", OPTIONS[i].name, s->value[i]);
  bool ok = f != NULL && ferror(f) == 0;
  return f != NULL && fclose(f) == 0 && ok;
}

/**
 * @brief Apply one line of the file
 *
 * @param s settings
 * @param line text such as "volume 7"
 * @return none
 */
static void apply(settings_t *s, const char *line) {
  char name[16];
  int v, words = sscanf(line, "%15s %6d", name, &v);
  for (int i = 0; words == 2 && i < OPT_COUNT; ++i)
    if (strcmp(name, OPTIONS[i].name) == 0)
      set(s, i, v);
}

bool settings_load(settings_t *s, const char *path) {
  char line[64];
  FILE *f = fopen(path, "r");
  while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    apply(s, line);
  return f != NULL && fclose(f) == 0;
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "raymath.h"
#include "settings.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Difficulty: 0 easy, 1 normal, 2 hard.
#define SKILL 1
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
// Radians per mouse pixel for each step of sensitivity.
#define MOUSE_STEP 0.0003f
// Turning speed with keys, in radians per second.
#define KEY_TURN 2.7f

/**
 * @brief Screens
 */
typedef enum {
  ON_TITLE,   // First menu.
  ON_OPTIONS, // Options.
  ON_INTRO,   // Story.
  ON_PLAY,    // The game.
  ON_TALLY,   // Results of a level.
  ON_DEAD,    // The player lost.
  ON_END,     // Results of the run.
  ON_COUNT,   // Number of screens.
} screen_t;

// Rows of the title menu.
enum { ROW_NEW, ROW_OPTIONS, ROW_QUIT, TITLE_ROWS };
// Texts of these rows.
static const char *const TITLE_TEXT[TITLE_ROWS] = {"New game", "Options",
                                                   "Quit"};

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Current screen.
static screen_t screen;
// Current row of a menu.
static int pick;
// True while a level waits behind the menus.
static bool playing;
// Options.
static settings_t settings;
// Story.
static intro_t intro;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// False after the player chose to quit.
static bool running;

/**
 * @brief Go to a screen and pick its first row
 *
 * @param to screen
 * @return none
 */
static void open_screen(screen_t to) { screen = to, pick = 0; }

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
  pending = (cmd_t){0}, last_eye = sim_eye(&sim);
  open_screen(ON_PLAY), playing = true;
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
 * @brief Start a new run with the story
 *
 * @param none
 * @return none
 */
static void new_game(void) {
  flow_new(&flow, SKILL), intro = (intro_t){0};
  open_screen(ON_INTRO), playing = false;
}

/**
 * @brief Whether a menu key went down on this frame, with a click
 *
 * @param key raylib key
 * @return 1 or 0
 */
static int pressed(int key) {
  bool down = IsKeyPressed(key);
  if (down)
    audio_click();
  return down;
}

/**
 * @brief Move the pick with the up and down keys
 *
 * @param count rows of the menu
 * @return none
 */
static void move_pick(int count) {
  int step = pressed(KEY_DOWN) - pressed(KEY_UP);
  pick = menu_move(pick, count, step);
}

/**
 * @brief Do what the picked row of the title menu says
 *
 * @param none
 * @return none
 */
static void choose_title(void) {
  running = pick != ROW_QUIT;
  if (pick == ROW_NEW)
    new_game();
  else if (pick == ROW_OPTIONS)
    open_screen(ON_OPTIONS);
}

/**
 * @brief Update the title menu, where Escape goes back to a waiting level
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  move_pick(TITLE_ROWS);
  if (pressed(KEY_ENTER))
    choose_title();
  else if (pressed(KEY_ESCAPE) && playing)
    resume();
}

/**
 * @brief Change the picked option with the left and right keys
 *
 * @param none
 * @return none
 */
static void change_option(void) {
  int step = pressed(KEY_RIGHT) - pressed(KEY_LEFT);
  if (step != 0)
    settings_change(&settings, (option_t)pick, step), apply_settings();
}

/**
 * @brief Update the options
 *
 * @param none
 * @return none
 */
static void update_options(void) {
  move_pick(OPT_COUNT);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
  else
    change_option();
}

/**
 * @brief Difference of two keys as a number
 *
 * @param plus raylib key that counts as 1
 * @param minus raylib key that counts as -1
 * @return -1, 0 or 1
 */
static float axis(int plus, int minus) {
  return (float)(IsKeyDown(plus) - IsKeyDown(minus));
}

/**
 * @brief Number key pressed on this frame
 *
 * @param none
 * @return weapon number from 1, 0 for none
 */
static int weapon_key(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      return i + 1;
  return 0;
}

/**
 * @brief Turn the keys and the mouse into one command
 *
 * @param none
 * @return command, with use and weapon only on the frame the key went down
 */
static cmd_t read_keys(void) {
  float speed = (float)settings.value[OPT_SENSITIVITY] * MOUSE_STEP;
  Vector2 m = Vector2Scale(GetMouseDelta(), speed);
  cmd_t c = {.weapon = weapon_key(), .use = IsKeyPressed(KEY_E)};
  c.forward = axis(KEY_W, KEY_S), c.strafe = axis(KEY_D, KEY_A), c.tilt = -m.y;
  c.turn = axis(KEY_RIGHT, KEY_LEFT) * KEY_TURN * GetFrameTime() + m.x;
  return c.fire = IsKeyDown(KEY_LEFT_CONTROL) || IsMouseButtonDown(0), c;
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = read_keys();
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
 * @brief Open the results when the level is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_PLAYING)
    return;
  playing = false, screen = ON_DEAD;
  if (sim.status == SIM_DONE)
    screen = flow_finish(&flow, &sim) ? ON_TALLY : ON_END;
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
    open_screen(ON_TITLE);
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
  if (screen == ON_INTRO)
    next = intro_tick(&intro, next, GetFrameTime());
  if (next)
    screen == ON_END ? open_screen(ON_TITLE) : enter_level();
}

// Function that updates or draws one screen.
typedef void (*screen_fn)(void);

// What updates every screen.
static const screen_fn UPDATE[ON_COUNT] = {
    [ON_TITLE] = update_title, [ON_OPTIONS] = update_options,
    [ON_INTRO] = update_pages, [ON_PLAY] = update_play,
    [ON_TALLY] = update_pages, [ON_DEAD] = update_pages,
    [ON_END] = update_pages};

/**
 * @brief Draw the title menu
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  menu_title("kENGINE");
  for (int i = 0; i < TITLE_ROWS; ++i)
    menu_row(i, TITLE_TEXT[i], "", i == pick);
}

/**
 * @brief Text on the right side of an option
 *
 * @param row option number
 * @return value, the view in degrees
 */
static const char *option_value(int row) {
  return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
}

/**
 * @brief Draw the options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  menu_title("Options");
  for (int i = 0; i < OPT_COUNT; ++i)
    menu_row(i, OPTIONS[i].name, option_value(i), i == pick);
}

/**
 * @brief Large text of the results
 *
 * @param none
 * @return text
 */
static const char *headline(void) {
  if (screen == ON_DEAD)
    return "You died";
  if (screen == ON_END)
    return "The keep is dark again";
  return CAMPAIGN[flow.level - 1].name;
}

/**
 * @brief Draw the results in two lines
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  const tally_t *t = screen == ON_END ? &flow.total : &sim.tally;
  menu_title(headline());
  menu_note(0.45f, TextFormat("Kills: %d of %d", t->kills, t->enemies));
  menu_note(0.9f, "Enter");
}

/**
 * @brief Draw the story
 *
 * @param none
 * @return none
 */
static void draw_intro(void) { intro_draw(&intro); }

/**
 * @brief Draw no menu, for the running game
 *
 * @param none
 * @return none
 */
static void draw_nothing(void) {}

// What draws every screen over the level.
static const screen_fn DRAW[ON_COUNT] = {
    [ON_TITLE] = draw_title, [ON_OPTIONS] = draw_options,
    [ON_INTRO] = draw_intro, [ON_PLAY] = draw_nothing,
    [ON_TALLY] = draw_page,  [ON_DEAD] = draw_page,
    [ON_END] = draw_page};

/**
 * @brief Draw the level, also behind the menus
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = screen == ON_PLAY ? ticker_alpha(&ticker) : 1.0f;
  if (playing || screen == ON_DEAD)
    view_draw(&sim, view_camera(&sim, last_eye, alpha, angle));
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
  DRAW[screen]();
  EndDrawing();
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = screen == ON_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Read the options, or use the start values
 *
 * @param none
 * @return none
 */
static void load_options(void) {
  settings_reset(&settings), settings_load(&settings, SETTINGS_FILE);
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
  open_screen(ON_TITLE);
  while (running && !WindowShouldClose())
    UPDATE[screen](), update_cursor(), draw();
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

Open the options, change the view, press `Escape` and start a game: you see more of the room. Quit, start again, and the value is still there. Look at the file with `cat settings.cfg`. Delete it, and the next start begins with the start values.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### settings.c

- `OPTIONS` is the table from above. The `enum` in the header gives each line a name, so `OPTIONS[OPT_VIEW]` is the line of the view.
- `settings_reset` copies the start column into the values.
- `set` is the guard. It lifts a value below the minimum and lowers a value above the maximum. For the view: 9 becomes 10, 21 becomes 20. It takes a `long`, a type that holds at least as much as an `int`.
- `settings_change` adds steps and calls `set`. Volume 7 plus 1 is 8. Volume 10 plus 1 is 11, and `set` makes it 10 again.
- `settings_save` opens the file for writing and prints one line per option. The loop condition contains `f != NULL`, so nothing is printed when the file could not be opened. Two checks follow: `ferror` reports a write that failed, and `fclose` reports the last bytes, which often reach the disk only when the file is closed.
- `apply` handles one line. `sscanf` with `%15s %6d` reads a word of at most 15 letters and a number of at most 6 digits. `name` has 16 places, one more for the zero byte at the end. `words == 2` means that both were found. Then the loop looks for an option with that name.
- `settings_load` reads line by line until `fgets` finds no more. It returns false when there is no file. That is not an error at the first start.

### game.c, what is new

- `apply_settings` makes the values work: it sets the volume, changes to fullscreen or back if the window is not yet as wanted, and writes the file.
- `move_pick` does for any menu what the title did for itself: read up and down, move the pick.
- `change_option` reads left and right. If one went down, it changes the picked option and applies everything.
- `update_options` moves the pick, then goes back on `Escape` or changes a value.
- `option_value` makes the text of the second column. The view is shown in degrees: 14 is printed as 70.
- `draw_options` draws one row per line of the table.
- `draw_intro` and `draw_nothing` exist because every entry of a function table needs the same form: no argument, no result.
- `screen_fn` is the name of that form. `UPDATE` and `DRAW` are the two tables. `[ON_PLAY] = update_play` puts a function at the place with that number, so the order of the lines does not matter.
- `load_options` sets the start values, reads the file over them, and applies the result. It runs once in `start`.

### game.c, what changed

- `choose_title` has a third row, "Options".
- `read_keys` takes the mouse speed from the options.
- `draw_game` takes the view angle from the options.
- `draw` calls `DRAW[screen]()`, and `game_run` calls `UPDATE[screen]()`. The square brackets choose the function, the round ones call it.

The rest is unchanged from `0xC9`.

## Under the hood

A function is a list of machine instructions somewhere in memory. Its name, without the round brackets, stands for the address of the first one. So a table of functions is a table of addresses. `UPDATE[screen]()` loads one address and jumps there. That takes the same time for the first screen as for the last, while a chain of seven `if` would check up to seven times. The difference in speed is far too small to notice. The gain is that nothing can be handled twice.

`%6d` has a limit for a good reason. The text 99999999999 does not fit into an `int`, whose largest value is 2,147,483,647, and C does not say what `sscanf` stores then. With at most six digits the largest number read is 999,999. It fits, and `set` cuts it down to the limit.

The file is written directly over the old one. If the power fails in that moment, the settings are lost, and the player sets the volume again. For a saved game that would be much worse, so `0xCC` does it in a safer way.

## Testing

`make test` prints:

```text
settings: limits, file, edited file, nonsense: ok
```

The tests push every option 2,000,000,000 steps up and down, compare the file letter by letter, load every line of the table with bad values, and try a missing file and a folder that does not exist.

To see the test work, we removed the upper limit in `set`. It stopped with:

```text
Assertion failed: (s.value[o] == OPTIONS[o].max), function check_limits
```

In a hidden window the real program wrote the file shown above and used the new view of 80 degrees in the level.

## Common mistakes

- **Limiting only the keys.** The file is a second way in. Send both through the same function.
- **Reading the file first and setting start values afterwards.** That erases what you have read.
- **Ignoring the result of `fclose`.** A full disk often shows itself only there.
- **`%s` without a number.** A line with a very long word would write past the end of `name`.
- **A hole in a function table.** A screen without an entry has the address 0, and calling it ends the program. Each new screen needs a line in both tables.

## Checkpoint

You are done when

- every value stops at both ends,
- the options survive a restart,
- a `settings.cfg` with `view 900` does no harm,
- `make test` prints the line above.

## Exercises

1. How many radians does a mouse movement of 50 pixels turn with sensitivity 12?
2. Add an option "crosshair" with 0 and 1. Which files change?
3. The file says `volume 5` and, further down, `volume 9`. Which one wins?
4. Show "on" and "off" for fullscreen instead of 1 and 0.

## Answers

1. 50 x 12 x 0.0003 = 0.18 radians, about 10 degrees.
2. One line in the `enum`, one in `OPTIONS`, and the place that draws the crosshair must look at the value. Saving, loading, limits and the options screen work without a change.
3. 9. The lines are applied from top to bottom, so the last one stays.
4. In `option_value`: `if (row == OPT_FULLSCREEN) return settings.value[row] ? "on" : "off";` before the other line.

## What you learned

- Facts in a table make the code around them short.
- Good start values, unknown names ignored, every number limited: that is a safe reader.
- `fclose` can fail, and its answer matters.
- A function table calls exactly one function per frame.

## Next

The keys are still fixed in the code. The next lesson lets the player choose them: [0xCB - Key Binds](chapter-0xCB-key-binds.md).
