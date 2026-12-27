# Lesson 0xE8 - Package Manifest

> **Before you start:** [Lesson 0xE7 - Performance Review](chapter-0xE7-performance-review.md)
>
> **Goal:** the game needs 35 files besides the program. If one is missing, the finished game from `0xDF` closes without a word and even reports success. We write a list of all files with their size and checksum, compare it at every start, name the file that is wrong and return a failure code. By the end you will be able to say exactly what belongs to a package and prove that it is complete.
>
> **Files:** [`lessons/0xE8-package-manifest/`](../lessons/0xE8-package-manifest/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE7` (performance review) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| asset | a file the game needs besides the program: picture, sound or map |
| manifest | a list of everything that belongs to a package |
| package | the program together with its assets, ready to be handed on |
| checksum | a short number calculated from all bytes of a file |
| CRC-32 | the checksum of ZIP and PNG files, 32 bits long |
| exit code | the number a program returns to whoever started it; 0 means success |
| standard error | a second output for messages about problems |
| damaged | there, but not with the right bytes |

## A silent end

Rename `level3.json` in the lesson `0xDF` and play until the third level. The window closes. No message, and the exit code is 0, which means "everything went well".

That is the worst kind of error. The player thinks the game crashed. A script that tests the game thinks all is fine. And the person who made the package never hears about it.

In the code it looked harmless: loading a level returned `false`, `running` became `false`, and the game left its loop in the same way as after "Quit". Nobody had asked **why** it left.

We want three things instead:

1. notice it at the start, not in level three
2. say which file it is
3. return a failure code

## A shopping list

To notice that something is missing, you have to know what should be there. That list is called a manifest. Ours is a text file, `assets/manifest.txt`, with one line for each file:

```text
7fcc1b5a 29808 assets/maps/level3.json
105b175a 7590 assets/tiles.png
|        |     |
|        |     path
|        size in bytes
checksum
```

Why is the path alone not enough? Because a file can be there and still be wrong. A download may have stopped in the middle. Then the size is different. Or one letter was changed. Then the size is the same, and only the checksum notices.

Suppose the file contains the five letters "walls". Three things can happen to it:

| On the disk | Size | Checksum | Verdict |
| --- | --- | --- | --- |
| walls | 5 | the same | good |
| walls! | 6 | | changed |
| wells | 5 | different | changed |
| nothing | | | missing |

A checksum with 32 bits has about 4 billion possible values. That a random mistake hits the right one by accident is very unlikely. It is no protection against somebody who changes files on purpose, because they can change the list too. For that, packages are signed, and we will come to that in a later lesson.

## What the player sees now

I moved one map out of the way and started the real program:

```text
$ ./kengine
missing: assets/maps/level3.json
$ echo $?
1
```

No window opens. The program checks its files first, which takes about 4.5 ms for all 35 files on a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026.

A file can also disappear while the game is running. Then the check at the start does not help, but the level loader says what is wrong, and the exit code is 1 as well:

```text
cannot load: assets/maps/level1.json
```

## Who writes the list?

Never write a list like this by hand. A tool looks into the folder, and `make manifest` starts it:

```text
written: 35 files
```

After you change a map or a picture, the game refuses to start and says "changed". That can be annoying while you work, and it is right for a finished game. Run `make manifest`, and the new file is the good one.

## The code

```text
src/
  manifest.h, manifest.c   <- new: reads, writes and checks the list
  game.c                   <- changed: checks the files, returns a failure code
assets/
  manifest.txt             <- new: the list, written by the tool
tools/
  manifest.c               <- new: writes the list or checks a folder
tests/
  manifest_test.c          <- new
  missing_test.sh          <- new: starts the real program without a file
Makefile                   <- changed: make manifest, one more test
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
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |
| `shape.h`, `shape.c` | the level as triangles | `0xE5` |
| `goals.h`, `goals.c` | the limits the game keeps | `0xE6` |
| `review.h`, `review.c` | compares two measurements | `0xE7` |

```c
// src/manifest.h
#ifndef MANIFEST_H
#define MANIFEST_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// The list itself, seen from the folder of the game.
#define MANIFEST_FILE "assets/manifest.txt"
// Most files in the list.
#define ASSET_MAX 64
// Longest path including the end.
#define ASSET_PATH 96

/**
 * @brief One file as it should be
 */
typedef struct {
  char path[ASSET_PATH]; // Path from the folder of the game.
  long size;             // Bytes.
  uint32_t crc;          // Checksum of the bytes.
} asset_t;

/**
 * @brief All files
 */
typedef struct {
  asset_t list[ASSET_MAX]; // Files.
  int count;               // Files stored.
} manifest_t;

/**
 * @brief How a file compares with the list
 */
typedef enum {
  ASSET_GOOD,    // As it should be.
  ASSET_MISSING, // Cannot be opened.
  ASSET_CHANGED, // Other size or other bytes.
} asset_state_t;

/**
 * @brief Measure a file and add it to the list
 *
 * @param m list
 * @param root folder of the game
 * @param path path from there, without spaces
 * @return false when the file cannot be read or does not fit into the list
 */
bool manifest_add(manifest_t *m, const char *root, const char *path);

/**
 * @brief Write the list, one line for every file
 *
 * @param m list
 * @param path file
 * @return true when everything was written
 */
bool manifest_save(const manifest_t *m, const char *path);

/**
 * @brief Read a list
 *
 * @param m list, replaced
 * @param path file
 * @return false without the file, when it is empty or a line makes no sense
 */
bool manifest_load(manifest_t *m, const char *path);

/**
 * @brief Compare one file with the list
 *
 * @param a entry of the list
 * @param root folder of the game
 * @return state
 */
asset_state_t manifest_state(const asset_t *a, const char *root);

/**
 * @brief Compare all files and name every bad one
 *
 * @param m list
 * @param root folder of the game
 * @param out receives one line for every bad file
 * @return number of bad files
 */
int manifest_check(const manifest_t *m, const char *root, FILE *out);

/**
 * @brief Read the list of a folder and compare all files with it
 *
 * @param root folder of the game
 * @param out receives what is wrong
 * @return true when the list is there and every file is as it should be
 */
bool manifest_ready(const char *root, FILE *out);

#endif // MANIFEST_H
```

```c
// src/manifest.c
#include "manifest.h"
#include "codec.h"
#include <inttypes.h>
#include <string.h>

// Largest file in bytes.
#define FILE_LIMIT (1024 * 1024)
// Room for a folder and a path.
#define FULL_PATH 512
// Room for one line of the list.
#define LINE 160

// Bytes of the file that is being measured.
static uint8_t bytes[FILE_LIMIT];

/**
 * @brief Read a file of the game
 *
 * @param root folder of the game
 * @param path path from there
 * @return number of bytes, -1 when it cannot be read, FILE_LIMIT when it is
 * too large
 */
static long slurp(const char *root, const char *path) {
  char full[FULL_PATH];
  snprintf(full, sizeof(full), "%s/%s", root, path);
  FILE *f = fopen(full, "rb");
  long n = f != NULL ? (long)fread(bytes, 1, sizeof(bytes), f) : -1;
  return f != NULL && fclose(f) == 0 ? n : -1;
}

/**
 * @brief Whether the list has room for a path
 *
 * @param m list
 * @param path path
 * @return false when the list is full or the path too long
 */
static bool fits(const manifest_t *m, const char *path) {
  return m->count < ASSET_MAX && strlen(path) < ASSET_PATH;
}

bool manifest_add(manifest_t *m, const char *root, const char *path) {
  long n = slurp(root, path);
  if (n < 0 || n == FILE_LIMIT || !fits(m, path))
    return false;
  asset_t *a = &m->list[m->count++];
  a->size = n, a->crc = codec_crc(bytes, (size_t)n), strcpy(a->path, path);
  return true;
}

bool manifest_save(const manifest_t *m, const char *path) {
  FILE *f = fopen(path, "w");
  bool ok = f != NULL;
  for (const asset_t *a = m->list; ok && a < m->list + m->count; ++a)
    ok = fprintf(f, "%08" PRIx32 " %ld %s\n", a->crc, a->size, a->path) > 0;
  return f != NULL && fclose(f) == 0 && ok;
}

/**
 * @brief Read one line of the list
 *
 * @param m list
 * @param line checksum, size and path with spaces between them
 * @return false when something is missing or the list is full
 */
static bool read_line(manifest_t *m, const char *line) {
  if (m->count == ASSET_MAX)
    return false;
  asset_t *a = &m->list[m->count++];
  return sscanf(line, "%8" SCNx32 " %ld %95s", &a->crc, &a->size, a->path) == 3;
}

bool manifest_load(manifest_t *m, const char *path) {
  char line[LINE];
  FILE *f = fopen(path, "r");
  bool ok = f != NULL;
  for (m->count = 0; ok && fgets(line, sizeof(line), f) != NULL;)
    ok = read_line(m, line);
  return f != NULL && fclose(f) == 0 && ok && m->count > 0;
}

asset_state_t manifest_state(const asset_t *a, const char *root) {
  long size = slurp(root, a->path);
  if (size < 0)
    return ASSET_MISSING;
  bool good = size == a->size && codec_crc(bytes, (size_t)size) == a->crc;
  return good ? ASSET_GOOD : ASSET_CHANGED;
}

/**
 * @brief Name a file that is not as it should be
 *
 * @param s state
 * @param path path
 * @param out receives the line
 * @return 1 for a bad file, 0 for a good one
 */
static int name_bad(asset_state_t s, const char *path, FILE *out) {
  if (s != ASSET_GOOD)
    fprintf(out, "%s: %s\n", s == ASSET_MISSING ? "missing" : "changed", path);
  return s != ASSET_GOOD;
}

int manifest_check(const manifest_t *m, const char *root, FILE *out) {
  int bad = 0;
  for (const asset_t *a = m->list; a < m->list + m->count; ++a)
    bad += name_bad(manifest_state(a, root), a->path, out);
  return bad;
}

bool manifest_ready(const char *root, FILE *out) {
  static manifest_t m;
  char full[FULL_PATH];
  snprintf(full, sizeof(full), "%s/%s", root, MANIFEST_FILE);
  if (manifest_load(&m, full))
    return manifest_check(&m, root, out) == 0;
  return fprintf(out, "missing or damaged: %s\n", MANIFEST_FILE), false;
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
#include "manifest.h"
#include "menu.h"
#include "meter.h"
#include "polish_draw.h"
#include "prof.h"
#include "savegame.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "version.h"
#include "view.h"
#include "world.h"
#include "rlgl.h"
#include <stdio.h>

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
// True after a level could not be loaded.
static bool failed;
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
 * @brief Map file of the current level
 *
 * @param none
 * @return path
 */
static const char *level_file(void) {
  return flow.level < CAMPAIGN_COUNT ? CAMPAIGN[flow.level].file : "no level";
}

/**
 * @brief Load the current level of the run and play it
 *
 * A level that cannot be loaded ends the game with an error, and says why.
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  meter_load(), running = flow_enter(&flow, &sim), meter_loaded("level");
  resume();
  if (!running)
    failed = true, fprintf(stderr, "cannot load: %s\n", level_file());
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
  BeginMode3D(c), prof_begin("walls"), world_draw(&sim.level, c.position);
  prof_next("sprites"), sprites_draw(&sim, c.position);
  polish_sparks(&polish), EndMode3D();
  prof_next("hud"), hud_draw(&sim), polish_flash(&polish);
  prof_end();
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

/**
 * @brief Show one picture after the other until the player leaves
 *
 * @param none
 * @return none
 */
static void loop(void) {
  shell_go(&shell, SCR_TITLE);
  while (running && !WindowShouldClose())
    measure(), update(), draw();
}

int game_run(void) {
  if (!manifest_ready(".", stderr))
    return 1;
  bool ok = running = start();
  loop();
  return stop(), ok && !failed ? 0 : 1;
}
```

```c
// tools/manifest.c
#include "manifest.h"
#include "raylib.h"
#include <stdlib.h>
#include <string.h>

// Endings of the files that belong to the game.
#define ENDINGS ".png;.ogg;.json"

/**
 * @brief Order for qsort: by the alphabet, so that the list is always the same
 *
 * @param a first path
 * @param b second path
 * @return negative when a comes first
 */
static int by_name(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}

/**
 * @brief Measure every file below the folder assets
 *
 * @param m list
 * @return true when all files fit
 */
static bool collect(manifest_t *m) {
  FilePathList l = LoadDirectoryFilesEx("assets", ENDINGS, true);
  bool ok = l.count > 0;
  qsort(l.paths, l.count, sizeof(l.paths[0]), by_name);
  for (unsigned i = 0; i < l.count; ++i)
    ok = manifest_add(m, ".", l.paths[i]) && ok;
  return UnloadDirectoryFiles(l), ok;
}

/**
 * @brief Write a new list
 *
 * @param none
 * @return 0 on success
 */
static int write_list(void) {
  static manifest_t m;
  bool ok = collect(&m) && manifest_save(&m, MANIFEST_FILE);
  return printf("%s: %d files\n", ok ? "written" : "FAILED", m.count), !ok;
}

/**
 * @brief Check the files of a folder, or write the list
 *
 * @param argc number of words
 * @param argv "write", or the folder to check, "." without a word
 * @return 0 on success and when every file is good
 */
int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_WARNING);
  const char *root = argc > 1 ? argv[1] : ".";
  if (strcmp(root, "write") == 0)
    return write_list();
  bool ok = manifest_ready(root, stdout);
  return puts(ok ? "every file is there" : "files are not right"), !ok;
}
```

```c
// tests/manifest_test.c
#include "campaign.h"
#include "manifest.h"
#include "raylib.h"
#include "textfile.h"
#include <assert.h>
#include <string.h>

// Files written by the tests.
#define ROOT "build"
#define SAMPLE "manifest_test.dat"
#define LIST "build/manifest_test.txt"

// List under test.
static manifest_t m;

/**
 * @brief Write the sample file
 *
 * @param text text
 * @return none
 */
static void put(const char *text) { assert(file_write(ROOT "/" SAMPLE, text)); }

/**
 * @brief Missing, longer and changed files are told apart from good ones
 *
 * @param none
 * @return none
 */
static void test_state(void) {
  const asset_t *a = m.list;
  put("walls"), assert(manifest_add(&m, ROOT, SAMPLE) && a->size == 5);
  assert(manifest_state(a, ROOT) == ASSET_GOOD);
  put("wells"), assert(manifest_state(a, ROOT) == ASSET_CHANGED);
  put("walls!"), assert(manifest_state(a, ROOT) == ASSET_CHANGED);
  remove(ROOT "/" SAMPLE), assert(manifest_state(a, ROOT) == ASSET_MISSING);
}

/**
 * @brief The message names the missing file
 *
 * @param none
 * @return none
 */
static void test_message(void) {
  char text[200];
  FILE *f = fopen(LIST, "w");
  assert(f != NULL && manifest_check(&m, ROOT, f) == 1 && fclose(f) == 0);
  assert(file_read(LIST, text, sizeof(text)) > 0);
  assert(strcmp(text, "missing: " SAMPLE "\n") == 0);
}

/**
 * @brief Whether a list with this text can be loaded
 *
 * @param text text
 * @return answer of manifest_load
 */
static bool loads(const char *text) {
  assert(file_write(LIST, text));
  bool ok = manifest_load(&m, LIST);
  return remove(LIST), ok;
}

/**
 * @brief A list survives the way through a file
 *
 * @param none
 * @return none
 */
static void test_list(void) {
  assert(loads("0000000a 5 assets/a.png\nffffffff 7 assets/b.png\n"));
  assert(m.count == 2 && m.list[0].crc == 10 && m.list[1].size == 7);
  assert(manifest_save(&m, LIST) && manifest_load(&m, LIST) && m.count == 2);
  assert(m.list[1].crc == 0xffffffffu);
  assert(strcmp(m.list[1].path, "assets/b.png") == 0 && remove(LIST) == 0);
}

/**
 * @brief A list that is empty, damaged or not there is refused
 *
 * @param none
 * @return none
 */
static void test_bad_list(void) {
  assert(!loads("") && !loads("0000000a assets/a.png\n") && !loads("?\n"));
  assert(!manifest_load(&m, "no/such/file"));
}

/**
 * @brief Whether the list has a path
 *
 * @param path path
 * @return true when it is there
 */
static bool listed(const char *path) {
  for (int i = 0; i < m.count; ++i)
    if (strcmp(m.list[i].path, path) == 0)
      return true;
  return false;
}

/**
 * @brief Every file in the folder and every level is in the list
 *
 * @param none
 * @return none
 */
static void test_complete(void) {
  assert(manifest_load(&m, MANIFEST_FILE));
  FilePathList l = LoadDirectoryFilesEx("assets", ".png;.ogg;.json", true);
  assert((int)l.count == m.count);
  for (unsigned i = 0; i < l.count; ++i)
    assert(listed(l.paths[i]));
  UnloadDirectoryFiles(l);
}

/**
 * @brief The files of the game fit their list, other folders do not
 *
 * @param none
 * @return none
 */
static void test_game(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(listed(CAMPAIGN[i].file));
  assert(manifest_ready(".", stdout) && !manifest_ready("tests", stdout));
  printf("manifest: %d files are listed and good\n", m.count);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  test_state(), test_message(), test_list(), test_bad_list();
  test_complete(), test_game();
  puts("manifest: every test passed");
  return 0;
}
```

```sh
# tests/missing_test.sh
#!/bin/sh
# Start the real program in a folder where files are missing or damaged. It must
# name the file and return a failure code. It never gets as far as a window.
set -eu

BOX=build/missing_test
rm -rf "$BOX" && mkdir -p "$BOX"
cp -R kengine assets "$BOX"
cd "$BOX"

# expect <text>: the program fails and says exactly this.
expect() {
  code=0
  said=$(./kengine 2>&1) || code=$?
  if [ "$code" -ne 1 ] || [ "$said" != "$1" ]; then
    echo "missing: wanted code 1 and '$1', got code $code and '$said'"
    exit 1
  fi
  echo "missing: code $code, $said"
}

mv assets/maps/level3.json kept
expect "missing: assets/maps/level3.json"
printf ' ' >assets/maps/level3.json
expect "changed: assets/maps/level3.json"
mv kept assets/maps/level3.json
rm assets/manifest.txt
expect "missing or damaged: assets/manifest.txt"
```

In the `Makefile` the test target now builds the program too, and there is a new target:

```make
# Test target: run every test, then the real program without some files
test: $(TESTS) $(BIN)
	@for t in $(TESTS); do ./$$t || exit 1; done
	@sh tests/missing_test.sh

# Manifest target: write the list of files again after a change in assets/
manifest: build/manifest
	./build/manifest write
```

## Build and run

```sh
make run
make test
make manifest
```

`make test` adds:

```text
manifest: 35 files are listed and good
missing or damaged: assets/manifest.txt
manifest: every test passed
missing: code 1, missing: assets/maps/level3.json
missing: code 1, changed: assets/maps/level3.json
missing: code 1, missing or damaged: assets/manifest.txt
```

The second line looks like an error and is none: the test asks on purpose about a folder without a list. The last three lines come from the real program.

Try it yourself, and do not forget to put the file back:

```sh
mv assets/tiles.png tiles.png
./kengine; echo "exit code $?"
mv tiles.png assets/tiles.png
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `slurp` in `manifest.c`

It joins folder and path, for example `.` and `assets/tiles.png` to `./assets/tiles.png`, reads the file into a buffer of 1 MB and returns the number of bytes. A file that cannot be opened gives -1. Our largest one has 34,582 bytes. If a file fills the whole buffer, it is too large for our list.

### `fits` and `manifest_add`

`fits` asks whether there is a free place and whether the path is short enough. `manifest_add` measures a file and stores path, size and checksum. The checksum comes from `codec_crc`, which already protects the save files since `0xCC`.

### `manifest_save`, `read_line` and `manifest_load`

`%08x` writes a number with the digits 0 to 9 and a to f, always eight of them. `PRIx32` and `SCNx32` are names for the right format of a `uint32_t` on every system. `read_line` expects three things. If a line has fewer, or the list is empty, `manifest_load` refuses the whole file: half a list would not notice the missing half.

### `manifest_state`

First the size, then the checksum. With `&&` the checksum is calculated only when the size is right.

### `name_bad` and `manifest_check`

`name_bad` writes one line for a bad file and returns 1, or 0 for a good one. `manifest_check` adds these up. It does not stop at the first problem. Whoever has to repair a package wants to see all missing files at once.

### `manifest_ready`

The whole check in one call: read the list, compare everything, say whether it is good. The game and the tool use the same function, so they can never disagree.

### `level_file`, `enter_level`, `loop` and `game_run` in `game.c`

`game_run` calls `manifest_ready` before anything else. The message goes to standard error, so it does not mix with normal output. `enter_level` now sets `failed` and names the map when a level cannot be loaded. `level_file` finds the path and is careful with a level number after the last one. `loop` is the old loop with its own name. The last line of `game_run` returns 0 only when everything was loaded at the start **and** nothing failed later.

### `by_name`, `collect`, `write_list` and `main` in `tools/manifest.c`

A folder has no fixed order. `by_name` sorts by the alphabet, so the same files always give the same list. `collect` takes every file with the ending png, ogg or json. The script `build.sh` in the sound folder makes the sounds, but the game does not need it, so it stays out. `main` writes the list with the word `write`, and otherwise checks a folder.

### `tests/missing_test.sh`

A small shell script. It copies program and assets into `build/missing_test`, so your real files are never touched. `expect` starts the program and compares the exit code and the exact message.

## Under the hood

- **Why before the window?** Without pictures there is nothing to show, and a window that opens and closes at once frightens people. It has a second advantage: the check can be tested on a computer without a screen.
- **Who reads standard error?** Somebody who starts the game from a terminal. A player who double-clicks an icon will not see the message yet. The exit code and the message are the foundation; showing it in a window can be built on top.
- **Is 4.5 ms too much?** It is less than a tenth of what opening the sound device costs.
- **Settings and saves are not in the list.** The game writes them itself, and it starts well without them.
- **The folder matters.** The list says `assets/...`, seen from the folder in which the game was started. A program that is started by a double-click often begins somewhere else. The lessons about packaging take care of that.

## Testing

`tests/manifest_test.c` opens no window. It checks:

- "walls" is good, "wells" and "walls!" are changed, and no file is missing
- the message is exactly `missing: `, the name and the end of the line
- a saved list comes back equal; an empty, damaged or absent one is refused
- every file in the folder is in the list, all six maps too, and all of them are good

`tests/missing_test.sh` starts the real program three times: without a map, with a damaged map, and without the list.

I broke it twice. When the checksum was ignored, "wells" counted as good and the first test failed. When `game_run` returned 0 after the message, as the old game did, the script stopped with "wanted code 1 ... got code 0".

## Common mistakes

- **Reporting success after a failure.** Every way out of a program needs the right exit code.
- **"File not found."** Which file? A message without a name does not help anybody.
- **Checking only that a file exists.** An empty file exists too.
- **Forgetting `make manifest` after a change.** The test tells you, and so does the game.
- **Listing files by hand.** The one you forget is the one that is missing later.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You removed a file, saw its name, and saw exit code 1.
- You can explain what the size finds and what the checksum finds.
- You can explain why the check runs before the window opens.
- All your files are back, and `make test` passes.

## Exercises

1. Which of these does the size alone find: a cut file, an exchanged letter, an empty file?
2. Add a new picture to `assets` and do not run `make manifest`. Does the game notice? Does the test?
3. Open a window with the names of the bad files when a player starts the game without a terminal.
4. Extend the tool so that it prints the sum of all sizes.

## Answers

1. The cut file and the empty one. The exchanged letter needs the checksum.
2. The game does not, because it only checks what is in the list. The test does: it compares the number of files in the folder with the list.
3. Let `manifest_check` write into a file or a buffer, open a small window, draw the lines and wait for a key. Return 1 afterwards, and do not open the window when a script runs the game.
4. Add `size` of every entry in `write_list`. For our 35 files it is 329,230 bytes.

## What you learned

- A manifest says what belongs to a package.
- Size and checksum find missing, cut and changed files.
- A good error message names the thing that is wrong.
- The exit code is part of the program, and it has to tell the truth.

## Next

[Lesson 0xE9 - Build Script](chapter-0xE9-build-script.md): we know what belongs into the package, and now one command builds, tests and packs it.
