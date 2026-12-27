# Lesson 0xE2 - Load Time

> **Before you start:** [Lesson 0xE1 - Memory Use](chapter-0xE1-memory-use.md)
>
> **Goal:** between the double-click and the title menu the game loads everything it needs. We measure each part of that wait, find the slowest one, and learn why a first time is different from a second time. By the end you will be able to divide a long job into laps and say which lap deserves your attention.
>
> **Files:** [`lessons/0xE2-load-time/`](../lessons/0xE2-load-time/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE1` (memory use) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| load time | the time until something is ready to use |
| lap | one part of a longer job, measured from the end of the part before |
| parse | to turn text into values a program can work with |
| cache | a fast place that keeps things for the next time |
| median | the value in the middle of a sorted list |
| sound device | the loudspeaker or headphones, as the system shows them to a program |

## Laps, like in a race

A runner on a track does not start a new watch for every round. The watch keeps running, and at the line somebody presses a button. The time since the last press is a lap.

We do the same. Suppose the clock shows these values:

| Moment | Clock | Lap |
| --- | --- | --- |
| start | 1000 ms | |
| window is open | 1150 ms | 150 ms |
| sounds are loaded | 1180 ms | 30 ms |

No time can fall between two laps, because each one begins where the last one ended. The sum of all laps, 180 ms, is exactly the whole job. That is a good test, and we will use it.

## What does the player wait for?

There are two different waits:

1. **the start:** window, sounds, pictures, options. It happens once.
2. **a level:** reading the map file, turning it into cells and things, placing everything. It happens six times in a run, and again after every "Try again".

People accept a second at the start. They are far less patient after they have died.

## What I measured

The machine is a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026. All times are in milliseconds.

```text
graphics card, no window       31.8
sound device and sounds        54.6
only the sounds, again          6.9
pictures                       12.6
together                      105.8

level             first     read    parse    whole
The Gatehouse      0.23     0.01     0.12     0.13
The Cisterns       0.22     0.01     0.16     0.17
The Foundry        0.25     0.01     0.20     0.22
The Archive        0.28     0.01     0.23     0.25
The Pit            0.30     0.01     0.26     0.28
The Warden         0.21     0.01     0.18     0.20
```

**The start.** 54.6 ms for sounds, but the row below loads the same 16 files again while the sound device is already open, and that takes only 6.9 ms. So most of this lap is not our files. It is the system opening the sound device. We cannot make that faster by making sounds smaller.

That lap also changes most from run to run. Earlier the same day it took 124 ms on the same machine. If I had measured only once, I would have told you the wrong number with great confidence.

**A level.** Look at The Pit, the largest file with 34 KB. Reading takes 0.01 ms, turning the text into a map 0.26 ms, everything together 0.28 ms. More than nine tenths of the work is the parsing. In a frame of 16.7 ms this level could be loaded almost sixty times.

**Decision.** We leave the loading as it is. A hidden loading thread, a progress bar or a binary map format would make the game more complicated and save nothing a person can feel.

## The first time is slower

The column "first" is larger than "whole". Between the two lies the cache of the system. A file that was read once stays in memory for a while, and the second read does not touch the disk.

My "first" is not the worst case either: these files had been used shortly before. After a restart of the computer everything is slower, and I did not measure that. When you compare two versions of a program, compare second runs with second runs.

**Not measured:** how long the real window takes to open. The display of my machine was off, and then macOS opens no window. The row "graphics card, no window" is the nearest thing I have. Your terminal shows the real value: see below.

## The code

```text
src/
  laps.h, laps.c     <- new: the lap clock
  meter.h, meter.c   <- changed: laps in the terminal and in the panel
  game.c             <- changed: marks the end of every part
tools/
  loadtime.c         <- new: the measurement
tests/
  laps_test.c        <- new
Makefile             <- changed: one more tool for make measure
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
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF` |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |

```c
// src/laps.h
#ifndef LAPS_H
#define LAPS_H

// Most laps of one measurement.
#define LAP_MAX 8

/**
 * @brief A row of laps
 */
typedef struct {
  const char *name[LAP_MAX]; // What was done.
  float ms[LAP_MAX];         // How long it took in milliseconds.
  int count;                 // Laps stored.
  double last;               // Clock at the end of the last lap.
} laps_t;

/**
 * @brief Forget all laps and start the clock
 *
 * @param l laps
 * @param now clock in milliseconds
 * @return none
 */
void laps_start(laps_t *l, double now);

/**
 * @brief End a lap, the next one begins at the same moment
 *
 * When all places are taken, the time is added to the last lap.
 *
 * @param l laps
 * @param name what was done, must stay valid
 * @param now clock in milliseconds
 * @return length of the lap in milliseconds
 */
float laps_mark(laps_t *l, const char *name, double now);

/**
 * @brief Sum of all laps
 *
 * @param l laps
 * @return milliseconds
 */
float laps_total(const laps_t *l);

#endif // LAPS_H
```

```c
// src/laps.c
#include "laps.h"

void laps_start(laps_t *l, double now) { *l = (laps_t){.last = now}; }

float laps_mark(laps_t *l, const char *name, double now) {
  float ms = (float)(now - l->last);
  int i = l->count < LAP_MAX ? l->count++ : LAP_MAX - 1;
  l->name[i] = name, l->ms[i] += ms, l->last = now;
  return ms;
}

float laps_total(const laps_t *l) {
  float total = 0.0f;
  for (int i = 0; i < l->count; ++i)
    total += l->ms[i];
  return total;
}
```

```c
// src/meter.h
#ifndef METER_H
#define METER_H

/**
 * @brief Remember the length of one frame
 *
 * @param ms milliseconds
 * @return none
 */
void meter_frame(float ms);

/**
 * @brief Start to measure a loading
 *
 * @param none
 * @return none
 */
void meter_load(void);

/**
 * @brief End one part of the loading and tell the terminal how long it took
 *
 * @param name what was loaded, must stay valid
 * @return none
 */
void meter_loaded(const char *name);

/**
 * @brief Show the panel, or hide it again
 *
 * @param none
 * @return none
 */
void meter_toggle(void);

/**
 * @brief Draw the panel when it is shown
 *
 * @param none
 * @return none
 */
void meter_draw(void);

#endif // METER_H
```

```c
// src/meter.c
#include "meter.h"
#include "frametime.h"
#include "laps.h"
#include "memuse.h"
#include "panel.h"
#include "raylib.h"
#include "stopwatch.h"

// Frame times of the last seconds.
static frametime_t frames;
// Parts of the last loading.
static laps_t loading;
// True while the panel is shown.
static bool shown;

void meter_frame(float ms) { frametime_add(&frames, ms); }

void meter_load(void) { laps_start(&loading, watch_ms()); }

void meter_loaded(const char *name) {
  float ms = laps_mark(&loading, name, watch_ms());
  TraceLog(LOG_INFO, "LOAD: %s %.1f ms", name, ms);
}

void meter_toggle(void) { shown = !shown; }

/**
 * @brief Write the frame times
 *
 * @param none
 * @return none
 */
static void draw_pace(void) {
  pace_t p = frametime_pace(&frames);
  panel_line(TextFormat("frame %.1f ms, %.0f per second", p.average,
                        pace_rate(p.average)));
  panel_line(TextFormat("slow %.1f ms, worst %.1f ms", p.slow, p.worst));
}

/**
 * @brief Write the memory
 *
 * @param none
 * @return none
 */
static void draw_memory(void) {
  panel_line(TextFormat("memory %.1f MB at most", memuse_mb(memuse_peak())));
}

/**
 * @brief Write the parts of the last loading
 *
 * @param none
 * @return none
 */
static void draw_loading(void) {
  for (int i = 0; i < loading.count; ++i)
    panel_line(TextFormat("load %s %.1f ms", loading.name[i], loading.ms[i]));
}

void meter_draw(void) {
  if (!shown)
    return;
  panel_begin();
  draw_pace();
  draw_memory();
  draw_loading();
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
#include "meter.h"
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
  meter_load();
  running = flow_enter(&flow, &sim);
  meter_loaded("level");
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
  meter_draw();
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
 * @brief Open the window
 *
 * @param none
 * @return none
 */
static void open_window(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, VERSION_TITLE), SetExitKey(KEY_NULL);
  meter_loaded("window");
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  meter_load(), open_window();
  bool ok = audio_load();
  ok = polish_load() && ok, meter_loaded("sounds");
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  meter_loaded("pictures"), load_options();
  return meter_loaded("options"), ok;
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

/**
 * @brief Remember the length of the last frame and look at the F3 key
 *
 * @param none
 * @return none
 */
static void measure(void) {
  meter_frame(GetFrameTime() * 1000.0f);
  if (IsKeyPressed(KEY_F3) && !waiting)
    meter_toggle();
}

int game_run(void) {
  bool ok = running = start();
  shell_go(&shell, SCR_TITLE);
  while (running && !WindowShouldClose())
    measure(), update(), update_cursor(), draw();
  stop();
  return ok ? 0 : 1;
}
```

```c
// tools/loadtime.c
#include "audio.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "hud.h"
#include "laps.h"
#include "polish_draw.h"
#include "sprites.h"
#include "stopwatch.h"
#include "textfile.h"
#include "world.h"
#include <stdio.h>

// How often every level is loaded.
#define TIMES 101

// Level in play.
static sim_t sim;
// Text of a map.
static char text[512 * 1024];
// A map.
static tiled_map_t map;

/**
 * @brief Read the text of a map
 *
 * @param path file
 * @return none
 */
static void read_text(const char *path) { file_read(path, text, sizeof(text)); }

/**
 * @brief Turn the text that was read last into a map
 *
 * @param path not used
 * @return none
 */
static void parse(const char *path) { (void)path, tiled_load(&map, text); }

/**
 * @brief Load a level completely, as the game does
 *
 * @param path file
 * @return none
 */
static void load(const char *path) { sim_load(&sim, path, 1); }

/**
 * @brief Repeat some work and return the time in the middle
 *
 * @param work work
 * @param path file
 * @return median in milliseconds
 */
static float middle(void (*work)(const char *), const char *path) {
  float ms[TIMES];
  for (int i = 0; i < TIMES; ++i) {
    double start = watch_ms();
    work(path), ms[i] = (float)(watch_ms() - start);
  }
  return pace_of(ms, TIMES), ms[TIMES / 2];
}

/**
 * @brief Measure one level
 *
 * @param s level of the campaign
 * @return none
 */
static void level(const stage_t *s) {
  double start = watch_ms();
  load(s->file);
  float first = (float)(watch_ms() - start), all = middle(load, s->file);
  float read = middle(read_text, s->file), turn = middle(parse, s->file);
  printf("%-14s %8.2f %8.2f %8.2f %8.2f\n", s->name, first, read, turn, all);
}

/**
 * @brief Load every sound once more while the sound device is already open
 *
 * @param none
 * @return none
 */
static void decode(void) {
  FilePathList l = LoadDirectoryFilesEx("assets/sfx", ".ogg", false);
  for (unsigned i = 0; i < l.count; ++i)
    UnloadSound(LoadSound(l.paths[i]));
  UnloadDirectoryFiles(l);
}

/**
 * @brief Load the sounds with the sound device, and then without it
 *
 * @param l laps
 * @return true on success
 */
static bool sounds(laps_t *l) {
  bool ok = audio_load();
  ok = polish_load() && ok;
  laps_mark(l, "sound device and sounds", watch_ms());
  return decode(), laps_mark(l, "only the sounds, again", watch_ms()), ok;
}

/**
 * @brief Load sounds and pictures as the game does, lap by lap
 *
 * @param l laps
 * @return true on success
 */
static bool start_up(laps_t *l) {
  laps_start(l, watch_ms());
  bool ok = canvas_open();
  laps_mark(l, "graphics card, no window", watch_ms());
  ok = sounds(l) && ok;
  ok = ok && world_load() && sprites_load() && hud_load(), canvas_wait();
  return laps_mark(l, "pictures", watch_ms()), ok;
}

/**
 * @brief Print laps
 *
 * @param l laps
 * @return none
 */
static void print(const laps_t *l) {
  for (int i = 0; i < l->count; ++i)
    printf("%-26s %8.1f\n", l->name[i], l->ms[i]);
  printf("%-26s %8.1f\n", "together", laps_total(l));
}

/**
 * @brief Print the start and then all levels
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  laps_t l;
  bool ok = start_up(&l);
  print(&l), puts("\nlevel             first     read    parse    whole");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    level(&CAMPAIGN[i]);
  return audio_unload(), !ok;
}
```

```c
// tests/laps_test.c
#include "campaign.h"
#include "laps.h"
#include "sim.h"
#include "stopwatch.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Longest time a level may need to load, in milliseconds.
#define LEVEL_LIMIT 500.0f

// Level in play.
static sim_t sim;

/**
 * @brief Each lap begins where the last one ended
 *
 * @param none
 * @return none
 */
static void test_laps(void) {
  laps_t l;
  laps_start(&l, 1000.0), assert(laps_total(&l) == 0.0f);
  assert(laps_mark(&l, "window", 1150.0) == 150.0f);
  assert(laps_mark(&l, "sounds", 1180.0) == 30.0f);
  assert(l.count == 2 && laps_total(&l) == 180.0f);
  assert(strcmp(l.name[1], "sounds") == 0 && l.ms[0] == 150.0f);
}

/**
 * @brief Too many laps lose no time
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  laps_t l;
  laps_start(&l, 0.0);
  for (int i = 1; i <= LAP_MAX + 3; ++i)
    laps_mark(&l, "lap", i);
  assert(l.count == LAP_MAX && l.ms[LAP_MAX - 1] == 4.0f);
  assert(laps_total(&l) == (float)(LAP_MAX + 3));
}

/**
 * @brief A new start forgets the old laps
 *
 * @param none
 * @return none
 */
static void test_restart(void) {
  laps_t l;
  laps_start(&l, 0.0), laps_mark(&l, "old", 70.0), laps_start(&l, 100.0);
  assert(l.count == 0 && laps_mark(&l, "new", 101.0) == 1.0f);
  assert(laps_total(&l) == 1.0f);
}

/**
 * @brief Every level loads within the limit, also on a slow computer
 *
 * @param none
 * @return none
 */
static void test_levels(void) {
  laps_t l;
  laps_start(&l, watch_ms());
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    assert(sim_load(&sim, CAMPAIGN[i].file, 1));
    assert(laps_mark(&l, CAMPAIGN[i].name, watch_ms()) < LEVEL_LIMIT);
  }
}

int main(void) {
  test_laps(), test_full(), test_restart(), test_levels();
  puts("load time: every test passed");
  return 0;
}
```

In the `Makefile` the list of measuring tools grows again:

```make
MEASURE := build/frames build/memory build/loadtime
```

## Build and run

```sh
make run
make test
make measure
```

The game now writes its own laps between the other messages of raylib. Look for lines that begin with `INFO: LOAD:`. There you find the missing number for the window.

```sh
make run | grep LOAD
```

I ran the real start of the game with only the window functions replaced by a texture, and it printed:

```text
INFO: LOAD: window 31.7 ms
INFO: LOAD: sounds 122.3 ms
INFO: LOAD: pictures 10.9 ms
INFO: LOAD: options 0.2 ms
INFO: LOAD: level 0.2 ms
```

Your "window" line will be different, because yours is a real one. `make test` adds:

```text
load time: every test passed
```

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `laps_start`

It empties the list and stores the clock. `*l = (laps_t){.last = now}` sets every other field to zero. Both functions get the time as a parameter instead of asking for it. That is what makes them testable: a test can claim any time it likes.

### `laps_mark`

It calculates the lap: `now - l->last`, for example 1180 - 1150 = 30. Then it stores name and time and moves `last` forward. The list has eight places. When it is full, the time is added to the last lap, so the sum stays right.

### `laps_total`

It adds all laps: 150 + 30 = 180.

### `meter_load` and `meter_loaded`

They connect the laps with the real clock. `meter_loaded` also writes the line for the terminal. `TraceLog` is raylib's function for messages, and `LOG_INFO` is the level that is shown by default.

### `draw_loading` in `meter.c`

It adds one line to the panel for each lap of the last loading. While you play, that is the level.

### `open_window`, `start` and `enter_level` in `game.c`

`start` was one block. Now `open_window` is its own function, and after window, sounds, pictures and options a lap ends. `enter_level` measures the loading of a level.

### `read_text`, `parse` and `load` in `tools/loadtime.c`

Three jobs with the same shape: they get a path and return nothing. Because of that `middle` can measure any of them.

### `middle`

It does a job 101 times and returns the median. `pace_of` sorts the list as a side effect, and place 101 / 2 = 50 is the middle one: fifty runs were faster, fifty slower. One disturbed run cannot move the median, but it would move an average.

### `level`, `decode`, `sounds`, `start_up` and `print`

`level` measures the first loading by itself and then the medians. `decode` loads all sounds without opening the device. `sounds` and `start_up` do what the game does and mark laps. `print` shows them.

## Under the hood

- **Why is parsing the slowest part of a level?** The file is text. For every one of the 1408 cells of The Pit, in four layers, the program reads digits, finds commas and builds a tree of values. Then it goes through that tree once more. It is a lot of work, and still only a quarter of a millisecond.
- **Where is the time for the pictures?** Unpacking a PNG and copying 24 MB to the graphics card takes 12.6 ms here. That is about 2 GB per second.
- **Why can the game show nothing before the window lap ends?** There is no place to show it yet. If the later laps were long, we would draw one picture with the word "Loading" right after the window opens.
- **Try again.** It loads the whole level from the file. It would be faster to keep a copy in memory, and it would be one more thing that can be wrong. 0.3 ms does not justify it.

## Testing

`tests/laps_test.c` opens no window. It checks:

- the laps from the table above: 150 and 30, together 180
- with too many laps no time is lost
- a new start forgets the old laps
- every real level loads in less than 500 ms

The last limit is a thousand times larger than what I measured, on purpose. Tests also run on slow computers and with checking tools. A test that fails because somebody else is using the processor teaches people to ignore it.

I broke it: when `laps_mark` forgot to move `last`, the second lap became 180 instead of 30, and the test failed.

## Common mistakes

- **Improving the part you like best.** Improve the longest one, or none.
- **Measuring only the second run.** Your player starts the game for the first time.
- **Setting tight time limits in tests.** They fail on slow computers and prove nothing.
- **Blaming the files.** Here the sound device needs more time than all pictures and sounds together.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You can say what your computer needs for window, sounds and pictures.
- You can explain why laps have no gaps between them.
- You can explain why the median is better than the average here.
- You can defend the decision not to change anything.

## Exercises

1. The clock shows 40, 65, 65 and 90. How long are the three laps, and what is their sum?
2. Sort 9, 2, 100, 3, 4. What are median and average?
3. Measure the options separately from the keys.
4. Suppose parsing took a hundred times longer. How would The Pit feel, and what would you do?

## Answers

1. 25, 0 and 25, together 50. A lap of 0 is fine.
2. Sorted: 2, 3, 4, 9, 100. The median is 4, the average 118 / 5 = 23.6. One slow run ruined the average.
3. In `load_options` call `meter_loaded("settings")` between the two lines, and rename the last lap to "keys".
4. 26 ms, one or two pictures. You would see a tiny jerk behind a black screen. Still no reason to act. At a thousand times, 260 ms, a loading screen would be polite.

## What you learned

- Laps divide a job without gaps, and their sum proves it.
- The first time and the second time are two different questions.
- The median ignores a disturbed run.
- Deciding to change nothing is a result, when a measurement supports it.

## Next

[Lesson 0xE3 - Frame Budget](chapter-0xE3-frame-budget.md): back to the running game, where every frame has a fixed amount of time to spend.
