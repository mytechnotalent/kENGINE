# Lesson 0xCD - End Screen

> **Before you start:** [Lesson 0xCC - Save Slots](chapter-0xCC-save-slots.md)
>
> **Goal:** after each level the player sees kills, items, secrets, time and score. After the last level the same screen shows the whole run, with a rank. By the end you will be able to calculate percentages and clock times with whole numbers, and test a rule on both sides of its limit.
>
> **Files:** [`lessons/0xCD-end-screen/`](../lessons/0xCD-end-screen/)

Controls: `Enter` on the results starts the next level. At the end of the run it leads to the title. Everything else is as in `0xCC`.

## What you need

- Lesson `0xC7`: the run and its totals
- Lesson `0xCC` finished: saving and loading
- Percent: 25 percent means 25 of every 100
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| tally | a list of counts: how many were beaten, taken, found |
| total | the sum over all levels |
| integer division | a division of whole numbers that drops the rest: 7 / 2 is 3 |
| rank | a word that sums up how well the run went |
| threshold | the number at which a rule changes its answer |

## Percent with whole numbers

Two of three secrets: how many percent is that? The formula is

```text
percent = part x 100 / all
        = 2 x 100 / 3 = 200 / 3 = 66
```

The order matters. With whole numbers `2 / 3` is 0, because the rest is dropped, and 0 x 100 is 0. Multiply first, divide last.

Dropping the rest means rounding down. That is on purpose. 199 of 200 enemies are 99.5 percent. Rounded to the nearest number this would show 100, and the player would search forever for a mistake in the counting. When we round down, 100 percent means all.

A level may have no secrets at all. Then the formula would divide by zero, and the program would stop. We answer 100 percent: whoever had nothing to find has missed nothing.

## Steps become a clock

The simulation does not count seconds. It counts steps, 60 per second. So the time of a level is exact and does not depend on the speed of the computer. The bot needs 1,728 steps for the Gatehouse:

```text
1728 / 60 = 28 seconds, rest dropped
28 / 60   = 0 minutes
28 % 60   = 28 seconds       ->  0:28
```

Another example: 7,500 steps are 125 seconds, that is 2 minutes and 5 seconds. The screen must show `2:05` and not `2:5`. The format `%02d` means: at least two digits, filled with a zero in front.

A pause takes no steps, so it takes no time on this clock.

## Three ranks

| Rank | Condition |
| --- | --- |
| Keeper | 100 percent of the kills and 100 percent of the secrets |
| Hunter | at least 75 percent of the kills |
| Survivor | everybody else who reached the end |

The rules are asked from top to bottom, and the first one that fits wins. 75 is a threshold. Mistakes love thresholds: is 75 itself a Hunter? The table says "at least", so yes. The test asks for 74 and for 75.

The rank does not look at items. Taking a medkit you do not need is no achievement.

## The code

```text
src/
  ending.h, ending.c  <- new: percentages, time, rank, drawing
  game.c              <- changed: result screens
tests/
  ending_test.c       <- new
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
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

```c
// src/ending.h
#ifndef ENDING_H
#define ENDING_H

#include "sim.h"

/**
 * @brief Part of a total in percent
 *
 * @param part counted
 * @param all total
 * @return 0 to 100, 100 when there was nothing to count
 */
int ending_percent(int part, int all);

/**
 * @brief Time as minutes and seconds
 *
 * @param ticks simulation steps
 * @return text such as "2:05", valid for a few calls
 */
const char *ending_time(int ticks);

/**
 * @brief Rank for a whole run
 *
 * @param t totals
 * @return "Keeper", "Hunter" or "Survivor"
 */
const char *ending_rank(const tally_t *t);

/**
 * @brief Draw counters with a title
 *
 * @param title text above
 * @param t counters
 * @param ticks simulation steps
 * @return none
 */
void ending_draw(const char *title, const tally_t *t, int ticks);

#endif // ENDING_H
```

```c
// src/ending.c
#include "ending.h"
#include "menu.h"

// Steps per second.
#define TICKS 60

int ending_percent(int part, int all) {
  return all <= 0 ? 100 : part * 100 / all;
}

const char *ending_time(int ticks) {
  int seconds = ticks / TICKS;
  return TextFormat("%d:%02d", seconds / 60, seconds % 60);
}

const char *ending_rank(const tally_t *t) {
  int kills = ending_percent(t->kills, t->enemies);
  int secrets = ending_percent(t->secrets, t->secret_total);
  if (kills == 100 && secrets == 100)
    return "Keeper";
  return kills >= 75 ? "Hunter" : "Survivor";
}

/**
 * @brief Draw one counter as a percentage
 *
 * @param row row number
 * @param name label
 * @param part counted
 * @param all total
 * @return none
 */
static void draw_part(int row, const char *name, int part, int all) {
  menu_row(row, name, TextFormat("%d%%", ending_percent(part, all)), 0);
}

void ending_draw(const char *title, const tally_t *t, int ticks) {
  menu_title(title);
  draw_part(0, "Kills", t->kills, t->enemies);
  draw_part(1, "Items", t->items, t->item_total);
  draw_part(2, "Secrets", t->secrets, t->secret_total);
  menu_row(3, "Time", ending_time(ticks), 0);
  menu_row(4, "Score", TextFormat("%d", t->score), 0);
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
#define KEYS_FILE "keys.cfg"

/**
 * @brief Screens
 */
typedef enum {
  ON_TITLE,   // First menu.
  ON_LOAD,    // Slots to load.
  ON_SAVE,    // Slots to save.
  ON_OPTIONS, // Options.
  ON_KEYS,    // Keys.
  ON_INTRO,   // Story.
  ON_PLAY,    // The game.
  ON_TALLY,   // Results of a level.
  ON_DEAD,    // The player lost.
  ON_END,     // Results of the run.
  ON_COUNT,   // Number of screens.
} screen_t;

// Rows of the title menu.
enum { ROW_NEW, ROW_LOAD, ROW_SAVE, ROW_OPTIONS, ROW_QUIT, TITLE_ROWS };
// Texts of these rows.
static const char *const TITLE_TEXT[TITLE_ROWS] = {
    "New game", "Load game", "Save game", "Options", "Quit"};

// Screens these rows open.
static const screen_t TITLE_TO[TITLE_ROWS] = {ON_INTRO, ON_LOAD, ON_SAVE,
                                              ON_OPTIONS, ON_TITLE};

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
// Keys.
static binds_t binds;
// True while the keys screen waits for a key.
static bool waiting;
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
// Line below the menus.
static const char *note = "";

/**
 * @brief Go to a screen and pick its first row
 *
 * @param to screen
 * @return none
 */
static void open_screen(screen_t to) { screen = to, pick = 0, note = ""; }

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
  note = step != 0 ? "" : note;
}

/**
 * @brief Do what the picked row of the title menu says
 *
 * @param none
 * @return none
 */
static void choose_title(void) {
  int row = pick;
  running = row != ROW_QUIT;
  if (row == ROW_NEW)
    new_game();
  else if (row != ROW_SAVE || playing)
    open_screen(TITLE_TO[row]);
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
 * @brief Load the picked slot and play it
 *
 * @param none
 * @return none
 */
static void load_slot(void) {
  if (save_read(save_path(pick), &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Save to the picked slot
 *
 * @param none
 * @return none
 */
static void save_slot(void) {
  bool ok = save_write(save_path(pick), &flow, &sim);
  note = ok ? "Saved" : "Not saved!";
}

/**
 * @brief Update the slots to load or to save
 *
 * @param none
 * @return none
 */
static void update_slots(void) {
  move_pick(SAVE_SLOTS);
  if (pressed(KEY_ENTER))
    screen == ON_SAVE ? save_slot() : load_slot();
  else if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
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
 * @brief Do what the picked row of the options says
 *
 * @param none
 * @return none
 */
static void use_option(void) {
  if (pick < OPT_COUNT)
    change_option();
  else if (pressed(KEY_ENTER))
    open_screen(ON_KEYS);
}

/**
 * @brief Update the options
 *
 * @param none
 * @return none
 */
static void update_options(void) {
  move_pick(OPT_COUNT + 1);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
  else
    use_option();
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
    binds_set(&binds, (action_t)pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update the keys screen
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  move_pick(ACT_COUNT);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_OPTIONS);
  else
    waiting = pressed(KEY_ENTER);
}

/**
 * @brief Update the keys screen, or wait for the new key
 *
 * @param none
 * @return none
 */
static void update_binds(void) { waiting ? update_binding() : update_keys(); }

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
    [ON_TITLE] = update_title, [ON_LOAD] = update_slots,
    [ON_SAVE] = update_slots,  [ON_OPTIONS] = update_options,
    [ON_KEYS] = update_binds,  [ON_INTRO] = update_pages,
    [ON_PLAY] = update_play,   [ON_TALLY] = update_pages,
    [ON_DEAD] = update_pages,  [ON_END] = update_pages};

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
 * @brief Draw the slots
 *
 * @param none
 * @return none
 */
static void draw_slots(void) {
  menu_title(screen == ON_SAVE ? "Save game" : "Load game");
  for (int i = 0; i < SAVE_SLOTS; ++i)
    menu_row(i, TextFormat("Slot %d", i + 1), "", i == pick);
  menu_note(0.92f, note);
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
  menu_row(OPT_COUNT, "keys", "", pick == OPT_COUNT);
}

/**
 * @brief Text on the right side of an action
 *
 * @param row action number
 * @return name of its key
 */
static const char *key_value(int row) {
  bool wanted = waiting && row == pick;
  return wanted ? "press a key" : binds_key(binds.key[row]);
}

/**
 * @brief Draw the keys
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  menu_title("Keys");
  for (int i = 0; i < ACT_COUNT; ++i)
    menu_row(i, binds_action((action_t)i), key_value(i), i == pick);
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
 * @brief Draw the page after a defeat
 *
 * @param none
 * @return none
 */
static void draw_dead(void) {
  menu_title("You died");
  menu_note(0.8f, "Enter: try again");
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
    [ON_TITLE] = draw_title,  [ON_LOAD] = draw_slots,
    [ON_SAVE] = draw_slots,   [ON_OPTIONS] = draw_options,
    [ON_KEYS] = draw_keys,    [ON_INTRO] = draw_intro,
    [ON_PLAY] = draw_nothing, [ON_TALLY] = draw_tally,
    [ON_DEAD] = draw_dead,    [ON_END] = draw_ending};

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

Finish the Gatehouse. The screen shows five rows and the name of the next level.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### ending.c

- `TICKS` is 60, the steps of one second.
- `ending_percent` first handles "nothing to count", then multiplies and divides as above. The largest numbers here are a few hundred, so `part * 100` is far below the limit of an `int`.
- `ending_time` divides by 60 twice, once for seconds and once for minutes, and lets `TextFormat` write the text. raylib keeps the last four such texts. That is enough, because we draw this one at once.
- `ending_rank` calculates both percentages and follows the table. `kills == 100 && secrets == 100` is the strictest rule and stands first.
- `draw_part` draws one row. `%%` in a format means one percent sign, because a single `%` starts a number.
- `ending_draw` draws the title and five rows with the functions of the menu. The last argument of `menu_row` is 0: no row is picked, so all are gray. The function does not know whether it shows a level or a run. It gets a title, counters and steps.

### game.c, what is new

- `draw_tally` shows a finished level. `flow_finish` has already moved the run to the next level, so the name of the finished one is at `flow.level - 1`, and `flow.level` is the next one. This is safe, because this screen appears only when a next level exists.
- `draw_ending` shows the totals of the run and the rank.
- `draw_dead` says that `Enter` tries again. After a defeat there are no results.

### game.c, what changed

- `headline` and `draw_page` are gone. The table `DRAW` names the three new functions in their place.

The rest is unchanged from `0xCC`.

## Under the hood

Why does the program count steps and not look at a clock? A clock in the computer runs on during a pause, a slow frame, or when the window is moved. Steps are part of the simulation. They are in the save file, so a loaded game goes on with the right time. And a bot that plays the same way twice gets exactly the same time twice. That is why the numbers in the next section will be the same on your computer, unless you change the game.

The percentages of the run are not the average of the percentages of the levels. The totals add the counts first. Suppose a small level has 1 of 1 items and a large one 10 of 20. The average of 100 and 50 percent is 75. But 11 of 21 items are 52 percent. The second number is the honest one, because it counts every item once.

## Testing

`make test` prints what the bot reached on normal difficulty:

```text
The Gatehouse  kills 100%  items 100%  secrets 100%  time  0:28  score 1175
The Cisterns   kills 100%  items  71%  secrets 100%  time  0:52  score 2250
The Foundry    kills 100%  items  77%  secrets 100%  time  1:04  score 3850
The Archive    kills 100%  items  77%  secrets 100%  time  1:33  score 5575
The Pit        kills 100%  items  70%  secrets 100%  time  1:53  score 7075
The Warden     kills 100%  items  77%  secrets 100%  time  0:43  score 6250
The whole run  kills 100%  items  77%  secrets 100%  time  6:37  score 26175
ending: rank Keeper, totals are the sums: ok
```

The bot knows the map and never gets lost, so do not feel bad about your time. It leaves items lying that it does not need.

The test adds up steps and scores itself and compares them with the totals. It also checks percentages, clock texts, and the ranks on both sides of every threshold.

Add the seconds of the six levels: 28 + 52 + 64 + 93 + 113 + 43 = 393 seconds, or 6:33. The last line says 6:37. Both are right. Each level drops its rest, up to 59 steps, and the run adds the steps before it divides.

We broke the rank by leaving out the secrets. The test stopped with:

```text
Assertion failed: (strcmp(ending_rank(&t), want) == 0), function check_rank
```

The screens of a level, a defeat and the whole run were checked in a hidden window.

## Common mistakes

- **Dividing first.** 2 / 3 x 100 is 0 with whole numbers.
- **Rounding up to 100 percent.** Then "all" does not mean all.
- **Dividing by zero** in a level without secrets.
- **Printing `%d` for the seconds.** 2 minutes and 5 seconds become `2:5`.
- **Reading `CAMPAIGN[flow.level]` after the last level.** There is no level seven. The ending uses the totals and no level name.

## Checkpoint

You are done when

- every finished level shows five rows and the next name,
- the end of the run shows a rank,
- `make test` prints the table above,
- you can calculate 5 of 7 in percent by hand (71).

## Exercises

1. What does the screen show for 3,599 steps? And for 3,600?
2. Show the time that a good run takes, `par` in `campaign.h`, next to the time.
3. Add a rank "Ghost" for a run with fewer than 25 percent of the kills. Where must the rule stand?
4. A level has 7 secrets and the player found 6. What is shown, and what would rounding to the nearest number show?

## Answers

1. 3,599 / 60 = 59 seconds, so `0:59`. 3,600 steps are 60 seconds, `1:00`.
2. In `draw_tally` call `ending_time(CAMPAIGN[flow.level - 1].par * 60)` and draw it as a row or a note. `par` is in seconds, and the function wants steps.
3. Before the line that returns "Hunter" or "Survivor", for example `if (kills < 25) return "Ghost";`. After that line it would never be reached.
4. 600 / 7 = 85 with a rest of 5, so 85. The exact value is 85.7, which would round to 86.

## What you learned

- Multiply before you divide, and decide on purpose how to round.
- Steps are a better clock for a game than the clock of the computer.
- Test a rule at the threshold and right beside it.
- One drawing function can serve a level and a run.

## Next

The menus are written by hand, screen by screen. The next lesson replaces them with one table: [0xCE - Shell Flow](chapter-0xCE-shell-flow.md).
