# Lesson 0xF7 - Beyond Milestone

> **Before you start:** [Lesson 0xF6 - Save Migration](chapter-0xF6-save-migration.md)
>
> **Goal:** use everything of this part at the same time, as one player would. A single test plays the role of that player. It installs mods and map packs, good and hostile ones, watches a demo, brings an old save along, plays the second game and reads the reference. Then the whole thing is packed as a release.
>
> **Files:** [`lessons/0xF7-beyond-milestone/`](../lessons/0xF7-beyond-milestone/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lessons `0xF0` to `0xF6` finished
- A Mac for `make release`. The tests run everywhere

## New words

| Word | Meaning |
| --- | --- |
| end-to-end test | a test of the finished program from the outside, from start to finish |
| integration | putting parts together, and finding out whether they get along |
| hostile | made to do harm |
| shell script | a text file with commands for the terminal |
| regression | something that worked before and is broken now |

## Seven lessons in one line

| Lesson | What it added |
| --- | --- |
| `0xF0` | mods replace pictures, sounds and maps, and never leave their folder |
| `0xF1` | map packs bring campaigns, checked before play |
| `0xF2` | 24 modules became a library |
| `0xF3` | a second game uses it |
| `0xF4` | a program writes the reference |
| `0xF5` | a level can be recorded and replayed exactly |
| `0xF6` | old saves are carried over |

Each lesson has its own tests, and all of them pass. Is there anything left to test?

## Parts that are fine alone

Yes, because parts meet each other. Look at the pairs:

- A mod changes level 2. What happens to a demo of level 2? It must be refused.
- The mod is taken out again. Is the demo good again? It must be.
- A hostile pack lies next to a good one. The good one must still work.
- The second game writes its score. It must not touch a file of the first.
- `--check` plays eight levels and a demo. It must leave no file behind.

With seven parts there are 7 * 6 / 2 = 21 pairs. Nobody writes 21 more test programs. One long story that uses everything touches most of them.

We did find something this way, already while writing the last chapter: the new save format changed the checksum in the demos. Neither the tests for saves nor those for demos had noticed.

## Test from the outside

All tests in C so far call our functions directly. A player cannot do that. A player has a program, a folder and files. So the last test is a shell script. It knows only what a player knows: commands, their output and their exit code.

It takes the finished programs to another place first, as the trial in `0xEF` did. If something still needed the source code, it would fail there.

Two small gaps showed up when we wrote the story. Nobody could ask from the outside what is in the save slots. And `--check` said nothing about demos. Both are filled in this lesson: `./kengine --saves` prints the slots, and the check records the first level and plays it again.

## The code

```text
src/
  slots.h, slots.c             <- new: prints what is in the save slots
  game.c                       <- changed: the word --saves
  selfcheck.c                  <- changed: records a level and plays the demo
tests/
  together_test.sh             <- new: one player who uses everything
Makefile                       <- changed: runs the new test
changes.txt                    <- changed: one more line
```

These files in `src/` did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62`, `0xF1` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0`, `0xF2` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0`, `0xF1`, `0xF5` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6`, `0xF2` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1`, `0xF2` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1`, `0xF2`, `0xF0` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2`, `0xF0` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3`, `0xF0` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5`, `0xF0` |
| `bot.h`, `bot.c` | a program that plays | `0xC5`, `0xF2` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7`, `0xF1`, `0xF5`, `0xF0` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, `0xDE`, `0xEC`, `0xF1`, `0xF5`, `0xF6` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `game.h` | names `game_run` | `0xC0`, `0xEA`, `0xF0`, `0xF1` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA`, `0xF0` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE`, `0xF0`, `0xF6` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF`, `0xF1`, `0xF5` |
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
| `plist.h`, `plist.c` | turns name, version and icon into an `Info.plist` | `0xEA` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `paths.h`, `paths.c` | finds the assets and the user folder | `0xEC`, `0xF2`, `0xF4` |
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |
| `parcel.h`, `parcel.c` | name and checksum of a release | `0xEE` |
| `selfcheck.h` | checks the files, and lets the bot play | `0xEA`, `0xEF`, `0xF1` |
| `safepath.h`, `safepath.c` | finds files inside a folder and refuses every way out | `0xF0` |
| `modcheck.h`, `modcheck.c` | checks a picture, sound or map of a mod | `0xF0`, `0xF1` |
| `mods.h`, `mods.c` | lists the mods and chooses between their files and ours | `0xF0` |
| `reach.h`, `reach.c` | looks for a way from the start to an exit | `0xF1`, `0xF2` |
| `mapcheck.h`, `mapcheck.c` | checks a map and explains what is wrong | `0xF1`, `0xF2` |
| `packs.h`, `packs.c` | reads and checks the map packs | `0xF1`, `0xF5` |
| `kengine.h` | names every header of the library | `0xF2` |
| `special.h` | names what a line can do | `0xF2` |
| `cave.h`, `cave.c` | a cave, its lamps, shades and rules | `0xF3` |
| `dig.h`, `dig.c` | digs caves and keeps those that can be won | `0xF3` |
| `guide.h`, `guide.c` | a program that plays the caves | `0xF3` |
| `run.h`, `run.c` | one cave after the other, points and best result | `0xF3` |
| `scene.h`, `scene.c` | draws the caves | `0xF3` |
| `lantern.h`, `lantern.c` | window, keys and command line of the second game | `0xF3` |
| `lantern_main.c` | hands the command line to `lantern_run` | `0xF3` |
| `apidoc.h`, `apidoc.c` | reads headers and writes the reference | `0xF4` |
| `demo.h`, `demo.c` | a demo in memory: record, check, play | `0xF5` |
| `demofile.c` | a demo as a file | `0xF5` |
| `tape.h`, `tape.c` | records and plays a run of the game | `0xF5` |
| `sane.h`, `sane.c` | doubts numbers from a file | `0xF5`, `0xF6` |
| `migrate.h`, `migrate.c` | turns old save files into new ones | `0xF6` |

```c
// src/slots.h
#ifndef SLOTS_H
#define SLOTS_H

#include <stdio.h>

/**
 * @brief Read every save slot and print what is in it
 *
 * Saves of an older version are converted, as they are when they are loaded in
 * the game.
 *
 * @param out receives one line for each slot
 * @return number of slots with a file that cannot be loaded
 */
int slots_report(FILE *out);

#endif // SLOTS_H
```

```c
// src/slots.c
#include "slots.h"
#include "paths.h"
#include "raylib.h"
#include "savegame.h"

// Run and level of the slot that is being read.
static flow_t flow;
static sim_t sim;

/**
 * @brief Print the game that was read
 *
 * @param out receives the end of the line
 * @return none
 */
static void print_game(FILE *out) {
  const char *name = campaign_now()->stages[flow.level].name;
  fprintf(out, "%s, %d steps, %d kills\n", name, sim.tick, sim.tally.kills);
}

/**
 * @brief Print one slot
 *
 * @param slot number from 0
 * @param out receives the line
 * @return 1 for a file that cannot be loaded, otherwise 0
 */
static int print_slot(int slot, FILE *out) {
  const char *path = paths_user(save_path(slot));
  bool there = FileExists(path), ok = save_read(path, &flow, &sim);
  fprintf(out, "slot %d: ", slot + 1);
  ok ? print_game(out) : (void)fprintf(out, "%s\n", save_problem());
  return there && !ok;
}

int slots_report(FILE *out) {
  int bad = 0;
  for (int i = 0; i < SAVE_SLOTS; ++i)
    bad += print_slot(i, out);
  return bad;
}
```

```c
// src/game.c
#include "game.h"
#include "appicon.h"
#include "audio.h"
#include "binds.h"
#include "credits.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "manifest.h"
#include "menu.h"
#include "paths.h"
#include "meter.h"
#include "mods.h"
#include "packs.h"
#include "polish_draw.h"
#include "prof.h"
#include "savegame.h"
#include "selfcheck.h"
#include "settings.h"
#include "shell.h"
#include "slots.h"
#include "sprites.h"
#include "tape.h"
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
// Files in the user folder.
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
  settings_save(&settings, paths_user(SETTINGS_FILE));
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
  const campaign_t *c = campaign_now();
  return flow.level < c->count ? c->stages[flow.level].file : "no level";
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
  tape_record(&flow), resume();
  if (!running)
    failed = true, fprintf(stderr, "cannot load: %s\n", level_file());
}

/**
 * @brief Load or save the slot of a row
 *
 * @param command CMD_LOAD or CMD_SAVE
 * @param path file of the slot
 * @return none
 */
static void use_slot(command_t command, const char *path) {
  if (command == CMD_SAVE)
    note = save_write(path, &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(path, &flow, &sim))
    tape_off(), resume();
  else
    note = save_problem();
}

/**
 * @brief Choose the campaign of a row, and say why when it cannot be played
 *
 * @param row row, 0 for the main campaign
 * @return none
 */
static void choose_pack(int row) {
  const pack_t *p = packs_get(row - 1);
  bool ok = row == 0 || (p != NULL && p->why[0] == '\0');
  if (ok)
    campaign_use(row == 0 ? NULL : &p->campaign);
  note = ok ? "Chosen. Now start a new game." : p != NULL ? p->why : "No pack";
}

/**
 * @brief Watch the demo of the last level, or say why that is not possible
 *
 * @param none
 * @return none
 */
static void watch(void) {
  demo_state_t state = tape_watch(paths_user(TAPE_FILE), &flow, &sim);
  if (state == DEMO_OK)
    resume();
  else
    note = demo_text(state);
}

/**
 * @brief Start, load or save a level when a menu row asks for it
 *
 * The story belongs to the main campaign, so a pack begins with its level.
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  bool pack = campaign_now()->id[0] != '\0';
  if (command == CMD_RETRY || (command == CMD_NEW && pack))
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, paths_user(save_path(row)));
}

/**
 * @brief Choose a pack or watch a demo when a menu row asks for it
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_extra(command_t command, int row) {
  if (command == CMD_PACK)
    choose_pack(row);
  if (command == CMD_DEMO)
    watch();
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
 * @brief Give the picked action a key and store all keys
 *
 * @param key raylib key
 * @return none
 */
static void take_key(int key) {
  binds_set(&binds, (action_t)shell.pick, key);
  binds_save(&binds, paths_user(KEYS_FILE));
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
    take_key(key);
  waiting = false;
}

/**
 * @brief Do what a menu row asks for
 *
 * @param c command
 * @param row row it belongs to
 * @param step direction of a change
 * @return none
 */
static void obey(command_t c, int row, int step) {
  execute(c, row, step), execute_level(c, row), execute_extra(c, row);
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
  obey(command, row, p.step);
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
 * @brief Tell the effects and the sounds about the step
 *
 * @param chance chance before the step
 * @return none
 */
static void show_step(rng_t chance) {
  polish_step(&polish, &sim, chance);
  audio_events(sim.events, sim.player.weapon), polish_sound(&polish);
}

/**
 * @brief Run one simulation step, unless a demo has no more of them
 *
 * @param none
 * @return none
 */
static void step(void) {
  rng_t chance = sim.rng;
  if (!tape_step(&pending))
    return;
  last_eye = sim_eye(&sim), sim_tick(&sim, &pending), show_step(chance);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Leave the level when it is won or lost, and keep its demo
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status != SIM_PLAYING)
    tape_end(&sim, paths_user(TAPE_FILE));
  if (sim.status == SIM_DEAD)
    shell_go(&shell, SCR_DEAD);
  if (sim.status == SIM_DONE)
    shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
}

/**
 * @brief Go back to the title when a demo is over, or when it is stopped
 *
 * @param stop true on the frame Escape went down
 * @return none
 */
static void check_demo(bool stop) {
  if (!tape_over() && !stop)
    return;
  const char *text = tape_end(&sim, "");
  shell_go(&shell, SCR_TITLE), note = text;
}

/**
 * @brief Run the steps that belong to this frame
 *
 * @param none
 * @return none
 */
static void run_steps(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
}

/**
 * @brief Look for the end of a level that is being played, or for a pause
 *
 * @param stop true on the frame Escape went down
 * @return none
 */
static void check_play(bool stop) {
  if (stop || !IsWindowFocused())
    shell_go(&shell, SCR_PAUSE);
  check_end();
}

/**
 * @brief Update the running game, or the demo
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  bool stop = IsKeyPressed(KEY_ESCAPE);
  run_steps();
  tape_watching() ? check_demo(stop) : check_play(stop);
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
 * @brief Name of the pack in a row
 *
 * @param row row, 0 for the main campaign
 * @return name, or a word when there is no pack to play
 */
static const char *pack_value(int row) {
  const pack_t *p = packs_get(row - 1);
  if (p == NULL)
    return row == 0 ? "The Keep" : "-";
  return p->why[0] == '\0' ? p->name : "damaged";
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
  return shell.screen == SCR_PACKS ? pack_value(row) : "";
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
  const stage_t *stages = campaign_now()->stages;
  ending_draw(stages[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", stages[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  const campaign_t *c = campaign_now();
  ending_draw(c->id[0] == '\0' ? "The keep is dark again" : c->name,
              &flow.total, flow.ticks);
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
  if (tape_watching())
    menu_note(0.12f, "Demo. ESC stops it.");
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
  settings_reset(&settings),
      settings_load(&settings, paths_user(SETTINGS_FILE));
  binds_reset(&binds), binds_load(&binds, paths_user(KEYS_FILE));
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
  appicon_set(mods_file("assets/icon.png"));
  meter_loaded("window");
}

/**
 * @brief Load every picture, those of the mods first
 *
 * @param none
 * @return true when every file was found
 */
static bool load_pictures(void) {
  bool ok = world_load(mods_file("assets/tiles.png"));
  ok = sprites_load() && ok, ok = hud_load() && ok;
  return meter_loaded("pictures"), ok;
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
  ok = load_pictures() && ok, load_options();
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
  note = mods_count() > 0 ? "Playing with mods" : "";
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
  bool ok = running = start();
  loop();
  return stop(), ok && !failed ? 0 : 1;
}

/**
 * @brief Whether the first word of the command line is a certain one
 *
 * @param argc number of words
 * @param argv words
 * @param word word to look for
 * @return true when it is there
 */
static bool asked(int argc, char **argv, const char *word) {
  return argc > 1 && strcmp(argv[1], word) == 0;
}

/**
 * @brief Find the mods and the packs
 *
 * @param mods false plays without mods
 * @return none
 */
static void open_extras(bool mods) {
  if (mods)
    mods_open(paths_user(MODS_FOLDER), stderr);
  packs_open(PACKS_SHIPPED, paths_user(PACKS_FOLDER));
}

/**
 * @brief Play a demo without a window
 *
 * @param path file, NULL for the one in the user folder
 * @return exit code, 0 when it ended as recorded
 */
static int play_demo(const char *path) {
  return tape_report(path ? path : paths_user(TAPE_FILE), stdout) ? 0 : 1;
}

/**
 * @brief Print a report when the command line asks for one
 *
 * @param argc number of words
 * @param argv words
 * @return number of things that cannot be used, -1 without a report
 */
static int print_report(int argc, char **argv) {
  if (asked(argc, argv, "--mods"))
    return mods_report(stdout), 0;
  if (asked(argc, argv, "--packs"))
    return packs_report(stdout);
  return asked(argc, argv, "--saves") ? slots_report(stdout) : -1;
}

/**
 * @brief List something, or play a demo, when the command line asks for it
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when it does not
 */
static int list_extras(int argc, char **argv) {
  if (asked(argc, argv, "--demo"))
    return play_demo(argc > 2 ? argv[2] : NULL);
  int bad = print_report(argc, argv);
  return bad > 0 ? 1 : bad;
}

/**
 * @brief Do something without a window when the command line asks for it
 *
 * The files of the game are checked before anything in the user folder is
 * touched, so a broken game leaves no folder behind.
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when the game should be played
 */
static int run_tool(int argc, char **argv) {
  if (asked(argc, argv, "--check"))
    return selfcheck_run();
  if (!manifest_ready(".", stderr))
    return 1;
  open_extras(!asked(argc, argv, "--no-mods"));
  return list_extras(argc, argv);
}

int game_run(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE);
  paths_app("kENGINE", "assets/tiles.png"), paths_start();
  int code = run_tool(argc, argv);
  SetTraceLogLevel(LOG_INFO);
  return code >= 0 ? code : play();
}
```

```c
// src/selfcheck.c
#include "selfcheck.h"
#include "bot.h"
#include "manifest.h"
#include "packs.h"
#include "paths.h"
#include "raylib.h"
#include "savegame.h"
#include "tape.h"
#include "version.h"
#include <stdio.h>
#include <string.h>

// Number of pictures and sounds the game loads.
#define PICTURES 14
#define SOUNDS 16

// Most steps in one level: ten minutes with 60 steps per second.
#define STEPS_MAX (10 * 60 * 60)

// Their names, without folder and ending.
static const char *const PICTURE[PICTURES] = {
    "tiles",   "items", "grunt",  "hound",   "imp",      "gunner",   "brute",
    "warlock", "boss",  "pistol", "shotgun", "chaingun", "launcher", "icon"};
static const char *const SOUND[SOUNDS] = {
    "pistol", "shotgun",  "chaingun", "launcher", "empty",  "hit",
    "kill",   "hurt",     "pickup",   "door",     "denied", "boom",
    "secret", "teleport", "click",    "step"};
// Run and level that are loaded to try a map and a save.
static flow_t flow;
static sim_t sim;
// The player of the check.
static bot_t bot;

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

bool selfcheck_saves(void) {
  const char *path = paths_user("check.sav");
  flow_new(&flow, 1);
  bool ok = flow_enter(&flow, &sim) && save_write(path, &flow, &sim) &&
            save_write(path, &flow, &sim) && save_read(path, &flow, &sim);
  return remove(path) == 0 && ok;
}

/**
 * @brief Try to save and print the user folder and the result
 *
 * @param none
 * @return true when saving works
 */
static bool check_saves(void) {
  bool ok = selfcheck_saves();
  printf("user folder: %s\nsaving: %s\n", paths_user(""), ok ? "ok" : "FAILED");
  return ok;
}

/**
 * @brief Let the bot decide and play one step
 *
 * @param none
 * @return none
 */
static void play_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  tape_step(&c), sim_tick(&sim, &c);
}

/**
 * @brief Let the bot play the current level of the run
 *
 * @param none
 * @return true when it reached the exit
 */
static bool finish_level(void) {
  bool ok = flow_enter(&flow, &sim);
  bot = (bot_t){0};
  while (ok && sim.status == SIM_PLAYING && sim.tick < STEPS_MAX)
    play_step();
  return ok && sim.status == SIM_DONE;
}

int selfcheck_play(const campaign_t *c) {
  int done = 0;
  campaign_use(c), flow_new(&flow, 1);
  while (done < campaign_now()->count && finish_level())
    flow_finish(&flow, &sim), ++done;
  return campaign_use(NULL), done;
}

/**
 * @brief Let the bot play a campaign and print how far it came
 *
 * @param c campaign, NULL for the main one
 * @param name word for the output
 * @param count number of levels
 * @return true when it finished the campaign
 */
static bool check_play(const campaign_t *c, const char *name, int count) {
  int done = selfcheck_play(c);
  printf("%s: %d of %d levels finished in %d steps\n", name, done, count,
         flow.ticks);
  return done == count;
}

/**
 * @brief Let the bot play one pack
 *
 * @param p pack
 * @return true when nothing is wrong with it and all levels were finished
 */
static bool check_pack(const pack_t *p) {
  bool ok = p->why[0] == '\0';
  ok ? (void)0 : (void)printf("%s: %s\n", p->id, p->why);
  return ok && check_play(&p->campaign, p->id, p->campaign.count);
}

/**
 * @brief Check the packs that come with the game
 *
 * @param none
 * @return true when there is one and all can be finished
 */
static bool check_packs(void) {
  int n = packs_open(PACKS_SHIPPED, "");
  bool ok = n > 0;
  for (int i = 0; i < n; ++i)
    ok = check_pack(packs_get(i)) && ok;
  return ok;
}

/**
 * @brief Let the bot play everything that comes with the game
 *
 * @param none
 * @return true when all levels can be finished
 */
static bool check_plays(void) {
  bool ok = check_play(NULL, "campaign", CAMPAIGN_COUNT);
  return check_packs() && ok;
}

/**
 * @brief Record the first level, and play the demo
 *
 * @param none
 * @return true when both ended in the same way
 */
static bool check_demo(void) {
  const char *path = paths_user("check.dem");
  flow_new(&flow, 1), tape_record(&flow);
  bool ok = finish_level();
  tape_end(&sim, path);
  ok = tape_report(path, stdout) && ok;
  return remove(path) == 0 && ok;
}

int selfcheck_run(void) {
  printf("%s\nworking folder: %s\n", VERSION_TITLE, GetWorkingDirectory());
  bool ok = check_files();
  ok = check_saves() && ok, ok = check_plays() && ok, ok = check_demo() && ok;
  puts(ok ? "check: ok" : "check: FAILED");
  return ok ? 0 : 1;
}
```

```sh
#!/bin/sh
# tests/together_test.sh
# One player, one home folder, and everything of this block at once: mods, map
# packs, a demo, an old save, the second game and the reference. The programs
# are the finished ones. No window opens, and the real home is never touched.
set -eu

TOP=$PWD
HOME=$TOP/build/together
export HOME XDG_DATA_HOME= APPDATA="$HOME"
rm -rf "$HOME" && mkdir -p "$HOME/elsewhere"
case $(uname -s) in
Darwin) FOLDERS="$HOME/Library/Application Support" ;;
Linux) FOLDERS="$HOME/.local/share" ;;
*) FOLDERS="$HOME" ;;
esac
MINE="$FOLDERS/kENGINE"
SAID="$HOME/said.txt"

fail() {
  echo "together: $*"
  sed 's/^/  /' "$SAID"
  exit 1
}

# ask <code> <words>: the game must answer with this exit code.
ask() {
  want=$1 code=0
  shift
  ./kengine "$@" >"$SAID" 2>&1 || code=$?
  [ "$code" -eq "$want" ] || fail "$* gave code $code, not $want"
}

# says <text>: the last answer must hold this.
says() { grep -qF -- "$1" "$SAID" || fail "missing: $1"; }

# The programs move into a folder that has nothing to do with the source code.
cp -R kengine lantern assets "$HOME/elsewhere"
cd "$HOME/elsewhere"

ask 0 --check
says "demo: The demo has ended"
says "check: ok"
[ -z "$(ls "$MINE")" ] || fail "the check left something behind"

# Two mods: a good one, and a spy that wants to show a file from outside.
echo "secret" >"$HOME/secret.txt"
mkdir -p "$MINE/mods/loud/sfx" "$MINE/mods/spy"
cp assets/sfx/boom.ogg "$MINE/mods/loud/sfx/click.ogg"
ln -s "$HOME/secret.txt" "$MINE/mods/spy/tiles.png"
ask 0 --mods
says "assets/sfx/click.ogg <- loud/sfx/click.ogg"
says "mod spy: tiles.png is a link"
says "replaced: 1 of"

# Two packs: a copy of the good one, and a spy.
mkdir -p "$MINE/packs/spy"
cp -R assets/packs/annex "$MINE/packs/mine"
printf 'kengine-pack 1\nname Spy\nlevel ../../../secret.txt 30 Boo\n' \
  >"$MINE/packs/spy/pack.cfg"
ask 1 --packs
says "pack mine: The Annex"
says "pack spy: line 3: level has a name that is not allowed"
says "packs: 3, cannot be played: 1"

# A demo of level 2. It is refused as long as a mod changes that map.
(cd "$TOP" && ./build/botdemo "$MINE/last.dem" 2 >/dev/null)
ask 0 --demo
says "level 2, skill 1: 3155 steps"
says "demo: The demo has ended"
mkdir "$MINE/mods/loud/maps"
{ cat assets/maps/level2.json && echo; } >"$MINE/mods/loud/maps/level2.json"
ask 1 --demo
says "The map of the demo was changed"
rm -r "$MINE/mods/loud/maps"
ask 0 --demo

# A save of version 1.0.0 is converted once, and the old file stays.
cp "$TOP/tests/data/slot-v1.sav" "$MINE/slot1.sav"
ask 0 --saves
says "slot 1: The Cisterns, 1500 steps, 9 kills"
says "slot 2: This slot is empty"
cmp "$TOP/tests/data/slot-v1.sav" "$MINE/slot1.sav.v1"
cp "$MINE/slot1.sav" "$HOME/new.sav"
ask 0 --saves
cmp "$HOME/new.sav" "$MINE/slot1.sav"
head -c 9999 "$HOME/new.sav" >"$MINE/slot2.sav"
ask 1 --saves
says "slot 2: This save is damaged"

# The second game keeps to itself.
ls -R "$MINE" >"$HOME/before.txt"
./lantern --check >"$SAID" 2>&1 || fail "the second game failed"
says "caves won"
ls -R "$MINE" | cmp - "$HOME/before.txt"

# The reference fits to the headers.
cd "$TOP"
./build/apidoc "$HOME/api.md" "$@" >"$SAID"
cmp docs/api.md "$HOME/api.md"
echo "together: mods, packs, a demo, an old save, two games and a reference"
```

`changes.txt`:

```text
# What changed for the player. The newest version comes first.
# Every change begins with new, changed or fixed.
version 1.2.0
new: Older saves are converted, and the old file is kept beside the new one.
new: kengine --saves lists the save slots.
fixed: A save that was changed by hand could load into an impossible game.
version 1.1.0
new: A folder with mods can replace pictures, sounds and maps.
new: Map packs bring campaigns of their own, and The Annex is the first.
new: Every level is recorded, and the last one can be watched as a demo.
changed: The reusable part of the game is a library of its own.
version 1.0.0
new: The screen shakes and flashes red when you are hurt.
new: A short white flash shows that you picked something up.
new: Sparks fly where a shot lands.
new: You hear your own footsteps.
new: Credits roll after the ending and from the title menu.
changed: The window title shows the version.
fixed: A lift could rise under one shoulder and trap you.
version 0.9.0
new: Six levels, from The Gatehouse to The Warden.
new: Four weapons and seven kinds of enemies.
new: Three difficulties: easy, normal and hard.
new: Three save slots.
new: Options for volume, mouse speed, view angle and fullscreen.
new: Every key can be changed.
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

# On macOS: put raylib into the program, and name the parts of macOS it uses
ifeq ($(shell uname -s),Darwin)
  ARCHIVE := $(wildcard $(RAYLIB)/lib/libraylib.a)
  PARTS := OpenGL Cocoa IOKit QuartzCore CoreAudio CoreVideo
endif
ifneq ($(ARCHIVE),)
  LDFLAGS := $(ARCHIVE) $(foreach p,$(PARTS),-framework $(p))
  # Oldest macOS that this raylib was built for
  MACOS_MIN ?= $(shell otool -l $(ARCHIVE) | awk '/minos/ {print $$2; exit}')
endif
ifneq ($(MACOS_MIN),)
  LDFLAGS += -mmacosx-version-min=$(MACOS_MIN)
  # Object files are made for the same system as the program they end up in
  INCLUDES += -mmacosx-version-min=$(MACOS_MIN)
endif

# On macOS: the icon in the Dock is set through the Objective-C library
ifeq ($(shell uname -s),Darwin)
  LDFLAGS += -lobjc
endif

# The modules of the library. They know nothing about the game.
ENGINE := appicon codec frametime health json laps level manifest memuse \
  menu mover panel path paths prof rng safepath \
  sectors shape stopwatch textfile ticker tiledmap world

# The modules of the second game, Lantern Cave
SECOND := cave dig guide lantern lantern_main run scene

# Sources of the game, and an object file for each of them
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
GAME := $(filter-out $(ENGINE:%=src/%.c) $(SECOND:%=src/%.c),$(SRC))
OBJ := $(GAME:src/%.c=build/game/%.o)

# The library, and the only headers its users see
KLIB := build/libkengine.a
PUBLIC := build/include/kengine.h $(ENGINE:%=build/include/%.h)

# The second game: its objects see their own headers and those of the library
CAVEOBJ := $(SECOND:%=build/second/%.o)
CAVELIB := $(filter-out build/second/lantern_main.o,$(CAVEOBJ)) $(KLIB)
CAVEHEADERS := $(patsubst %,src/%.h,$(filter-out lantern_main,$(SECOND)))

# LIB is everything a test may use, without the window code
LIB := $(filter-out build/game/main.o build/game/game.o,$(OBJ)) $(KLIB)

# Words for the linker that take every module, whether it is used or not
ifeq ($(shell uname -s),Darwin)
  WHOLE := -Wl,-force_load,$(KLIB)
else
  WHOLE := -Wl,--whole-archive $(KLIB) -Wl,--no-whole-archive
endif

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
  CAVE := lantern.exe
else
  BIN := kengine
  CAVE := lantern
endif

# The application folder, and the folders inside it
APP := build/kENGINE.app
CONTENTS := $(APP)/Contents
# Tools that belong to packing
PACKING := build/apidoc build/mkplist build/iconinfo build/libcheck build/parcel

# The icon, and the picture it is made from
ICON := build/kENGINE.icns
PICTURE ?= ../../kENGINE.png

# A home folder for checks, so that no file of the player is touched
HOUSE := $(CURDIR)/build/home
TRIAL := env HOME="$(HOUSE)" XDG_DATA_HOME= APPDATA="$(HOUSE)"

# Phony targets
.PHONY: all clean run test reference library lantern-run report measure before review manifest release \
	check app doubleclick icon libs \
	sign gatekeeper zip

# Default target
all: $(BIN) $(CAVE)

# Executable rule
$(BIN): $(OBJ) $(KLIB)
	$(CC) $(CFLAGS) $(OBJ) $(KLIB) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools, and those for the parts of the library
build build/game build/engine build/include build/second build/cave:
	mkdir -p $@

# Object rule for the game
$(OBJ): build/game/%.o: src/%.c $(HEADERS) | build/game
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Header rule: the library comes with copies of its headers and no others
$(PUBLIC): build/include/%.h: src/%.h | build/include
	cp $< $@

# Object rule for the library. A copy is compiled in a folder without any other
# header, so a module that needs the game cannot be compiled at all.
$(ENGINE:%=build/engine/%.o): build/engine/%.o: src/%.c $(PUBLIC) | build/engine
	cp $< build/engine/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include -c build/engine/$*.c -o $@

# Library rule: all object files in one file
$(KLIB): $(ENGINE:%=build/engine/%.o)
	rm -f $@
	ar rcs $@ $^

# Second game rules. Its headers are copied to a folder of their own, so an
# include of the first game cannot be found.
$(CAVEHEADERS:src/%=build/cave/%): build/cave/%.h: src/%.h | build/cave
	cp $< $@

$(CAVEOBJ): build/second/%.o: src/%.c $(CAVEHEADERS:src/%=build/cave/%) $(PUBLIC) \
	  | build/second
	cp $< build/second/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include \
	  -c build/second/$*.c -o $@

$(CAVE): $(CAVEOBJ) $(KLIB)
	$(CC) $(CFLAGS) $(CAVEOBJ) $(KLIB) -o $(CAVE) $(LDFLAGS)

build/cave_test: tests/cave_test.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include $< $(CAVELIB) -o $@ $(LDFLAGS)

build/caveshot: tools/caveshot.c tools/canvas.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include -Itools \
	  $< tools/canvas.c $(CAVELIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Reference target: write docs/api.md again after a change in a header
reference: build/apidoc $(PUBLIC)
	mkdir -p docs
	./build/apidoc docs/api.md $(PUBLIC)

# Library target
library: $(KLIB)

# Proof rule: this test sees the library only, and takes all of it
build/engine_test: tests/engine_test.c $(KLIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include $< $(WHOLE) -o $@ $(LDFLAGS)

# Test rule (no window is opened)
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Tool rule (no window is opened)
build/%: tools/%.c $(HELPERS) $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc -Itools $< $(HELPERS) $(LIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Test target, in a home of its own: every test in C, then the scripts
test: $(TESTS) $(BIN) $(CAVE) build/manifest build/relnotes build/apidoc build/botdemo
	@for t in $(TESTS); do $(TRIAL) ./$$t || exit 1; done
	@$(TRIAL) sh tests/missing_test.sh
	@$(TRIAL) sh tests/build_test.sh
	@$(TRIAL) sh tests/loaders_test.sh
	@$(TRIAL) CC="$(CC)" sh tests/library_test.sh "$(INCLUDES)"
	@$(TRIAL) sh tests/reference_test.sh $(PUBLIC)
	@$(TRIAL) sh tests/modrun_test.sh
	@$(TRIAL) sh tests/lantern_test.sh
	@$(TRIAL) sh tests/together_test.sh $(PUBLIC)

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

# Release target. On a Mac: test, build, sign, zip, unpack elsewhere and start.
# On other systems build.sh makes the package.
ifeq ($(shell uname -s),Darwin)
release: test zip
	sh pack/trial.sh build/mac/*.zip
else
release:
	sh build.sh
endif

# Check target: try files and saving without a window, in a home of its own
check: $(BIN) | build
	mkdir -p "$(HOUSE)"
	$(TRIAL) ./$(BIN) --check

# Library target: no library may come from outside macOS (macOS)
libs: $(BIN) build/libcheck
	otool -L $(BIN) | ./build/libcheck

# Icon rule: ten pictures in one file (macOS)
$(ICON): $(PICTURE) pack/icon.sh | build
	sh pack/icon.sh $(PICTURE) $(ICON)

# Icon target: make the icon and list what is inside
icon: $(ICON) build/iconinfo
	./build/iconinfo

# App target: put program, assets and Info.plist into one folder (macOS)
app: $(BIN) build/mkplist icon libs
	rm -rf $(APP)
	mkdir -p $(CONTENTS)/MacOS $(CONTENTS)/Resources
	cp $(BIN) $(CONTENTS)/MacOS/kengine
	cp -R assets $(CONTENTS)/Resources/
	rm -f $(CONTENTS)/Resources/assets/sfx/build.sh
	cp $(ICON) $(CONTENTS)/Resources/
	./build/mkplist > $(CONTENTS)/Info.plist
	plutil -replace LSMinimumSystemVersion -string \
	  "$$(otool -l $(BIN) | awk '/minos/ {print $$2; exit}')" $(CONTENTS)/Info.plist
	plutil -lint $(CONTENTS)/Info.plist

# Sign target: seal the app without an identity, and check the seal
sign: app
	codesign --force --sign - $(APP)
	codesign --verify --strict --verbose=2 $(APP)

# Gatekeeper target: ask what another Mac would say; it says rejected
gatekeeper: sign
	-spctl --assess --verbose=2 $(APP)

# Zip target: one file to hand out, and its checksum
zip: sign build/parcel
	sh pack/zip.sh $(APP) build/mac

# Double-click target: let macOS open the app, and show what it printed
doubleclick: sign
	sh pack/doubleclick.sh $(APP)

# Run target
run: $(BIN)
	./$(BIN)

# Second game target
lantern-run: $(CAVE)
	./$(CAVE)

# Clean target
clean:
	rm -rf build $(BIN) $(CAVE)
```

## Build and run

```sh
make
./kengine --saves
```

In our test folder lay an old save in slot 1 and a damaged file in slot 3:

```text
slot 1: The Cisterns, 1500 steps, 9 kills
slot 2: This slot is empty
slot 3: This save is damaged
```

The exit code is 1 when a slot cannot be loaded. An empty slot is fine. As in the game, an old save is converted when it is read.

On a Mac, build the release:

```sh
make release
```

These are the last lines, with the folder names shortened:

```text
kENGINE-1.2.0-macos-arm64.zip: OK
kENGINE 1.2.0
working folder: /private/var/.../unpacked/kENGINE.app/Contents/Resources
pictures: 14 of 14
sounds: 16 of 16
levels: 6 of 6
user folder: /var/.../home/Library/Application Support/kENGINE/
saving: ok
campaign: 6 of 6 levels finished in 23826 steps
annex: 2 of 2 levels finished in 1944 steps
level 1, skill 1: 1728 steps, 8 kills, 100 health
demo: The demo has ended
check: ok
release: ok, kENGINE-1.2.0-macos-arm64.zip
```

The packed program won all eight levels, recorded one, and played it again with the same result. Lantern Cave is not in the zip. It is a game of its own, and packing it would be a good project.

## Line by line

### `slots.c`

`slots_report` goes over the three slots and counts those with a problem. `print_slot` asks two questions: is there a file, and can it be loaded? Only "there, but cannot be loaded" counts as bad. `print_game` prints name, steps and kills. The other line comes from `save_problem` of the last lesson.

### `selfcheck.c`

`play_step` got the call of `tape_step` before the simulation. When the tape is off, that does nothing, so the campaign is played as before.

`check_demo` switches the tape on, lets the bot finish the first level, stores the demo as `check.dem` and plays it with `tape_report`. In the end it removes the file. The result is true only if the level was won, the replay was the same and the file could be removed.

### `game.c`

`print_report` is new. It chooses between `--mods`, `--packs` and `--saves` and returns how many things cannot be used, or -1 when none of these words was there. `list_extras` makes an exit code of that: more than 0 becomes 1.

### `together_test.sh`: the tools

The script sets `HOME` to a new folder inside of `build`. Everything that follows happens there, and your own saves are safe. `case` chooses the place of the user folder for each system.

Three small functions make the story easy to read:

- `ask 1 --packs` starts the game with `--packs` and expects the exit code 1. The whole output goes into a file.
- `says "text"` looks for a text in that file. `-F` means "this text, letter by letter", so that dots and stars have no special meaning.
- `fail` prints what went wrong together with the last output, and stops.

### `together_test.sh`: the story

1. Copy programs and assets to another folder and run `--check`. Afterwards the user folder must be empty.
2. Install two mods. `loud` has a new click. `spy` has a link to a file outside. The first works, the second is refused.
3. Install two packs. `mine` is a copy of The Annex under another name. `spy` names a file outside. Three packs are found and one cannot be played.
4. Let the bot record level 2, and play the demo. Then `loud` gets a level 2 that differs by a single line break. The demo is refused. Take it out, and the demo is good again.
5. Put the save of version 1.0.0 into slot 1. It is converted, and `cmp` proves that the backup has the same bytes as the original. A second look changes nothing. A save that is cut off is reported.
6. Play the second game. The list of files of the first game must be the same before and after.
7. Write the reference again and compare.

## Under the hood

- **Why only one long test?** Such a test is slow to write and vague: when it fails, you know that something is wrong, not where. The small tests tell you where. You need many small ones and a few long ones.
- **Order matters.** Step 4 takes the changed map out before step 5 puts the save in. Otherwise the save of level 2 would meet a foreign map. The story has to stay true at every point.
- **A test must clean up before, not after.** The script deletes its folder at the start. If it fails, everything is still there for you to look at.
- **What no script sees.** Colors, sounds, the feeling of a door. We looked at pictures from a hidden window for mods, packs, demos, the old save and the second game. Nobody listened to the sounds, because the volume was 0.

## Testing

```sh
make test
```

The last line is:

```text
together: mods, packs, a demo, an old save, two games and a reference
```

Does the long test notice anything? We broke three things. Without `tape_step` in the self-check the demo had 0 steps, and the replay said "It ended differently!". When `check.dem` was not removed, the script found the file. And when `--saves` returned 0 for a damaged slot, the exit code was wrong.

**What was not tested:** Windows and Linux. The code has a branch for each, and the scripts choose the right folders, but nobody has run them there. The release runs on Macs with Apple chips, and Gatekeeper still refuses it on other Macs, because it is not signed by a registered developer.

## Common mistakes

- **Only testing the parts.** The bugs like to live between them.
- **Letting a test use the real home folder.** One day it deletes a real save.
- **Looking for a text and forgetting the exit code.** A program can say "ok" and crash afterwards.
- **`set -e` without knowing its holes.** It does not stop inside of `if` or before `||`. That is why `ask` keeps the code itself.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make test` ends with the line of `together`.
- `make release` ends with `release: ok` (on a Mac).
- You can explain which two lessons meet in step 4 of the story.
- You played both games and at least one mod or pack of your own.
- You know what was not tested.

## Exercises

1. How many pairs are there with eight parts?
2. Add a step to the story: a save of The Annex must not show up in the slots of The Keep. Which file name do you use?
3. Let `--saves` print the points as well.
4. Write a mod, a pack and a demo that fit together, zip them, and give them to a friend with a sentence on how to install them.

## Answers

1. 8 * 7 / 2 = 28.
2. `annex-slot2.sav`. Copy a good save to that name and expect "slot 2: This slot is empty".
3. In `print_game` add `sim.tally.score` to the line and `%d points` to the text. Then `together_test.sh` still passes, because it looks only for a part of the line.
4. The demo must be recorded with the pack installed, and your friend needs the same version of the game on the same kind of computer.

## What you learned

- Parts that work alone can still fail together.
- An end-to-end test knows only what a player knows.
- A story with a good and a bad example of each kind tests much with little.
- A project can live longer than one game: others can add to it, and it keeps its promises to old files.

## Next

You built a game, a library, a second game and the tools around them. That was the last of the building lessons. The appendix explains the things we used all the time without a chapter of their own. It begins with the build: [Lesson 0xF8](chapter-0xF8-appendix-build-and-make.md).
