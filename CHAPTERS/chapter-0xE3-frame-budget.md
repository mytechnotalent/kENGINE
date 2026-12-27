# Lesson 0xE3 - Frame Budget

> **Before you start:** [Lesson 0xE2 - Load Time](chapter-0xE2-load-time.md)
>
> **Goal:** a frame has a fixed amount of time to spend, like pocket money. We divide it into updating, drawing and waiting, show in the running game how much is used, and find out what happens when the money is gone. By the end you will be able to calculate a budget for any screen and explain why a slow game can get slower and slower.
>
> **Files:** [`lessons/0xE3-frame-budget/`](../lessons/0xE3-frame-budget/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE2` (load time) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| budget | an amount you may spend, here milliseconds per frame |
| refresh rate | how often a screen shows a new picture in one second |
| share | the part of the budget that something needs, in percent |
| vsync | the picture is handed over exactly when the screen starts a new one |
| step | one move of the simulation, always 1/60 of a second |
| to catch up | to run several steps in one frame after a delay |

## How much is there to spend?

The screen sets the budget. It shows a new picture in a fixed rhythm, and whoever is not ready misses the beat.

| Screen | Budget per frame |
| --- | --- |
| 60 per second | 1000 / 60 = 16.7 ms |
| 120 per second | 1000 / 120 = 8.3 ms |
| 240 per second | 1000 / 240 = 4.2 ms |

With vsync there is no "a little too late". If the work takes 17 ms on a screen with 60 pictures per second, the picture misses its turn and waits for the next one. It appears after 33.3 ms. One millisecond too much costs a whole beat.

## Where does it go?

We divide every frame into three parts, with the lap idea from the last lesson:

```text
|update|  draw  |                wait                 |
0     1.0      3.5                                  16.7 ms
```

- **update:** read the keys and run the simulation steps
- **draw:** describe the picture for the graphics card
- **wait:** hand it over and sleep until the screen is ready

In this picture the work is 1.0 + 2.5 = 3.5 ms. The share is 3.5 / 16.7 = 21%. The same work on a screen with 120 pictures per second is 42%. The frame time from `0xE0` would show 16.7 ms in both a lazy and an almost overloaded game. The share tells them apart. That is why the panel now shows both.

## What I measured

`tools/shares.c` lets the bot play and measures the parts. Instead of waiting for a screen, it waits until the graphics card is done. The machine is a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026. Average times are in milliseconds:

```text
level             step    draw    card    slow   of 60  of 240
The Gatehouse   0.0023  0.0969  0.3147  0.4840    2.9%   11.6%
The Cisterns    0.0029  0.1349  0.3086  0.5120    3.1%   12.3%
The Foundry     0.0033  0.1532  0.3132  0.5410    3.2%   13.0%
The Archive     0.0026  0.2275  0.3220  0.6210    3.7%   14.9%
The Pit         0.0031  0.2056  0.3235  0.6030    3.6%   14.5%
The Warden      0.0024  0.1359  0.3142  0.5250    3.2%   12.6%
slowest step 0.0170 ms, 5 are 0.5% of a frame
```

- **step:** the whole simulation, with all enemies, needs about 0.003 ms.
- **draw:** up to 0.23 ms, a hundred times as much as a step. It grows with the level: The Archive has the most walls.
- **card:** about 0.31 ms, nearly the same everywhere. The number of pixels is the same everywhere too.
- **slow:** everything together in a slow frame. At most 3.7% of a budget at 60 pictures per second, and 14.9% at 240.

So this game would fit even on the fastest screens, on this machine. On a computer ten times slower it would need 37% at 60 pictures per second. That is still fine, and it is a good reason to know the number before somebody asks.

**Not measured:** the status bar, menus and the real waiting for the screen. For that a window is needed, and the display of my machine was off. The panel in the game shows it to you.

## When the money is gone

Our simulation always moves in steps of 1/60 second. If a frame took 50 ms, three steps are missing, and the next frame runs all three. That is catching up, with the ticker from `0x0B`.

Now imagine that one step needs 20 ms of work. In 20 ms of real time, 1.2 steps become due. The computer can never catch up. Each frame has more to do than the last one, takes longer, and leaves even more for the next. This is called the spiral of death.

Two things protect us:

1. `MAX_TICKS` in `game.c` allows at most five steps per frame. If the computer is too slow, the game runs in slow motion. It does not freeze.
2. A step is cheap. Our slowest one of 23,014 took 0.017 ms. Five of them are 0.5% of a frame.

The spiral starts when one step needs more than 16.7 ms. Our slowest is about a thousand times below that.

## The code

```text
src/
  budget.h, budget.c   <- new: the three parts and the share
  meter.h, meter.c     <- changed: measures the parts, two more lines
  game.c               <- changed: says when a part ends
tools/
  shares.c             <- new: the measurement
tests/
  budget_test.c        <- new
Makefile               <- changed: one more tool for make measure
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
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |

```c
// src/budget.h
#ifndef BUDGET_H
#define BUDGET_H

/**
 * @brief Parts of a frame
 */
typedef enum {
  PART_UPDATE, // Keys and simulation steps.
  PART_DRAW,   // Describing the picture for the graphics card.
  PART_WAIT,   // Handing it over and waiting for the screen.
  PART_COUNT,  // Number of parts.
} part_t;

/**
 * @brief Time spent in one frame
 */
typedef struct {
  float ms[PART_COUNT]; // Milliseconds per part.
  double last;          // Clock at the end of the last part.
} budget_t;

/**
 * @brief Begin a frame
 *
 * @param b budget
 * @param now clock in milliseconds
 * @return none
 */
void budget_start(budget_t *b, double now);

/**
 * @brief Give the time since the last call to a part
 *
 * @param b budget
 * @param p part that has ended
 * @param now clock in milliseconds
 * @return none
 */
void budget_end(budget_t *b, part_t p, double now);

/**
 * @brief Time of the frame without the waiting
 *
 * @param b budget
 * @return milliseconds
 */
float budget_work(const budget_t *b);

/**
 * @brief Time one frame may take
 *
 * @param rate frames per second, above 0
 * @return milliseconds
 */
float budget_limit(int rate);

/**
 * @brief Part of the budget that some work needs
 *
 * @param ms milliseconds of work
 * @param rate frames per second, above 0
 * @return percent, more than 100 when the work does not fit
 */
float budget_share(float ms, int rate);

#endif // BUDGET_H
```

```c
// src/budget.c
#include "budget.h"

void budget_start(budget_t *b, double now) { *b = (budget_t){.last = now}; }

void budget_end(budget_t *b, part_t p, double now) {
  b->ms[p] += (float)(now - b->last);
  b->last = now;
}

float budget_work(const budget_t *b) {
  return b->ms[PART_UPDATE] + b->ms[PART_DRAW];
}

float budget_limit(int rate) { return 1000.0f / (float)rate; }

float budget_share(float ms, int rate) {
  return 100.0f * ms / budget_limit(rate);
}
```

```c
// src/meter.h
#ifndef METER_H
#define METER_H

#include "budget.h"

/**
 * @brief Remember the length of the last frame and begin a new one
 *
 * @param ms milliseconds
 * @return none
 */
void meter_frame(float ms);

/**
 * @brief End one part of the frame
 *
 * @param p part
 * @return none
 */
void meter_part(part_t p);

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

// Rate the budget is made for, in frames per second.
#define RATE 60

// Frame times of the last seconds.
static frametime_t frames;
// Parts of the current frame.
static budget_t budget;
// Work of the last frames.
static frametime_t work;
// Parts of the last loading.
static laps_t loading;
// True while the panel is shown.
static bool shown;

void meter_frame(float ms) {
  frametime_add(&frames, ms), frametime_add(&work, budget_work(&budget));
  budget_start(&budget, watch_ms());
}

void meter_part(part_t p) { budget_end(&budget, p, watch_ms()); }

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
 * @brief Write how much of the budget the work needs
 *
 * @param none
 * @return none
 */
static void draw_budget(void) {
  pace_t p = frametime_pace(&work);
  panel_line(TextFormat("work %.2f ms, %.0f%% of %.1f ms", p.average,
                        budget_share(p.average, RATE), budget_limit(RATE)));
  panel_line(TextFormat("slow work %.2f ms, worst %.2f ms", p.slow, p.worst));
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
  panel_begin(), draw_pace(), draw_budget();
  draw_memory(), draw_loading();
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
#include "rlgl.h"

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
static void update_screen(void) {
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
  BeginDrawing(), ClearBackground(BLACK);
  draw_game(), draw_screen(), meter_draw();
  rlDrawRenderBatchActive(), meter_part(PART_DRAW);
  EndDrawing(), meter_part(PART_WAIT);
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
 * @brief Everything that happens before the picture is drawn
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_screen(), update_cursor();
  meter_part(PART_UPDATE);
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
    measure(), update(), draw();
  stop();
  return ok ? 0 : 1;
}
```

```c
// tools/shares.c
#include "budget.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <math.h>
#include <stdio.h>

// Most steps the game takes in one frame.
#define STEPS 5

// Times per part in milliseconds, and their sum.
static float part[PART_COUNT][REPLAY_MAX], work[REPLAY_MAX];
// Slowest simulation step of all levels.
static float slowest;

/**
 * @brief Play and draw one step, and measure its parts
 *
 * @param c command of the bot
 * @return times of the parts, PART_WAIT is the waiting for the graphics card
 */
static budget_t frame(const cmd_t *c) {
  budget_t b;
  budget_start(&b, watch_ms()), sim_tick(replay_sim(), c);
  budget_end(&b, PART_UPDATE, watch_ms()), replay_draw();
  budget_end(&b, PART_DRAW, watch_ms()), canvas_wait();
  return budget_end(&b, PART_WAIT, watch_ms()), b;
}

/**
 * @brief Store the parts of one frame
 *
 * @param n frame number
 * @param b times of the parts
 * @return none
 */
static void store(int n, budget_t b) {
  for (int i = 0; i < PART_COUNT; ++i)
    part[i][n] = b.ms[i];
  work[n] = budget_work(&b) + b.ms[PART_WAIT];
  slowest = fmaxf(slowest, b.ms[PART_UPDATE]);
}

/**
 * @brief Let the bot play a level
 *
 * @param level number in the campaign
 * @return number of frames
 */
static int play(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    store(n, frame(&c));
  return n;
}

/**
 * @brief Print a time and the share of the budget it needs
 *
 * @param ms milliseconds
 * @return none
 */
static void shares(float ms) {
  float slow = budget_share(ms, 60), fast = budget_share(ms, 240);
  printf(" %7.4f %6.1f%% %6.1f%%\n", ms, slow, fast);
}

/**
 * @brief Measure one level, print every part and the shares
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool measure(int level) {
  int n = play(level);
  printf("%-14s", CAMPAIGN[level].name);
  for (int i = 0; i < PART_COUNT; ++i)
    printf(" %7.4f", pace_of(part[i], n).average);
  shares(pace_of(work, n).slow);
  return replay_sim()->status == SIM_DONE;
}

/**
 * @brief Print what the most expensive catching up costs
 *
 * @param none
 * @return none
 */
static void catch_up(void) {
  printf("slowest step %.4f ms, %d are %.1f%% of a frame\n", slowest, STEPS,
         budget_share(STEPS * slowest, 60));
}

/**
 * @brief Print the parts of all levels and the most expensive catching up
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  puts("level             step    draw    card    slow   of 60  of 240");
  bool ok = canvas_open() && world_load() && sprites_load();
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = measure(i);
  return catch_up(), !ok;
}
```

```c
// tests/budget_test.c
#include "budget.h"
#include "campaign.h"
#include "sim.h"
#include "stopwatch.h"
#include "ticker.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

// Most steps the game takes in one frame.
#define STEPS 5
// Steps played for the measurement.
#define TICKS 600

// Level in play.
static sim_t sim;

/**
 * @brief Whether two times are equal up to a rounding error
 *
 * @param a first time
 * @param b second time
 * @return true when they are close
 */
static bool near(float a, float b) { return fabsf(a - b) < 0.01f; }

/**
 * @brief Every moment of a frame belongs to exactly one part
 *
 * @param none
 * @return none
 */
static void test_parts(void) {
  budget_t b;
  budget_start(&b, 500.0), budget_end(&b, PART_UPDATE, 501.0);
  budget_end(&b, PART_DRAW, 503.5), budget_end(&b, PART_WAIT, 516.5);
  assert(b.ms[PART_UPDATE] == 1.0f && b.ms[PART_DRAW] == 2.5f);
  assert(b.ms[PART_WAIT] == 13.0f && budget_work(&b) == 3.5f);
  budget_start(&b, 516.5), assert(budget_work(&b) == 0.0f);
}

/**
 * @brief The budget of common screens
 *
 * @param none
 * @return none
 */
static void test_limits(void) {
  assert(near(budget_limit(60), 16.67f) && near(budget_limit(120), 8.33f));
  assert(near(budget_share(3.5f, 60), 21.0f));
  assert(near(budget_share(3.5f, 120), 42.0f));
  assert(near(budget_share(20.0f, 60), 120.0f));
}

/**
 * @brief After a pause of two seconds the game catches up STEPS steps only
 *
 * @param none
 * @return none
 */
static void test_catch_up(void) {
  ticker_t t;
  ticker_init(&t, SIM_DT);
  assert(ticker_update(&t, 2.0f, STEPS) == STEPS);
  assert(ticker_update(&t, SIM_DT, STEPS) <= STEPS);
}

/**
 * @brief STEPS steps fit into one frame, also on a slow computer
 *
 * @param none
 * @return none
 */
static void test_steps_fit(void) {
  assert(sim_load(&sim, CAMPAIGN[4].file, 2));
  double start = watch_ms();
  for (int i = 0; i < TICKS; ++i)
    sim_tick(&sim, &(cmd_t){.forward = 1.0f, .turn = 0.01f, .fire = true});
  float ms = (float)(watch_ms() - start) / TICKS;
  assert(budget_share(STEPS * ms, 60) < 100.0f);
}

int main(void) {
  test_parts(), test_limits(), test_catch_up(), test_steps_fit();
  puts("frame budget: every test passed");
  return 0;
}
```

In the `Makefile` the list of measuring tools gets a second line. The backslash at the end of the first one says "this goes on":

```make
MEASURE := build/frames build/memory build/loadtime \
  build/shares
```

## Build and run

```sh
make run
make test
make measure
```

In the panel, look at the line that begins with "work". Then walk into the largest room you know and look again. `make test` adds:

```text
frame budget: every test passed
```

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `budget_start` and `budget_end`

`budget_start` clears all parts and stores the clock. `budget_end` gives the time since the last call to one part. With the clock at 501.0 and then at 503.5, `PART_DRAW` gets 2.5 ms. It adds with `+=`, so a part may come more than once in a frame.

### `budget_work`

Update and draw together, without the waiting: 1.0 + 2.5 = 3.5.

### `budget_limit` and `budget_share`

1000 / 60 = 16.67. The share is 100 * 3.5 / 16.67 = 21.0. For 20 ms it is 120, and more than 100 means: does not fit.

### `meter_frame` and `meter_part` in `meter.c`

A new frame begins, so `meter_frame` first stores what the last one needed and then starts a new budget. `work` is a second ring of 240 values like `frames`. `meter_part` passes the end of a part on together with the clock.

### `draw_budget`

It writes the average, its share of 16.7 ms, and the slow and the worst value. `%%` in a format prints one percent sign.

### `update`, `update_screen` and `draw` in `game.c`

What was called `update` is now `update_screen`. The new `update` calls it, takes care of the mouse pointer, and ends the first part. In `draw` there is a new call: `rlDrawRenderBatchActive`. raylib collects drawing orders in a list and sends them when the list is full or the frame ends. We send them ourselves, so that this work counts as drawing and not as waiting. `EndDrawing` then only hands over and waits.

### `frame`, `store` and `play` in `tools/shares.c`

`frame` measures one step of the bot in three parts. `store` keeps them for the statistics and remembers the slowest step. `play` repeats that for a level.

### `shares`, `measure` and `catch_up`

`measure` prints the averages, `shares` the percentages for the slow frame. We judge the slow frame and not the average, because a budget has to work on bad days too. `catch_up` prints the last line: 5 * 0.017 = 0.085 ms, and 0.085 / 16.7 is 0.5%.

## Under the hood

- **The parts overlap in reality.** While the graphics card fills the pixels of this picture, the processor already works on the next. In our tool they run one after the other, so "slow" is a little larger than what the game needs. For a budget that is the safe side.
- **Which one is the brake?** If the processor needs 5 ms and the card 20 ms, a faster processor changes nothing. Always ask which of the two is late. Here both have plenty of time.
- **Fewer pixels help the card only.** With half the width and half the height it has a quarter of the pixels. The column "draw" would stay as it is.
- **The panel is part of the drawing time.** It is drawn before the part ends. Hide it and the game does a little less.

## Testing

`tests/budget_test.c` opens no window. It checks:

- every moment of a made-up frame belongs to exactly one part
- a new frame starts at zero
- the budgets 16.67 and 8.33, and the shares 21, 42 and 120 percent
- after a pause of two seconds the game runs five steps and not 120
- five real steps of The Pit on "hard" fit into one frame

I broke it: when `budget_work` counted the waiting as work, the first check failed, 16.5 instead of 3.5.

## Common mistakes

- **Looking at the frame rate only.** With vsync it says 60 until the moment it says 30.
- **Counting the waiting.** Then every game seems to use 100%.
- **Spending the whole budget.** Leave room. Other programs run too, and other computers are slower.
- **Unlimited catching up.** Without a limit one long pause becomes the spiral of death.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You can calculate the budget for 144 pictures per second.
- You can explain why 17 ms of work can cost 33 ms.
- You know the share on your computer.
- You can explain the spiral of death with your own numbers.

## Exercises

1. Budget and share for 2 ms of work at 144 pictures per second?
2. One step needs 10 ms, drawing 4 ms, the screen has 60 pictures per second. Does it fit? What if one frame has to run two steps?
3. Show the update time and the drawing time separately in the panel.
4. Set `MAX_TICKS` to 1 and play. When would you notice it?

## Answers

1. 1000 / 144 = 6.94 ms. The share is 2 / 6.94 = 29%.
2. 14 ms fit into 16.7. With two steps it is 24 ms, the picture misses a beat, and the next frame has two steps to run again. The game never gets out of this, so it does not fit after all.
3. Keep one `frametime_t` for each part in `meter.c`, add the values of `budget.ms` in `meter_frame`, and write two lines.
4. Only when a frame takes longer than 1/60 second. Then the game runs slower than real time instead of catching up.

## What you learned

- The screen sets the budget: 1000 divided by its rate.
- Work is what counts, the waiting is free.
- Missing a beat by a little costs a whole beat.
- A simulation step must be much shorter than the time it stands for.
- In this game the drawing of the walls needs most of the processor's time.

## Next

[Lesson 0xE4 - Profiling](chapter-0xE4-profiling.md): we know that drawing is the largest part, and now we look inside.
