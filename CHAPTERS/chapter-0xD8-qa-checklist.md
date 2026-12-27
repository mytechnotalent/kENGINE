# Lesson 0xD8 - QA Checklist

> **Before you start:** [Lesson 0xD7 - Balance Milestone](chapter-0xD7-balance-milestone.md)
>
> **Goal:** before a game goes out to other people, somebody must check that everything works. Here that somebody is a program. We write a checklist as a table in C, and every line of the table is a function that tries something on the real game. By the end you will be able to explain what quality assurance is, how a table of functions works, and why a check that never failed proves nothing.
>
> **Files:** [`lessons/0xD8-qa-checklist/`](../lessons/0xD8-qa-checklist/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses.

## What you need

- Lessons `0xC0` to `0xD7` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| quality assurance, QA | the work of making sure that a product does what it should |
| checklist | a list of things that must all be true, checked one by one |
| function pointer | a variable that holds the address of a function, so that a table can store what to call |
| rule | a question about a map with the answer yes or no |
| report | the printed result of all checks |
| exit code | the number a program gives back when it ends, 0 for success |

## Why a list

Pilots have flown thousands of hours, and they still read a checklist before every start. Not because they know too little, but because people forget things when they are in a hurry. A game has the same problem. You move one wall in level three on the evening before the release. Is the red key still reachable? You think so. You are in a hurry.

A checklist has two good sides. It never forgets a point, and it can only grow. Each time something goes wrong that the list did not notice, you add one line, and that mistake is caught forever.

## A line of the list is a function

On paper a line says "every locked door has a key". A computer cannot do anything with that sentence, but it can call a function that looks. So each line gets two things, a name for people and a function for the computer:

```c
{"every locked door has a key", rule_keys, NULL},
```

`rule_keys` without round brackets is not a call. It is the address of the function, a **function pointer**. The table stores it, and later the program calls whatever is stored there. A new check needs one function and one line, and the program that prints the report stays the same.

There are two kinds of checks:

| Kind | How it runs | Example |
| --- | --- | --- |
| rule | once for each of the six maps, with the loaded level | is there an exit? |
| run | once, and it does everything itself | let the bot play the campaign |

Five rules times six maps are 30 questions, and nobody wants to write 30 lines. The rule asks about one map, and the list does the repeating.

## What the list asks

The five rules are about maps. The player needs room at the start. Every locked door needs its key. Every level needs an exit. Every door, lift and teleporter needs a sector to work on. And no enemy or item may stand inside a wall.

The keys are a good example of a small rule with a big effect. In level one there is a red door, and the map holds a thing of the type `key_red`. Suppose somebody types `key_rod`. The map still loads. The game still starts. Only after ten minutes of play does a person stand before a door that will never open. The rule finds that in a few milliseconds. I tried it, and this is what the report says:

```text
[FAIL] every locked door has a key      assets/maps/level1.json breaks the rule
[FAIL] the bot finishes the campaign    0 of 3 runs won, 0 s of play
8 of 10 passed
```

Two lines fail, and that is typical. The rule says what is wrong. The bot says that it matters.

The five runs are about the program. All 28 pictures and sounds must exist. The bot must win on easy, normal and hard. A loaded game must go on exactly like the one that was saved. Damaged saves must be refused. Changed options and keys must still be there after a restart.

## The check that did not check

The first version of the save check had a hole, and it is worth a story. It played 600 steps, saved, loaded, and compared the two games for 600 more steps. All was well. Then I broke the save code on purpose: I removed the line that stores the walking field, which tells the enemies where to go. The check still said "ok".

Why? The enemies ask for a new walking field in every 15th step, and 600 is a multiple of 15. The save happened in the one step where the missing field did not matter. It was one try, at a lucky moment.

The check you see now saves 145 times, every 97 steps while the bot plays, in all six levels. After every load both games play on for one second, side by side, and every enemy must stand at the same place. With the broken save code it fails in the first level, at the tenth save. So the rule for this lesson is: **break the game on purpose and watch your check fail.** A check that you never saw failing may be asleep.

## The code

```text
src/
  qa_rules.h, qa_rules.c   <- new: five questions about a map
  qa.h, qa.c               <- new: the checklist
tests/
  qa_test.c                <- new
tools/
  qa_report.c              <- new: prints the list
```

The folder `tools/` holds programs that are not the game. `make report` builds and runs all of them. The two `qa` modules are for the people who make the game. Nothing in `game.c` calls them, so the next lessons only bring them back where they are needed.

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
| `game.c` | the game loop with all screens | `0xCE` |

```c
// src/qa_rules.h
#ifndef QA_RULES_H
#define QA_RULES_H

#include "sim.h"

/**
 * @brief Whether the player fits at the start point
 *
 * @param s level as loaded
 * @return true when there is room to stand
 */
bool rule_start(const sim_t *s);

/**
 * @brief Whether every locked door has its key in the level
 *
 * @param s level as loaded
 * @return false when a color is asked for and never given
 */
bool rule_keys(const sim_t *s);

/**
 * @brief Whether the level can be left
 *
 * @param s level as loaded
 * @return true when an exit line exists
 */
bool rule_exit(const sim_t *s);

/**
 * @brief Whether every door, lift and teleporter leads to a sector
 *
 * @param s level as loaded
 * @return false when a tag points at nothing
 */
bool rule_tags(const sim_t *s);

/**
 * @brief Whether every enemy and item stands in open space
 *
 * @param s level as loaded
 * @return false when one is inside a wall or a closed door
 */
bool rule_things(const sim_t *s);

#endif // QA_RULES_H
```

```c
// src/qa_rules.c
#include "qa_rules.h"
#include <string.h>

// Half width and height used to test the place of a thing.
#define THING_RADIUS 0.3f
#define THING_HEIGHT 1.0f

bool rule_start(const sim_t *s) {
  return level_fits(&s->level, s->player.pos, s->player.z, PLAYER_RADIUS,
                    PLAYER_HEIGHT);
}

/**
 * @brief Whether a map contains a thing of one type
 *
 * @param m map
 * @param type Tiled object type
 * @return true when at least one is placed
 */
static bool has_thing(const tiled_map_t *m, const char *type) {
  for (int i = 0; i < m->thing_count; ++i)
    if (strcmp(m->things[i].type, type) == 0)
      return true;
  return false;
}

/**
 * @brief Whether the key for one line can be found
 *
 * @param m map
 * @param special line action
 * @return true for lines without a lock too
 */
static bool key_exists(const tiled_map_t *m, int special) {
  if (special < SP_DOOR_RED || special > SP_DOOR_YELLOW)
    return true;
  return has_thing(m, KINDS[K_KEY_RED + special - SP_DOOR_RED].type);
}

bool rule_keys(const sim_t *s) {
  const tiled_map_t *m = &s->level.map;
  for (int i = 0; i < m->line_count; ++i)
    if (!key_exists(m, m->lines[i].special))
      return false;
  return true;
}

bool rule_exit(const sim_t *s) {
  for (int i = 0; i < s->level.map.line_count; ++i)
    if (s->level.map.lines[i].special == SP_EXIT)
      return true;
  return false;
}

/**
 * @brief Whether a line needs a sector to act on
 *
 * @param special line action
 * @return true for doors, lifts and teleporters
 */
static bool needs_tag(int special) {
  return special != SP_NONE && special != SP_EXIT && special != SP_SECRET;
}

bool rule_tags(const sim_t *s) {
  const linedef_t *l = s->level.map.lines, *end = l + s->level.map.line_count;
  Vector2 unused;
  for (; l < end; ++l)
    if (needs_tag(l->special) && !level_tag_center(&s->level, l->tag, &unused))
      return false;
  return true;
}

bool rule_things(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (e->kind != K_NONE &&
        !level_fits(&s->level, e->pos, e->z, THING_RADIUS, THING_HEIGHT))
      return false;
  return true;
}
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
    "assets/sfx/teleport.ogg", "assets/sfx/click.ogg"};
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
// tools/qa_report.c
#include "qa.h"
#include <stdio.h>

/**
 * @brief Check one line and print it
 *
 * @param item line
 * @return 1 when it failed, 0 when it passed
 */
static int print_item(const qa_item_t *item) {
  char note[QA_NOTE] = "";
  bool ok = qa_check(item, note);
  printf("[%s] %-32s %s\n", ok ? " ok " : "FAIL", item->name, note);
  return ok ? 0 : 1;
}

/**
 * @brief Print the whole checklist
 *
 * @param none
 * @return 0 when everything passed, 1 otherwise
 */
int main(void) {
  int failed = 0;
  SetTraceLogLevel(LOG_NONE);
  for (int i = 0; i < qa_count(); ++i)
    failed += print_item(qa_item(i));
  printf("%d of %d passed\n", qa_count() - failed, qa_count());
  return failed == 0 ? 0 : 1;
}
```

```c
// tests/qa_test.c
#include "campaign.h"
#include "qa.h"
#include "qa_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Level that the tests break on purpose.
static sim_t s;

/**
 * @brief Load a level of the campaign in its good state
 *
 * @param level number from 0
 * @return none
 */
static void load(int level) { assert(sim_load(&s, CAMPAIGN[level].file, 1)); }

/**
 * @brief Remove every thing of one type from the map
 *
 * @param type Tiled object type
 * @return number of things removed
 */
static int remove_type(const char *type) {
  int n = 0;
  for (int i = 0; i < s.level.map.thing_count; ++i)
    if (strcmp(s.level.map.things[i].type, type) == 0)
      s.level.map.things[i].type[0] = '\0', ++n;
  return n;
}

/**
 * @brief Change the action of every line of one kind
 *
 * @param from action to look for
 * @param to new action
 * @return number of lines changed
 */
static int change_lines(int from, int to) {
  int n = 0;
  for (int i = 0; i < s.level.map.line_count; ++i)
    if (s.level.map.lines[i].special == from)
      s.level.map.lines[i].special = to, ++n;
  return n;
}

/**
 * @brief The key rule fails when the key is taken out of the map
 *
 * @param none
 * @return none
 */
static void test_keys(void) {
  load(0);
  assert(rule_keys(&s));
  assert(remove_type("key_red") == 1);
  assert(!rule_keys(&s));
}

/**
 * @brief The exit rule fails when the exit does nothing
 *
 * @param none
 * @return none
 */
static void test_exit(void) {
  load(0);
  assert(rule_exit(&s));
  assert(change_lines(SP_EXIT, SP_NONE) > 0);
  assert(!rule_exit(&s));
}

/**
 * @brief The tag rule fails when a door leads to nothing
 *
 * @param none
 * @return none
 */
static void test_tags(void) {
  load(3);
  assert(rule_tags(&s));
  for (int i = 0; i < s.level.map.line_count; ++i)
    if (s.level.map.lines[i].special == SP_TELEPORT)
      s.level.map.lines[i].tag = 99;
  assert(!rule_tags(&s));
}

/**
 * @brief The place rules fail for a thing or a player inside a wall
 *
 * @param none
 * @return none
 */
static void test_places(void) {
  load(0);
  assert(rule_things(&s) && rule_start(&s));
  s.ents[0].pos = (Vector2){0.5f, 0.5f};
  assert(!rule_things(&s) && rule_start(&s));
  s.player.pos = (Vector2){0.5f, 0.5f};
  assert(!rule_start(&s));
}

/**
 * @brief A missing and an empty file are both named
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  const char *files[] = {"assets/tiles.png", "build/empty.png"};
  char note[QA_NOTE];
  remove("build/empty.png");
  assert(!qa_files(files, 2, note) && strstr(note, "empty.png"));
  fclose(fopen("build/empty.png", "wb"));
  assert(!qa_files(files, 2, note) && qa_files(files, 1, note));
}

/**
 * @brief A map that does not keep a rule fails the line of the list
 *
 * @param level level as loaded
 * @return false for the map with the boss
 */
static bool no_boss(const sim_t *level) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (level->ents[i].kind == K_BOSS)
      return false;
  return true;
}

/**
 * @brief The list reports the first map that breaks a rule
 *
 * @param none
 * @return none
 */
static void test_report(void) {
  char note[QA_NOTE];
  qa_item_t item = {"no boss", no_boss, NULL};
  assert(!qa_check(&item, note));
  assert(strcmp(note, "assets/maps/level6.json breaks the rule") == 0);
}

/**
 * @brief The real game passes every line, and every line can be run
 *
 * @param none
 * @return none
 */
static void test_game(void) {
  char note[QA_NOTE];
  assert(qa_count() == 10);
  for (int i = 0; i < qa_count(); ++i) {
    assert((qa_item(i)->rule == NULL) != (qa_item(i)->run == NULL));
    assert(qa_check(qa_item(i), note));
  }
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_keys(), test_exit(), test_tags();
  test_places(), test_files(), test_report();
  test_game();
  puts("qa: every rule can fail, and the game passes all of them");
  return 0;
}
```

## Build and run

```sh
make report
make test
make run
```

`make report` prints the checklist:

```text
[ ok ] the player fits at the start     6 maps
[ ok ] every locked door has a key      6 maps
[ ok ] every level has an exit          6 maps
[ ok ] every tag leads to a sector      6 maps
[ ok ] nothing is stuck in a wall       6 maps
[ ok ] every picture and sound exists   28 files
[ ok ] the bot finishes the campaign    3 of 3 runs won, 1187 s of play
[ ok ] a loaded game goes on the same   145 saves, 6 levels without a difference
[ ok ] damaged saves are refused        27 damaged files, 0 accepted
[ ok ] options and keys are remembered  option kept, key kept
10 of 10 passed
```

1187 seconds of play are almost 20 minutes. The computer needs about a second for them, because it does not wait for a screen.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### `rule_start`, `rule_exit` and `rule_things`

`rule_start` asks `level_fits`, the same function that moves the player, whether a body 0.6 units wide and 1.7 high fits at the start. `rule_exit` walks through the lines of the map and is satisfied with the first exit. `rule_things` looks at every used slot of `ents` and asks if a body of 1.0 units fits there. A slot with `K_NONE` is empty and is skipped.

### `has_thing`, `key_exists` and `rule_keys`

`has_thing` compares the type of every thing in the map with a name. `key_exists` turns a door into such a name. The three locked doors have the numbers 4, 5 and 6, and the three keys stand in the same order in `kind_t`. For the blue door that means: 5 minus 4 is 1, and one after `K_KEY_RED` comes `K_KEY_BLUE`. Its name in the map is `key_blue`. `rule_keys` asks this for every line.

### `needs_tag` and `rule_tags`

A **tag** is the number that connects a line with a sector. `needs_tag` says which lines need one: all except empty lines, exits and secrets. `rule_tags` asks `level_tag_center` to find the sector. The place it finds is thrown away, only the yes or no counts.

### `qa_files` and `run_assets`

`GetFileLength` from raylib gives the size of a file, and 0 for a missing one. So a missing and an empty file fail in the same way. `snprintf` writes the explanation into `note` and never more than `QA_NOTE` bytes. The comma in `return snprintf(...), false;` first writes, then returns `false`.

### `play`, `finish_level`, `finish_campaign` and `run_bot`

`play` lets the bot decide and the game move, up to a number of steps. `finish_level` gives the bot ten minutes: 60 steps times 600 seconds are 36000. Without that limit a bot that is stuck would keep the check running forever. `finish_campaign` repeats levels until `flow_finish` says that there is no next one. `run_bot` does this for the difficulties 0, 1 and 2 and stops at the first defeat.

### `same_things`, `same`, `play_both` and `compare_here`

`same_things` compares kind and place of all 320 slots. `same` adds the step, the random numbers, the player and the health. `play_both` gives the same command to both games and compares after every step. If one enemy turns left in one game and right in the other, `i` stops below 60 and the answer is no. `compare_here` writes, reads and starts the comparison. At the end of a level there is nothing to save, so it answers yes at once.

### `compare_later`, `compare_level` and `run_save`

`compare_later` plays 97 steps and then compares. 97 is a **prime number**: it can only be divided by 1 and itself. So the saves fall on steps 97, 254, 411 and so on (97 steps plus the 60 of the comparison) and hit every position between two updates of the walking field. `compare_level` repeats that to the exit, `run_save` does it for six levels.

### `make_save`, `spoil` and `run_damage`

`make_save` plays ten seconds and saves. `spoil` changes one bit: `c ^ 1` turns 6 into 7 and 7 into 6, so calling it twice repairs the file. `run_damage` does this at the bytes 0, 997, 1994 and so on. 27 damaged files are tried, and each of them must be refused.

### `option_kept`, `key_kept` and `run_options`

Both change one value, write a file, read it into a fresh variable and compare. `memcmp` compares memory byte by byte and gives 0 when nothing differs.

### `qa_count`, `qa_item`, `try_map` and `qa_check`

`qa_count` divides the size of the table by the size of one line, so nobody has to count. `try_map` loads one map and asks the rule. `qa_check` looks which of the two pointers is set, and calls it.

### `print_item` and `main` in the tool

`print_item` prints one line and gives back 1 for a failure. `main` adds these numbers up. Its exit code is 0 only when nothing failed, so `make` stops with an error when the game is not ready.

## Under the hood

- **A table instead of ten calls.** The program could call ten functions by hand. But then the names, the calls and the counting stand in three places, and one day one of them is forgotten.
- **The checks use the real code.** `rule_start` does not measure walls itself. If it had its own idea of a wall, it could say yes where the game says no.
- **A person is still needed.** The list cannot tell whether a level is fun, a sound is ugly or a text has a spelling mistake.

## Testing

`tests/qa_test.c` mostly tests that checks can fail:

- without the red key `rule_keys` says no
- without an exit line `rule_exit` says no
- a teleporter with the tag 99 fails `rule_tags`
- a thing in a wall fails `rule_things`, a player in a wall fails `rule_start`
- a missing file and an empty file are both reported by name
- a made-up rule "no boss" fails at level six, and the report names that map
- the real game passes all ten lines

I also ran the report on a game with a missing key and on one with a broken save. Both were caught.

## Common mistakes

- **Writing checks only for things that work.** Break each one once.
- **Trying one lucky moment.** Save at many different steps.
- **No time limit.** A stuck bot then keeps the check running all night.
- **Checking a copy of the rules.** Ask the function that the game uses.
- **Printing "failed" and nothing else.** Say which file and which map.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` says "10 of 10 passed".
- You can explain what `rule_keys` means without round brackets.
- You know why the save check uses 97 and not 600.
- After renaming one picture the report names it. (Rename it back.)

## Exercises

1. How many times is a rule called when all five rules pass on all maps?
2. Write `rule_enemies`, which wants at least one enemy in each level.
3. The save check used every 60th step. Which steps between two updates of the walking field would it never try?
4. Why does `qa_files` use `<= 0` and not `== 0`?

## Answers

1. 5 times 6, so 30 times.
2. `return s->tally.enemies > 0;` and a line `{"every level has enemies", rule_enemies, NULL}` in the table. The test that counts ten lines must be changed to eleven.
3. All of them except the first: with the 60 steps of comparison the saves fall on 60, 180 and 300. All are multiples of 15, so it would always save right at an update.
4. A size below 0 makes no sense, but some functions use -1 to report an error. `<= 0` is safe in both cases.

## What you learned

- A checklist remembers what people forget in a hurry.
- A function pointer lets a table say what to call.
- Rules are asked for every map, runs happen once.
- A check is only worth something after it has failed once.
- A useful report names the file, the map and the number.

## Next

[Lesson 0xD9 - Bug Log](chapter-0xD9-bug-log.md): six real bugs from this project, how they were found, and how a test keeps each of them away.
