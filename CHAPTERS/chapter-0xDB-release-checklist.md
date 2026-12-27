# Lesson 0xDB - Release Checklist

> **Before you start:** [Lesson 0xDA - Polish Pass](chapter-0xDA-polish-pass.md)
>
> **Goal:** soon other people will get our game. Before that we ask new questions: is every file really what its name says, is the license in every source, and did we leave our own saves in the folder? A program checks what a program can check, and it lists honestly what a person must still do. By the end you will be able to write such a checklist and look inside files to find out what they are.
>
> **Files:** [`lessons/0xDB-release-checklist/`](../lessons/0xDB-release-checklist/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses.

## What you need

- Lessons `0xC0` to `0xDA` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| release | a version of a program that is given to other people |
| license | the rules that say what others may do with a work |
| file format | the way in which bytes are ordered inside a file |
| signature | the first bytes of a file, which tell its format |
| leftover | a file that stayed behind by accident |
| path | the address of a file on a computer |

## Working is not the same as ready

The quality checklist from `0xD8` asks: does the game work? It does. Still, the folder may not be ready to be given away. Imagine that you test the game, save in slot 1, and send the folder to a friend. The friend starts the game for the first time and finds your save in the menu. No rule of the game is broken, and it is still embarrassing.

A release has questions of its own:

| Question | What goes wrong without it |
| --- | --- |
| Does the quality checklist pass? | a broken game goes out |
| Is every picture and sound a real one? | it plays on one computer and not on another |
| Is it small enough? | nobody waits for the download |
| Are our own options and saves gone? | friends find our saves |
| Does every source name its license? | nobody knows if they may use it |
| Is no work left open? | a note to yourself goes out into the world |

## The first bytes tell the truth

Anyone can rename `song.wav` to `song.ogg`. The name is new, the content is not. A program that needs the real thing looks at the first bytes. Many formats begin with a **signature**:

| Format | First bytes |
| --- | --- |
| PNG | `0x89` `P` `N` `G` and a line break |
| OGG | `O` `g` `g` `S` |
| WAV | `R` `I` `F` `F` |

So six bytes are enough to know that a picture is no PNG. They do not prove that the rest of the file is fine. For that, somebody must look at it and listen to it.

## Searching the sources

Programmers leave notes in their code, such as `TODO: make this wall higher`. That is fine while they work. In a release such a note says "we forgot something". The checklist searches every source for the usual words.

It also searches for paths like `/Users/anna/game/map.json`. Such a path works on one computer in the world. On every other one the file is missing.

There is a funny problem. The words to search for stand in `release.c`, and that file is a source as well. The first thing the program would find is itself! C has a nice way out. Two texts next to each other are joined by the compiler, so `"TO" "DO"` becomes one word in the program and never appears as one word in the file.

## What a program cannot do

Three lines of the list have no function. The program prints them with an empty box:

1. Play from the title to the end.
2. Listen to every sound.
3. Start it on a second computer.

We could leave them out, and then the report would look perfect. That would be a lie. A good checklist shows what it does **not** know.

## The code

```text
src/
  release.h, release.c      <- new: the checklist
  qa.h, qa.c                <- back from 0xD8, one more sound in the list
  qa_rules.h, qa_rules.c    <- back from 0xD8
tests/
  release_test.c            <- new
tools/
  release_report.c          <- new: prints the list
```

`qa_rules` is unchanged. In `qa.c` one line is new: `step.ogg` from `0xDA` belongs to the files that must exist, so there are 29 of them now.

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
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `shell.h`, `shell.c` | the table of all menus | `0xCE` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `game.c` | the game loop with all screens | `0xDA` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `qa_rules.h`, `qa_rules.c` | rules that every map must keep | `0xD8` |

```c
// src/release.h
#ifndef RELEASE_H
#define RELEASE_H

#include <stdbool.h>

// Longest explanation of a result, with its ending zero.
#define RELEASE_NOTE 160

/**
 * @brief A check of a lesson folder that explains its result
 */
typedef bool (*release_fn)(const char *folder, char *note);

/**
 * @brief One line of the checklist
 */
typedef struct {
  const char *name; // What must be true before a release.
  release_fn check; // Check, or NULL when a person must do it.
} release_item_t;

/**
 * @brief Number of lines on the checklist
 *
 * @param none
 * @return count
 */
int release_count(void);

/**
 * @brief One line of the checklist
 *
 * @param i line, 0 to release_count() - 1
 * @return line
 */
const release_item_t *release_item(int i);

#endif // RELEASE_H
```

```c
// src/release.c
#include "release.h"
#include "qa.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

// Largest total size of the assets in bytes: two megabytes.
#define ASSETS_MAX (2L * 1024 * 1024)

/**
 * @brief A question about one file
 */
typedef bool (*file_fn)(const char *path);

// Names of files that the game writes while somebody plays.
static const char *const LEFTOVERS[] = {"settings.cfg", "keys.cfg", "slot1.sav",
                                        "slot2.sav", "slot3.sav"};
#define LEFTOVER_COUNT ((int)(sizeof(LEFTOVERS) / sizeof(LEFTOVERS[0])))
// Words that must not be in a finished source file. They are cut in two here,
// so that this file does not report itself.
static const char *const MARKS[] = {"TO"
                                    "DO",
                                    "FIX"
                                    "ME",
                                    "/Us"
                                    "ers/",
                                    "/ho"
                                    "me/",
                                    "C:"
                                    "\\\\"};
#define MARK_COUNT ((int)(sizeof(MARKS) / sizeof(MARKS[0])))

/**
 * @brief Whether every line of the quality checklist passes
 *
 * @param folder unused, the quality checklist runs where the program runs
 * @param note receives the number of lines, or the first failure
 * @return true when all pass
 */
static bool check_quality(const char *folder, char *note) {
  char why[QA_NOTE];
  (void)folder;
  for (int i = 0; i < qa_count(); ++i)
    if (!qa_check(qa_item(i), why))
      return snprintf(note, RELEASE_NOTE, "%s", qa_item(i)->name), false;
  return snprintf(note, RELEASE_NOTE, "%d lines", qa_count()), true;
}

/**
 * @brief Find the first file that gives a bad answer
 *
 * @param list files
 * @param ask question
 * @return its place in the list, list->count when all are good
 */
static unsigned first_bad(const FilePathList *list, file_fn ask) {
  unsigned i = 0;
  while (i < list->count && ask(list->paths[i]))
    ++i;
  return i;
}

/**
 * @brief Ask a question about every file of some kinds in a folder
 *
 * @param folder folder, searched with everything inside it
 * @param kinds endings such as ".c;.h"
 * @param ask question
 * @param note receives the number of files, or the first bad one
 * @return true when there are files and all are good
 */
static bool all_files(const char *folder, const char *kinds, file_fn ask,
                      char *note) {
  FilePathList list = LoadDirectoryFilesEx(folder, kinds, true);
  unsigned n = list.count, bad = first_bad(&list, ask);
  bad < n ? snprintf(note, RELEASE_NOTE, "%s", list.paths[bad])
          : snprintf(note, RELEASE_NOTE, "%u files", n);
  return UnloadDirectoryFiles(list), n > 0 && bad == n;
}

/**
 * @brief Whether a file begins with some bytes
 *
 * @param path file
 * @param magic bytes that every file of this kind begins with
 * @param size number of bytes, at most 8
 * @return true when they are there
 */
static bool begins(const char *path, const char *magic, size_t size) {
  char head[8] = {0};
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return false;
  size_t n = fread(head, 1, size, f);
  return fclose(f) == 0 && n == size && memcmp(head, magic, size) == 0;
}

/**
 * @brief Whether a file is a PNG picture
 *
 * @param path file
 * @return true when it begins like one
 */
static bool is_png(const char *path) { return begins(path, "\x89PNG\r\n", 6); }

/**
 * @brief Whether a file is an OGG sound
 *
 * @param path file
 * @return true when it begins like one
 */
static bool is_ogg(const char *path) { return begins(path, "OggS", 4); }

/**
 * @brief Whether a text file contains some text
 *
 * @param path file
 * @param text text to look for
 * @return true when it is there
 */
static bool contains(const char *path, const char *text) {
  char *all = LoadFileText(path);
  bool found = all != NULL && strstr(all, text) != NULL;
  UnloadFileText(all);
  return found;
}

/**
 * @brief Whether a source file names its license
 *
 * @param path file
 * @return true when it does
 */
static bool is_licensed(const char *path) {
  return contains(path, "MIT License") && contains(path, "Copyright (c)");
}

/**
 * @brief Whether a source file has no open work and no path of one computer
 *
 * @param path file
 * @return false when one of the marks is in it
 */
static bool is_finished(const char *path) {
  for (int i = 0; i < MARK_COUNT; ++i)
    if (contains(path, MARKS[i]))
      return false;
  return true;
}

/**
 * @brief Whether every picture is a PNG file
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all are
 */
static bool check_pictures(const char *folder, char *note) {
  return all_files(TextFormat("%s/assets", folder), ".png", is_png, note);
}

/**
 * @brief Whether every sound is an OGG file
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all are
 */
static bool check_sounds(const char *folder, char *note) {
  return all_files(TextFormat("%s/assets", folder), ".ogg", is_ogg, note);
}

/**
 * @brief Whether every source file names its license
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all do
 */
static bool check_license(const char *folder, char *note) {
  return all_files(TextFormat("%s/src", folder), ".c;.h", is_licensed, note);
}

/**
 * @brief Whether no source file is unfinished
 *
 * @param folder lesson folder
 * @param note receives the result
 * @return true when all are finished
 */
static bool check_finished(const char *folder, char *note) {
  return all_files(TextFormat("%s/src", folder), ".c;.h", is_finished, note);
}

/**
 * @brief Add up the size of every file in a list
 *
 * @param list files
 * @return bytes
 */
static long total_size(const FilePathList *list) {
  long size = 0;
  for (unsigned i = 0; i < list->count; ++i)
    size += DirectoryExists(list->paths[i]) ? 0 : GetFileLength(list->paths[i]);
  return size;
}

/**
 * @brief Whether the assets are small enough to download quickly
 *
 * @param folder lesson folder
 * @param note receives the size
 * @return true below ASSETS_MAX
 */
static bool check_size(const char *folder, char *note) {
  const char *assets = TextFormat("%s/assets", folder);
  FilePathList list = LoadDirectoryFilesEx(assets, NULL, true);
  long size = total_size(&list);
  snprintf(note, RELEASE_NOTE, "%ld of %ld bytes", size, ASSETS_MAX);
  return UnloadDirectoryFiles(list), size > 0 && size <= ASSETS_MAX;
}

/**
 * @brief Whether nobody's options, keys and saves are in the folder
 *
 * @param folder lesson folder
 * @param note receives the last file that must go
 * @return true when none is there
 */
static bool check_leftovers(const char *folder, char *note) {
  int found = 0;
  snprintf(note, RELEASE_NOTE, "none found");
  for (int i = 0; i < LEFTOVER_COUNT; ++i)
    if (FileExists(TextFormat("%s/%s", folder, LEFTOVERS[i])))
      snprintf(note, RELEASE_NOTE, "%s", LEFTOVERS[i]), ++found;
  return found == 0;
}

// The checklist.
static const release_item_t ITEMS[] = {
    {"the quality checklist passes", check_quality},
    {"every picture is a PNG file", check_pictures},
    {"every sound is an OGG file", check_sounds},
    {"the assets are below 2 MB", check_size},
    {"no options or saves are left", check_leftovers},
    {"every source has its license", check_license},
    {"no source is unfinished", check_finished},
    {"play from the title to the end", NULL},
    {"listen to every sound", NULL},
    {"start it on a second computer", NULL}};

int release_count(void) { return (int)(sizeof(ITEMS) / sizeof(ITEMS[0])); }

const release_item_t *release_item(int i) { return &ITEMS[i]; }
```

```c
// src/qa.h
#ifndef QA_H
#define QA_H

#include "sim.h"

// Longest explanation of a result, with its ending zero.
#define QA_NOTE 96

/**
 * @brief A rule that is tried on every map of the campaign
 */
typedef bool (*qa_rule_fn)(const sim_t *s);

/**
 * @brief A check that runs once and explains its result
 */
typedef bool (*qa_run_fn)(char *note);

/**
 * @brief One line of the checklist, with either a rule or a run
 */
typedef struct {
  const char *name; // What must be true.
  qa_rule_fn rule;  // Tried on every map, or NULL.
  qa_run_fn run;    // Run once, or NULL.
} qa_item_t;

/**
 * @brief Number of lines on the checklist
 *
 * @param none
 * @return count
 */
int qa_count(void);

/**
 * @brief One line of the checklist
 *
 * @param i line, 0 to qa_count() - 1
 * @return line
 */
const qa_item_t *qa_item(int i);

/**
 * @brief Check one line on the real game
 *
 * @param item line
 * @param note receives QA_NOTE bytes at most: numbers, or the reason
 * @return true when it passes
 */
bool qa_check(const qa_item_t *item, char *note);

/**
 * @brief Whether every file in a list exists and is not empty
 *
 * @param files paths
 * @param count number of paths
 * @param note receives the number of files, or the first missing one
 * @return true when all are there
 */
bool qa_files(const char *const *files, int count, char *note);

#endif // QA_H
```

```c
// src/qa.c
#include "qa.h"
#include "binds.h"
#include "bot.h"
#include "qa_rules.h"
#include "raymath.h"
#include "savegame.h"
#include "settings.h"
#include <stdio.h>
#include <string.h>

// Files written by the checks, next to the test programs.
#define SAVE_FILE "build/qa.sav"
#define OPTIONS_FILE "build/qa_settings.cfg"
#define KEYS_FILE "build/qa_keys.cfg"
// Steps before the save that the checks damage.
#define STEPS 600
// Steps between two saves, and how long each loaded game is compared.
#define SAVE_EVERY 97
#define COMPARE 60
// Longest time the bot may need for one level: ten minutes.
#define PATIENCE 36000

// Every picture and sound the game loads.
static const char *const ASSETS[] = {
    "assets/tiles.png",        "assets/grunt.png",
    "assets/hound.png",        "assets/imp.png",
    "assets/gunner.png",       "assets/brute.png",
    "assets/warlock.png",      "assets/boss.png",
    "assets/items.png",        "assets/pistol.png",
    "assets/shotgun.png",      "assets/chaingun.png",
    "assets/launcher.png",     "assets/sfx/pistol.ogg",
    "assets/sfx/shotgun.ogg",  "assets/sfx/chaingun.ogg",
    "assets/sfx/launcher.ogg", "assets/sfx/empty.ogg",
    "assets/sfx/hit.ogg",      "assets/sfx/kill.ogg",
    "assets/sfx/hurt.ogg",     "assets/sfx/pickup.ogg",
    "assets/sfx/door.ogg",     "assets/sfx/denied.ogg",
    "assets/sfx/boom.ogg",     "assets/sfx/secret.ogg",
    "assets/sfx/teleport.ogg", "assets/sfx/click.ogg",
    "assets/sfx/step.ogg"};
#define ASSET_COUNT ((int)(sizeof(ASSETS) / sizeof(ASSETS[0])))

// Run, level, a second copy of the level, and the bot.
static flow_t flow;
static sim_t sim, twin;
static bot_t bot;

bool qa_files(const char *const *files, int count, char *note) {
  for (int i = 0; i < count; ++i)
    if (GetFileLength(files[i]) <= 0)
      return snprintf(note, QA_NOTE, "%s is missing", files[i]), false;
  return snprintf(note, QA_NOTE, "%d files", count), true;
}

/**
 * @brief Whether every picture and sound is there
 *
 * @param note receives the result
 * @return true when all exist
 */
static bool run_assets(char *note) {
  return qa_files(ASSETS, ASSET_COUNT, note);
}

/**
 * @brief Let the bot play the current level for some steps
 *
 * @param steps most steps
 * @return none
 */
static void play(int steps) {
  for (int i = 0; i < steps && sim.status == SIM_PLAYING; ++i) {
    cmd_t c = bot_think(&bot, &sim);
    sim_tick(&sim, &c);
  }
}

/**
 * @brief Let the bot play the current level of the run to its exit
 *
 * @param none
 * @return true when it got there alive and in time
 */
static bool finish_level(void) {
  memset(&bot, 0, sizeof(bot));
  if (!flow_enter(&flow, &sim))
    return false;
  play(PATIENCE);
  return sim.status == SIM_DONE;
}

/**
 * @brief Let the bot play the whole campaign
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @return true when it reached the end
 */
static bool finish_campaign(int skill) {
  flow_new(&flow, skill);
  while (finish_level())
    if (!flow_finish(&flow, &sim))
      return true;
  return false;
}

/**
 * @brief Whether the bot wins on every difficulty
 *
 * @param note receives the time, or the level where it failed
 * @return true when it always wins
 */
static bool run_bot(char *note) {
  int ticks = 0, skill = 0;
  while (skill < 3 && finish_campaign(skill))
    ticks += flow.ticks, ++skill;
  snprintf(note, QA_NOTE, "%d of 3 runs won, %d s of play", skill, ticks / 60);
  return skill == 3;
}

/**
 * @brief Whether every enemy, item and projectile stands at the same place
 *
 * @param none
 * @return true when all agree
 */
static bool same_things(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (sim.ents[i].kind != twin.ents[i].kind ||
        !Vector2Equals(sim.ents[i].pos, twin.ents[i].pos))
      return false;
  return true;
}

/**
 * @brief Whether two levels are in the same state
 *
 * @param none
 * @return true when place, chance, health and all things agree
 */
static bool same(void) {
  return sim.tick == twin.tick && sim.rng.state == twin.rng.state &&
         Vector2Equals(sim.player.pos, twin.player.pos) &&
         sim.player.health.hp == twin.player.health.hp && same_things();
}

/**
 * @brief Play a while and write a save
 *
 * @param none
 * @return true when the file was written
 */
static bool make_save(void) {
  flow_new(&flow, 1), memset(&bot, 0, sizeof(bot));
  if (!flow_enter(&flow, &sim))
    return false;
  play(STEPS);
  return save_write(SAVE_FILE, &flow, &sim);
}

/**
 * @brief Play the original and the loaded game side by side
 *
 * @param none
 * @return true when they stay the same for COMPARE steps
 */
static bool play_both(void) {
  int i = 0;
  for (; i < COMPARE && same(); ++i) {
    cmd_t c = bot_think(&bot, &sim);
    sim_tick(&sim, &c), sim_tick(&twin, &c);
  }
  return i == COMPARE && same();
}

/**
 * @brief Save and load the game, unless the level is over
 *
 * @param none
 * @return true when the loaded game goes on the same
 */
static bool compare_here(void) {
  return sim.status != SIM_PLAYING ||
         (save_write(SAVE_FILE, &flow, &sim) &&
          save_read(SAVE_FILE, &flow, &twin) && play_both());
}

/**
 * @brief Let the bot play for a moment, then save and compare
 *
 * @param saves counts the saves
 * @return true when the loaded game stayed the same
 */
static bool compare_later(int *saves) {
  play(SAVE_EVERY);
  *saves += sim.status == SIM_PLAYING;
  return compare_here();
}

/**
 * @brief Save again and again while the bot plays one level
 *
 * @param level level of the campaign
 * @param saves counts the saves
 * @return true when every loaded game stayed the same
 */
static bool compare_level(int level, int *saves) {
  flow_new(&flow, 1), flow.level = level, memset(&bot, 0, sizeof(bot));
  bool ok = flow_enter(&flow, &sim);
  while (ok && sim.status == SIM_PLAYING && sim.tick < PATIENCE)
    ok = compare_later(saves);
  return ok;
}

/**
 * @brief Whether a loaded game goes on exactly like the original
 *
 * @param note receives the number of saves, or the first bad one
 * @return true when both stay the same
 */
static bool run_save(char *note) {
  int level = 0, saves = 0;
  while (level < CAMPAIGN_COUNT && compare_level(level, &saves))
    ++level;
  snprintf(note, QA_NOTE, "%d saves, %d levels without a difference", saves,
           level);
  return level == CAMPAIGN_COUNT;
}

/**
 * @brief Change one byte of the save file
 *
 * @param at position in the file
 * @return none
 */
static void spoil(long at) {
  FILE *f = fopen(SAVE_FILE, "r+b");
  if (f == NULL)
    return;
  int c = (fseek(f, at, SEEK_SET), fgetc(f));
  fseek(f, at, SEEK_SET), fputc(c ^ 1, f), fclose(f);
}

/**
 * @brief Whether a save with one wrong bit is refused
 *
 * @param note receives the number of damaged files
 * @return true when every one was refused
 */
static bool run_damage(char *note) {
  int tries = 0, taken = make_save() ? 0 : 1;
  for (long at = 0; at < GetFileLength(SAVE_FILE); at += 997, ++tries)
    spoil(at), taken += save_read(SAVE_FILE, &flow, &twin), spoil(at);
  snprintf(note, QA_NOTE, "%d damaged files, %d accepted", tries, taken);
  return tries > 0 && taken == 0;
}

/**
 * @brief Whether a changed option is still there after a restart
 *
 * @param none
 * @return true when it comes back
 */
static bool option_kept(void) {
  settings_t a, b;
  settings_reset(&a), settings_change(&a, OPT_VOLUME, -3), settings_reset(&b);
  return settings_save(&a, OPTIONS_FILE) && settings_load(&b, OPTIONS_FILE) &&
         memcmp(&a, &b, sizeof(a)) == 0;
}

/**
 * @brief Whether a changed key is still there after a restart
 *
 * @param none
 * @return true when it comes back
 */
static bool key_kept(void) {
  binds_t a, b;
  binds_reset(&a), binds_set(&a, ACT_USE, KEY_F), binds_reset(&b);
  return binds_save(&a, KEYS_FILE) && binds_load(&b, KEYS_FILE) &&
         memcmp(&a, &b, sizeof(a)) == 0;
}

/**
 * @brief Whether options and keys are remembered
 *
 * @param note receives which of the two came back
 * @return true when both did
 */
static bool run_options(char *note) {
  bool option = option_kept(), key = key_kept();
  snprintf(note, QA_NOTE, "option %s, key %s", option ? "kept" : "lost",
           key ? "kept" : "lost");
  return option && key;
}

// The checklist.
static const qa_item_t ITEMS[] = {
    {"the player fits at the start", rule_start, NULL},
    {"every locked door has a key", rule_keys, NULL},
    {"every level has an exit", rule_exit, NULL},
    {"every tag leads to a sector", rule_tags, NULL},
    {"nothing is stuck in a wall", rule_things, NULL},
    {"every picture and sound exists", NULL, run_assets},
    {"the bot finishes the campaign", NULL, run_bot},
    {"a loaded game goes on the same", NULL, run_save},
    {"damaged saves are refused", NULL, run_damage},
    {"options and keys are remembered", NULL, run_options}};

int qa_count(void) { return (int)(sizeof(ITEMS) / sizeof(ITEMS[0])); }

const qa_item_t *qa_item(int i) { return &ITEMS[i]; }

/**
 * @brief Try a rule on one map
 *
 * @param rule rule
 * @param stage level of the campaign
 * @param note receives the reason of a failure
 * @return true when the map loads and keeps the rule
 */
static bool try_map(qa_rule_fn rule, const stage_t *stage, char *note) {
  bool ok = sim_load(&sim, stage->file, 1);
  if (!ok)
    snprintf(note, QA_NOTE, "%s does not load", stage->file);
  else if (!rule(&sim))
    snprintf(note, QA_NOTE, "%s breaks the rule", stage->file), ok = false;
  return ok;
}

bool qa_check(const qa_item_t *item, char *note) {
  if (item->run != NULL)
    return item->run(note);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    if (!try_map(item->rule, &CAMPAIGN[i], note))
      return false;
  return snprintf(note, QA_NOTE, "%d maps", CAMPAIGN_COUNT), true;
}
```

```c
// tools/release_report.c
#include "raylib.h"
#include "release.h"
#include <stdio.h>

/**
 * @brief Check one line and print it
 *
 * @param item line
 * @return 1 when a check failed, 0 otherwise
 */
static int print_item(const release_item_t *item) {
  char note[RELEASE_NOTE] = "by a person";
  bool ok = item->check == NULL || item->check(".", note);
  const char *mark = ok ? " ok " : "FAIL";
  printf("[%s] %-32s %s\n", item->check == NULL ? "    " : mark, item->name,
         note);
  return ok ? 0 : 1;
}

/**
 * @brief Count the lines that a person must do
 *
 * @param none
 * @return count
 */
static int by_hand(void) {
  int n = 0;
  for (int i = 0; i < release_count(); ++i)
    n += release_item(i)->check == NULL;
  return n;
}

/**
 * @brief Print the whole checklist
 *
 * @param none
 * @return 0 when no check failed, 1 otherwise
 */
int main(void) {
  int failed = 0;
  SetTraceLogLevel(LOG_NONE);
  for (int i = 0; i < release_count(); ++i)
    failed += print_item(release_item(i));
  printf("%d failed, %d left for a person\n", failed, by_hand());
  return failed == 0 ? 0 : 1;
}
```

```c
// tests/release_test.c
#include "raylib.h"
#include "release.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A small folder that keeps every rule until a test breaks one.
#define FOLDER "build/release"
// Text that a finished source file has.
#define GOOD "MIT License, Copyright (c) somebody"
// Text with open work, and text with a path of one computer.
#define OPEN_WORK                                                              \
  GOOD " TO"                                                                   \
       "DO: walls"
#define OWN_PATH                                                               \
  GOOD " /Us"                                                                  \
       "ers/me/map.json"

/**
 * @brief Write a file into the small folder
 *
 * @param name path in the folder
 * @param text content
 * @return none
 */
static void put(const char *name, const char *text) {
  FILE *f = fopen(TextFormat("%s/%s", FOLDER, name), "wb");
  assert(f != NULL && fputs(text, f) >= 0 && fclose(f) == 0);
}

/**
 * @brief Build the small folder in its good state
 *
 * @param none
 * @return none
 */
static void good_folder(void) {
  MakeDirectory(FOLDER "/assets/sfx"), MakeDirectory(FOLDER "/src");
  put("assets/a.png", "\x89PNG\r\n picture"), put("assets/sfx/b.ogg", "OggS b");
  put("src/a.c", GOOD), put("src/a.h", GOOD);
  remove(FOLDER "/slot2.sav");
}

/**
 * @brief Run one line of the checklist on the small folder
 *
 * @param name beginning of the line
 * @return true when it passes
 */
static bool passes(const char *name) {
  char note[RELEASE_NOTE];
  for (int i = 0; i < release_count(); ++i)
    if (strncmp(release_item(i)->name, name, strlen(name)) == 0)
      return release_item(i)->check(FOLDER, note);
  assert(false && "no such line");
  return false;
}

/**
 * @brief A line passes on the good folder and fails after one change
 *
 * @param name beginning of the line
 * @param path file to change
 * @param text new content
 * @return none
 */
static void breaks(const char *name, const char *path, const char *text) {
  good_folder();
  assert(passes(name));
  put(path, text);
  assert(!passes(name));
}

/**
 * @brief Every check of the assets and of the folder can fail
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  breaks("every picture", "assets/a.png", "GIF89a");
  breaks("every sound", "assets/sfx/b.ogg", "RIFF");
  breaks("every sound", "assets/sfx/b.ogg", "");
  breaks("no options", "slot2.sav", "KENG");
}

/**
 * @brief Every check of the sources can fail
 *
 * @param none
 * @return none
 */
static void test_sources(void) {
  breaks("every source", "src/a.h", "no words about it");
  breaks("no source", "src/a.c", OPEN_WORK);
  breaks("no source", "src/a.c", OWN_PATH);
}

/**
 * @brief Assets above two megabytes are refused
 *
 * @param none
 * @return none
 */
static void test_size(void) {
  static char big[2 * 1024 * 1024 + 1];
  memset(big, 'x', sizeof(big) - 1);
  breaks("the assets", "assets/big.png", big);
  remove(FOLDER "/assets/big.png");
  assert(passes("the assets"));
}

/**
 * @brief The game itself passes one line
 *
 * Whoever played has options and saves in the folder, so that line is left out.
 *
 * @param item line
 * @return none
 */
static void test_line(const release_item_t *item) {
  char note[RELEASE_NOTE];
  if (item->check != NULL && strncmp(item->name, "no options", 10) != 0)
    assert(item->check(".", note));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_files(), test_sources(), test_size();
  for (int i = 0; i < release_count(); ++i)
    test_line(release_item(i));
  puts("release: every check can fail, and the game passes");
  return 0;
}
```

## Build and run

```sh
make report
make test
```

`make report` prints:

```text
[ ok ] the quality checklist passes     10 lines
[ ok ] every picture is a PNG file      13 files
[ ok ] every sound is an OGG file       16 files
[ ok ] the assets are below 2 MB        330469 of 2097152 bytes
[ ok ] no options or saves are left     none found
[ ok ] every source has its license     81 files
[ ok ] no source is unfinished          81 files
[    ] play from the title to the end   by a person
[    ] listen to every sound            by a person
[    ] start it on a second computer    by a person
0 failed, 3 left for a person
```

I then made two mistakes in a copy of the folder. I left a save in it, and I replaced `step.ogg` by something that is no OGG file:

```text
[ ok ] the quality checklist passes     10 lines
[ ok ] every picture is a PNG file      13 files
[FAIL] every sound is an OGG file       ./assets/sfx/step.ogg
[ ok ] the assets are below 2 MB        326522 of 2097152 bytes
[FAIL] no options or saves are left     slot1.sav
[ ok ] every source has its license     81 files
[ ok ] no source is unfinished          81 files
[    ] play from the title to the end   by a person
[    ] listen to every sound            by a person
[    ] start it on a second computer    by a person
2 failed, 3 left for a person
```

After you have played, the line about options and saves fails in your folder, too. That is right. Delete `settings.cfg`, `keys.cfg` and the `slot` files before you give the folder away.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### `check_quality`

It runs the whole list from `0xD8` and stops at the first failure. Its answer is one line, so ten small results become one. All checks have the same shape, a folder and a note, because the table needs one type of function. This one does not need the folder, and `(void)folder;` says so to the compiler.

### `first_bad` and `all_files`

`LoadDirectoryFilesEx` from raylib lists the files of a folder and of all folders inside it. The ending `.c;.h` means "one of these two". `first_bad` asks its question for each file and stops at the first no. With 16 good sounds it gives 16, which is the count, so all are good. If the third one is bad it gives 2, because counting starts at 0. `all_files` also says no for an empty list. "All 0 pictures are fine" would be true and useless.

### `begins`, `is_png` and `is_ogg`

`begins` reads up to 8 bytes and compares them. `n == size` matters: an empty file gives 0 bytes, and 0 is not 4. `"\x89PNG\r\n"` holds six bytes. `\x89` is one byte with the value 137, which no ordinary text begins with.

### `contains`, `is_licensed` and `is_finished`

`contains` loads a text file, searches with `strstr` and frees the memory. `is_licensed` wants two texts. `is_finished` wants none of the five marks.

### `check_pictures`, `check_sounds`, `check_license`, `check_finished`

Four short functions that choose a folder, an ending and a question. `TextFormat("%s/src", folder)` makes `./src` from the folder `.`.

### `total_size` and `check_size`

They add up the length of every file. The limit is 2 times 1024 times 1024, that is 2097152 bytes. Our assets have 330469, about a sixth of it. If somebody adds a huge sound, this line fails before the download gets slow.

### `check_leftovers`

It looks for five names that the game writes itself. The note keeps the last one it found.

### `release_count`, `release_item` and the tool

As in `0xD8` the table is the list. `print_item` prints an empty box when there is no function, `by_hand` counts those lines, and `main` ends with 1 if a check failed.

## Under the hood

- **The test builds its own folder.** `good_folder` makes a tiny game folder in `build/` with one picture, one sound and two sources. Tests may break it without touching the real files.
- **The order of the list.** The slowest check comes first here. For a list that takes minutes you would put the quick ones first.
- **A license is more than a line.** The MIT License allows others to use our code, and it asks them to keep the notice. Without a license they may do nothing with it.

## Testing

`tests/release_test.c` breaks every rule once in the small folder:

- a GIF called `a.png`, a WAV called `b.ogg`, and an empty sound
- a save in slot 2
- a source without a license, one with an open note, one with a path of one computer
- assets one byte too large to be allowed

Each check must pass before the change and fail after it. At the end the real game passes every line except the one about leftovers, which is skipped, because you may have played.

```text
make: Nothing to be done for `all'.
polish: 23014 steps are the same with and without effects
polish: 79 of 140 pellets hit, sparks agree
polish: every test passed
release: every check can fail, and the game passes
```

## Common mistakes

- **Trusting the name of a file.** Look at its first bytes.
- **Hiding what was not checked.** List it with an empty box.
- **Checking an empty folder.** Zero files must be a failure.
- **Checking the wrong copy.** Run the list on the folder that you give away.
- **Changing "one small thing" after the check.** Run it again.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` shows 0 failed and 3 left for a person.
- You can say which bytes a PNG file begins with.
- You know why `"TO" "DO"` is written in two parts.
- You played the game to the end and did the three lines yourself.

## Exercises

1. What does `first_bad` return when the first of 13 pictures is bad?
2. Add a check that every map begins with `{`, the first byte of a JSON object.
3. How many megabytes may a new sound have before the size check fails?
4. Why does the program not delete the leftovers itself?

## Answers

1. 0. The caller compares it with 13 and knows that something is wrong.
2. Write `is_json` with `begins(path, "{", 1)`, and a check with the ending `.json`. Add the line to the table.
3. 1766683 bytes are left, about 1.7 megabytes.
4. A saved game may be hours of somebody's evening. A program that checks should not destroy anything.

## What you learned

- A game that works may still not be ready for others.
- The first bytes of a file tell its format.
- Notes and private paths do not belong into a release.
- An honest checklist shows what it cannot check.

## Next

[Lesson 0xDC - Final QA](chapter-0xDC-final-qa.md): one and a half million random steps, and a bug that nobody had seen.
