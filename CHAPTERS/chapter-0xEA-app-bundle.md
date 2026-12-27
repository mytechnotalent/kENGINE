# Lesson 0xEA - App Bundle

> **Before you start:** [Lesson 0xE9 - Build Script](chapter-0xE9-build-script.md)
>
> **Goal:** turn the program and its files into one thing that looks like an app on a Mac: `kENGINE.app`. By the end you will know what is inside an app, you will have built one with `make app`, and you will have caught it failing. Opened by macOS, it finds none of its files. We prove that with a real run, and lesson `0xEC` repairs it.
>
> **Files:** [`lessons/0xEA-app-bundle/`](../lessons/0xEA-app-bundle/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lessons `0xC0` to `0xE9` finished
- A Mac for `make app`. On Linux and Windows the game, the tests and `make check` work, but there are no app bundles
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| app bundle | a folder with the ending `.app` that macOS shows as one single thing |
| Finder | the part of macOS that shows files and folders |
| Info.plist | a text file inside the bundle that tells macOS the name, the version and the program to start |
| XML | a way to write text between names in angle brackets, such as `<key>...</key>` |
| identifier | a name that no other app has |
| working folder | the folder in which a program looks for files whose name does not start with `/` |
| relative path | a file name such as `assets/tiles.png`, which counts from the working folder |
| self-check | a mode in which a program tests itself, prints the result and ends |

## An app is a folder

An icon in the Finder looks like one file. It is a folder in disguise. macOS sees the ending `.app`, hides what is inside, and starts a program when you double-click it. Our bundle looks like this:

```text
kENGINE.app/
  Contents/
    Info.plist          <- the label: name, version, program
    MacOS/
      kengine           <- the program
    Resources/
      assets/           <- pictures, sounds, maps, manifest.txt
```

Think of a lunch box. `MacOS` holds the food, `Resources` holds everything that goes with it, and `Info.plist` is the name tag on the lid. The names of the folders are fixed. If `Contents/MacOS` is called anything else, macOS does not find the program.

You can look inside any app: in the Finder, right-click it and choose "Show Package Contents".

## The name tag

`Info.plist` is a list of pairs. Each pair has a key, which is a name that macOS knows, and a text:

| Key | Our text | What it is for |
| --- | --- | --- |
| `CFBundleName` | `kENGINE` | the name people see |
| `CFBundleExecutable` | `kengine` | the file in `MacOS` to start |
| `CFBundleIdentifier` | `com.example.kengine` | the name nobody else has |
| `CFBundlePackageType` | `APPL` | "this is an application" |
| `CFBundleShortVersionString` | `1.0.0` | the version people see |
| `CFBundleVersion` | `1.0.0` | the version for macOS |

The identifier is a web address written backwards, because every web address has one owner. `example.com` belongs to nobody and is reserved for examples. Before you give your own game away, put in a name of your own.

The version could be typed into this file by hand. Then it would stand in two places, and one day they would differ. In `0xDE` we decided that the version is written in `version.h` and nowhere else. So a small program of ours writes `Info.plist`, and it takes the number from there.

## Where am I?

The game loads `"assets/tiles.png"`. That is a relative path, so the computer puts the working folder in front of it. When you type `./kengine` in a terminal, the working folder is the one you are in, and that is where `assets` is.

Who chooses the working folder when you double-click? Not you. We ask the program itself. With `--check` it opens no window. It prints its working folder, tries to load all 35 files, and ends. Here is the same program, started twice:

| Started by | Working folder | Files found |
| --- | --- | --- |
| `make check` in the lesson folder | the lesson folder | 35 of 35 |
| macOS, as with a double-click | `/` | 0 of 35 |

`/` is the top folder of the disk. With it in front, the game looks for `/assets/tiles.png`, and there is no such file. The real game does not get far there. Since `0xE8` it compares its files with the manifest before it opens a window, and in `/` there is no manifest. It ends with the exit code 1. The player double-clicks, and nothing happens at all.

This is worth remembering: **a program that works in your terminal can still fail for everybody else.** You always start it from the right place. Players never do.

## The code

```text
src/
  plist.h, plist.c           <- new: the text of Info.plist
  selfcheck.h, selfcheck.c   <- new: tries every file without a window
  game.h, game.c             <- changed: understands --check
  main.c                     <- changed: passes the command line on
tools/
  mkplist.c                  <- new: prints Info.plist
tests/
  plist_test.c               <- new
  selfcheck_test.c           <- new
pack/
  doubleclick.sh             <- new: lets macOS open the app
Makefile                     <- changed: check, app, doubleclick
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
| `manifest.h`, `manifest.c` | the list of all files | `0xE8` |

```c
// src/plist.h
#ifndef PLIST_H
#define PLIST_H

#include <stdio.h>

/**
 * @brief One entry of the file: a name and a text
 */
typedef struct {
  const char *key;   // Name that macOS knows.
  const char *value; // Text that belongs to it.
} plist_row_t;

/**
 * @brief Entries of the file
 *
 * @param count receives the number of entries
 * @return first entry
 */
const plist_row_t *plist_rows(int *count);

/**
 * @brief Text that belongs to a key
 *
 * @param key name
 * @return text, empty when the key does not exist
 */
const char *plist_value(const char *key);

/**
 * @brief Write the whole Info.plist
 *
 * @param out open file
 * @return none
 */
void plist_print(FILE *out);

#endif // PLIST_H
```

```c
// src/plist.c
#include "plist.h"
#include "version.h"
#include <string.h>

// Lines before the entries: XML, and the kind of XML.
static const char HEAD[] =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
    "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
    "<plist version=\"1.0\">\n<dict>\n";
// Lines after the entries.
static const char TAIL[] = "</dict>\n</plist>\n";
// The entries.
static const plist_row_t ROWS[] = {
    {"CFBundleName", "kENGINE"},
    {"CFBundleExecutable", "kengine"},
    {"CFBundleIdentifier", "com.example.kengine"},
    {"CFBundlePackageType", "APPL"},
    {"CFBundleShortVersionString", VERSION_TEXT},
    {"CFBundleVersion", VERSION_TEXT},
};

const plist_row_t *plist_rows(int *count) {
  *count = (int)(sizeof(ROWS) / sizeof(ROWS[0]));
  return ROWS;
}

const char *plist_value(const char *key) {
  int count;
  const plist_row_t *rows = plist_rows(&count);
  for (int i = 0; i < count; ++i)
    if (strcmp(rows[i].key, key) == 0)
      return rows[i].value;
  return "";
}

/**
 * @brief Write one entry as two lines of XML
 *
 * @param out open file
 * @param row entry
 * @return none
 */
static void print_row(FILE *out, const plist_row_t *row) {
  fprintf(out, "  <key>%s</key>\n", row->key);
  fprintf(out, "  <string>%s</string>\n", row->value);
}

void plist_print(FILE *out) {
  int count;
  const plist_row_t *rows = plist_rows(&count);
  fputs(HEAD, out);
  for (int i = 0; i < count; ++i)
    print_row(out, &rows[i]);
  fputs(TAIL, out);
}
```

```c
// src/selfcheck.h
#ifndef SELFCHECK_H
#define SELFCHECK_H

#include <stdbool.h>

/**
 * @brief How many files of each kind there should be, or were found
 */
typedef struct {
  int pictures; // PNG files.
  int sounds;   // OGG files.
  int levels;   // Maps of the campaign.
} files_t;

/**
 * @brief Number of files the game needs
 *
 * @param none
 * @return counts
 */
files_t selfcheck_needed(void);

/**
 * @brief Load every file the game needs and count what worked
 *
 * @param none
 * @return counts
 */
files_t selfcheck_found(void);

/**
 * @brief Check the program and print the result
 *
 * @param none
 * @return 0 when everything works, 1 otherwise
 */
int selfcheck_run(void);

#endif // SELFCHECK_H
```

```c
// src/selfcheck.c
#include "selfcheck.h"
#include "campaign.h"
#include "manifest.h"
#include "raylib.h"
#include "sim.h"
#include "version.h"
#include <stdio.h>
#include <string.h>

// Number of pictures and sounds the game loads.
#define PICTURES 13
#define SOUNDS 16

// Their names, without folder and ending.
static const char *const PICTURE[PICTURES] = {
    "tiles",   "items", "grunt",  "hound",   "imp",      "gunner",  "brute",
    "warlock", "boss",  "pistol", "shotgun", "chaingun", "launcher"};
static const char *const SOUND[SOUNDS] = {
    "pistol", "shotgun",  "chaingun", "launcher", "empty",  "hit",
    "kill",   "hurt",     "pickup",   "door",     "denied", "boom",
    "secret", "teleport", "click",    "step"};
// Level that is loaded to try a map.
static sim_t sim;

/**
 * @brief Try to load a picture
 *
 * @param name name without folder and ending
 * @return 1 when it worked, 0 otherwise
 */
static int try_picture(const char *name) {
  Image image = LoadImage(TextFormat("assets/%s.png", name));
  int ok = IsImageValid(image) ? 1 : 0;
  UnloadImage(image);
  return ok;
}

/**
 * @brief Try to load a sound
 *
 * @param name name without folder and ending
 * @return 1 when it worked, 0 otherwise
 */
static int try_sound(const char *name) {
  Wave wave = LoadWave(TextFormat("assets/sfx/%s.ogg", name));
  int ok = IsWaveValid(wave) ? 1 : 0;
  UnloadWave(wave);
  return ok;
}

/**
 * @brief Try to load every map of the campaign
 *
 * @param none
 * @return number of maps that worked
 */
static int try_levels(void) {
  int ok = 0;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    ok += sim_load(&sim, CAMPAIGN[i].file, 1) ? 1 : 0;
  return ok;
}

files_t selfcheck_needed(void) {
  return (files_t){PICTURES, SOUNDS, CAMPAIGN_COUNT};
}

files_t selfcheck_found(void) {
  files_t f = {0, 0, try_levels()};
  for (int i = 0; i < PICTURES; ++i)
    f.pictures += try_picture(PICTURE[i]);
  for (int i = 0; i < SOUNDS; ++i)
    f.sounds += try_sound(SOUND[i]);
  return f;
}

/**
 * @brief Load every file and print the counts
 *
 * @param none
 * @return true when nothing is missing
 */
static bool check_files(void) {
  files_t need = selfcheck_needed(), have = selfcheck_found();
  printf("pictures: %d of %d\n", have.pictures, need.pictures);
  printf("sounds: %d of %d\n", have.sounds, need.sounds);
  printf("levels: %d of %d\n", have.levels, need.levels);
  return manifest_ready(".", stdout) && memcmp(&need, &have, sizeof(need)) == 0;
}

int selfcheck_run(void) {
  SetTraceLogLevel(LOG_NONE);
  printf("%s\nworking folder: %s\n", VERSION_TITLE, GetWorkingDirectory());
  bool ok = check_files();
  puts(ok ? "check: ok" : "check: FAILED");
  return ok ? 0 : 1;
}
```

```c
// src/main.c
#include "game.h"

/**
 * @brief Start the game
 *
 * @param argc number of words on the command line
 * @param argv the words, the first one is the program
 * @return exit code
 */
int main(int argc, char **argv) { return game_run(argc, argv); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

/**
 * @brief Run the game until the player quits, or only check it
 *
 * With the word --check no window opens. The program tries every file it
 * needs, prints the result and ends.
 *
 * @param argc number of words on the command line
 * @param argv the words, the first one is the program
 * @return 0 on success, 1 when a file is missing
 */
int game_run(int argc, char **argv);

#endif // GAME_H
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
#include "selfcheck.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "version.h"
#include "view.h"
#include "world.h"
#include "rlgl.h"
#include <stdio.h>
#include <string.h>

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

/**
 * @brief Open the window and play until the player quits
 *
 * @param none
 * @return 0 on success, 1 when a file is missing
 */
static int play(void) {
  if (!manifest_ready(".", stderr))
    return 1;
  bool ok = running = start();
  loop();
  return stop(), ok && !failed ? 0 : 1;
}

int game_run(int argc, char **argv) {
  if (argc > 1 && strcmp(argv[1], "--check") == 0)
    return selfcheck_run();
  return play();
}
```

```c
// tools/mkplist.c
#include "plist.h"

/**
 * @brief Write the Info.plist to the screen, or to where the shell sends it
 *
 * @param none
 * @return 0
 */
int main(void) {
  plist_print(stdout);
  return 0;
}
```

```c
// tests/plist_test.c
#include "plist.h"
#include "raylib.h"
#include "version.h"
#include <assert.h>
#include <string.h>

// File that the test writes.
#define PLIST "build/test_plist.txt"

/**
 * @brief The entries that macOS needs are there and fit the Makefile
 *
 * @param none
 * @return none
 */
static void test_values(void) {
  assert(strcmp(plist_value("CFBundleExecutable"), "kengine") == 0);
  assert(strcmp(plist_value("CFBundlePackageType"), "APPL") == 0);
  assert(strcmp(plist_value("CFBundleVersion"), VERSION_TEXT) == 0);
  assert(strcmp(plist_value("CFBundleShortVersionString"), VERSION_TEXT) == 0);
  assert(strcmp(plist_value("NoSuchKey"), "") == 0);
}

/**
 * @brief The identifier has only letters, digits, dots and minus signs
 *
 * @param none
 * @return none
 */
static void test_identifier(void) {
  const char *all = "abcdefghijklmnopqrstuvwxyz"
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-";
  const char *id = plist_value("CFBundleIdentifier");
  assert(strchr(id, '.') != NULL && strspn(id, all) == strlen(id));
}

/**
 * @brief No text has a character that means something in XML
 *
 * @param none
 * @return none
 */
static void test_plain(void) {
  int count;
  const plist_row_t *rows = plist_rows(&count);
  for (int i = 0; i < count; ++i)
    assert(strpbrk(rows[i].value, "<>&") == NULL && rows[i].value[0] != '\0');
}

/**
 * @brief Write the file
 *
 * @param none
 * @return none
 */
static void write_file(void) {
  FILE *f = fopen(PLIST, "w");
  assert(f != NULL);
  plist_print(f), fclose(f);
}

/**
 * @brief The file has every entry and is closed at the end
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  write_file();
  char *text = LoadFileText(PLIST);
  assert(strstr(text, "<key>CFBundleName</key>\n  <string>kENGINE</string>"));
  assert(strcmp(strstr(text, "</dict>"), "</dict>\n</plist>\n") == 0);
  UnloadFileText(text);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_values(), test_identifier(), test_plain(), test_file();
  puts("plist: names, version and file are right");
  return 0;
}
```

```c
// tests/selfcheck_test.c
#include "selfcheck.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Count the files in a folder
 *
 * @param folder folder
 * @param ending ending with its dot
 * @return number of files
 */
static int count(const char *folder, const char *ending) {
  FilePathList list = LoadDirectoryFilesEx(folder, ending, false);
  int n = (int)list.count;
  UnloadDirectoryFiles(list);
  return n;
}

/**
 * @brief The lists in the check are as long as the folders are full
 *
 * @param none
 * @return none
 */
static void test_lists(void) {
  files_t need = selfcheck_needed();
  assert(need.pictures == count("assets", ".png"));
  assert(need.sounds == count("assets/sfx", ".ogg"));
  assert(need.levels == count("assets/maps", ".json"));
}

/**
 * @brief In the folder of the lesson every file is found
 *
 * @param none
 * @return none
 */
static void test_here(void) {
  files_t need = selfcheck_needed(), have = selfcheck_found();
  assert(memcmp(&need, &have, sizeof(need)) == 0);
}

/**
 * @brief In the folder "/" nothing is found
 *
 * @param none
 * @return none
 */
static void test_elsewhere(void) {
  char home[1024];
  snprintf(home, sizeof(home), "%s", GetWorkingDirectory());
  assert(ChangeDirectory("/") == 0);
  files_t have = selfcheck_found();
  assert(have.pictures == 0 && have.sounds == 0 && have.levels == 0);
  assert(ChangeDirectory(home) == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_lists(), test_here(), test_elsewhere();
  puts("selfcheck: 35 files here, none of them from the folder /");
  return 0;
}
```

```sh
#!/bin/sh
# pack/doubleclick.sh
# Let macOS open the app, as a double-click does, and show what it printed.
# Usage: sh pack/doubleclick.sh build/kENGINE.app
set -e
OUT="$PWD/build/open.txt"
rm -f "$OUT"

open -n -g --stdout "$OUT" "$1" --args --check
for i in 1 2 3 4 5 6 7 8 9 10; do
  grep -qs "^check:" "$OUT" && break
  sleep 1
done
cat "$OUT"
```

```make
# Makefile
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
HELPERS := tools/canvas.c tools/replay.c tools/oldwalls.c
TESTS := $(patsubst tests/%.c,build/%,$(wildcard tests/*_test.c))
TOOLS := $(patsubst tools/%.c,build/%,$(filter-out $(HELPERS),$(wildcard tools/*.c)))
CANVAS_LIBS := $(if $(filter Darwin,$(shell uname -s)),-framework OpenGL)

# Tools that measure this computer; they need up to a minute
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile build/compare build/goals

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := kengine.exe
else
  BIN := kengine
endif

# The application folder, and the folders inside it
APP := build/kENGINE.app
CONTENTS := $(APP)/Contents
# Tools that belong to packing
PACKING := build/mkplist

# Phony targets
.PHONY: all clean run test report measure before review manifest release \
	check app doubleclick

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

# Test target: every test, the real program without some files, the script
test: $(TESTS) $(BIN) build/manifest build/relnotes
	@for t in $(TESTS); do ./$$t || exit 1; done
	@sh tests/missing_test.sh
	@sh tests/build_test.sh

# Manifest target: write the list of files again after a change in assets/
manifest: build/manifest
	./build/manifest write

# Report target: run every tool that does not measure or pack
report: $(filter-out $(MEASURE) $(PACKING) build/review,$(TOOLS))
	@for t in $^; do ./$$t || exit 1; done

# Measure target: how fast is the game on this computer?
measure: $(MEASURE)
	@for t in $(MEASURE); do ./$$t || exit 1; done

# Before target: keep the results of today
before: build/review
	./build/review save

# Review target: compare the game with the results that were kept
review: build/review
	./build/review

# Release target: build, test, pack and try
release:
	sh build.sh

# Check target: try every file without a window
check: $(BIN)
	./$(BIN) --check

# App target: put program, assets and Info.plist into one folder (macOS)
app: $(BIN) build/mkplist
	rm -rf $(APP)
	mkdir -p $(CONTENTS)/MacOS $(CONTENTS)/Resources
	cp $(BIN) $(CONTENTS)/MacOS/kengine
	cp -R assets $(CONTENTS)/Resources/
	rm -f $(CONTENTS)/Resources/assets/sfx/build.sh
	./build/mkplist > $(CONTENTS)/Info.plist
	plutil -lint $(CONTENTS)/Info.plist

# Double-click target: let macOS open the app, and show what it printed
doubleclick: app
	sh pack/doubleclick.sh $(APP)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
```

## Build and run

Check the program where it was built:

```sh
make check
```

```text
kENGINE 1.0.0
working folder: /Users/ana/kENGINE/lessons/0xEA-app-bundle
pictures: 13 of 13
sounds: 16 of 16
levels: 6 of 6
check: ok
```

(The folder on your computer has another name. We shortened ours.) Now build the bundle and let macOS open it:

```sh
make doubleclick
```

```text
kENGINE 1.0.0
working folder: /
pictures: 0 of 13
sounds: 0 of 16
levels: 0 of 6
missing or damaged: assets/manifest.txt
check: FAILED
```

That failure is the result we were looking for. The bundle itself is fine, and you can prove it by going to the right folder first:

```sh
cd build/kENGINE.app/Contents/Resources && ../MacOS/kengine --check
```

This prints 13, 16 and 6 again, and `check: ok`.

`make run` starts the game as before, and `make test` runs the tests.

## Line by line

### `plist_rows`, `plist_value` and `plist_print`

`ROWS` holds the six pairs. `plist_rows` returns the first one and counts them: the size of the whole table divided by the size of one row. If a pair is 16 bytes long, the table has 96 bytes, and 96 / 16 = 6. A seventh pair is counted without changing anything else.

`plist_value` walks through the pairs and compares the keys. For a key that does not exist it returns an empty text. `plist_print` writes the fixed beginning, lets `print_row` write two lines for every pair, and writes the fixed end.

### `try_picture` and `try_sound`

`LoadImage` reads a picture into memory, and `LoadWave` does the same for a sound. Neither needs a window or a loudspeaker, and that makes them right for a check. `LoadTexture`, which the game uses, puts the picture into the graphics card, and without a window there is no graphics card to talk to. Both functions give the memory back at once and return 1 or 0, so that the results can be added.

### `selfcheck_needed` and `selfcheck_found`

One says how many files there should be: 13, 16 and 6. The other tries all of them and counts. For the levels, `try_levels` uses `sim_load`, the function of the real game, so a map that exists but is broken is noticed too.

### `check_files` and `selfcheck_run`

`check_files` prints both counts side by side. Then `manifest_ready` from `0xE8` compares the size and the checksum of every file. The two questions are different. The manifest knows whether a file is still the one we shipped, and loading it shows that the game can read it. `memcmp` compares the two structs byte by byte, and 0 means "all the same". `selfcheck_run` first silences raylib, which would print a line for every file. It returns 0 for good and 1 for bad. That is the custom for programs, and `make` stops when a program returns anything but 0.

### `main`, `play` and `game_run`

`argc` is the number of words on the command line, and `argv` are the words. For `./kengine --check` that is 2, with `./kengine` as word 0 and `--check` as word 1. `game_run` compares word 1. In every other case it calls `play`, which is the old `game_run` under a new name.

### `mkplist.c`

The tool prints the text to the screen. The line `./build/mkplist > ...Info.plist` in the `Makefile` sends it into the file.

### The target `app` in the `Makefile`

It deletes the old bundle, makes the folders, and copies the program and the assets. `build.sh`, which makes the sounds, is a tool for us and not for players, so it is taken out again. At last `plutil -lint`, a program of macOS, reads `Info.plist` and complains if the XML is broken.

The names after the colon, `$(BIN)` and `build/mkplist`, are built first if they are missing or old.

### `doubleclick.sh`

`open` is the command behind a double-click. Its manual says it works as if you had double-clicked the icon. `-n` starts a new copy, `-g` leaves your other windows in front, `--stdout` sends the printed text to a file, and everything after `--args` goes to our program. `open` does not wait, so the script looks up to ten times, once per second, whether the line that starts with `check:` has arrived.

## Under the hood

- **Why is the folder `/`?** Your terminal hands its folder to every program it starts. After a double-click there is no terminal. A system program called `launchd` starts the app, and its own folder is `/`.
- **A bundle moves as one piece.** Because everything is in one folder, you can drag the app anywhere, and deleting it deletes all of it.
- **Linux and Windows have no bundles.** There a game is a folder with the program and `assets` side by side. The check works there too.
- **`make report` skips the packing tools.** `mkplist` prints a file for macOS and no report about the game, so its name is in the list `PACKING`, and `report` leaves that list out.

## Testing

`make test` opens no window. The new tests check:

- the program, the type and both versions in `Info.plist` are right
- the identifier has only letters, digits, dots and minus signs, the characters Apple allows
- no text contains `<`, `>` or `&`, which would break the XML
- the finished file has the pairs and is closed at the end
- the lists in the self-check are as long as the folders are full, so a forgotten picture is noticed
- in the lesson folder all 35 files load, and in `/` none

We broke it twice. With `"0.9.0"` typed as the version, `plist_test` failed. With one picture fewer in the list, `selfcheck_test` failed.

What the check cannot see is the window. Whether the game looks right is still a question for your eyes.

## Common mistakes

- **Testing only in the terminal.** It hides the wrong working folder.
- **Calling the program differently in `Info.plist`.** `CFBundleExecutable` must be the exact file name in `MacOS`.
- **Typing the version by hand.** It will be forgotten one day.
- **Keeping an identifier from an example.** Two apps with one identifier confuse macOS.
- **Editing files inside the bundle.** The next `make app` deletes it. Change the source.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make app` builds a folder, and you know the three things inside `Contents`.
- `make check` says ok, and `make doubleclick` says FAILED.
- You can explain why the same program finds 35 files once and 0 files the other time.

## Exercises

1. Which file does the game look for when the working folder is `/Users/ana` and the path is `assets/items.png`?
2. Add the key `NSHumanReadableCopyright` with the text `Copyright 2026` and a name. What else must change?
3. Delete one map inside the built bundle. What does the check print when you start it from `Resources`?
4. Why does the check use `sim_load` for a map and not only ask whether the file exists?

## Answers

1. `/Users/ana/assets/items.png`.
2. Only one line in `ROWS`. The rows are counted, printed and tested by the same code.
3. `levels: 5 of 6` and `check: FAILED`. After that, build the bundle again.
4. A file can exist and still be cut in half. `sim_load` reads it as the game does.

## What you learned

- A Mac app is a folder with fixed names inside.
- `Info.plist` is its name tag, and ours is written by a program.
- A double-clicked program starts in the folder `/`.
- A program that can check itself without a window can be tested anywhere.

## Next

[Lesson 0xEB - App Icon](chapter-0xEB-app-icon.md): the bundle works, but it still has the plain icon of an app without one. We give it a face.
