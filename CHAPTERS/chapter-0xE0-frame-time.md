# Lesson 0xE0 - Frame Time

> **Before you start:** [Lesson 0xDF - Credits](chapter-0xDF-credits.md)
>
> **Goal:** the game is complete, so now we ask how fast it is. A number like "60 frames per second" hides the moments that hurt. We build a stopwatch, look at frame times instead of averages alone, show them in the running game with `F3`, and measure the whole campaign with a bot. By the end you will be able to say how long a frame takes, how bad the slow ones are, and how somebody else can repeat your measurement.
>
> **Files:** [`lessons/0xE0-frame-time/`](../lessons/0xE0-frame-time/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xDF` (credits) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| frame | one picture of the game, from reading the keys to showing it |
| frame time | how long one frame takes, in milliseconds |
| millisecond, ms | a thousandth of a second |
| frame rate | frames per second |
| average | the sum of all values divided by their number |
| percentile | a value that a given part of all values does not exceed |
| processor | the part of the computer that runs our C code |
| graphics card | the part that fills the pixels, on a Mac inside the same chip |
| context | the memory in which OpenGL keeps its state for one program |
| checksum | a short number calculated from many bytes; equal bytes give equal numbers |

## Milliseconds are better than frames per second

A game shows many still pictures one after the other. At 60 pictures per second each one has 1000 / 60 = 16.7 ms.

Frame rate and frame time say the same thing, but only one of them can be added up. Look at two frames, one of 10 ms and one of 40 ms:

| Way to calculate | Result |
| --- | --- |
| average time | (10 + 40) / 2 = 25 ms, that is 1000 / 25 = 40 per second |
| average rate | (100 + 25) / 2 = 62.5 per second |

Two pictures in 50 ms are 40 pictures per second. The second row is wrong, because the short frame counts as much as the long one although less time passed. So we store times, calculate with times, and turn the result into a rate at the very end.

## The average hides the jerk

Imagine 100 frames. 99 of them take 10 ms and one takes 110 ms. You feel that one: the picture stands still for a tenth of a second. What do the numbers say?

- **average:** (99 * 10 + 110) / 100 = 11 ms. That looks perfect.
- **worst:** 110 ms. There it is.
- **slow:** 10 ms. This is the 99th percentile: sort all times and take number 99 of 100.

Why do we want "slow" when we have "worst"? Because one single bad frame may be chance. Another program woke up, for example. When two frames of a hundred are bad, the slow time shows it, and that is no longer chance. The three numbers together tell the story.

## Measuring without a person

If I play the level twice, I play it differently twice. For a comparison the work must be the same every time. We have somebody who can do that: the bot from `0xC5`. It plays all six levels in exactly the same way, 23,014 frames in total.

The program `tools/frames.c` lets it play, draws every frame, and measures. The thinking of the bot is not counted, because a real player does that part.

It also draws without a window. The picture goes into a texture in the memory of the graphics card, the same size as our window, 1280 by 720. That has two advantages. Nothing flashes on your screen, and nothing waits for the screen: we see the **work** of a frame, not the pause after it.

## What I measured

This is the output on a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026. Other programs were running at the same time.

```text
first picture: 2.7 ms
level          frames  average     slow    worst   picture
The Gatehouse    1728     0.40     0.46     1.67   fe6657fe
The Cisterns     3155     0.45     0.52     1.04   3e21b13c
The Foundry      3993     0.46     0.54     1.07   c825720c
The Archive      5412     0.54     0.61     1.14   3379d513
The Pit          5992     0.52     0.60     1.13   7a7a6eca
The Warden       2734     0.45     0.52     1.01   ba449ced
all times in milliseconds
```

A slow frame needs 0.61 ms of work. A frame at 60 per second has 16.7 ms. The game needs less than a twentieth of that on this machine. A second run gave the same averages within 0.01 ms.

Three honest limits belong to these numbers:

- They contain one simulation step, the level, the enemies and the items. They do **not** contain the status bar, the menus or the panel, because those ask for the size of a window.
- They are times on a fast computer. Yours will differ.
- The time from picture to picture on a real screen is **not** in this table. The display of my machine was off, and then macOS opens no window. You can measure it in ten seconds: see "Build and run".

## The code

```text
src/
  stopwatch.h, stopwatch.c   <- new: a steady clock
  frametime.h, frametime.c   <- new: average, slow and worst time
  panel.h, panel.c           <- new: lines of text over the picture
  meter.h, meter.c           <- new: connects them for the game
  game.c                     <- changed: measures every frame, F3
tools/
  canvas.h, canvas.c         <- new: draws without a window
  replay.h, replay.c         <- new: the bot plays the campaign
  frames.c                   <- new: the measurement
tests/
  frametime_test.c           <- new
Makefile                     <- changed: helpers for tools, make measure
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

```c
// src/stopwatch.h
#ifndef STOPWATCH_H
#define STOPWATCH_H

/**
 * @brief Milliseconds on a clock that never jumps
 *
 * Only the difference between two readings means something.
 *
 * @param none
 * @return milliseconds since an unknown moment
 */
double watch_ms(void);

#endif // STOPWATCH_H
```

```c
// src/stopwatch.c
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L // Linux shows clock_gettime only then.
#endif
#include "stopwatch.h"
#include <time.h>

double watch_ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1000000.0;
}
```

```c
// src/frametime.h
#ifndef FRAMETIME_H
#define FRAMETIME_H

// Frames remembered: 4 seconds at 60 frames per second.
#define FRAMES_KEPT 240

/**
 * @brief What a list of times says, in milliseconds
 */
typedef struct {
  float average; // Sum divided by count.
  float slow;    // 99 of 100 frames are not slower than this.
  float worst;   // The slowest frame.
} pace_t;

/**
 * @brief The last FRAMES_KEPT frame times
 */
typedef struct {
  float ms[FRAMES_KEPT]; // Times in milliseconds.
  int count;             // Times stored.
  int next;              // Place of the next one.
} frametime_t;

/**
 * @brief Remember one frame, and forget the oldest when all places are taken
 *
 * @param f frame times, all zero at the start
 * @param ms length of the frame in milliseconds
 * @return none
 */
void frametime_add(frametime_t *f, float ms);

/**
 * @brief Judge the remembered frames
 *
 * @param f frame times
 * @return average, slow and worst, all 0 without frames
 */
pace_t frametime_pace(const frametime_t *f);

/**
 * @brief Judge a list of times
 *
 * @param ms times, sorted by this function
 * @param n number of times
 * @return average, slow and worst, all 0 when n is 0
 */
pace_t pace_of(float *ms, int n);

/**
 * @brief Frames per second at a frame time
 *
 * @param ms milliseconds per frame
 * @return frames per second, 0 when ms is not positive
 */
float pace_rate(float ms);

#endif // FRAMETIME_H
```

```c
// src/frametime.c
#include "frametime.h"
#include <stdlib.h>
#include <string.h>

void frametime_add(frametime_t *f, float ms) {
  f->ms[f->next] = ms;
  f->next = (f->next + 1) % FRAMES_KEPT;
  f->count += f->count < FRAMES_KEPT;
}

/**
 * @brief Order for qsort: short times first
 *
 * @param a first time
 * @param b second time
 * @return negative when a is shorter
 */
static int shorter(const void *a, const void *b) {
  float x = *(const float *)a, y = *(const float *)b;
  return (x > y) - (x < y);
}

/**
 * @brief Add up a list
 *
 * @param ms times
 * @param n number of times
 * @return sum
 */
static double sum(const float *ms, int n) {
  double total = 0.0;
  for (int i = 0; i < n; ++i)
    total += ms[i];
  return total;
}

pace_t pace_of(float *ms, int n) {
  if (n <= 0)
    return (pace_t){0};
  qsort(ms, (size_t)n, sizeof(ms[0]), shorter);
  int rank = (n * 99 + 99) / 100;
  return (pace_t){(float)(sum(ms, n) / n), ms[rank - 1], ms[n - 1]};
}

pace_t frametime_pace(const frametime_t *f) {
  float copy[FRAMES_KEPT];
  memcpy(copy, f->ms, sizeof(copy));
  return pace_of(copy, f->count);
}

float pace_rate(float ms) { return ms > 0.0f ? 1000.0f / ms : 0.0f; }
```

```c
// src/panel.h
#ifndef PANEL_H
#define PANEL_H

/**
 * @brief Begin a new panel in the upper left corner
 *
 * @param none
 * @return none
 */
void panel_begin(void);

/**
 * @brief Draw one line below the last one
 *
 * @param text text
 * @return none
 */
void panel_line(const char *text);

#endif // PANEL_H
```

```c
// src/panel.c
#include "panel.h"
#include "raylib.h"

// Letter height and line height in pixels.
#define SIZE 20
#define LINE 24
// Width of the dark strip behind each line.
#define WIDTH 520

// Upper edge of the next line.
static int top;

void panel_begin(void) { top = 8; }

void panel_line(const char *text) {
  DrawRectangle(8, top, WIDTH, LINE, Fade(BLACK, 0.7f));
  DrawText(text, 14, top + 2, SIZE, LIME);
  top += LINE;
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
#include "panel.h"
#include "raylib.h"

// Frame times of the last seconds.
static frametime_t frames;
// True while the panel is shown.
static bool shown;

void meter_frame(float ms) { frametime_add(&frames, ms); }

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

void meter_draw(void) {
  if (!shown)
    return;
  panel_begin();
  draw_pace();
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
// tools/canvas.h
#ifndef CANVAS_H
#define CANVAS_H

#include "raylib.h"
#include <stdint.h>

// Size of the picture, the same as the window of the game.
#define CANVAS_W 1280
#define CANVAS_H_PX 720

/**
 * @brief Prepare the graphics card and the picture
 *
 * @param none
 * @return false when there is no graphics card to draw with
 */
bool canvas_open(void);

/**
 * @brief Start an empty picture seen through a camera
 *
 * @param c camera
 * @return none
 */
void canvas_begin(Camera3D c);

/**
 * @brief End the picture and send it to the graphics card
 *
 * @param none
 * @return none
 */
void canvas_end(void);

/**
 * @brief Wait until the graphics card has finished
 *
 * @param none
 * @return none
 */
void canvas_wait(void);

/**
 * @brief Copy the picture out of the graphics card
 *
 * @param none
 * @return picture, free it with UnloadImage
 */
Image canvas_copy(void);

/**
 * @brief Checksum of the picture
 *
 * @param none
 * @return CRC-32 of all pixels, equal for equal pictures
 */
uint32_t canvas_crc(void);

#endif // CANVAS_H
```

```c
// tools/canvas.c
#include "canvas.h"
#include "codec.h"
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include "rlgl.h"
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#include <dlfcn.h>
#endif

// The picture.
static RenderTexture2D target;

#ifdef __APPLE__
// Wishes for the graphics card: OpenGL 3.2 or newer, no software drawing.
static const CGLPixelFormatAttribute WISHES[] = {
    kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_3_2_Core,
    kCGLPFAAccelerated, (CGLPixelFormatAttribute)0};

/**
 * @brief Find an OpenGL function by its name
 *
 * @param name name
 * @return address, NULL when unknown
 */
static void *find(const char *name) { return dlsym(RTLD_DEFAULT, name); }

/**
 * @brief Make a context, which holds everything OpenGL remembers
 *
 * @param none
 * @return context, NULL when no graphics card fits the wishes
 */
static CGLContextObj make_context(void) {
  CGLPixelFormatObj format = NULL;
  CGLContextObj context = NULL;
  GLint count;
  CGLChoosePixelFormat(WISHES, &format, &count);
  return CGLCreateContext(format, NULL, &context) == 0 ? context : NULL;
}

/**
 * @brief Talk to the graphics card without any window
 *
 * @param none
 * @return true on success
 */
static bool connect_card(void) {
  CGLContextObj context = make_context();
  if (context == NULL)
    return false;
  CGLSetCurrentContext(context), rlLoadExtensions((void *)find);
  return rlglInit(CANVAS_W, CANVAS_H_PX), true;
}

void canvas_wait(void) { glFinish(); }
#else
/**
 * @brief Open a window that stays hidden
 *
 * @param none
 * @return true on success
 */
static bool connect_card(void) {
  SetConfigFlags(FLAG_WINDOW_HIDDEN);
  InitWindow(CANVAS_W, CANVAS_H_PX, "canvas");
  return IsWindowReady();
}

void canvas_wait(void) { UnloadImage(canvas_copy()); }
#endif

bool canvas_open(void) {
  SetTraceLogLevel(LOG_WARNING);
  if (!connect_card())
    return false;
  target = LoadRenderTexture(CANVAS_W, CANVAS_H_PX);
  return target.id != 0;
}

void canvas_begin(Camera3D c) {
  BeginTextureMode(target);
  ClearBackground(BLACK);
  BeginMode3D(c);
}

void canvas_end(void) { EndMode3D(), EndTextureMode(); }

Image canvas_copy(void) {
  Image i = LoadImageFromTexture(target.texture);
  ImageFlipVertical(&i);
  return i;
}

uint32_t canvas_crc(void) {
  Image i = canvas_copy();
  size_t bytes = (size_t)GetPixelDataSize(i.width, i.height, i.format);
  uint32_t crc = codec_crc(i.data, bytes);
  return UnloadImage(i), crc;
}
```

```c
// tools/replay.h
#ifndef REPLAY_H
#define REPLAY_H

#include "sim.h"

// Most frames of one level: ten minutes.
#define REPLAY_MAX 36000

/**
 * @brief Load a level for the bot on normal difficulty
 *
 * @param level number in the campaign, from 0
 * @return true on success
 */
bool replay_load(int level);

/**
 * @brief Ask the bot what to do next
 *
 * @param c receives the command
 * @return false when the level is over
 */
bool replay_think(cmd_t *c);

/**
 * @brief The level in play
 *
 * @param none
 * @return simulation, one step further after every sim_tick
 */
sim_t *replay_sim(void);

/**
 * @brief Draw the level from the eyes of the player on the canvas
 *
 * The graphics card may still be working when this returns.
 *
 * @param none
 * @return none
 */
void replay_draw(void);

#endif // REPLAY_H
```

```c
// tools/replay.c
#include "replay.h"
#include "bot.h"
#include "campaign.h"
#include "canvas.h"
#include "sprites.h"
#include "view.h"
#include "world.h"
#include <string.h>

// View angle of the game in degrees.
#define ANGLE 75.0f

// Level in play.
static sim_t sim;
// Player.
static bot_t bot;

bool replay_load(int level) {
  memset(&bot, 0, sizeof(bot));
  return sim_load(&sim, CAMPAIGN[level].file, 1);
}

bool replay_think(cmd_t *c) {
  bool on = sim.status == SIM_PLAYING && sim.tick < REPLAY_MAX;
  *c = on ? bot_think(&bot, &sim) : (cmd_t){0};
  return on;
}

sim_t *replay_sim(void) { return &sim; }

void replay_draw(void) {
  Camera3D c = view_camera(&sim, sim_eye(&sim), 1.0f, ANGLE);
  canvas_begin(c);
  world_draw(&sim.level, c.position), sprites_draw(&sim, c.position);
  canvas_end();
}
```

```c
// tools/frames.c
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <stdio.h>

// Frame whose picture gets a checksum.
#define SAMPLE 600

// Work of every frame in milliseconds.
static float work[REPLAY_MAX];

/**
 * @brief Draw a picture and wait until it is complete
 *
 * @param none
 * @return none
 */
static void picture(void) { replay_draw(), canvas_wait(); }

/**
 * @brief Play one step and draw it
 *
 * @param c command of the bot
 * @return milliseconds of work
 */
static float frame(const cmd_t *c) {
  double start = watch_ms();
  sim_tick(replay_sim(), c), picture();
  return (float)(watch_ms() - start);
}

/**
 * @brief Let the bot play a level
 *
 * The thinking of the bot is not counted, because a person needs none of it.
 *
 * @param level number in the campaign
 * @param crc receives the checksum of the picture at frame SAMPLE
 * @return number of frames
 */
static int play(int level, uint32_t *crc) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    work[n] = frame(&c), *crc = n == SAMPLE ? canvas_crc() : *crc;
  return n;
}

/**
 * @brief Measure one level and print a row
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool measure(int level) {
  uint32_t crc = 0;
  int n = play(level, &crc);
  pace_t p = pace_of(work, n);
  printf("%-14s %6d %8.2f %8.2f %8.2f   %08x\n", CAMPAIGN[level].name, n,
         p.average, p.slow, p.worst, (unsigned)crc);
  return replay_sim()->status == SIM_DONE;
}

/**
 * @brief Draw the first picture, which is slower than all others
 *
 * @param none
 * @return true when the level could be drawn
 */
static bool warm_up(void) {
  if (!canvas_open() || !world_load() || !sprites_load() || !replay_load(0))
    return false;
  double start = watch_ms();
  picture();
  return printf("first picture: %.1f ms\n", watch_ms() - start) > 0;
}

/**
 * @brief Measure all levels
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  bool ok = warm_up();
  puts("level          frames  average     slow    worst   picture");
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = measure(i);
  return puts(ok ? "all times in milliseconds" : "cannot measure"), !ok;
}
```

```c
// tests/frametime_test.c
#include "frametime.h"
#include "stopwatch.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

/**
 * @brief Whether two times are equal up to a rounding error
 *
 * @param a first time
 * @param b second time
 * @return true when they are close
 */
static int near(float a, float b) { return fabsf(a - b) < 0.001f; }

/**
 * @brief The stopwatch runs forward and measures a wait
 *
 * @param none
 * @return none
 */
static void test_watch(void) {
  double start = watch_ms(), last = start, now = start;
  for (; now - start < 5.0; now = watch_ms())
    assert(now >= last), last = now;
  assert(now - start < 5000.0);
}

/**
 * @brief 99 fast frames and one slow one: only the worst time shows it
 *
 * @param none
 * @return none
 */
static void test_hidden_jerk(void) {
  frametime_t f = {0};
  for (int i = 0; i < 100; ++i)
    frametime_add(&f, i == 40 ? 110.0f : 10.0f);
  pace_t p = frametime_pace(&f);
  assert(near(p.average, 11.0f) && near(p.slow, 10.0f));
  assert(near(p.worst, 110.0f));
}

/**
 * @brief Two slow frames in a hundred move the slow time
 *
 * @param none
 * @return none
 */
static void test_slow(void) {
  float ms[100];
  for (int i = 0; i < 100; ++i)
    ms[i] = i < 2 ? 50.0f : 10.0f;
  pace_t p = pace_of(ms, 100);
  assert(near(p.average, 10.8f) && near(p.slow, 50.0f));
}

/**
 * @brief Old frames are forgotten, and nothing is read before it was stored
 *
 * @param none
 * @return none
 */
static void test_ring(void) {
  frametime_t f = {0};
  assert(frametime_pace(&f).average == 0.0f);
  frametime_add(&f, 1000.0f), assert(near(frametime_pace(&f).worst, 1000.0f));
  for (int i = 0; i < FRAMES_KEPT; ++i)
    frametime_add(&f, 16.0f);
  assert(f.count == FRAMES_KEPT && near(frametime_pace(&f).worst, 16.0f));
}

/**
 * @brief Judging the frames leaves them in their order
 *
 * @param none
 * @return none
 */
static void test_untouched(void) {
  frametime_t f = {0};
  frametime_add(&f, 30.0f), frametime_add(&f, 20.0f);
  assert(near(frametime_pace(&f).average, 25.0f));
  assert(f.ms[0] == 30.0f && f.ms[1] == 20.0f);
}

/**
 * @brief The rate belongs to the average time, not to the average rate
 *
 * @param none
 * @return none
 */
static void test_rate(void) {
  float ms[2] = {10.0f, 40.0f};
  pace_t p = pace_of(ms, 2);
  assert(near(pace_rate(p.average), 40.0f));
  assert(near((pace_rate(10.0f) + pace_rate(40.0f)) / 2.0f, 62.5f));
  assert(near(pace_rate(16.0f), 62.5f) && pace_rate(0.0f) == 0.0f);
}

int main(void) {
  test_watch(), test_hidden_jerk(), test_slow();
  test_ring(), test_untouched(), test_rate();
  puts("frame time: every test passed");
  return 0;
}
```

```make
# Makefile
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0xE0 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable, and
# every file in tests/ and tools/ into a program in build/.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 26, 2026
# UPDATE DATE: December 26, 2026
# =============================================================

# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# raylib location: Homebrew on macOS, pkg-config elsewhere
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES := $(if $(RAYLIB),-I$(RAYLIB)/include,$(shell pkg-config --cflags raylib))
LDFLAGS := $(if $(RAYLIB),-L$(RAYLIB)/lib -lraylib,$(shell pkg-config --libs raylib)) -lm

# Sources; LIB is everything a test may use, without the window code
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
LIB := $(filter-out src/main.c src/game.c,$(SRC))

# Programs that are not the game. HELPERS are parts of every tool.
HELPERS := tools/canvas.c tools/replay.c
TESTS := $(patsubst tests/%.c,build/%,$(wildcard tests/*_test.c))
TOOLS := $(patsubst tools/%.c,build/%,$(filter-out $(HELPERS),$(wildcard tools/*.c)))
CANVAS_LIBS := $(if $(filter Darwin,$(shell uname -s)),-framework OpenGL)

# Tools that measure this computer; they need up to a minute
MEASURE := build/frames

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := kengine.exe
else
  BIN := kengine
endif

# Phony targets
.PHONY: all clean run test report measure

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools
build:
	mkdir -p build

# Test rule (no window is opened)
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Tool rule (no window is opened)
build/%: tools/%.c $(HELPERS) $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc -Itools $< $(HELPERS) $(LIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Test target: run every test
test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

# Report target: run every tool that does not measure
report: $(filter-out $(MEASURE),$(TOOLS))
	@for t in $^; do ./$$t || exit 1; done

# Measure target: how fast is the game on this computer?
measure: $(MEASURE)
	@for t in $(MEASURE); do ./$$t || exit 1; done

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
```

## Build and run

```sh
make run
make test
make measure
```

Press `F3` in a level. The first line shows the real time from picture to picture on your screen, the second line the slow and the worst one. This is the measurement that is missing above. On a screen with 60 pictures per second I expect about 16.7 ms, because the game waits for the screen, but please trust your panel and not my expectation.

`make test` prints one new line:

```text
frame time: every test passed
```

`make measure` prints the table from above and takes about 12 seconds here. For a fair comparison close other programs, connect a laptop to its charger, and run it twice.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `watch_ms`

`clock_gettime` fills in seconds and nanoseconds (a billionth of a second). We turn both into milliseconds: 5 seconds and 250,000,000 nanoseconds give 5000 + 250 = 5250. The clock `CLOCK_MONOTONIC` only runs forward. The clock on the wall does not: when the computer corrects its time, it can jump back, and a frame would take minus three seconds. The first lines of the file ask Linux to show this function, which it hides in strict C11.

### `frametime_add`

This is a ring: 240 places, and after the last one comes the first again. With `next` at 239, (239 + 1) % 240 is 0, so the next time replaces the oldest one. `f->count += f->count < FRAMES_KEPT` adds 1 while the ring is not full, and 0 after that.

### `shorter` and `sum`

`shorter` tells `qsort` which of two times comes first: (x > y) - (x < y) is 1, 0 or -1. `sum` adds all times as `double`, because many small additions in `float` lose digits.

### `pace_of`

It sorts the list and reads three values. The place of the slow time is rounded up: for 100 frames (100 * 99 + 99) / 100 = 99 in whole numbers, so number 99, which has index 98. For 240 frames it is (23760 + 99) / 100 = 238, index 237. An empty list gives zeros and no division by zero.

### `frametime_pace` and `pace_rate`

`frametime_pace` sorts a copy. If it sorted the ring itself, "the oldest time" would become "the shortest time", and the ring would be broken. `pace_rate` turns 25 ms into 1000 / 25 = 40 per second.

### `panel_begin` and `panel_line`

`panel_begin` puts the first line 8 pixels below the edge. Each `panel_line` draws a dark strip, writes the text on it and moves 24 pixels down. So the third line starts at 8 + 2 * 24 = 56.

### `meter_frame`, `meter_toggle`, `draw_pace` and `meter_draw`

`meter.c` is the only place that knows what is measured. The game gives it numbers and asks it to draw. Later lessons add lines here and leave `game.c` almost alone.

### `measure` in `game.c`

`GetFrameTime` gives the length of the last frame in seconds, so we multiply by 1000. `F3` switches the panel. While the keys screen waits for a key, `F3` is left to that screen. `draw` calls `meter_draw` last, so the panel lies over everything else.

### `tools/canvas.c`

`connect_card` exists twice. On a Mac it asks for an OpenGL context without any window: `make_context` describes the wishes, `CGLSetCurrentContext` makes the context the current one, and `rlLoadExtensions` and `rlglInit` start the part of raylib that draws. On other systems it opens a hidden window. I could only run the Mac version.

`canvas_open` creates the texture. `canvas_begin` and `canvas_end` put a camera around the drawing. `canvas_wait` calls `glFinish`, which returns when the graphics card is done. `canvas_copy` fetches the picture and turns it upside down, because OpenGL counts rows from the bottom. `canvas_crc` calculates the checksum with `codec_crc` from `0xCC`.

### `tools/replay.c`

`replay_load` loads a level and empties the memory of the bot. `replay_think` asks for the next command and says `false` when the level is over. `replay_sim` hands out the level. `replay_draw` draws it with the same functions the game uses.

### `tools/frames.c`

`frame` starts the clock, runs one step, draws, waits for the card and stops the clock. `play` does that for a whole level and takes the checksum of one picture. `measure` prints a row. `warm_up` draws the first picture separately, because it is slower: the card has to prepare its programs first.

### The `Makefile`

`HELPERS` are parts that every tool may use, so they are not programs of their own. `make measure` runs the measuring tools, and `make report` runs all others.

## Under the hood

- **Processor and graphics card work side by side.** `sim_tick` and the drawing functions are finished before the picture is. They only fill a list of orders. Without `canvas_wait` we would measure how fast we can write orders. With it we add both workers one after the other, which is a little pessimistic: in the game they overlap.
- **Why the checksum?** Six numbers at the end of the rows say which picture was drawn at frame 600. If a later lesson makes the game faster and a checksum changes, it also changed the picture. On another graphics card the numbers will be different from mine, but they stay the same from run to run.
- **The panel costs time too.** It draws text in every frame while it is shown. Measuring always changes the thing you measure a little.
- **Why a clock with nanoseconds?** Our shortest measurement in this block will be about 0.0001 ms. A clock that counts whole milliseconds would show 0.

## Testing

`tests/frametime_test.c` opens no window. It checks:

- the stopwatch never runs backwards
- 99 frames of 10 ms and one of 110 ms give 11, 10 and 110
- two slow frames in a hundred move the slow time to 50
- the ring forgets the oldest frame, and an empty one gives zeros
- judging the frames leaves their order alone
- 10 ms and 40 ms give 40 frames per second, not 62.5

I broke it twice. When the slow time took the last place of the sorted list, the second check failed. When the ring stopped at its last place, the test with 240 new frames failed.

## Common mistakes

- **Averaging frame rates.** Average the times, then divide.
- **Looking at the average only.** Always ask for the worst frame as well.
- **Measuring once.** Two runs show you how much is chance.
- **Measuring different work.** A person never plays the same way twice. The bot does.
- **Forgetting the machine.** "0.6 ms" without the name of the computer says nothing.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You can turn 8 ms into frames per second and back.
- You can explain why "average" and "worst" are both needed.
- `F3` shows your own numbers, and you wrote them down with the name of your computer.
- `make measure` prints the same checksums twice.

## Exercises

1. How long is a frame at 144 frames per second?
2. Ten frames take 5 ms and one takes 60 ms. What are average and worst? What rate does the average suggest?
3. Let the panel show the shortest frame as well.
4. Play with and without another busy program and compare the slow time. Which of the three numbers changes most?

## Answers

1. 1000 / 144 = 6.9 ms.
2. The sum is 110 ms for 11 frames, so 10 ms on average and 60 ms at worst. 10 ms suggests 100 frames per second, although the picture stood still for 60 ms once.
3. After sorting, the shortest time is `ms[0]`. Add a field to `pace_t` and one more `TextFormat`.
4. That depends on your computer. Usually the average moves least and the worst time most.

## What you learned

- Frame time in milliseconds can be added and averaged; frame rate cannot.
- Average, slow and worst time belong together.
- A bot makes measurements repeatable.
- Drawing into a texture measures work without waiting for a screen.
- A number needs a machine, a date and a way to repeat it.

## Next

[Lesson 0xE1 - Memory Use](chapter-0xE1-memory-use.md): time is one half, now we measure how much memory the game takes.
