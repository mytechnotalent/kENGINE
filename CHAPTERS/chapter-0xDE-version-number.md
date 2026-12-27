# Lesson 0xDE - Version Number

> **Before you start:** [Lesson 0xDD - Release Notes](chapter-0xDD-release-notes.md)
>
> **Goal:** somebody writes: "The game does not load my save." The first question back is always the same: which version do you have? We write the version number in one single place, and the window title, the save files and the release notes all take it from there. By the end you will know what the three numbers in 1.0.0 promise, when to raise which one, and how a macro turns a number into text.
>
> **Files:** [`lessons/0xDE-version-number/`](../lessons/0xDE-version-number/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses.

## What you need

- Lessons `0xC0` to `0xDD` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| version number | the name of one state of a program, written as numbers |
| major, minor, patch | the first, second and third of the three numbers |
| compatible | able to work together; here a game that can load an older save |
| macro | a name that is replaced by text before the compiler reads the program |
| preprocessor | the part of the compiler that replaces the macros |
| single source of truth | one place where a fact is written, used by all others |

## Three numbers, three promises

You could count versions 1, 2, 3. But one number does not say if the change is big or small. Many programs use three numbers with dots, and each one is a promise:

| Number | Raise it when | What it tells the player |
| --- | --- | --- |
| major, **1**.0.0 | old saves can no longer be loaded | finish your game first |
| minor, 1.**0**.0 | something new was added | there is more, and your saves work |
| patch, 1.0.**0** | only bugs were repaired | take it, nothing else changes |

When a number goes up, all numbers after it go back to 0. Some examples, one after the other:

```text
1.0.0   the first release
1.0.1   the lift no longer traps anybody
1.1.0   a new option for the flashes
1.1.1   a spelling mistake is gone
2.0.0   saves store something new, old files cannot be loaded
```

These are numbers and not a decimal fraction. After 1.9.0 comes 1.10.0, and that is newer, although 1.10 looks smaller than 1.9.

Before 1.0.0 many people use 0.9.0 or 0.10.0. A zero in front says: this is not finished, anything may change. Our notes do the same.

## One place

Without a plan the version would stand in the window title, in the save code, in the notes, and later in the packages. When it is raised, somebody forgets one of them. Then the title says 1.1.0, the notes say 1.0.0, and the answer to "which version do you have?" is wrong.

So there is one file, `version.h`, with three numbers. Everything else is made from it:

```text
version.h --+--> window title      kENGINE 1.0.0
            +--> save files        major version 1
            +--> release notes     must begin with 1.0.0
```

## Saves know the major version

Since `0xCC` every save file holds a version, and the loader refuses any other one. Until now that was a number of its own. Now it is the major version of the game. The rule from the table becomes a rule of the program: a game 1.4.2 loads a save of 1.0.0, because both have the 1. A game 2.0.0 refuses it politely and does not read nonsense from it.

The other direction works, too, and it is easy to forget. Somebody plays with 1.4.2 and then starts an old 1.0.0. The save is loaded. That is only right if 1.4.2 writes the same format. So **every** change of the save format raises the major version, however small it looks.

## A program watches

Nobody remembers all of this on a busy day. `make report` now compares the newest version in `changes.txt` with `version.h`. I raised the minor number in a copy and changed nothing else:

```text
Notes for 1.0.0, game is 1.1.0
```

The program ends with an error, and no notes are written.

## The code

```text
src/
  version.h        <- new: the version number
  savegame.h       <- changed: saves use the major version
  game.c           <- changed: the window title
changes.txt        <- changed: one line more
tests/
  version_test.c   <- new
tools/
  relnotes.c       <- changed: compares the versions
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
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `shell.h`, `shell.c` | the table of all menus | `0xCE` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `savegame.c` | the whole game as a file | `0xCC` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |

```c
// src/version.h
#ifndef VERSION_H
#define VERSION_H

// The version is written here and nowhere else.
// Major: raise it when old save files can no longer be loaded.
#define VERSION_MAJOR 1
// Minor: raise it for something new, and set the patch back to 0.
#define VERSION_MINOR 0
// Patch: raise it when a release only fixes bugs.
#define VERSION_PATCH 0

// Turn a number into text. Two steps, so that the macro is replaced first.
#define VERSION_QUOTE(n) #n
#define VERSION_WORD(n) VERSION_QUOTE(n)

// The version as text, such as "1.0.0".
#define VERSION_TEXT                                                           \
  VERSION_WORD(VERSION_MAJOR)                                                  \
  "." VERSION_WORD(VERSION_MINOR) "." VERSION_WORD(VERSION_PATCH)
// Title of the window.
#define VERSION_TITLE "kENGINE " VERSION_TEXT

#endif // VERSION_H
```

```c
// src/savegame.h
#ifndef SAVEGAME_H
#define SAVEGAME_H

#include "flow.h"
#include "version.h"

// Version of the file format: the major version of the game.
#define SAVE_VERSION VERSION_MAJOR
// Number of slots.
#define SAVE_SLOTS 3
// Largest file in bytes.
#define SAVE_MAX 65536

/**
 * @brief Write the whole game, keeping the old file if anything fails
 *
 * @param path file
 * @param f run
 * @param s simulation
 * @return true on success
 */
bool save_write(const char *path, const flow_t *f, const sim_t *s);

/**
 * @brief Read a game
 *
 * The level comes from its map file. Everything that moves comes from the
 * save. A missing, damaged or impossible file changes nothing.
 *
 * @param path file
 * @param f run, untouched on failure
 * @param s simulation, untouched on failure
 * @return true on success
 */
bool save_read(const char *path, flow_t *f, sim_t *s);

/**
 * @brief File name of a slot
 *
 * @param slot 0 to SAVE_SLOTS - 1
 * @return path, valid until the next call
 */
const char *save_path(int slot);

#endif // SAVEGAME_H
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
// tools/relnotes.c
#include "notes.h"
#include "version.h"
#include <string.h>

// The changes, and the notes made from them.
#define CHANGES_FILE "changes.txt"
#define NOTES_FILE "build/RELEASE_NOTES.md"

/**
 * @brief Write the notes to the screen and to a file
 *
 * @param n notes
 * @return 0 on success, 1 when the file cannot be written
 */
static int publish(const notes_t *n) {
  FILE *f = fopen(NOTES_FILE, "w");
  if (f == NULL)
    return 1;
  notes_print(n, stdout), notes_print(n, f);
  return fclose(f) == 0 ? 0 : 1;
}

/**
 * @brief Whether the newest notes are for this version, and say so if not
 *
 * @param n notes
 * @return true when both agree
 */
static bool current(const notes_t *n) {
  bool ok = strcmp(n->versions[0], VERSION_TEXT) == 0;
  if (!ok)
    printf("Notes for %s, game is %s\n", n->versions[0], VERSION_TEXT);
  return ok;
}

/**
 * @brief Make the release notes when they fit the version of the game
 *
 * @param none
 * @return 0 on success, 1 when a line is wrong or the version differs
 */
int main(void) {
  static notes_t n;
  if (notes_load(&n, CHANGES_FILE))
    return current(&n) ? publish(&n) : 1;
  printf("%s: line %d makes no sense\n", CHANGES_FILE, n.bad_line);
  return 1;
}
```

```c
// tests/version_test.c
#include "codec.h"
#include "notes.h"
#include "savegame.h"
#include "version.h"
#include <assert.h>
#include <string.h>

// Save file of the test, and the place of the version in it.
#define SAVE_FILE "build/version.sav"
#define VERSION_AT 4

// Run, level, and the bytes of the file.
static flow_t flow;
static sim_t sim;
static unsigned char bytes[SAVE_MAX];

/**
 * @brief The text is made of the three numbers, and the title of the text
 *
 * @param none
 * @return none
 */
static void test_text(void) {
  char want[32], title[48];
  snprintf(want, sizeof(want), "%d.%d.%d", VERSION_MAJOR, VERSION_MINOR,
           VERSION_PATCH);
  snprintf(title, sizeof(title), "kENGINE %s", want);
  assert(strcmp(VERSION_TEXT, want) == 0);
  assert(strcmp(VERSION_TITLE, title) == 0);
}

/**
 * @brief The newest release notes belong to this version
 *
 * @param none
 * @return none
 */
static void test_notes(void) {
  static notes_t n;
  assert(notes_load(&n, "changes.txt"));
  assert(strcmp(n.versions[0], VERSION_TEXT) == 0);
}

/**
 * @brief Read the save file into the buffer
 *
 * @param none
 * @return number of bytes
 */
static size_t take(void) {
  FILE *f = fopen(SAVE_FILE, "rb");
  assert(f != NULL);
  size_t n = fread(bytes, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Write the buffer to the save file
 *
 * @param n number of bytes
 * @return none
 */
static void put(size_t n) {
  FILE *f = fopen(SAVE_FILE, "wb");
  assert(f != NULL && fwrite(bytes, 1, n, f) == n && fclose(f) == 0);
}

/**
 * @brief Whether a save file of another version can be loaded
 *
 * The checksum is made to fit, so that only the version can be the reason.
 *
 * @param version major version to write into the file
 * @return true when the game loads it
 */
static bool loads(unsigned char version) {
  size_t n = take();
  bytes[VERSION_AT] = version;
  codec_t end = {bytes, n, n - 4, true, true};
  uint32_t crc = codec_crc(bytes, n - 4);
  codec_u32(&end, &crc), put(n);
  return save_read(SAVE_FILE, &flow, &sim);
}

/**
 * @brief A save of this major version is loaded, any other one is refused
 *
 * @param none
 * @return none
 */
static void test_save(void) {
  flow_new(&flow, 1);
  assert(flow_enter(&flow, &sim) && save_write(SAVE_FILE, &flow, &sim));
  assert(take() > 8 && bytes[VERSION_AT] == VERSION_MAJOR);
  assert(!loads(VERSION_MAJOR + 1) && !loads(VERSION_MAJOR - 1));
  assert(loads(VERSION_MAJOR));
}

int main(void) {
  test_text(), test_notes(), test_save();
  puts("version: title, notes and saves agree on " VERSION_TEXT);
  return 0;
}
```

## Build and run

```sh
make run
make report
make test
```

The window title now says `kENGINE 1.0.0`. `make report` prints the notes. The first version has a new part:

```text
### Changed

- The window title shows the version.
```

`make test` ends with:

```text
version: title, notes and saves agree on 1.0.0
```

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### The numbers in `version.h`

Three macros hold the numbers, and the comments say when to raise them. The rule stands right where you change the number, because that is the moment when you need it.

### `VERSION_QUOTE` and `VERSION_WORD`

The title needs text, and `1` is a number. In a macro the sign `#` puts quotation marks around its argument. `VERSION_QUOTE(1)` becomes `"1"`. But `VERSION_QUOTE(VERSION_MAJOR)` becomes `"VERSION_MAJOR"`, because `#` takes the argument as it is written. The second macro solves this. Its argument is replaced first and handed on afterwards:

```text
VERSION_WORD(VERSION_MAJOR)
VERSION_QUOTE(1)
"1"
```

### `VERSION_TEXT` and `VERSION_TITLE`

Texts that stand next to each other are joined by the compiler. `"1" "." "0" "." "0"` is the text `"1.0.0"`, and `"kENGINE " "1.0.0"` is the title. All this happens while the program is built. The running game does nothing for it.

### `savegame.h` and `game.c`

`SAVE_VERSION` is now `VERSION_MAJOR`. It was 1 and it still is 1, so a save from the last lesson can still be loaded. `game.c` gives `VERSION_TITLE` to `InitWindow`. These are the only two changes in the game.

### `publish`, `current` and `main` in `relnotes.c`

`current` compares two texts. `strcmp` returns 0 when they are equal. If they differ, it prints both. `main` publishes only when the notes can be read and belong to this version. `publish` now returns the exit code itself, 0 for success.

### The functions of the test

`test_text` builds the text from the numbers with `snprintf` and compares. `test_notes` checks the real changes file. `take` and `put` read and write the save as bytes. `loads` writes a version into byte 4, right behind the four letters `KENG`, calculates a fitting checksum, and tries to load. `test_save` asks this for 2, 0 and 1.

## Under the hood

- **Why the checksum is repaired in the test.** Without it every changed file would be refused, but because of the checksum. The test would pass even if nobody looked at the version.
- **Macros or variables?** Texts can only be joined like this when they are known before the program is built, and macros are.
- **Reading old saves.** A bigger program often has code that reads old formats and turns them into the new one. Then the major version could stay. Ours refuses, which is less comfortable and much less code.
- **Changing the number is an own step.** First finish the changes, then raise the number, then run all checks again.

## Testing

`tests/version_test.c` proves that text and title match the numbers, that the newest notes belong to this version, and that a save of major version 0 or 2 is refused while 1 is loaded.

In my copy with `VERSION_MINOR` 1 the test failed as well, in `test_notes`.

## Common mistakes

- **Writing the version twice.** The second place will be forgotten.
- **Raising the patch for a new save format.** Players lose their games without a warning.
- **Not setting the smaller numbers back.** After 1.2.3 comes 1.3.0 and not 1.3.3.
- **Comparing versions as decimal numbers.** 1.10 is newer than 1.9.
- **Two different games with the same number.** Once a version was given away, any change needs a new number.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The window title shows the version.
- You raised the minor number, and `make report` refused to write the notes. (Set it back.)
- You can say which number a repaired door raises.
- You can explain why there are two macros for one job.

## Exercises

1. The game is 1.4.2. What is the next version after a new weapon that does not change the saves? And after a new save format?
2. Can 1.3.0 load a save of 1.5.1 under our rules?
3. Show the version small in a corner of the title screen.
4. What does `VERSION_QUOTE(VERSION_PATCH)` give?

## Answers

1. 1.5.0 and 2.0.0. In both cases the smaller numbers go back to 0.
2. Yes. Both have the major version 1, so the format must be the same.
3. Call `DrawText(VERSION_TEXT, 10, GetScreenHeight() - 30, 20, GRAY)` when the title is drawn, and include `version.h`.
4. The text `"VERSION_PATCH"`, because nothing replaced the name before `#` was used.

## What you learned

- Major, minor and patch are three different promises.
- The version stands in one file, and everything else uses it.
- Saves carry the major version, so a new format can never be read wrongly.
- `#` turns a macro argument into text, and a second macro makes sure it is replaced first.
- A program compares notes and version, so nobody has to remember.

## Next

[Lesson 0xDF - Credits](chapter-0xDF-credits.md): the last screen of the game says who made it and with what.
