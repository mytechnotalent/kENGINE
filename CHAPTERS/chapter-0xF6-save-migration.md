# Lesson 0xF6 - Save Migration

> **Before you start:** [Lesson 0xF5 - Demo Replay](chapter-0xF5-demo-replay.md)
>
> **Goal:** change the format of the save files without losing a single saved game. An old file is converted step by step when it is loaded, and the old one is kept beside the new. We test that with a real file from version 1.0.0. On the way we close a gap: a save that somebody changed by hand can no longer put you into an impossible game.
>
> **Files:** [`lessons/0xF6-save-migration/`](../lessons/0xF6-save-migration/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xF5` finished
- The format of the save file from `0xCC`: a header, five chunks with a name and a size, and a checksum

## New words

| Word | Meaning |
| --- | --- |
| migration | moving something from an old form to a new one |
| format version | a number in the file that says how to read the rest |
| backup | a copy that is kept in case something goes wrong |
| chunk | a piece of a file with its own name and size |
| to forge | to make something false that looks real |
| plausible | it could be true |

## Why the format has to change

A save stores where the player is, how high the doors are and which enemies live. It does not store the map itself. Until `0xEF` that was fine: there was only one map for level 2.

Now there are mods and packs. You save in level 2, install a mod with another level 2, and load. The save puts you at the old place, which may be a wall today. So the file must say which map it belongs to. In version 2 of the format, the chunk `WRLD` gets 28 more bytes at its end:

| Bytes | Content |
| --- | --- |
| 4 | checksum of the map file |
| 24 | short name of the campaign, empty for The Keep |

And what about the saves that players have now? "Please begin again" is not an answer.

## One step at a time

We could write a function that reads version 1. In a year there is version 3, and we need one for 1 and one for 2. Later still there are ten, and nobody dares to touch them.

A chain is better. Each step knows only two versions, its own and the next:

```text
version 1  --step 1-->  version 2  --step 2-->  version 3
```

A file of version 1 takes both steps, a file of version 2 only the second. The rest of the program reads the newest version and nothing else. A new version adds one function, and the old ones are never changed again. That is important, because nobody plays with old files any more and would notice a mistake.

Our first step is small. It finds `WRLD`, inserts 28 zeros and writes the new size and version. The zeros mean "unknown". The step cannot do better: version 1 never said which map it was.

## Do not break what you repair

Conversion can fail. The disk may be full, or our code may have a bug that shows up next week. So we follow three rules:

1. Convert in memory first. If the result cannot be played, the file on the disk was never touched.
2. Keep the old file. `slot1.sav` becomes `slot1.sav.v1` before the new one is written.
3. Never write over a backup. If there is one already, both files stay as they are, and the game converts in memory again next time.

## Can this game exist?

A checksum finds accidents. Whoever changes a file on purpose calculates a new checksum. Lesson `0xDC` showed the result: a few forged files loaded into a game that cannot exist, with a player inside a wall or a door that hangs in the air.

We measured that. In each of 20 saves we changed one random bit, repaired the checksum, tried to load, and did that 200 times. That makes 4,000 forged files:

| Loader | Loaded | Of these impossible |
| --- | --- | --- |
| lesson `0xF5` | 3,635 | 41 |
| this lesson | 3,636 | 0 |

The long test in `0xDC` has a list of things that must be true in every step of the game. Those rules move into the game now. `sane_level` asks each of them after loading, and one "no" is enough to refuse the file.

Do not be surprised that most files still load. A changed bit often makes no harm: one health less, or a position half a millimeter to the left. We do not hunt cheaters. We protect the game from states it cannot handle.

## The code

```text
src/
  migrate.h, migrate.c         <- new: turns old files into new ones, step by step
  game.c                       <- changed: shows why a save was refused
  sane.h, sane.c               <- changed: the rules for a whole level
  savegame.h, savegame.c       <- changed: version 2, backup, reasons
  version.h                    <- changed: 1.2.0
tests/
  migrate_test.c               <- new: a real old file, and forged ones
  version_test.c               <- changed: the format has its own version now
tests/data/
  slot-v1.sav                  <- new: saved by version 1.0.0
Makefile                       <- changed: the number of the lesson
changes.txt                    <- changed: version 1.2.0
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
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `game.h` | names `game_run` | `0xC0`, `0xEA`, `0xF0`, `0xF1` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA`, `0xF0` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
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
| `selfcheck.h`, `selfcheck.c` | checks the files, and lets the bot play | `0xEA`, `0xEF`, `0xF1` |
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

```c
// src/migrate.h
#ifndef MIGRATE_H
#define MIGRATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Bytes that version 2 adds to the WRLD chunk: a checksum and a name.
#define MIGRATE_WRLD 28

/**
 * @brief A file in memory, without its checksum
 */
typedef struct {
  uint8_t *data; // Bytes.
  size_t size;   // Bytes in use.
  size_t max;    // Bytes that may be used.
} blob_t;

/**
 * @brief Turn a file of one version into the next one
 *
 * It returns false when the file is not what it should be.
 */
typedef bool (*migrate_fn)(blob_t *b);

/**
 * @brief Version of a file
 *
 * @param b file
 * @return version, 0 when the file is too short to have one
 */
int migrate_version(const blob_t *b);

/**
 * @brief Write another version into a file
 *
 * @param b file with a version
 * @param version version
 * @return none
 */
void migrate_stamp(blob_t *b, int version);

/**
 * @brief Convert a file step by step
 *
 * steps[0] turns version 1 into 2, steps[1] turns 2 into 3, and so on. A file
 * that is new already stays as it is.
 *
 * @param b file
 * @param steps one function for each step
 * @param count number of steps, so the newest version is count + 1
 * @return false for versions that are unknown, and when a step fails
 */
bool migrate_chain(blob_t *b, const migrate_fn *steps, int count);

/**
 * @brief Convert a save file to the newest version
 *
 * @param b file
 * @return true on success
 */
bool migrate_save(blob_t *b);

#endif // MIGRATE_H
```

```c
// src/migrate.c
#include "migrate.h"
#include <string.h>

// Bytes before the version, before the first chunk, and before the content
// of a chunk: its name and its size.
#define VERSION_AT 4
#define FIRST_CHUNK 12
#define CHUNK_HEAD 8

int migrate_version(const blob_t *b) {
  if (b->size < FIRST_CHUNK)
    return 0;
  return b->data[VERSION_AT] | b->data[VERSION_AT + 1] << 8;
}

void migrate_stamp(blob_t *b, int version) {
  b->data[VERSION_AT] = (uint8_t)(version & 0xFF);
  b->data[VERSION_AT + 1] = (uint8_t)(version >> 8);
}

bool migrate_chain(blob_t *b, const migrate_fn *steps, int count) {
  int version = migrate_version(b);
  bool ok = version >= 1 && version <= count + 1;
  for (; ok && version <= count; ++version)
    ok = steps[version - 1](b) && migrate_version(b) == version + 1;
  return ok;
}

/**
 * @brief Read a size, lowest byte first
 *
 * @param p four bytes
 * @return number
 */
static size_t get_size(const uint8_t *p) {
  return (size_t)p[0] | (size_t)p[1] << 8 | (size_t)p[2] << 16 |
         (size_t)p[3] << 24;
}

/**
 * @brief Write a size, lowest byte first
 *
 * @param p four bytes
 * @param size number
 * @return none
 */
static void put_size(uint8_t *p, size_t size) {
  for (int i = 0; i < 4; ++i)
    p[i] = (uint8_t)(size >> (8 * i));
}

/**
 * @brief Whether a whole chunk begins at a place
 *
 * @param b file
 * @param at place
 * @return false when its name, its size or its content is cut off
 */
static bool whole_chunk(const blob_t *b, size_t at) {
  return at + CHUNK_HEAD <= b->size &&
         get_size(b->data + at + 4) <= b->size - at - CHUNK_HEAD;
}

/**
 * @brief Find a chunk
 *
 * @param b file
 * @param name four letters
 * @return place of its name, 0 when it is not there or not complete
 */
static size_t find_chunk(const blob_t *b, const char *name) {
  size_t at = FIRST_CHUNK;
  while (whole_chunk(b, at) && memcmp(b->data + at, name, 4) != 0)
    at += CHUNK_HEAD + get_size(b->data + at + 4);
  return whole_chunk(b, at) ? at : 0;
}

/**
 * @brief Add zeros to the end of a chunk
 *
 * @param b file
 * @param at place of the chunk
 * @param more number of zeros
 * @return false when there is no room
 */
static bool grow_chunk(blob_t *b, size_t at, size_t more) {
  size_t size = get_size(b->data + at + 4), end = at + CHUNK_HEAD + size;
  if (more > b->max - b->size)
    return false;
  memmove(b->data + end + more, b->data + end, b->size - end);
  memset(b->data + end, 0, more), b->size += more;
  return put_size(b->data + at + 4, size + more), true;
}

/**
 * @brief Version 1 did not say which map it belongs to
 *
 * Zeros mean that nobody knows.
 *
 * @param b file of version 1
 * @return false when the WRLD chunk is not there
 */
static bool from_1_to_2(blob_t *b) {
  size_t at = find_chunk(b, "WRLD");
  if (at == 0 || !grow_chunk(b, at, MIGRATE_WRLD))
    return false;
  return migrate_stamp(b, 2), true;
}

// One function for each step. A new version adds a line and changes none.
static const migrate_fn STEPS[] = {from_1_to_2};

bool migrate_save(blob_t *b) {
  return migrate_chain(b, STEPS, (int)(sizeof(STEPS) / sizeof(STEPS[0])));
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
 * @brief List packs or mods, or play a demo, when the command line asks for it
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when it does not
 */
static int list_extras(int argc, char **argv) {
  if (asked(argc, argv, "--packs"))
    return packs_report(stdout) == 0 ? 0 : 1;
  if (asked(argc, argv, "--demo"))
    return play_demo(argc > 2 ? argv[2] : NULL);
  return asked(argc, argv, "--mods") ? mods_report(stdout), 0 : -1;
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
// src/sane.h
#ifndef SANE_H
#define SANE_H

#include "sim.h"

/**
 * @brief Whether a player can exist
 *
 * @param p player from a file
 * @return false for numbers that would index outside a table, and for a
 * weapon in hand that the player does not own
 */
bool sane_player(const player_t *p);

/**
 * @brief Whether a command can come from keys and a mouse
 *
 * @param c command from a file
 * @return false when it walks faster than a key can, or turns absurdly far
 */
bool sane_command(const cmd_t *c);

/**
 * @brief Look for something in a level that cannot happen in the game
 *
 * @param s simulation from a file, with its map loaded
 * @return text that names the first broken rule, NULL when all is well
 */
const char *sane_level(const sim_t *s);

#endif // SANE_H
```

```c
// src/sane.c
#include "sane.h"
#include "mover.h"
#include <math.h>
#include <stddef.h>

// Fastest walk. A direction of length 1 can be a little longer by rounding.
#define WALK_LIMIT 1.001f
// Farthest turn in one step in radians, more than ten times around.
#define TURN_LIMIT 100.0f
// Fastest believable body or projectile in units per second.
#define SPEED_MAX 100.0f
// Longest believable pause of a weapon or an enemy in seconds.
#define PAUSE_MAX 10.0f
// How far a thing may sink into the floor or the ceiling by rounding.
#define SLACK 0.001f

/**
 * @brief A question about a level
 */
typedef bool (*rule_fn)(const sim_t *s);

/**
 * @brief A rule and its text
 */
typedef struct {
  const char *text; // What is wrong when the rule is broken.
  rule_fn holds;    // True when all is well.
} rule_t;

bool sane_player(const player_t *p) {
  bool ok = p->weapon >= 0 && p->weapon < WEAPON_COUNT && p->owned[p->weapon];
  for (int i = 0; i < AMMO_COUNT; ++i)
    ok = ok && p->ammo[i] >= 0 && p->ammo[i] <= AMMO_MAX[i];
  return ok && p->health.hp >= 0.0f && p->health.hp <= HEALTH_MAX &&
         p->health.armor >= 0.0f && p->health.armor <= ARMOR_MAX;
}

bool sane_command(const cmd_t *c) {
  return fabsf(c->forward) <= WALK_LIMIT && fabsf(c->strafe) <= WALK_LIMIT &&
         fabsf(c->turn) <= TURN_LIMIT && fabsf(c->tilt) <= TURN_LIMIT &&
         c->weapon >= 0 && c->weapon <= WEAPON_COUNT;
}

/**
 * @brief Whether the player owns only what exists
 *
 * @param s simulation
 * @return true when all is well
 */
static bool player_right(const sim_t *s) {
  return s->tick >= 0 && sane_player(&s->player);
}

/**
 * @brief Whether the player lives; nobody can save after the end
 *
 * @param s simulation
 * @return true when all is well
 */
static bool player_lives(const sim_t *s) {
  return s->player.health.hp > 0.0f && s->player.health.absorb >= 0.0f &&
         s->player.health.absorb <= 1.0f;
}

/**
 * @brief Whether the player falls and waits no longer than possible
 *
 * @param s simulation
 * @return true when all is well
 */
static bool player_calm(const sim_t *s) {
  const player_t *p = &s->player;
  return fabsf(p->vz) <= SPEED_MAX && fabsf(p->pitch) < PI / 2.0f &&
         fabsf(p->yaw) <= 2.0f * PI && p->cooldown >= 0.0f &&
         p->cooldown <= PAUSE_MAX;
}

/**
 * @brief Whether a point lies on the map
 *
 * @param m map
 * @param p point
 * @return true inside
 */
static bool on_map(const tiled_map_t *m, Vector2 p) {
  return p.x >= 0.0f && p.y >= 0.0f && p.x < (float)m->width &&
         p.y < (float)m->height;
}

/**
 * @brief Whether all four corners of a body are over open cells
 *
 * @param s simulation
 * @param p center
 * @return false inside a wall and outside the map
 */
static bool in_open(const sim_t *s, Vector2 p) {
  bool touched[DEF_MAX] = {false};
  if (!on_map(&s->level.map, p))
    return false;
  level_mark(&s->level, p, PLAYER_RADIUS, touched);
  return !touched[0];
}

/**
 * @brief Whether the player is on the map and in no wall
 *
 * @param s simulation
 * @return true when all is well
 */
static bool player_open(const sim_t *s) { return in_open(s, s->player.pos); }

/**
 * @brief Whether the player has room between floor and ceiling
 *
 * @param s simulation
 * @return false when a door or a lift squeezes the body
 */
static bool player_room(const sim_t *s) {
  return level_fits(&s->level, s->player.pos, s->player.z, PLAYER_RADIUS,
                    PLAYER_HEIGHT - SLACK);
}

/**
 * @brief Whether a thing has a kind, a place and a speed that can be
 *
 * @param m map
 * @param e thing
 * @return true when all is well
 */
static bool thing_right(const tiled_map_t *m, const ent_t *e) {
  return e->kind >= K_NONE && e->kind < K_COUNT && on_map(m, e->pos) &&
         fabsf(e->vel.x) <= SPEED_MAX && fabsf(e->vel.y) <= SPEED_MAX &&
         fabsf(e->vel.z) <= SPEED_MAX && e->timer <= PAUSE_MAX &&
         e->wind <= PAUSE_MAX && e->hurt <= PAUSE_MAX;
}

/**
 * @brief Whether every thing can exist
 *
 * @param s simulation
 * @return true when all is well
 */
static bool things_right(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (!thing_right(&s->level.map, e))
      return false;
  return true;
}

/**
 * @brief Whether an enemy has a believable health and stands in no wall
 *
 * @param s simulation
 * @param e enemy
 * @return true when all is well
 */
static bool enemy_right(const sim_t *s, const ent_t *e) {
  return e->hp <= KINDS[e->kind].hp && e->dead == (e->hp <= 0.0f) &&
         in_open(s, e->pos);
}

/**
 * @brief Whether every enemy is right
 *
 * @param s simulation
 * @return true when all is well
 */
static bool enemies_right(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (kind_is_enemy(e->kind) && !enemy_right(s, e))
      return false;
  return true;
}

/**
 * @brief Whether a height lies between two others, in any order
 *
 * @param h height
 * @param a first end
 * @param b second end
 * @return true from the lower end to the upper one
 */
static bool between(float h, float a, float b) {
  return h >= fminf(a, b) && h <= fmaxf(a, b);
}

/**
 * @brief Whether a sector that moves is on its way
 *
 * @param now its heights
 * @param rest its heights in the map
 * @param m its movement
 * @return true when nothing else about it has changed
 */
static bool moving_right(const sector_t *now, const sector_def_t *rest,
                         const mover_t *m) {
  bool lift = m->lift;
  return rest->tag != 0 && m->wait <= MOVER_WAIT && m->state <= MOVE_BACK &&
         m->state > MOVE_NONE &&
         between(now->floor, rest->floor, lift ? m->goal : rest->floor) &&
         between(now->ceil, rest->ceil, lift ? rest->ceil : m->goal);
}

/**
 * @brief Whether one sector is at rest in its place, or on its way
 *
 * @param l level
 * @param i sector id
 * @return true when all is well
 */
static bool sector_right(const level_t *l, int i) {
  const sector_t *now = &l->live[i];
  const sector_def_t *rest = &l->map.defs[i];
  if (l->movers[i].state != MOVE_NONE)
    return moving_right(now, rest, &l->movers[i]);
  return now->floor == rest->floor && now->ceil == rest->ceil;
}

/**
 * @brief Whether every sector is right
 *
 * @param s simulation
 * @return true when all is well
 */
static bool sectors_right(const sim_t *s) {
  for (int i = 0; i < s->level.map.def_count; ++i)
    if (!sector_right(&s->level, i))
      return false;
  return true;
}

/**
 * @brief Count the things of the level that are still there
 *
 * @param s simulation
 * @param is question about a kind
 * @return items on the floor, or enemies alive
 */
static int left(const sim_t *s, int (*is)(kind_t k)) {
  int n = 0;
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    n += is(e->kind) && !e->dead;
  return n;
}

/**
 * @brief Whether everything is either there or counted
 *
 * @param s simulation
 * @return true when nothing was lost or counted twice
 */
static bool counts_right(const sim_t *s) {
  const tally_t *t = &s->tally;
  return t->kills >= 0 && t->items >= 0 && t->score >= 0 && t->secrets >= 0 &&
         t->secrets <= t->secret_total &&
         t->kills + left(s, kind_is_enemy) == t->enemies &&
         t->items + left(s, kind_is_item) == t->item_total;
}

// Every rule. Numbers come first, because the others calculate with them.
static const rule_t RULES[] = {
    {"the player has what nobody can have", player_right},
    {"the player is dead", player_lives},
    {"the player falls or waits too long", player_calm},
    {"the player is in a wall", player_open},
    {"a thing cannot exist", things_right},
    {"an enemy is half dead or in a wall", enemies_right},
    {"a sector is not in its place", sectors_right},
    {"the player is squeezed", player_room},
    {"the counters do not add up", counts_right}};

const char *sane_level(const sim_t *s) {
  for (size_t i = 0; i < sizeof(RULES) / sizeof(RULES[0]); ++i)
    if (!RULES[i].holds(s))
      return RULES[i].text;
  return NULL;
}
```

```c
// src/savegame.h
#ifndef SAVEGAME_H
#define SAVEGAME_H

#include "flow.h"

// Version of the file format. migrate.c turns every older one into this one.
#define SAVE_VERSION 2
// Longest name of a campaign in a file, with its end.
#define SAVE_ID 24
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
 * save. A missing, damaged or impossible file changes nothing. A file of an
 * older version is converted, and the old one is kept beside it: slot1.sav
 * becomes slot1.sav.v1.
 *
 * @param path file
 * @param f run, untouched on failure
 * @param s simulation, untouched on failure
 * @return true on success
 */
bool save_read(const char *path, flow_t *f, sim_t *s);

/**
 * @brief Why save_read has refused the last file
 *
 * @param none
 * @return text for the player, "" when it was loaded
 */
const char *save_problem(void);

/**
 * @brief Checksum of everything about a level that a save would hold
 *
 * @param s simulation
 * @return equal numbers for simulations that go on in the same way
 */
uint32_t save_sum(const sim_t *s);

/**
 * @brief File name of a slot of the campaign that is being played
 *
 * Every map pack has files of its own, such as "annex-slot1.sav".
 *
 * @param slot 0 to SAVE_SLOTS - 1
 * @return path, valid until the next call
 */
const char *save_path(int slot);

#endif // SAVEGAME_H
```

```c
// src/savegame.c
#include "savegame.h"
#include "codec.h"
#include "paths.h"
#include "migrate.h"
#include "raylib.h"
#include "sane.h"
#include <stdio.h>
#include <string.h>

// Reason for files that are cut off, changed, or no saves at all.
#define DAMAGED "This save is damaged"
// Number of chunks in a file.
#define CHUNKS 5

/**
 * @brief Everything one file describes
 */
typedef struct {
  flow_t flow;            // Run.
  sim_t sim;              // Level in play.
  uint32_t map;           // Checksum of the map file, 0 when nobody knows.
  char campaign[SAVE_ID]; // Short name of the campaign.
} game_t;

// Function that transfers the content of one chunk.
typedef void (*chunk_fn)(codec_t *c, game_t *g);

// Game while it is written or read.
static game_t work;
// File content.
static uint8_t bytes[SAVE_MAX];
// Why the last file was refused, NULL when it was not.
static const char *problem;

/**
 * @brief Transfer weapons, ammunition and keys
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_belongings(codec_t *c, player_t *p) {
  codec_int(c, &p->weapon);
  for (int i = 0; i < WEAPON_COUNT; ++i)
    codec_bool(c, &p->owned[i]);
  for (int i = 0; i < 3; ++i)
    codec_int(c, &p->ammo[i]), codec_bool(c, &p->keys[i]);
}

/**
 * @brief Transfer a player
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_player(codec_t *c, player_t *p) {
  codec_float(c, &p->pos.x), codec_float(c, &p->pos.y), codec_float(c, &p->z);
  codec_float(c, &p->vz), codec_float(c, &p->yaw), codec_float(c, &p->pitch);
  codec_float(c, &p->health.hp), codec_float(c, &p->health.armor);
  codec_float(c, &p->health.absorb), codec_float(c, &p->cooldown);
  io_belongings(c, p);
}

/**
 * @brief Transfer counters
 *
 * @param c codec
 * @param t counters
 * @return none
 */
static void io_tally(codec_t *c, tally_t *t) {
  codec_int(c, &t->kills), codec_int(c, &t->enemies);
  codec_int(c, &t->items), codec_int(c, &t->item_total);
  codec_int(c, &t->secrets), codec_int(c, &t->secret_total);
  codec_int(c, &t->score);
}

/**
 * @brief PLYR: the player now and the player carried into the level
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_plyr(codec_t *c, game_t *g) {
  io_player(c, &g->sim.player);
  codec_bool(c, &g->flow.carrying);
  io_player(c, &g->flow.carry);
}

/**
 * @brief Transfer the walking field, so enemies keep their way
 *
 * Steps are stored plus one, which turns "no way" from -1 into 0.
 *
 * @param c codec
 * @param f field
 * @return none
 */
static void io_nav(codec_t *c, field_t *f) {
  for (int i = 0; i < PATH_MAX; ++i) {
    uint16_t steps = (uint16_t)(f->dist[i] + 1);
    codec_u16(c, &steps);
    f->dist[i] = (int)steps - 1;
  }
}

/**
 * @brief Transfer the name of the campaign, two letters at a time
 *
 * @param c codec
 * @param id name, zeros behind it
 * @return none
 */
static void io_id(codec_t *c, char id[SAVE_ID]) {
  for (int i = 0; i < SAVE_ID; i += 2) {
    uint16_t pair = (uint16_t)((uint8_t)id[i] | (uint8_t)id[i + 1] << 8);
    codec_u16(c, &pair);
    id[i] = (char)(pair & 0xFF), id[i + 1] = (char)(pair >> 8);
  }
}

/**
 * @brief WRLD: level, difficulty, time, chance, found secrets and the map
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_wrld(codec_t *c, game_t *g) {
  codec_int(c, &g->flow.level), codec_int(c, &g->flow.skill);
  codec_int(c, &g->sim.tick), codec_u32(c, &g->sim.rng.state);
  for (int i = 0; i < LINEDEF_MAX; ++i)
    codec_bool(c, &g->sim.found[i]);
  io_nav(c, &g->sim.nav), codec_u32(c, &g->map), io_id(c, g->campaign);
}

/**
 * @brief Transfer the movement of one sector
 *
 * @param c codec
 * @param m mover
 * @return none
 */
static void io_mover(codec_t *c, mover_t *m) {
  int state = (int)m->state;
  codec_int(c, &state), m->state = (move_t)state;
  codec_bool(c, &m->lift);
  codec_float(c, &m->goal), codec_float(c, &m->wait);
}

/**
 * @brief SECT: heights and movement of every sector
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_sect(codec_t *c, game_t *g) {
  for (int i = 0; i < DEF_MAX; ++i) {
    codec_float(c, &g->sim.level.live[i].floor);
    codec_float(c, &g->sim.level.live[i].ceil);
    io_mover(c, &g->sim.level.movers[i]);
  }
}

/**
 * @brief Transfer a direction or speed
 *
 * @param c codec
 * @param v vector
 * @return none
 */
static void io_vector(codec_t *c, Vector3 *v) {
  codec_float(c, &v->x), codec_float(c, &v->y), codec_float(c, &v->z);
}

/**
 * @brief Transfer one enemy, item or projectile
 *
 * @param c codec
 * @param e thing
 * @return none
 */
static void io_ent(codec_t *c, ent_t *e) {
  int kind = (int)e->kind;
  codec_int(c, &kind), e->kind = (kind_t)kind;
  codec_float(c, &e->pos.x), codec_float(c, &e->pos.y), codec_float(c, &e->z);
  io_vector(c, &e->vel), codec_float(c, &e->hp), codec_float(c, &e->damage);
  codec_float(c, &e->timer), codec_float(c, &e->wind), codec_float(c, &e->hurt);
  codec_bool(c, &e->awake), codec_bool(c, &e->dead);
}

/**
 * @brief ENTS: every enemy, item and projectile
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_ents(codec_t *c, game_t *g) {
  for (int i = 0; i < ENT_MAX; ++i)
    io_ent(c, &g->sim.ents[i]);
}

/**
 * @brief STAT: level counters and totals of the run
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_stat(codec_t *c, game_t *g) {
  io_tally(c, &g->sim.tally);
  io_tally(c, &g->flow.total);
  codec_int(c, &g->flow.ticks);
}

// Chunk names and their functions, in file order.
static const char NAMES[CHUNKS][5] = {"PLYR", "WRLD", "SECT", "ENTS", "STAT"};
static const chunk_fn FUNCS[CHUNKS] = {io_plyr, io_wrld, io_sect, io_ents,
                                       io_stat};

/**
 * @brief Transfer four letters and check them when reading
 *
 * @param c codec
 * @param name expected letters
 * @return none
 */
static void io_name(codec_t *c, const char *name) {
  uint32_t want = 0;
  for (int i = 0; i < 4; ++i)
    want |= (uint32_t)(unsigned char)name[i] << (8 * i);
  uint32_t got = want;
  codec_u32(c, &got);
  c->ok = c->ok && got == want;
}

/**
 * @brief Transfer the header: magic, version, flags and chunk count
 *
 * @param c codec
 * @return none
 */
static void io_header(codec_t *c) {
  uint16_t version = SAVE_VERSION, flags = 0;
  uint32_t count = CHUNKS;
  io_name(c, "KENG");
  codec_u16(c, &version), codec_u16(c, &flags), codec_u32(c, &count);
  c->ok = c->ok && version == SAVE_VERSION && count == CHUNKS;
}

/**
 * @brief Fill in the size of a chunk, or compare it when reading
 *
 * @param c codec after the content
 * @param mark codec at the size field
 * @param size size found in the file, used when reading
 * @return none
 */
static void close_chunk(codec_t *c, codec_t *mark, uint32_t size) {
  uint32_t used = (uint32_t)(c->pos - mark->pos - 4);
  if (c->writing)
    codec_u32(mark, &used);
  else
    c->ok = c->ok && used == size;
}

/**
 * @brief Transfer one chunk: name, size and content
 *
 * The size is written as 0 first and filled in when the content is known.
 *
 * @param c codec
 * @param g game
 * @param i chunk number
 * @return none
 */
static void io_chunk(codec_t *c, game_t *g, int i) {
  io_name(c, NAMES[i]);
  codec_t mark = *c;
  uint32_t size = 0;
  codec_u32(c, &size), FUNCS[i](c, g);
  close_chunk(c, &mark, size);
}

/**
 * @brief Transfer a whole file without its checksum
 *
 * @param g game
 * @param size bytes that may be used
 * @param writing direction
 * @return bytes used, 0 on failure
 */
static size_t io_game(game_t *g, size_t size, bool writing) {
  codec_t c = {bytes, size, 0, writing, true};
  io_header(&c);
  for (int i = 0; i < CHUNKS; ++i)
    io_chunk(&c, g, i);
  return c.ok ? c.pos : 0;
}

/**
 * @brief Write the buffer to a new file and put it in place of the old one
 *
 * @param path file
 * @param size bytes to write
 * @return true on success
 */
static bool store(const char *path, size_t size) {
  const char *temp = TextFormat("%s.tmp", path);
  FILE *f = path[0] != '\0' ? fopen(temp, "wb") : NULL;
  if (f == NULL)
    return false;
  bool ok = fwrite(bytes, 1, size, f) == size;
  return fclose(f) == 0 && ok && paths_replace(temp, path);
}

/**
 * @brief Write the work game into a file
 *
 * @param path file
 * @return true on success
 */
static bool write_work(const char *path) {
  size_t n = io_game(&work, SAVE_MAX - 4, true);
  codec_t end = {bytes, SAVE_MAX, n, true, n > 0};
  uint32_t crc = codec_crc(bytes, n);
  codec_u32(&end, &crc);
  return end.ok && store(path, end.pos);
}

bool save_write(const char *path, const flow_t *f, const sim_t *s) {
  memset(work.campaign, 0, SAVE_ID);
  snprintf(work.campaign, SAVE_ID, "%s", campaign_now()->id);
  work.flow = *f, work.sim = *s, work.map = flow_map_sum(f);
  return write_work(path);
}

uint32_t save_sum(const sim_t *s) {
  memset(&work, 0, sizeof(work)), work.sim = *s;
  return codec_crc(bytes, io_game(&work, SAVE_MAX - 4, true));
}

/**
 * @brief Read a file into the buffer
 *
 * @param path file
 * @return bytes read, 0 when missing
 */
static size_t slurp(const char *path) {
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return 0;
  size_t n = fread(bytes, 1, SAVE_MAX, f);
  return fclose(f) == 0 ? n : 0;
}

/**
 * @brief Read a file and check its checksum
 *
 * @param path file
 * @return bytes before the checksum, 0 when missing or damaged
 */
static size_t fetch(const char *path) {
  size_t n = slurp(path);
  codec_t end = {bytes, n, n - 4, false, n > 4};
  uint32_t crc = 0;
  codec_u32(&end, &crc);
  return end.ok && crc == codec_crc(bytes, n - 4) ? n - 4 : 0;
}

/**
 * @brief Ask whether the work game can be played
 *
 * @param none
 * @return NULL when nothing is impossible, otherwise the reason
 */
static const char *judge(void) {
  const flow_t *f = &work.flow;
  bool ok = f->skill >= 0 && f->skill <= 2 && f->ticks >= 0 &&
            (!f->carrying || sane_player(&f->carry));
  return ok && !sane_level(&work.sim) ? NULL
                                      : "This save cannot come from the game";
}

/**
 * @brief Whether a save belongs to the map that is installed
 *
 * The map may have changed since. Then doors, walls and things may not be
 * where the save expects them. A save of version 1 does not know its map.
 *
 * @param none
 * @return true when both are the same, or nobody knows
 */
static bool same_map(void) {
  return work.map == 0 || (work.map == flow_map_sum(&work.flow) &&
                           strcmp(work.campaign, campaign_now()->id) == 0);
}

/**
 * @brief Load the map of the work game, and put what moves into it
 *
 * @param n bytes before the checksum
 * @return true when both worked
 */
static bool fill_level(size_t n) {
  return flow_enter(&work.flow, &work.sim) && io_game(&work, n, false) == n;
}

/**
 * @brief Decode the buffer into the work game
 *
 * The first pass finds the level number, then the map is loaded, and the
 * second pass puts everything that moves into it.
 *
 * @param n bytes before the checksum
 * @return NULL when the game can be played, otherwise the reason
 */
static const char *decode(size_t n) {
  memset(&work, 0, sizeof(work));
  if (io_game(&work, n, false) != n || work.campaign[SAVE_ID - 1] != '\0')
    return DAMAGED;
  if (!same_map())
    return "The map of this save was changed";
  return fill_level(n) ? judge() : "The level of this save is missing";
}

/**
 * @brief Convert the file in memory and read it
 *
 * @param b file without its checksum
 * @return NULL when the work game is ready, otherwise the reason
 */
static const char *read_blob(blob_t *b) {
  if (migrate_version(b) > SAVE_VERSION)
    return "This save is from a newer game";
  return migrate_save(b) ? decode(b->size) : DAMAGED;
}

/**
 * @brief Read a file into the work game
 *
 * @param path file
 * @param version receives the version of the file
 * @return NULL when the work game is ready, otherwise the reason
 */
static const char *read_work(const char *path, int *version) {
  blob_t b = {bytes, fetch(path), SAVE_MAX - 4};
  *version = migrate_version(&b);
  return FileExists(path) ? read_blob(&b) : "This slot is empty";
}

/**
 * @brief Copy a file, unless the copy exists already
 *
 * @param from file
 * @param to name of the copy
 * @return true when there is a new and complete copy
 */
static bool keep_copy(const char *from, const char *to) {
  int size = 0;
  unsigned char *data = FileExists(to) ? NULL : LoadFileData(from, &size);
  const char *temp = TextFormat("%s.tmp", to);
  bool ok =
      data != NULL && SaveFileData(temp, data, size) && paths_replace(temp, to);
  return UnloadFileData(data), ok;
}

/**
 * @brief Write an old save again in the new format, and keep the old file
 *
 * When the old file cannot be kept, nothing is written. The game goes on, and
 * the file is converted again next time.
 *
 * @param path file that was read into the work game
 * @param version its version
 * @return none
 */
static void renew(const char *path, int version) {
  if (version == SAVE_VERSION ||
      !keep_copy(path, TextFormat("%s.v%d", path, version)))
    return;
  work.map = flow_map_sum(&work.flow);
  snprintf(work.campaign, SAVE_ID, "%s", campaign_now()->id);
  write_work(path);
}

bool save_read(const char *path, flow_t *f, sim_t *s) {
  int version;
  problem = read_work(path, &version);
  if (problem == NULL)
    *f = work.flow, *s = work.sim, renew(path, version);
  return problem == NULL;
}

const char *save_problem(void) { return problem ? problem : ""; }

const char *save_path(int slot) {
  static char path[64];
  const char *id = campaign_now()->id, *dash = id[0] != '\0' ? "-" : "";
  snprintf(path, sizeof(path), "%s%sslot%d.sav", id, dash, slot + 1);
  return path;
}
```

```c
// src/version.h
#ifndef VERSION_H
#define VERSION_H

// The version is written here and nowhere else.
// Major: raise it when the game becomes a really different one. Save files
// have a version of their own, see savegame.h.
#define VERSION_MAJOR 1
// Minor: raise it for something new, and set the patch back to 0.
#define VERSION_MINOR 2
// Patch: raise it when a release only fixes bugs.
#define VERSION_PATCH 0

// Turn a number into text. Two steps, so that the macro is replaced first.
#define VERSION_QUOTE(n) #n
#define VERSION_WORD(n) VERSION_QUOTE(n)

// The version as text, such as "1.2.0".
#define VERSION_TEXT                                                           \
  VERSION_WORD(VERSION_MAJOR)                                                  \
  "." VERSION_WORD(VERSION_MINOR) "." VERSION_WORD(VERSION_PATCH)
// Title of the window.
#define VERSION_TITLE "kENGINE " VERSION_TEXT

#endif // VERSION_H
```

```c
// tests/migrate_test.c
#include "bot.h"
#include "codec.h"
#include "migrate.h"
#include "raylib.h"
#include "sane.h"
#include "savegame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A real save, written by version 1.0.0 of the game in lesson 0xEF.
#define OLD "tests/data/slot-v1.sav"
// Files of the test.
#define SLOT "build/slot.sav"
#define KEPT "build/slot.sav.v1"
#define EDIT "build/edit.sav"
// Steps between two saves of the bot, and random changes to each of them.
#define PACE 1200
#define CHANGES 15

// Runs and levels.
static flow_t flow, other;
static sim_t sim, back;
static bot_t bot;
static rng_t chance = {2026u};
// Forged copies, and how many of them were loaded.
static int forged, loaded;

/**
 * @brief Copy a file
 *
 * @param from file
 * @param to name of the copy
 * @return none
 */
static void copy(const char *from, const char *to) {
  int size;
  unsigned char *data = LoadFileData(from, &size);
  assert(data && SaveFileData(to, data, size)), UnloadFileData(data);
}

/**
 * @brief Whether two files hold the same bytes
 *
 * @param a first file
 * @param b second file
 * @return true when they do
 */
static bool equal(const char *a, const char *b) {
  int n, m;
  unsigned char *x = LoadFileData(a, &n), *y = LoadFileData(b, &m);
  bool same = x && y && n == m && memcmp(x, y, (size_t)n) == 0;
  return UnloadFileData(x), UnloadFileData(y), same;
}

/**
 * @brief Version of a file
 *
 * @param path file
 * @return the byte behind the four letters
 */
static int version_of(const char *path) {
  int size, version;
  unsigned char *data = LoadFileData(path, &size);
  assert(data && size > 4), version = data[4];
  return UnloadFileData(data), version;
}

/**
 * @brief The old save is loaded with everything that was in it
 *
 * @param none
 * @return none
 */
static void test_old(void) {
  remove(KEPT), copy(OLD, SLOT), assert(version_of(SLOT) == 1);
  assert(save_read(SLOT, &flow, &sim) && save_problem()[0] == '\0');
  assert(flow.level == 1 && flow.carrying && flow.ticks == 1728);
  assert(sim.tick == 1500 && sim.tally.kills == 9 && sim.tally.score == 1475);
  assert(sim.player.health.hp == 100.0f);
}

/**
 * @brief The slot is new now, the old file is kept, and both are the same game
 *
 * @param none
 * @return none
 */
static void test_kept(void) {
  assert(equal(OLD, KEPT) && version_of(SLOT) == SAVE_VERSION);
  assert(save_read(SLOT, &other, &back) && save_sum(&back) == save_sum(&sim));
  assert(memcmp(&other.total, &flow.total, sizeof(flow.total)) == 0);
}

/**
 * @brief A file that was kept is never replaced
 *
 * @param none
 * @return none
 */
static void test_keeper(void) {
  assert(SaveFileText(KEPT, (char[]){"mine"})), copy(OLD, SLOT);
  assert(save_read(SLOT, &other, &back) && save_sum(&back) == save_sum(&sim));
  assert(GetFileLength(KEPT) == 4 && equal(OLD, SLOT)), remove(KEPT);
}

/**
 * @brief Let the bot play one step
 *
 * @param none
 * @return true while the level goes on
 */
static bool play_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  return sim.status == SIM_PLAYING;
}

/**
 * @brief The bot finishes the level that began with version 1.0.0
 *
 * @param none
 * @return none
 */
static void test_go_on(void) {
  bot = (bot_t){0};
  while (play_step())
    ;
  assert(sim.status == SIM_DONE);
  printf("migrate: the old save is finished after %d steps\n", sim.tick);
}

/**
 * @brief Pretended step: one more letter and the next version
 *
 * @param b file
 * @param letter letter that tells which step it was
 * @return true
 */
static bool pretend(blob_t *b, char letter) {
  b->data[b->size++] = (uint8_t)letter;
  return migrate_stamp(b, migrate_version(b) + 1), true;
}

/**
 * @brief Pretended step from version 1 to 2
 *
 * @param b file
 * @return true
 */
static bool step_a(blob_t *b) { return pretend(b, 'a'); }

/**
 * @brief Pretended step from version 2 to 3
 *
 * @param b file
 * @return true
 */
static bool step_b(blob_t *b) { return pretend(b, 'b'); }

/**
 * @brief Pretended step that forgets to write the new version
 *
 * @param b file
 * @return true
 */
static bool forgets(blob_t *b) { return b->size > 0; }

/**
 * @brief Every step runs once and in order, from whatever version
 *
 * @param none
 * @return none
 */
static void test_chain(void) {
  const migrate_fn good[] = {step_a, step_b};
  uint8_t data[20] = {0, 0, 0, 0, 1};
  blob_t b = {data, 12, 20};
  assert(migrate_chain(&b, good, 2) && memcmp(data + 12, "ab", 3) == 0);
  b.size = 12, migrate_stamp(&b, 2), migrate_chain(&b, good, 2);
  assert(b.size == 13 && data[12] == 'b' && migrate_version(&b) == 3);
}

/**
 * @brief New files stay as they are, unknown ones and bad steps are refused
 *
 * @param none
 * @return none
 */
static void test_refuse(void) {
  const migrate_fn good[] = {step_a, step_b}, bad[] = {forgets};
  uint8_t data[20] = {0};
  blob_t b = {data, 12, 20};
  migrate_stamp(&b, 3), assert(migrate_chain(&b, good, 2) && b.size == 12);
  assert(!migrate_chain(&b, good, 1)), migrate_stamp(&b, 1);
  assert(!migrate_chain(&b, bad, 1) && migrate_version(&(blob_t){0}) == 0);
}

/**
 * @brief Try the first bytes of an old file, in memory that ends with them
 *
 * @param old bytes of the file
 * @param n number of bytes
 * @param more room behind them
 * @return true when they were converted
 */
static bool converts(const unsigned char *old, size_t n, size_t more) {
  unsigned char *part = memcpy(MemAlloc((unsigned)(n + more)), old, n);
  bool ok = migrate_save(&(blob_t){part, n, n + more});
  return MemFree(part), ok;
}

/**
 * @brief An old file that is cut off before the end of WRLD is refused
 *
 * @param none
 * @return none
 */
static void test_cut(void) {
  int size;
  unsigned char *old = LoadFileData(OLD, &size);
  for (size_t n = 0; n < 8000; ++n)
    assert(!converts(old, n, MIGRATE_WRLD));
  assert(!converts(old, (size_t)size - 4, MIGRATE_WRLD - 1));
  assert(converts(old, (size_t)size - 4, MIGRATE_WRLD)), UnloadFileData(old);
}

/**
 * @brief Write a checksum that fits to the bytes before it
 *
 * @param data bytes of a file
 * @param size number of bytes
 * @return none
 */
static void sign(unsigned char *data, size_t size) {
  uint32_t sum = codec_crc(data, size - 4);
  codec_t c = {data, size, size - 4, true, true};
  codec_u32(&c, &sum);
}

/**
 * @brief Change some bits of a new save and make the checksum fit
 *
 * @param at place
 * @param mask bits to change
 * @return true when the game loads the file
 */
static bool loads(int at, int mask) {
  int size;
  unsigned char *data = LoadFileData(SLOT, &size);
  data[at] ^= (unsigned char)mask, sign(data, (size_t)size);
  assert(SaveFileData(EDIT, data, size)), UnloadFileData(data);
  return save_read(EDIT, &other, &back);
}

/**
 * @brief Spoil one thing in a level, and expect a certain rule to notice
 *
 * @param say text of the rule
 * @return none
 */
static void broken(const char *say) {
  assert(save_write(SLOT, &flow, &sim) && !save_read(SLOT, &other, &back));
  assert(strcmp(sane_level(&sim), say) == 0);
  assert(strstr(save_problem(), "cannot come from the game"));
  assert(flow_enter(&flow, &sim) && !sane_level(&sim));
}

/**
 * @brief Rules about the player
 *
 * @param none
 * @return none
 */
static void test_player(void) {
  flow_new(&flow, 1), assert(flow_enter(&flow, &sim));
  sim.player.weapon = 3, broken("the player has what nobody can have");
  sim.player.health.hp = 0.0f, broken("the player is dead");
  sim.player.cooldown = 1e6f, broken("the player falls or waits too long");
  sim.player.pos = (Vector2){0.5f, 0.5f}, broken("the player is in a wall");
  sim.player.z = -5.0f, broken("the player is squeezed");
}

/**
 * @brief Find an enemy
 *
 * @param none
 * @return the first one in the level
 */
static ent_t *enemy(void) {
  ent_t *e = sim.ents;
  while (!kind_is_enemy(e->kind))
    ++e;
  return e;
}

/**
 * @brief Rules about enemies
 *
 * @param none
 * @return none
 */
static void test_enemy(void) {
  enemy()->timer = 1e6f, broken("a thing cannot exist");
  enemy()->hp = 9999.0f, broken("an enemy is half dead or in a wall");
  enemy()->dead = true, broken("an enemy is half dead or in a wall");
  enemy()->kind = K_NONE, broken("the counters do not add up");
}

/**
 * @brief Rules about sectors and counters
 *
 * @param none
 * @return none
 */
static void test_level(void) {
  sim.level.live[1].floor -= 1.0f, broken("a sector is not in its place");
  sim.level.movers[1].state = MOVE_WAIT, broken("a sector is not in its place");
  sim.tally.items = 1, broken("the counters do not add up");
  sim.tally.secrets = 9, broken("the counters do not add up");
}

/**
 * @brief Save and load, then try copies with a wrong bit and a good checksum
 *
 * @param none
 * @return none
 */
static void spoil(void) {
  assert(save_write(SLOT, &flow, &sim) && save_read(SLOT, &other, &back));
  assert(save_sum(&back) == save_sum(&sim));
  for (int i = 0; i < CHANGES; ++i, ++forged) {
    int at = rng_range(&chance, 0, GetFileLength(SLOT) - 5);
    loaded += loads(at, 1 << rng_range(&chance, 0, 7));
  }
}

/**
 * @brief Play the current level and save it again and again
 *
 * @param none
 * @return none
 */
static void play_level(void) {
  bot = (bot_t){0}, assert(flow_enter(&flow, &sim));
  do
    if (sim.tick % PACE == 0)
      spoil();
  while (play_step());
}

/**
 * @brief No save of a real game is refused, whenever it is written
 *
 * @param none
 * @return none
 */
static void test_real(void) {
  flow_new(&flow, 1), play_level();
  while (flow_finish(&flow, &sim))
    play_level();
  assert(loaded < forged);
  printf("migrate: %d real saves are fine, and %d of %d forged ones\n",
         forged / CHANGES, loaded, forged);
}

/**
 * @brief Try the save while another campaign is chosen
 *
 * @param c campaign
 * @return none
 */
static void other_map(const campaign_t *c) {
  campaign_use(c), assert(!loads(0, 0)), campaign_use(NULL);
  assert(strcmp(save_problem(), "The map of this save was changed") == 0);
}

/**
 * @brief A save fits to one map of one campaign only
 *
 * @param none
 * @return none
 */
static void test_map(void) {
  flow_new(&flow, 1), assert(flow_enter(&flow, &sim));
  assert(save_write(SLOT, &flow, &sim) && loads(0, 0));
  other_map(&(campaign_t){"", "Changed", CAMPAIGN + 1, 5});
  other_map(&(campaign_t){"else", "Renamed", CAMPAIGN, 6});
}

/**
 * @brief The other reasons to refuse a file
 *
 * @param none
 * @return none
 */
static void test_reasons(void) {
  assert(!loads(0, 1) && strstr(save_problem(), "damaged"));
  assert(!loads(4, 2 ^ 1) && strstr(save_problem(), "damaged"));
  assert(!loads(4, 2 ^ 7) && strstr(save_problem(), "newer game"));
  assert(!save_read("build/none.sav", &other, &back));
  assert(strcmp(save_problem(), "This slot is empty") == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_old(), test_kept(), test_keeper(), test_go_on();
  test_chain(), test_refuse(), test_cut(), test_player();
  test_enemy(), test_level(), test_real(), test_map(), test_reasons();
  printf("migrate: every test passed\n");
  return 0;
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
 * @param version version of the format to write into the file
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
 * @brief A new save is loaded, one that only claims another version is not
 *
 * @param none
 * @return none
 */
static void test_save(void) {
  flow_new(&flow, 1);
  assert(flow_enter(&flow, &sim) && save_write(SAVE_FILE, &flow, &sim));
  assert(take() > 8 && bytes[VERSION_AT] == SAVE_VERSION);
  assert(!loads(SAVE_VERSION + 1) && !loads(0) && !loads(1));
  assert(loads(SAVE_VERSION));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_text(), test_notes(), test_save();
  puts("version: title, notes and saves are fine in " VERSION_TEXT);
  return 0;
}
```

`changes.txt`:

```text
# What changed for the player. The newest version comes first.
# Every change begins with new, changed or fixed.
version 1.2.0
new: Older saves are converted, and the old file is kept beside the new one.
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
test: $(TESTS) $(BIN) $(CAVE) build/manifest build/relnotes build/apidoc
	@for t in $(TESTS); do $(TRIAL) ./$$t || exit 1; done
	@$(TRIAL) sh tests/missing_test.sh
	@$(TRIAL) sh tests/build_test.sh
	@$(TRIAL) sh tests/loaders_test.sh
	@$(TRIAL) CC="$(CC)" sh tests/library_test.sh "$(INCLUDES)"
	@$(TRIAL) sh tests/reference_test.sh $(PUBLIC)
	@$(TRIAL) sh tests/modrun_test.sh
	@$(TRIAL) sh tests/lantern_test.sh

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

The folder `tests/data` holds a real save, written by the unchanged game of lesson `0xEF`. Put it into your third slot, but look first whether you have a save of your own there:

```sh
make
SAVES="$HOME/Library/Application Support/kENGINE"
mkdir -p "$SAVES"
cp -n tests/data/slot-v1.sav "$SAVES/slot3.sav"
make run
```

Choose "Load game" and "Slot 3". You stand in The Cisterns with 100 health, 9 kills and 1,475 points, as somebody left it in version 1.0.0. Now look into the folder:

```sh
ls -l "$SAVES"
```

The new file has 25,951 bytes. Beside it lies `slot3.sav.v1` with 25,923 bytes, the old one. The difference is 28, exactly what the step inserts.

"Load game" says more than before when it fails. "This slot is empty", "This save is damaged", "This save is from a newer game", "The map of this save was changed", "The level of this save is missing" and "This save cannot come from the game" are different problems, and you can do something about some of them.

## Line by line

### `migrate.c`

`migrate_version` reads the two bytes of the version, lowest first: 2 and 0 are 2 + 0 * 256 = 2. A file that is too short has version 0. `migrate_stamp` writes them.

`migrate_chain` takes a list of functions. `steps[0]` goes from 1 to 2. For a file of version 1 and one step, the loop runs once, and then version and `count + 1` are both 2. After every step it looks whether the version really rose by one. A step that forgets its stamp would otherwise lead to the wrong next step.

`from_1_to_2` is our step. `find_chunk` jumps from chunk to chunk: name, size, content. `whole_chunk` asks before each jump whether the chunk ends inside of the file. The order of that question matters. `at + 8 <= size` comes first, and then we compare with what is *left*. If we wrote `at + size <= end`, a gigantic size could make the sum wrap around to a small number.

`grow_chunk` moves everything behind the chunk 28 bytes back with `memmove`, which may copy between places that overlap. Then it fills the gap with zeros and corrects the size. `get_size` and `put_size` read and write four bytes.

`migrate_save` is the chain with our list `STEPS`. A new version adds one name there.

### `savegame.c`

`save_read` calls `read_work` and copies the result only if there is no problem. `read_work` gets the file and its version, `read_blob` refuses newer files, converts older ones and calls `decode`:

- The first pass reads everything, to learn level, map and campaign.
- `same_map` compares them with what is installed. A map of 0 means "unknown" and is accepted.
- `fill_level` loads the map and reads the file a second time into it.
- `judge` asks whether that game can exist.

`renew` writes an old save again, after `keep_copy` has made the backup. `keep_copy` refuses when there is a backup already. `io_id` transfers the name of the campaign, two letters in each number. `write_work` is the old end of `save_write`, used twice now, and `save_problem` returns the reason for the player.

### `sane.c`

`RULES` is a table: a sentence and a function. `sane_level` goes through it from top to bottom and returns the first sentence whose function says no. The rules about numbers come first, because the others calculate with them.

- `player_right`: weapons, ammunition and health within their limits, and the weapon in the hand is one you own.
- `player_lives`: you cannot save after your death.
- `player_calm`: no endless pause of a weapon, no fall faster than anything falls.
- `player_open` and `player_room`: not in a wall, and with a place to stand. `on_map` and `in_open` help them.
- `things_right` asks `thing_right` for each thing: a known kind, on the map, a believable speed.
- `enemies_right` asks `enemy_right`: not more health than its kind has, dead exactly when it has none, not in a wall.
- `sectors_right` asks `sector_right`: a sector at rest is where the map has it. One that moves must lie between its two ends, and `moving_right` and `between` check that. A door that rises from 0 to 3 may be at 1.2 but not at 3.5.
- `counts_right`: the enemies that you killed and those that live (`left` counts them) make all enemies. If there were 13, and 9 are dead, 4 must be standing somewhere.

## Under the hood

- **The file has its own version number.** In `0xDE` it was the first number of the game, 1. But a game changes for many reasons, and the file only sometimes. Now the format is 2 while the game is 1.2.0.
- **We nearly forgot the demos.** The checksum at the end of a demo is made from the same bytes as a save. With 28 more bytes it is another number. While we wrote this chapter, a demo from `0xF5` played perfectly and then said "It ended differently!". That is why the game is now 1.2.0: a demo of 1.1.0 is refused with the right reason.
- **Keep old files forever.** `slot-v1.sav` is worth more than any made-up example, because our imagination of the old format may be wrong, and the file is not. Whenever you change the format, save a game first and add the file to the tests.
- **An old save and a changed map.** For version 1 nobody can compare the map. The rules in `sane.c` catch many of these cases, for example when a door is at the wrong height, but not all.
- **Going back.** The old game cannot read the new file. Whoever goes back to 1.0.0 gives the `.v1` file its old name.

## Testing

```text
migrate: the old save is finished after 3155 steps
migrate: 23 real saves are fine, and 299 of 345 forged ones
migrate: every test passed
version: title, notes and saves are fine in 1.2.0
```

`migrate_test.c` loads the old file, compares level, kills and points, and lets the bot play it to the exit. It arrives in step 3,155, the same step as in the demo of the last lesson. So the old game did not only load, it goes on exactly as it would have.

The chain is tested with pretended steps as well: from 1 and from 2, a file that is new already, and a step that forgets its stamp. The old file is cut off at 8,000 places.

A check that is too strict would be worse than none, because it would refuse honest games. So the bot saves 23 times during the whole campaign, and all are accepted. We also let a random player run through every level 40 times, nearly a million steps (974,171), and asked the rules after every one. They never complained.

Seven broken versions failed: writing over the backup, always taking the first step, a forgotten stamp, a forgotten size, no comparison of the map, a weapon nobody owns, and a door in the air. The second one passed at first, because there is only one real step. That is why the pretended ones exist.

## Common mistakes

- **Converting the file in place.** If the light goes out in the middle, both versions are gone.
- **One function that knows all versions.** It grows with every version and is never finished.
- **Changing an old step.** Files that took it last year look different from those that take it today.
- **Testing with a file from the new program.** Then you test your memory of the old format.
- **Refusing without a reason.** "Cannot load" makes people delete good files.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You loaded the old save and found the `.v1` file.
- You can explain why there are zeros in the new bytes.
- You can say what happens if `slot3.sav.v1` exists already.
- You can name three rules of `sane_level`.
- `make test` passes.

## Exercises

1. Version 3 shall store the name of the player, 16 bytes at the end of `PLYR`. Which functions do you write, and what do you change?
2. A file of version 1 has a chunk `WRLD` at place 200 with a size of 9,000. At which place are the zeros inserted?
3. Why is the player's position compared with the walls *after* the map was loaded?
4. Change one byte in the middle of a save and load it. Which sentence do you see, and why not "cannot come from the game"?

## Answers

1. `from_2_to_3`, which grows `PLYR` by 16, and its name in `STEPS`. `SAVE_VERSION` becomes 3, and `io_plyr` transfers the name. `from_1_to_2` stays as it is.
2. At 200 + 8 + 9,000 = 9,208, right behind its content.
3. The walls are in the map file and not in the save.
4. "This save is damaged". The checksum does not fit, and nobody looks any further.

## What you learned

- A format needs a version number of its own from the first day.
- Small steps in a chain keep every old file readable.
- Keep the original until the new file has proved itself, and longer.
- Ask not only "is the file intact?" but also "can this be true?".

## Next

Mods, packs, a library, two games, a reference, demos and old saves: in [Lesson 0xF7](chapter-0xF7-beyond-milestone.md) all of it has to work together, on one player's computer.
