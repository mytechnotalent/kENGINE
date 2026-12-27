# Lesson 0xD9 - Bug Log

> **Before you start:** [Lesson 0xD8 - QA Checklist](chapter-0xD8-qa-checklist.md)
>
> **Goal:** every program has bugs, and ours had some good ones. This lesson keeps a log of six real bugs from this project. For each one you read what the player saw, why it happened and what was changed, and a test makes sure that it never comes back. By the end you will be able to write a useful bug report, repeat a bug exactly with a recording, and write a regression test.
>
> **Files:** [`lessons/0xD9-bug-log/`](../lessons/0xD9-bug-log/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses.

## What you need

- Lessons `0xC0` to `0xD8` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| bug | a mistake in a program that makes it do something wrong |
| symptom | what somebody sees when the bug happens |
| cause | the mistake in the code behind it |
| reproduce | make a bug happen again on purpose |
| regression | an old bug that comes back |
| regression test | a test that fails when one certain bug comes back |
| seed | the start value of the random numbers; the same seed gives the same numbers |
| replay | a game played again from recorded commands |

## Four questions about every bug

A player writes: "The door is broken!" Which door? What does broken mean? You cannot repair that. A **bug log** has the same four questions for every entry:

| Question | Bad answer | Good answer |
| --- | --- | --- |
| What did you see? | the door is broken | the door closed on me and I could not move |
| Why did it happen? | collision | only the center of the body kept the door open |
| What was changed? | fixed it | all four corners of the body count now |
| How do we know it is gone? | it looks fine | a test walks into the doorway and out again |

The symptom belongs to the player, the cause belongs to the programmer. They can be far apart. In bug 2 enemies walk the wrong way, and the mistake is in the save file.

## The door on the shoulder

The player's body is a square, 0.6 units wide. The old game kept a door open while the **center** of that square was under it. Now stand at x = 6.917 in level four, in front of the first door. The door begins at x = 7:

```text
center of the body     6.917   -> in front of the door
right shoulder  6.917 + 0.3 = 7.217   -> 0.217 under the door
```

The old game asked about the center, found nobody under the door, and closed it. Now the shoulder was inside a closed door. Each step of the game moves the player by 5 / 60 = 0.083 units, and a step is only allowed when the body fits afterwards. One step back puts the shoulder at 7.134, still inside. So no step is allowed, in no direction, forever.

The fix marks the ground under all four corners. It has been in `sim.c` since `0xC1`.

## Recording a bug

A bug that happens "sometimes" is hard to repair. Our simulation helps us, because it is **deterministic**: the same start and the same commands give exactly the same game. All chance comes from one seed. So a level, a difficulty, a seed and the commands are a complete recording. This is `replays/door.txt`:

```text
# The door that closed on the player's shoulder.
# steps forward strafe turn tilt fire use weapon
level 4 skill 0 seed 1993
# Two cells to the right, then ahead until the door stops the player.
run 24 0 1 0 0 0 0 0
run 60 1 0 0 0 0 0 0
# Open the door and wait until it is up.
run 1 0 0 0 0 0 1 0
run 60 0 0 0 0 0 0 0
# Three steps on: the shoulder is under the door, the center is not.
run 3 1 0 0 0 0 0 0
# Stand still for five seconds.
run 300 0 0 0 0 0 0 0
# Walk back for half a second.
run 30 -1 0 0 0 0 0 0
```

Every `run` line is one command that is held for some steps. `run 24 0 1 ...` steps to the right for 24 steps, and 24 times 0.083 are 2 units. This file is small enough to be written by hand, and anybody can read it. If you send somebody such a file instead of "sometimes the door closes", they see the bug in the first second.

I ran it twice, once with the old rule and once with the new one:

| After | Old rule | New rule |
| --- | --- | --- |
| standing in the doorway | x = 6.917 | x = 6.917 |
| five seconds of waiting | ceiling of the door at 0 | ceiling of the door at 3 |
| half a second of walking back | x = 6.917, stuck | x = 4.417, free |

My first try used level two and showed nothing. A hound ran into the doorway and held the door open. Finding a place where a bug shows itself clearly is part of the work.

## A test that must fail

A regression test guards one bug. But how do you know that it would notice? Each entry of our log has two functions. `fixed` tests the game of today and must say yes. `before` does the same with a small copy of the old rule and must say **no**. If `before` ever says yes, the test has stopped looking at the bug.

The last bug of the first four shows how much a small mistake can do. One function moved the player along x and along y. It took the changing number first, so for y it asked the map about column y and row x. On a square, empty map you may never notice. I tried every step from every open cell of our six levels: 2656 of 12784 were wrong. Steps along x were always right. Half of the steps go along y, so about four of ten steps up or down gave the wrong answer.

## The code

```text
src/
  replay.h, replay.c     <- new: recorded games
  bugs.h, bugs.c         <- new: the log and its tests
replays/
  door.txt               <- new: the recording of bug 1
tests/
  replay_test.c, bugs_test.c   <- new
tools/
  buglog.c               <- new: prints the log
```

The new modules are for the people who make the game. `game.c` does not use them, so the next lessons do not take them along.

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
// src/replay.h
#ifndef REPLAY_H
#define REPLAY_H

#include "sim.h"

// Most groups of equal commands in one recording.
#define RUNS_MAX 4096

/**
 * @brief The same command held for some steps
 */
typedef struct {
  int steps;     // Number of steps.
  cmd_t command; // Command of every one of them.
} run_t;

/**
 * @brief Everything needed to play a game again
 */
typedef struct {
  int level;            // Level of the campaign, from 0.
  int skill;            // Difficulty.
  unsigned seed;        // Start of the random numbers.
  int count;            // Runs stored.
  run_t runs[RUNS_MAX]; // Commands in order.
} replay_t;

/**
 * @brief Start an empty recording
 *
 * @param r recording
 * @param level level from 0
 * @param skill difficulty
 * @param seed start of the random numbers
 * @return none
 */
void replay_new(replay_t *r, int level, int skill, unsigned seed);

/**
 * @brief Add the command of one step
 *
 * @param r recording
 * @param c command
 * @return false when the recording is full
 */
bool replay_add(replay_t *r, const cmd_t *c);

/**
 * @brief Write a recording as text
 *
 * @param r recording
 * @param path file
 * @return true on success
 */
bool replay_save(const replay_t *r, const char *path);

/**
 * @brief Read a recording
 *
 * @param r recording
 * @param path file
 * @return false when the file is missing or a line makes no sense
 */
bool replay_load(replay_t *r, const char *path);

/**
 * @brief Load the level of a recording and set its random numbers
 *
 * @param r recording
 * @param s simulation to fill
 * @return true on success
 */
bool replay_start(const replay_t *r, sim_t *s);

/**
 * @brief Give every recorded command to a level
 *
 * @param r recording
 * @param s simulation from replay_start
 * @return none
 */
void replay_play(const replay_t *r, sim_t *s);

#endif // REPLAY_H
```

```c
// src/replay.c
#include "replay.h"
#include "campaign.h"
#include "textfile.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Largest file in bytes.
#define TEXT_MAX (512 * 1024)
// Most lines: every run, and room for comments.
#define LINES_MAX (RUNS_MAX + 64)
// Columns of one line after the word run.
#define COLUMNS 8

// File content and its lines.
static char text[TEXT_MAX];
static char *lines[LINES_MAX];

void replay_new(replay_t *r, int level, int skill, unsigned seed) {
  r->level = level, r->skill = skill, r->seed = seed, r->count = 0;
}

/**
 * @brief Whether two commands ask for the same
 *
 * @param a command
 * @param b command
 * @return true when every field agrees
 */
static bool equal(const cmd_t *a, const cmd_t *b) {
  return a->forward == b->forward && a->strafe == b->strafe &&
         a->turn == b->turn && a->tilt == b->tilt && a->fire == b->fire &&
         a->use == b->use && a->weapon == b->weapon;
}

bool replay_add(replay_t *r, const cmd_t *c) {
  if (r->count > 0 && equal(&r->runs[r->count - 1].command, c))
    return ++r->runs[r->count - 1].steps, true;
  if (r->count >= RUNS_MAX)
    return false;
  r->runs[r->count++] = (run_t){1, *c};
  return true;
}

/**
 * @brief Write one run
 *
 * Nine digits are enough to bring back every float exactly.
 *
 * @param f file
 * @param r run
 * @return none
 */
static void write_run(FILE *f, const run_t *r) {
  const cmd_t *c = &r->command;
  fprintf(f, "run %d %.9g %.9g %.9g %.9g %d %d %d\n", r->steps, c->forward,
          c->strafe, c->turn, c->tilt, c->fire, c->use, c->weapon);
}

/**
 * @brief Write the game and every run
 *
 * @param f file
 * @param r recording
 * @return none
 */
static void write_all(FILE *f, const replay_t *r) {
  fprintf(f, "level %d skill %d seed %u\n", r->level + 1, r->skill, r->seed);
  for (int i = 0; i < r->count; ++i)
    write_run(f, &r->runs[i]);
}

bool replay_save(const replay_t *r, const char *path) {
  FILE *f = fopen(path, "w");
  if (f == NULL)
    return false;
  write_all(f, r);
  return fclose(f) == 0;
}

/**
 * @brief Add a run when it makes sense
 *
 * @param r recording
 * @param run run
 * @return false for no steps, for infinite numbers and for a full recording
 */
static bool push(replay_t *r, run_t run) {
  const cmd_t *c = &run.command;
  if (run.steps < 1 || r->count >= RUNS_MAX ||
      !isfinite(c->forward + c->strafe + c->turn + c->tilt))
    return false;
  return r->runs[r->count++] = run, true;
}

/**
 * @brief Read one run
 *
 * @param r recording
 * @param line text after the word run
 * @return true when all eight numbers are there
 */
static bool read_run(replay_t *r, const char *line) {
  int steps, fire, use;
  cmd_t c = {0};
  int n = sscanf(line, "%d %f %f %f %f %d %d %d", &steps, &c.forward, &c.strafe,
                 &c.turn, &c.tilt, &fire, &use, &c.weapon);
  c.fire = n == COLUMNS && fire != 0, c.use = n == COLUMNS && use != 0;
  return n == COLUMNS && push(r, (run_t){steps, c});
}

/**
 * @brief Read the line that says which game was recorded
 *
 * @param r recording
 * @param line text
 * @return true when level, difficulty and seed are there
 */
static bool read_game(replay_t *r, const char *line) {
  bool ok = sscanf(line, "level %d skill %d seed %u", &r->level, &r->skill,
                   &r->seed) == 3;
  r->level -= ok ? 1 : 0;
  return ok;
}

/**
 * @brief Read one line
 *
 * @param r recording
 * @param line text without spaces at its ends
 * @return false when the line makes no sense
 */
static bool read_line(replay_t *r, const char *line) {
  if (strncmp(line, "run ", 4) == 0)
    return read_run(r, line + 4);
  return line[0] == '\0' || line[0] == '#' || read_game(r, line);
}

bool replay_load(replay_t *r, const char *path) {
  replay_new(r, -1, 1, 0);
  bool ok = file_read(path, text, TEXT_MAX) >= 0;
  int n = ok ? text_lines(text, lines, LINES_MAX) : 0;
  for (int i = 0; i < n; ++i)
    ok = ok && read_line(r, lines[i]);
  return ok && r->level >= 0;
}

bool replay_start(const replay_t *r, sim_t *s) {
  if (r->level < 0 || r->level >= CAMPAIGN_COUNT ||
      !sim_load(s, CAMPAIGN[r->level].file, r->skill))
    return false;
  rng_seed(&s->rng, r->seed);
  return true;
}

void replay_play(const replay_t *r, sim_t *s) {
  for (int i = 0; i < r->count; ++i)
    for (int n = 0; n < r->runs[i].steps; ++n)
      sim_tick(s, &r->runs[i].command);
}
```

```c
// src/bugs.h
#ifndef BUGS_H
#define BUGS_H

#include <stdbool.h>

/**
 * @brief One entry of the bug log
 */
typedef struct {
  const char *title;    // Name of the bug.
  const char *where;    // Module or lesson it was in.
  const char *symptom;  // What the player saw.
  const char *cause;    // Why it happened.
  const char *fix;      // What was changed.
  bool (*fixed)(void);  // Regression test on the code of today.
  bool (*before)(void); // The same test with the old rule, must fail.
} bug_t;

/**
 * @brief Number of entries
 *
 * @param none
 * @return count
 */
int bugs_count(void);

/**
 * @brief One entry
 *
 * @param i entry, 0 to bugs_count() - 1
 * @return entry
 */
const bug_t *bugs_get(int i);

/**
 * @brief Try every step from every open cell of all levels
 *
 * @param old true uses the code with swapped coordinates
 * @param all receives the number of steps tried
 * @return number of steps with a wrong result
 */
int bugs_wrong_steps(bool old, int *all);

#endif // BUGS_H
```

```c
// src/bugs.c
#include "bugs.h"
#include "bot.h"
#include "item.h"
#include "mover.h"
#include "raymath.h"
#include "replay.h"
#include "savegame.h"
#include <math.h>
#include <string.h>

// Recording of the door bug.
#define DOOR_REPLAY "replays/door.txt"
// Save file of the walking field test.
#define SAVE_FILE "build/bugs.sav"
// Steps between two saves, and how long the loaded game is compared.
#define SAVE_EVERY 97
#define COMPARE 60
// Longest time for a level, in steps.
#define PATIENCE 36000
// Seconds a player waits before we call it forever.
#define FOREVER 60

// Levels, bot, run and recording used by the tests.
static sim_t sim, twin;
static bot_t bot;
static flow_t flow;
static replay_t replay;

/**
 * @brief Load one level for a test
 *
 * @param level level from 0
 * @return true on success
 */
static bool begin(int level) {
  flow_new(&flow, 1), flow.level = level;
  memset(&bot, 0, sizeof(bot));
  return flow_enter(&flow, &sim);
}

/**
 * @brief One step of the bot
 *
 * @param none
 * @return command the bot chose
 */
static cmd_t bot_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  return c;
}

/**
 * @brief Play the recording of the door bug without its last run
 *
 * @param none
 * @return true when the player stands in the doorway for five seconds now
 */
static bool stand_in_door(void) {
  if (!replay_load(&replay, DOOR_REPLAY) || !replay_start(&replay, &sim))
    return false;
  --replay.count, replay_play(&replay, &sim);
  return true;
}

/**
 * @brief Door: the player walks out of the doorway after five seconds
 *
 * @param none
 * @return true when the last commands of the recording moved the player
 */
static bool door_fixed(void) {
  if (!stand_in_door())
    return false;
  Vector2 stand = sim.player.pos;
  for (int i = 0; i < replay.runs[replay.count].steps; ++i)
    sim_tick(&sim, &replay.runs[replay.count].command);
  return Vector2Distance(stand, sim.player.pos) > 1.0f;
}

/**
 * @brief Move the doors while only the center of the player counts
 *
 * @param seconds time to pass
 * @return none
 */
static void move_doors_old(int seconds) {
  for (int i = 0; i < seconds * 60; ++i) {
    bool busy[DEF_MAX] = {false};
    level_mark(&sim.level, sim.player.pos, 0.0f, busy);
    mover_tick(&sim.level, busy, SIM_DT);
  }
}

/**
 * @brief Door: the same place with the old rule
 *
 * @param none
 * @return false because the player no longer fits where they stand
 */
static bool door_before(void) {
  bool ok = stand_in_door();
  move_doors_old(5);
  return !ok || level_fits(&sim.level, sim.player.pos, sim.player.z,
                           PLAYER_RADIUS, PLAYER_HEIGHT);
}

/**
 * @brief Whether every thing stands at the same place in both games
 *
 * @param none
 * @return true when all agree
 */
static bool same_places(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (!Vector2Equals(sim.ents[i].pos, twin.ents[i].pos))
      return false;
  return true;
}

/**
 * @brief Give both games the same commands for a moment
 *
 * @param none
 * @return true when they stay the same
 */
static bool stay_same(void) {
  for (int i = 0; i < COMPARE; ++i) {
    cmd_t c = bot_step();
    sim_tick(&twin, &c);
  }
  return same_places();
}

/**
 * @brief Save and load, and play both games
 *
 * @param old true forgets the walking field, like the old save did
 * @return true when both games stay the same
 */
static bool reload(bool old) {
  static sim_t fresh;
  bool ok = save_write(SAVE_FILE, &flow, &sim) &&
            save_read(SAVE_FILE, &flow, &twin) && flow_enter(&flow, &fresh);
  if (old)
    twin.nav = fresh.nav;
  return ok && stay_same();
}

/**
 * @brief Play for a while, then save, load and compare
 *
 * @param old true forgets the walking field
 * @return true when the loaded game did not drift apart
 */
static bool save_later(bool old) {
  for (int i = 0; i < SAVE_EVERY; ++i)
    bot_step();
  return sim.status != SIM_PLAYING || reload(old);
}

/**
 * @brief Save many times during the first level
 *
 * @param old true forgets the walking field
 * @return true when no loaded game drifted apart
 */
static bool field_kept(bool old) {
  bool ok = begin(0);
  while (ok && sim.status == SIM_PLAYING && sim.tick < PATIENCE)
    ok = save_later(old);
  return ok;
}

/**
 * @brief Save: the loaded game goes on the same
 *
 * @param none
 * @return true when it does
 */
static bool field_fixed(void) { return field_kept(false); }

/**
 * @brief Save: the same without the walking field in the file
 *
 * @param none
 * @return false because the games drift apart
 */
static bool field_before(void) { return field_kept(true); }

/**
 * @brief Load the fifth level with a chaingun and all bullets in the bag
 *
 * @param none
 * @return true on success
 */
static bool begin_full(void) {
  bool ok = begin(4);
  sim.player.owned[WEAPON_CHAINGUN] = true;
  sim.player.ammo[AMMO_BULLETS] = AMMO_MAX[AMMO_BULLETS];
  return ok;
}

/**
 * @brief Bot: it leaves a level with a weapon that it already has
 *
 * @param none
 * @return true when it reaches the exit
 */
static bool bot_fixed(void) {
  bool ok = begin_full();
  while (ok && sim.status == SIM_PLAYING && sim.tick < PATIENCE)
    bot_step();
  return sim.status == SIM_DONE;
}

/**
 * @brief First thing of one kind in the level
 *
 * @param k kind that is in the level
 * @return thing
 */
static ent_t *find_kind(kind_t k) {
  ent_t *e = sim.ents;
  while (e->kind != k)
    ++e;
  return e;
}

/**
 * @brief Bot: the old rule was to stay until the weapon is gone
 *
 * @param none
 * @return false because a player with full bags never takes it
 */
static bool bot_before(void) {
  bool ok = begin_full();
  ent_t *gun = find_kind(K_CHAINGUN);
  sim.player.pos = gun->pos;
  for (int i = 0; i < FOREVER * 60; ++i)
    item_tick(&sim);
  return ok && gun->kind != K_CHAINGUN;
}

/**
 * @brief Play the first level for seven steps
 *
 * The search of the bot runs in every tenth step. Seven is none of them.
 *
 * @param none
 * @return true on success
 */
static bool begin_late(void) {
  bool ok = begin(0);
  for (int i = 0; i < 7; ++i)
    sim_tick(&sim, &(cmd_t){0});
  return ok;
}

/**
 * @brief Late start: a fresh bot searches first and then walks
 *
 * @param none
 * @return true when it finds a target in its first step
 */
static bool late_fixed(void) {
  bool ok = begin_late();
  bot_step();
  return ok && bot.ready && bot.target > 0;
}

/**
 * @brief Late start: follow the way back that no search has filled in
 *
 * The old bot did this without an end. This copy gives up.
 *
 * @param none
 * @return false because cell 0 leads to cell 0 forever
 */
static bool late_before(void) {
  bool ok = begin_late();
  int w = sim.level.map.width, c = bot.target, steps = 0;
  int here = (int)sim.player.pos.y * w + (int)sim.player.pos.x;
  while (c != here && bot.from[c] != here && steps < MAP_MAX)
    c = bot.from[c], ++steps;
  return !ok || steps < MAP_MAX;
}

/**
 * @brief Save a level with a fireball of this speed
 *
 * @param speed units per second
 * @return true when the loader accepts the file
 */
static bool load_fireball(float speed) {
  bool ok = begin(0);
  sim.ents[ENT_MAX - 1] = (ent_t){
      .kind = K_FIREBALL, .pos = sim.player.pos, .z = 1, .vel = {speed, 0, 0}};
  return ok && save_write(SAVE_FILE, &flow, &sim) &&
         save_read(SAVE_FILE, &flow, &twin);
}

/**
 * @brief Fireball: an absurd speed is refused, a normal one is loaded
 *
 * @param none
 * @return true when both are treated right
 */
static bool speed_fixed(void) {
  return load_fireball(7.0f) && !load_fireball(1e30f);
}

/**
 * @brief Fireball: the ray that the old game sent out for it
 *
 * @param none
 * @return false because its direction has length 0, so it never arrives
 */
static bool speed_before(void) {
  Vector3 way = Vector3Normalize((Vector3){1e30f, 0.0f, 0.0f});
  return Vector3Length(way) > 0.5f;
}

/**
 * @brief Whether the map lets a body walk into a cell
 *
 * @param x column
 * @param y row
 * @param z height of the feet
 * @return false for walls, high steps and low ceilings
 */
static bool may_enter(int x, int y, float z) {
  const sectormap_t map = level_view(&sim.level);
  int id = sector_id(&map, x, y);
  sector_t at = sim.level.live[id];
  return id != 0 && at.floor - z <= STEP_UP &&
         at.ceil - fmaxf(at.floor, z) >= PLAYER_HEIGHT;
}

/**
 * @brief Whether the game moves a body one cell along one axis
 *
 * @param from middle of a cell
 * @param step one cell along x or y
 * @param z height of the feet
 * @return true when it moved
 */
static bool moves(Vector2 from, Vector2 step, float z) {
  Vector2 to =
      level_slide(&sim.level, from, step, z, PLAYER_RADIUS, PLAYER_HEIGHT);
  return !Vector2Equals(from, to);
}

/**
 * @brief The answer of try_move in lessons 0x62 and 0x6F before the fix
 *
 * One function served both axes and took the changing coordinate first. For a
 * step along y it therefore asked about the cell with x and y swapped.
 *
 * @param from middle of a cell
 * @param step one cell along x or y
 * @param z height of the feet
 * @return true when the old code would have moved
 */
static bool moves_old(Vector2 from, Vector2 step, float z) {
  int x = (int)(from.x + step.x), y = (int)(from.y + step.y);
  return step.y != 0.0f ? may_enter(y, x, z) : may_enter(x, y, z);
}

/**
 * @brief Whether one step ends differently than the map says
 *
 * @param from middle of a cell
 * @param step one cell along x or y
 * @param old true asks the old code instead of the game
 * @return true for a wrong answer
 */
static bool wrong_step(Vector2 from, Vector2 step, bool old) {
  float z = level_floor(&sim.level, from, 0.0f);
  Vector2 to = Vector2Add(from, step);
  bool moved = old ? moves_old(from, step, z) : moves(from, step, z);
  return moved != may_enter((int)to.x, (int)to.y, z);
}

/**
 * @brief Count the wrong answers for the four steps out of one cell
 *
 * @param cell cell index
 * @param old true asks the old code
 * @return 0 to 4
 */
static int wrong_here(int cell, bool old) {
  static const Vector2 STEPS[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  int w = sim.level.map.width, wrong = 0;
  Vector2 from = {(float)(cell % w) + 0.5f, (float)(cell / w) + 0.5f};
  for (int i = 0; i < 4; ++i)
    wrong += wrong_step(from, STEPS[i], old);
  return wrong;
}

/**
 * @brief Count the wrong answers in the level that is loaded
 *
 * @param old true asks the old code
 * @param all counts the steps tried
 * @return number of wrong answers
 */
static int wrong_in_level(bool old, int *all) {
  const tiled_map_t *m = &sim.level.map;
  int wrong = 0;
  for (int i = 0; i < m->width * m->height; ++i)
    if (m->cells[i] != 0)
      *all += 4, wrong += wrong_here(i, old);
  return wrong;
}

int bugs_wrong_steps(bool old, int *all) {
  int wrong = 0;
  *all = 0;
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    if (begin(level))
      wrong += wrong_in_level(old, all);
  return wrong;
}

/**
 * @brief Axes: the game goes through every opening and through no wall
 *
 * @param none
 * @return true when every step in all levels is right
 */
static bool axes_fixed(void) {
  int all;
  return bugs_wrong_steps(false, &all) == 0 && all > 0;
}

/**
 * @brief Axes: the same with the old code
 *
 * @param none
 * @return false because many steps are wrong
 */
static bool axes_before(void) {
  int all;
  return bugs_wrong_steps(true, &all) == 0;
}

// The log.
static const bug_t LOG[] = {
    {"The door that closed on a shoulder", "sim.c",
     "A player stopped at the edge of a doorway. The door came down and the "
     "player could never move again.",
     "Only the sector under the center of the body kept the door open. The "
     "body is 0.6 units wide, so a shoulder could be under the door.",
     "level_mark marks the sectors under all four corners of the body.",
     door_fixed, door_before},
    {"The loaded game that drifted apart", "savegame.c",
     "After loading a save, enemies walked another way than in the game that "
     "was saved.",
     "The walking field was not in the file. Until its next update enemies "
     "used the field of a fresh level.",
     "The chunk WRLD stores the field, two bytes for each cell.", field_fixed,
     field_before},
    {"The bot that waited forever", "bot.c",
     "The test player stood on a chaingun and never left the level.",
     "It wanted every weapon it saw. A player who has the weapon and full "
     "ammunition does not take it, so it stayed on the floor.",
     "wanted() asks for a weapon only while the player does not own it.",
     bot_fixed, bot_before},
    {"The swapped x and y", "try_move, lessons 0x62 and 0x6F",
     "Walking up or down stopped in open space and could enter walls.",
     "One function moved x and y and passed the moving coordinate first. For "
     "y that asked the map about column y and row x.",
     "The step is a Vector2, so x stays x. This game uses level_slide.",
     axes_fixed, axes_before},
    {"The bot that thought in circles", "bot.c",
     "A test that started a fresh bot in the middle of a level never ended.",
     "The bot searches in every tenth step. A fresh bot at step 7 followed "
     "a way that no search had filled in: from cell 0 to cell 0.",
     "The field ready makes the first call search, whatever the step is.",
     late_fixed, late_before},
    {"The fireball that was too fast", "savegame.c",
     "A save edited by hand, with a new checksum, froze the game.",
     "A speed of 1e30 squared is too big for a float. The direction became "
     "0, and a ray that does not move never meets a wall.",
     "sane_ent refuses every speed above 100 units per second.", speed_fixed,
     speed_before}};

int bugs_count(void) { return (int)(sizeof(LOG) / sizeof(LOG[0])); }

const bug_t *bugs_get(int i) { return &LOG[i]; }
```

```c
// tools/buglog.c
#include "bugs.h"
#include "raylib.h"
#include <stdio.h>

/**
 * @brief Print what is known about one bug
 *
 * @param number number for the reader, from 1
 * @param b entry
 * @return none
 */
static void print_bug(int number, const bug_t *b) {
  printf("Bug %d: %s (%s)\n", number, b->title, b->where);
  printf("  Symptom: %s\n", b->symptom);
  printf("  Cause:   %s\n  Fix:     %s\n", b->cause, b->fix);
}

/**
 * @brief Run the test of one bug on the code of today and on the old rule
 *
 * @param b entry
 * @return 1 when the bug is back, 0 when it stays fixed
 */
static int print_test(const bug_t *b) {
  bool now = b->fixed(), before = b->before();
  printf("  Test:    %s now, %s with the old rule\n\n",
         now ? "passes" : "FAILS", before ? "passes" : "fails");
  return now ? 0 : 1;
}

/**
 * @brief Print the log
 *
 * @param none
 * @return 0 when every bug stays fixed, 1 otherwise
 */
int main(void) {
  int back = 0, all, wrong = bugs_wrong_steps(true, &all);
  SetTraceLogLevel(LOG_NONE);
  for (int i = 0; i < bugs_count(); ++i)
    print_bug(i + 1, bugs_get(i)), back += print_test(bugs_get(i));
  printf("Swapped x and y: %d of %d steps were wrong\n", wrong, all);
  return back == 0 ? 0 : 1;
}
```

```c
// tests/replay_test.c
#include "bot.h"
#include "replay.h"
#include "savegame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Files of the test.
#define FILE_NAME "build/replay.txt"
#define SAVE_A "build/replay_a.sav"
#define SAVE_B "build/replay_b.sav"

// Recording, its copy from the file, two levels and a bot.
static replay_t a, b;
static sim_t s, t;
static bot_t bot;
// Contents of two save files.
static unsigned char first[SAVE_MAX], second[SAVE_MAX];

/**
 * @brief Equal commands become one run, other ones start a new run
 *
 * @param none
 * @return none
 */
static void test_runs(void) {
  cmd_t walk = {.forward = 1}, fire = {.fire = true};
  replay_new(&a, 0, 1, 7);
  assert(replay_add(&a, &walk) && replay_add(&a, &walk));
  assert(replay_add(&a, &fire) && a.count == 2);
  assert(a.runs[0].steps == 2 && a.runs[1].steps == 1);
}

/**
 * @brief A full recording refuses another run
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  cmd_t odd = {.weapon = 1}, even = {0}, other = {.weapon = 3};
  replay_new(&a, 0, 1, 7);
  for (int i = 0; i < RUNS_MAX; ++i)
    assert(replay_add(&a, i % 2 == 0 ? &even : &odd));
  assert(replay_add(&a, &odd));
  assert(!replay_add(&a, &other) && a.count == RUNS_MAX);
}

/**
 * @brief Let the bot play the first level and record it
 *
 * @param none
 * @return none
 */
static void record(void) {
  replay_new(&a, 0, 2, 4711);
  assert(replay_start(&a, &s));
  while (s.status == SIM_PLAYING) {
    cmd_t c = bot_think(&bot, &s);
    assert(replay_add(&a, &c)), sim_tick(&s, &c);
  }
}

/**
 * @brief Read a whole file
 *
 * @param path file
 * @param to buffer of SAVE_MAX bytes
 * @return number of bytes
 */
static size_t slurp(const char *path, unsigned char *to) {
  FILE *f = fopen(path, "rb");
  assert(f != NULL);
  size_t n = fread(to, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Whether two levels give the same save file, byte for byte
 *
 * @param none
 * @return true when s and t are equal
 */
static bool same_state(void) {
  static flow_t flow;
  assert(save_write(SAVE_A, &flow, &s) && save_write(SAVE_B, &flow, &t));
  size_t n = slurp(SAVE_A, first);
  return n == slurp(SAVE_B, second) && memcmp(first, second, n) == 0;
}

/**
 * @brief A recording from a file ends in exactly the same game
 *
 * @param none
 * @return none
 */
static void test_same_end(void) {
  record();
  assert(replay_save(&a, FILE_NAME) && replay_load(&b, FILE_NAME));
  assert(replay_start(&b, &t));
  replay_play(&b, &t);
  assert(t.status == SIM_DONE && t.tick == s.tick && same_state());
  printf("replay: %d steps in %d runs end the same\n", t.tick, b.count);
}

/**
 * @brief Another seed gives another game
 *
 * @param none
 * @return none
 */
static void test_seed(void) {
  b.seed = 1;
  assert(replay_start(&b, &t));
  replay_play(&b, &t);
  assert(t.rng.state != s.rng.state);
}

/**
 * @brief Read a recording with this text
 *
 * @param text content of the file
 * @return true when it was accepted
 */
static bool accepts(const char *text) {
  FILE *f = fopen(FILE_NAME, "w");
  assert(f != NULL && fputs(text, f) >= 0 && fclose(f) == 0);
  return replay_load(&b, FILE_NAME);
}

/**
 * @brief Comments are fine
 *
 * @param none
 * @return none
 */
static void test_text(void) {
  assert(accepts("# hi\n\nlevel 2 skill 0 seed 5\nrun 3 1 0 0 0 0 0 0\n"));
  assert(b.level == 1 && b.skill == 0 && b.seed == 5 && b.count == 1);
  assert(b.runs[0].steps == 3 && b.runs[0].command.forward == 1.0f);
  assert(accepts("level 9 skill 0 seed 5\n") && !replay_start(&b, &t));
}

/**
 * @brief Nonsense is refused
 *
 * @param none
 * @return none
 */
static void test_nonsense(void) {
  assert(accepts("level 1 skill 0 seed 5\n"));
  assert(!accepts("level 1 skill 0 seed 5\nwalk 3\n"));
  assert(!accepts("level 1 skill 0 seed 5\nrun 3 1 0\n"));
  assert(!accepts("level 1 skill 0 seed 5\nrun 0 1 0 0 0 0 0 0\n"));
  assert(!accepts("level 1 skill 0 seed 5\nrun 3 nan 0 0 0 0 0 0\n"));
  assert(!accepts("run 3 1 0 0 0 0 0 0\n") && !replay_load(&b, "build/none"));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_runs(), test_full();
  test_same_end(), test_seed();
  test_text(), test_nonsense();
  puts("replay: every test passed");
  return 0;
}
```

```c
// tests/bugs_test.c
#include "bugs.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Every entry is complete
 *
 * @param b entry
 * @return none
 */
static void test_entry(const bug_t *b) {
  assert(strlen(b->title) > 0 && strlen(b->where) > 0);
  assert(strlen(b->symptom) > 0 && strlen(b->cause) > 0);
  assert(strlen(b->fix) > 0);
}

/**
 * @brief The bug is gone, and its test would notice the old rule
 *
 * @param b entry
 * @return none
 */
static void test_bug(const bug_t *b) {
  test_entry(b);
  assert(b->fixed());
  assert(!b->before());
  printf("bug stays fixed: %s\n", b->title);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  assert(bugs_count() == 6);
  for (int i = 0; i < bugs_count(); ++i)
    test_bug(bugs_get(i));
  return 0;
}
```

## Build and run

```sh
make report
make test
make run
```

`make report` prints the log and runs the tests:

```text
make: Nothing to be done for `all'.
Bug 1: The door that closed on a shoulder (sim.c)
  Symptom: A player stopped at the edge of a doorway. The door came down and the player could never move again.
  Cause:   Only the sector under the center of the body kept the door open. The body is 0.6 units wide, so a shoulder could be under the door.
  Fix:     level_mark marks the sectors under all four corners of the body.
  Test:    passes now, fails with the old rule

Bug 2: The loaded game that drifted apart (savegame.c)
  Symptom: After loading a save, enemies walked another way than in the game that was saved.
  Cause:   The walking field was not in the file. Until its next update enemies used the field of a fresh level.
  Fix:     The chunk WRLD stores the field, two bytes for each cell.
  Test:    passes now, fails with the old rule

Bug 3: The bot that waited forever (bot.c)
  Symptom: The test player stood on a chaingun and never left the level.
  Cause:   It wanted every weapon it saw. A player who has the weapon and full ammunition does not take it, so it stayed on the floor.
  Fix:     wanted() asks for a weapon only while the player does not own it.
  Test:    passes now, fails with the old rule

Bug 4: The swapped x and y (try_move, lessons 0x62 and 0x6F)
  Symptom: Walking up or down stopped in open space and could enter walls.
  Cause:   One function moved x and y and passed the moving coordinate first. For y that asked the map about column y and row x.
  Fix:     The step is a Vector2, so x stays x. This game uses level_slide.
  Test:    passes now, fails with the old rule

Bug 5: The bot that thought in circles (bot.c)
  Symptom: A test that started a fresh bot in the middle of a level never ended.
  Cause:   The bot searches in every tenth step. A fresh bot at step 7 followed a way that no search had filled in: from cell 0 to cell 0.
  Fix:     The field ready makes the first call search, whatever the step is.
  Test:    passes now, fails with the old rule

Bug 6: The fireball that was too fast (savegame.c)
  Symptom: A save edited by hand, with a new checksum, froze the game.
  Cause:   A speed of 1e30 squared is too big for a float. The direction became 0, and a ray that does not move never meets a wall.
  Fix:     sane_ent refuses every speed above 100 units per second.
  Test:    passes now, fails with the old rule

Swapped x and y: 2656 of 12784 steps were wrong
```

`make test` says:

```text
make: Nothing to be done for `all'.
bug stays fixed: The door that closed on a shoulder
bug stays fixed: The loaded game that drifted apart
bug stays fixed: The bot that waited forever
bug stays fixed: The swapped x and y
bug stays fixed: The bot that thought in circles
bug stays fixed: The fireball that was too fast
replay: 1793 steps in 1742 runs end the same
replay: every test passed
```

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### `replay_new`, `equal` and `replay_add`

A recording is a list of **runs**. `replay_add` compares the new command with the last run. If they are equal, the run gets one step longer. 60 steps of standing still are one run instead of 60. A bot that aims changes its turn almost every step, so 1793 steps of the bot make 1742 runs.

### `write_run`, `write_all` and `replay_save`

The numbers are written with `%.9g`, nine digits. That is enough to bring back every `float` exactly. With the usual six digits a turn of 0.0123456789 would come back as 0.0123457, and after a thousand steps the player would stand somewhere else.

### `push`, `read_run`, `read_game`, `read_line` and `replay_load`

`sscanf` reads eight numbers and says how many it found. Fewer than eight is an error. `push` refuses runs without steps and numbers such as `nan`, which means "not a number". `read_game` reads level, difficulty and seed from one line. People count levels from 1 and the program from 0, so it takes 1 away. `read_line` skips empty lines and lines with `#`. `replay_load` wants every line to make sense and a level to be named.

### `replay_start` and `replay_play`

`replay_start` loads the level and then sets the seed. `replay_play` is two loops: every run, and every step of it.

### `begin` and `bot_step`

`begin` starts a run at one level with an empty bot. `bot_step` plays one step and gives back the command, so that a second game can get the same one.

### Bug 1: `stand_in_door`, `door_fixed`, `move_doors_old`, `door_before`

`stand_in_door` plays the recording without its last run. `door_fixed` then gives the last commands and wants the player to have moved by more than 1 unit. `door_before` stands in the same place but lets the doors move with the old rule: `level_mark` with a radius of 0 marks only the ground under the center. After five seconds the body does not fit any more.

### Bug 2: `same_places`, `stay_same`, `reload`, `save_later`, `field_kept`, `field_fixed`, `field_before`

`reload` saves, loads, and plays both games for 60 steps. For the old rule it replaces the walking field by the one of a fresh level, which is what the old loader left behind. `field_kept` repeats that every 97 steps through level one.

### Bug 3: `begin_full`, `bot_fixed`, `find_kind`, `bot_before`

`begin_full` starts level five with a chaingun and 200 bullets in the bag. `bot_fixed` wants the bot to reach the exit. `bot_before` puts the player on the chaingun and waits a minute. The weapon is still there, so a bot that waits for it to go away waits forever.

### Bug 4: `may_enter`, `moves`, `moves_old`, `wrong_step`, `wrong_here`, `wrong_in_level`, `bugs_wrong_steps`, `axes_fixed`, `axes_before`

`may_enter` reads the truth from the map. `moves` asks the game. `moves_old` asks the way the old code did: for a step along y it calls `may_enter(y, x, z)`. From the cell (3, 8) one step down is the cell (3, 9), and the old code asked about (9, 3). The other functions count over four directions, all cells and all levels.

### Bug 5: `begin_late`, `late_fixed`, `late_before`

The bot looks for a new target in every tenth step. A test that created a fresh bot at step 7 got a bot full of zeros. It believed that its target was cell 0 and that the way to cell 0 led over cell 0. It followed that way in a circle and never came back. `late_before` follows the same way but gives up after `MAP_MAX` steps.

### Bug 6: `load_fireball`, `speed_fixed`, `speed_before`

A fireball with a speed of 1e30, a 1 with 30 zeros, was accepted from a save file. To find its direction the game divides by the length, and the length needs 1e30 squared. That is 1e60, and the largest `float` is about 3.4e38. The length becomes infinite, the direction becomes 0, and the ray stays where it is and looks for a wall forever.

### `bugs_count`, `bugs_get` and the tool

The table `LOG` holds the texts and the two functions of each bug. `print_bug` prints an entry, `print_test` runs its tests, and `main` ends with 1 when a bug is back.

## Under the hood

- **Why "before" is a copy.** The old code is gone from the game, and that is good. A few lines that behave like it are enough for the test.
- **A test can hang.** When I put the old bot back, the test of bug 5 did not fail. It never ended. A test for an endless loop needs somebody outside who stops it.
- **An early test of mine could hang, too.** With swapped axes the bot never reached the exit, and the loop in `field_kept` had no limit. That is why `PATIENCE` is there.
- **Deterministic for one program.** Another compiler or processor may round differently, so a recording is made for the version it was recorded with.

## Testing

`tests/bugs_test.c` runs all twelve functions: six must say yes and six must say no. `tests/replay_test.c` tests the recordings:

- equal commands become one run, and a full recording refuses more
- a recorded bot game, written and read again, ends in the same save file, byte for byte
- another seed gives another game
- comments are fine; unknown words, missing numbers, zero steps and `nan` are refused

I put each piece of old code back into the real modules, one after the other. The old door rule, the save without the walking field, the greedy bot, the swapped axes and the loader without a speed limit all made the test fail. The old search of the bot made it hang.

## Common mistakes

- **Repairing the symptom.** Pushing the player out of the door would hide the cause.
- **Closing a bug without a test.** It comes back with the next big change.
- **A test that passes with the old code.** It does not test the bug.
- **"I cannot reproduce it."** Then record more: level, seed, commands.
- **Loops without a limit in tests.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` shows six bugs, and each test "passes now, fails with the old rule".
- You can explain why 6.917 is in front of the door and still too far.
- You can say what a recording must contain.
- You changed one number in `door.txt` and know why the test passed or failed.

## Exercises

1. The player stands with the center at x = 6.75. Does the shoulder reach under the door at x = 7? How many steps back of 0.083 free the player?
2. Write a recording that walks forward for two seconds and fires for one second.
3. Why does `replay_start` set the seed after loading the level and not before?
4. Write a log entry for a bug that you had yourself. Use the four questions.

## Answers

1. The shoulder is at 7.05, so it is 0.05 under the door. One step back puts it at 6.967, and the player is free. That is why the bug needs a player who stands a little farther in.
2. `level 1 skill 1 seed 1993`, then `run 120 1 0 0 0 0 0 0` and `run 60 0 0 0 0 1 0 0`.
3. `sim_load` clears everything and sets its own seed. It would overwrite ours.
4. Your own. If you cannot answer the second question, you have found a symptom and not yet a cause.

## What you learned

- Symptom, cause, fix and test are four different things.
- A deterministic game can be recorded with a seed and commands.
- A regression test must fail on the old code.
- The place where you see a bug is often not the place where it lives.
- Tests need limits, or they hang with the game.

## Next

[Lesson 0xDA - Polish Pass](chapter-0xDA-polish-pass.md): shaking, flashes, sparks and footsteps that make the game feel better and never change it.
