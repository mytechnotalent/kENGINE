# Lesson 0xDC - Final QA

> **Before you start:** [Lesson 0xDB - Release Checklist](chapter-0xDB-release-checklist.md)
>
> **Goal:** all our tests so far try things that we thought of. The bugs that are left are the ones that nobody thought of. So now we let random hands play the game for one and a half million steps, and after every step a program asks if anything impossible has happened. It found a real bug. By the end you will be able to write a soak test, choose good invariants, and use tools that watch the memory of a program.
>
> **Files:** [`lessons/0xDC-final-qa/`](../lessons/0xDC-final-qa/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses.

## What you need

- Lessons `0xC0` to `0xDB` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| soak test | a test that lets a program run for a very long time |
| invariant | something that must be true at every moment |
| fuzzing | feeding a program with random or damaged input |
| sanitizer | an extra check that the compiler builds into a program to catch bad memory use and bad arithmetic |
| undefined behavior | a step in C for which the language promises nothing at all |
| checksum | a number calculated from all bytes of a file, which shows damage |

## Hands without a plan

A person who tests a door walks up to it, opens it and walks through. A cat on the keyboard does something else. It presses use while falling, turns in circles and changes to a weapon that is not there. Games break in front of cats.

So we build a cat. `soak_command` chooses random keys and holds them for up to a second, because keys that change in every step only tremble in one place. Its random numbers have a seed, so every strange evening can be repeated.

Random hands alone rarely come far. They do not know the way. For this reason every second game is shared: ten seconds the bot, ten seconds the cat, and so on. The bot carries the game deep into the level, and the cat makes trouble there.

## What must always be true

A test needs to know what is wrong. In a random game nobody can say where the player should be after 4000 steps. But we can say what must be true wherever the player is. Such a rule is an **invariant**:

| Kind | Rule |
| --- | --- |
| numbers | nothing is infinite or undefined |
| places | the player and the enemies are in no wall |
| places | the player has room between floor and ceiling |
| limits | health, armor and ammunition stay in their range |
| logic | the player is dead exactly when no health is left |
| logic | the weapon in the hand belongs to the player |
| counting | killed enemies plus living enemies are all enemies |
| counting | taken items plus items on the floor are all items |
| counting | no more secrets are found than exist |

The counting rules are the strongest ones. If any code anywhere loses an enemy, the sum is wrong in the same step.

## What the cat found

The first run did not end with 0 problems. This is what it printed:

```text
The Gatehouse   144678 steps  25 exits  35 deaths   2075 shots 0 broken
The Cisterns    268139 steps  17 exits  39 deaths   2945 shots 1 broken
  seed 54, step 4288: the player is squeezed
The Foundry     240965 steps   9 exits  49 deaths   3380 shots 1 broken
  seed 36, step 4228: the player is squeezed
The Archive     387912 steps   7 exits  42 deaths   4285 shots 0 broken
The Pit         216222 steps   2 exits  50 deaths   4142 shots 0 broken
The Warden      267859 steps  16 exits  43 deaths   4993 shots 0 broken
Checksum wrong: 6000 refused, 0 accepted, 0 of them impossible
Checksum repaired: 553 refused, 5447 accepted, 76 of them impossible
2 problems
```

"The player is squeezed", in two of 360 games. Because every game has a seed, I could play these two again and look. In both the player stood half on a lift. These are the heights in the first one, in level two:

```text
              left shoulder    right shoulder
stands on     hall             lift
ceiling       3.0              4.5
floor         0.0              0.0, and it rises to 1.5
```

The feet follow the highest floor under the body. The lift goes up to 1.5 and carries the player. But the left shoulder is still in the hall, and there the ceiling is at 3.0. That leaves 3.0 - 1.5 = 1.5 units for a body of 1.7. Now nothing fits. I tried 32 walking directions, and not one of them led out. A player could still press `E`, bring the lift down and be free, but who would guess that?

All our tests had passed. The bot had finished this level again and again. But the bot walks onto the middle of a lift, and so does every person who wants to go up. Only the cat stopped halfway.

## The repair, and where it went

A lift must turn round before it presses somebody against a ceiling. These lines in `sim.c` do it:

```c
static bool pinched(const sim_t *s) {
  const player_t *p = &s->player;
  return !level_fits(&s->level, p->pos, p->z, PLAYER_RADIUS,
                     PLAYER_HEIGHT + HEAD_ROOM);
}
```

The body is 1.7 high and `HEAD_ROOM` is 0.05. So the lift turns round when less than 1.75 units are left, which happens above a height of 1.25. A lift rises 0.033 units per step, so it is always noticed in time. In the test the lift comes up to 1.267, goes down again, waits, and tries once more. It keeps trying until the player makes room.

You will not find `sim.c` in the list of changed files. The bug was found here, at the very end, and then the repair was carried back to every earlier lesson with this lift, like the door in `0xC1`. Nobody should have to learn from code with a known trap. The test in this lesson still keeps a small copy of the old lift and shows that it catches the player.

## The code

```text
src/
  soak.h, soak.c          <- new: random hands and the invariants
  soakrun.h, soakrun.c    <- new: plays a level and judges every step
  damage.h, damage.c      <- new: damages save files
tests/
  soak_test.c             <- new: a short soak test
tools/
  final_qa.c              <- new: the long one
```

The checklists of `0xD8` and `0xDB` stay in their lessons. They are tools for a release and not a part of the game.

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

```c
// src/soak.h
#ifndef SOAK_H
#define SOAK_H

#include "sim.h"

/**
 * @brief Hands that press random keys
 */
typedef struct {
  rng_t rng;     // Chance of the hands, not of the game.
  cmd_t command; // Keys held now.
  int left;      // Steps until other keys are pressed.
} hands_t;

/**
 * @brief Start with the same hands for the same seed
 *
 * @param h hands
 * @param seed start of the random numbers
 * @return none
 */
void soak_hands(hands_t *h, unsigned seed);

/**
 * @brief Command of the next step
 *
 * @param h hands
 * @return command, held for up to a second before it changes
 */
cmd_t soak_command(hands_t *h);

/**
 * @brief Look for something that must never happen
 *
 * @param s simulation after a step
 * @return text that names the broken rule, NULL when all is well
 */
const char *soak_broken(const sim_t *s);

#endif // SOAK_H
```

```c
// src/soak.c
#include "soak.h"
#include <math.h>
#include <stddef.h>

// Longest time one group of keys is held, in steps.
#define HOLD_MAX 60
// Fastest turn per step in radians.
#define TURN_MAX 0.15f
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
  const char *text; // What went wrong when the rule is broken.
  rule_fn holds;    // True when all is well.
} rule_t;

void soak_hands(hands_t *h, unsigned seed) {
  *h = (hands_t){0};
  rng_seed(&h->rng, seed);
}

/**
 * @brief Random number between -1 and 1
 *
 * @param h hands
 * @return number
 */
static float any(hands_t *h) { return rng_float(&h->rng) * 2.0f - 1.0f; }

/**
 * @brief Press other keys
 *
 * @param h hands
 * @return none
 */
static void press(hands_t *h) {
  h->left = rng_range(&h->rng, 1, HOLD_MAX);
  h->command.forward = (float)rng_range(&h->rng, -1, 1);
  h->command.strafe = (float)rng_range(&h->rng, -1, 1);
  h->command.turn = any(h) * TURN_MAX, h->command.tilt = any(h) * TURN_MAX;
  h->command.fire = rng_range(&h->rng, 0, 2) == 0;
  h->command.weapon = rng_range(&h->rng, -1, WEAPON_COUNT + 1);
}

cmd_t soak_command(hands_t *h) {
  if (--h->left < 0)
    press(h);
  h->command.use = rng_range(&h->rng, 0, 9) == 0;
  return h->command;
}

/**
 * @brief Whether every number of the player is a real number
 *
 * @param s simulation
 * @return true when none is infinite or undefined
 */
static bool finite_player(const sim_t *s) {
  const player_t *p = &s->player;
  return isfinite(p->pos.x) && isfinite(p->pos.y) && isfinite(p->z) &&
         isfinite(p->vz) && isfinite(p->yaw) && isfinite(p->pitch) &&
         isfinite(p->cooldown);
}

/**
 * @brief Whether every number of every thing is a real number
 *
 * @param s simulation
 * @return true when none is infinite or undefined
 */
static bool finite_things(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (!isfinite(e->pos.x + e->pos.y + e->z + e->hp + e->timer + e->wind) ||
        !isfinite(e->vel.x + e->vel.y + e->vel.z))
      return false;
  return true;
}

/**
 * @brief Whether all four corners of a body are over open cells
 *
 * @param s simulation
 * @param p center
 * @param r half width
 * @return false inside a wall and outside the map
 */
static bool in_open(const sim_t *s, Vector2 p, float r) {
  bool touched[DEF_MAX] = {false};
  level_mark(&s->level, p, r, touched);
  return !touched[0];
}

/**
 * @brief Whether the player is on the map and in no wall
 *
 * @param s simulation
 * @return true when all is well
 */
static bool player_open(const sim_t *s) {
  return in_open(s, s->player.pos, PLAYER_RADIUS);
}

/**
 * @brief Whether every living enemy is in no wall
 *
 * @param s simulation
 * @return true when all is well
 */
static bool enemies_open(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (kind_is_enemy(e->kind) && !in_open(s, e->pos, PLAYER_RADIUS))
      return false;
  return true;
}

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
 * @brief Whether health and armor are between 0 and their caps
 *
 * @param s simulation
 * @return true when all is well
 */
static bool health_range(const sim_t *s) {
  const health_t *h = &s->player.health;
  return h->hp >= 0.0f && h->hp <= HEALTH_MAX && h->armor >= 0.0f &&
         h->armor <= ARMOR_MAX;
}

/**
 * @brief Whether the player is dead exactly when no health is left
 *
 * @param s simulation
 * @return true when all is well
 */
static bool death_right(const sim_t *s) {
  return (s->status == SIM_DEAD) == (s->player.health.hp <= 0.0f);
}

/**
 * @brief Whether ammunition is between 0 and its caps
 *
 * @param s simulation
 * @return true when all is well
 */
static bool ammo_range(const sim_t *s) {
  for (int i = 0; i < AMMO_COUNT; ++i)
    if (s->player.ammo[i] < 0 || s->player.ammo[i] > AMMO_MAX[i])
      return false;
  return true;
}

/**
 * @brief Whether the weapon in hand exists and belongs to the player
 *
 * @param s simulation
 * @return true when all is well
 */
static bool weapon_owned(const sim_t *s) {
  int w = s->player.weapon;
  return w >= 0 && w < WEAPON_COUNT && s->player.owned[w];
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
 * @brief Whether every enemy is either alive or counted as killed
 *
 * @param s simulation
 * @return true when none was lost or counted twice
 */
static bool kills_right(const sim_t *s) {
  return s->tally.kills + left(s, kind_is_enemy) == s->tally.enemies;
}

/**
 * @brief Whether every item is either there or counted as taken
 *
 * @param s simulation
 * @return true when none was lost or counted twice
 */
static bool items_right(const sim_t *s) {
  return s->tally.items + left(s, kind_is_item) == s->tally.item_total;
}

/**
 * @brief Whether no more secrets are found than exist
 *
 * @param s simulation
 * @return true when all is well
 */
static bool secrets_right(const sim_t *s) {
  return s->tally.secrets >= 0 && s->tally.secrets <= s->tally.secret_total;
}

// Every rule. Numbers come first, because the others calculate with them.
static const rule_t RULES[] = {
    {"a number of the player is not finite", finite_player},
    {"a number of a thing is not finite", finite_things},
    {"the player is in a wall", player_open},
    {"an enemy is in a wall", enemies_open},
    {"the player is squeezed", player_room},
    {"health or armor is out of range", health_range},
    {"dead and alive are mixed up", death_right},
    {"ammunition is out of range", ammo_range},
    {"the weapon in hand is not owned", weapon_owned},
    {"the kills do not add up", kills_right},
    {"the items do not add up", items_right},
    {"too many secrets were found", secrets_right}};

const char *soak_broken(const sim_t *s) {
  for (size_t i = 0; i < sizeof(RULES) / sizeof(RULES[0]); ++i)
    if (!RULES[i].holds(s))
      return RULES[i].text;
  return NULL;
}
```

```c
// src/soakrun.h
#ifndef SOAKRUN_H
#define SOAKRUN_H

#include "soak.h"

// Number of event bits that are counted.
#define EVENT_KINDS 11

/**
 * @brief What happened in one or more runs
 */
typedef struct {
  long steps;              // Steps played.
  int done;                // Runs that reached the exit.
  int dead;                // Runs in which the player died.
  int events[EVENT_KINDS]; // How often every event happened.
  int broken;              // Runs stopped by a broken rule.
  const char *rule;        // First broken rule, NULL when all is well.
  int level, seed, tick;   // Where that happened.
} soak_result_t;

/**
 * @brief Play one level with random input and check every rule every step
 *
 * With an odd seed random hands play alone. With an even seed they take turns
 * with the bot, ten seconds each, so they get deep into the level.
 *
 * @param r result, added to
 * @param level level from 0
 * @param seed seed of the hands, also chooses the difficulty
 * @param steps most steps
 * @return none
 */
void soak_run(soak_result_t *r, int level, int seed, int steps);

#endif // SOAKRUN_H
```

```c
// src/soakrun.c
#include "soakrun.h"
#include "bot.h"
#include "campaign.h"
#include <stddef.h>
#include <string.h>

// Steps the bot plays before the random hands take over, and back.
#define TURN_STEPS 600

// Level, bot and hands of the run.
static sim_t sim;
static bot_t bot;
static hands_t hands;

/**
 * @brief Count the events of the last step
 *
 * @param r result
 * @return none
 */
static void count_events(soak_result_t *r) {
  for (int i = 0; i < EVENT_KINDS; ++i)
    r->events[i] += sim.events >> i & 1u;
}

/**
 * @brief Remember the first broken rule
 *
 * @param r result
 * @param level level from 0
 * @param seed seed
 * @return true when a rule was broken in this step
 */
static bool judge(soak_result_t *r, int level, int seed) {
  const char *rule = soak_broken(&sim);
  if (rule == NULL)
    return false;
  if (r->broken++ == 0)
    r->rule = rule, r->level = level, r->seed = seed, r->tick = sim.tick;
  return true;
}

/**
 * @brief Decide who plays the next step
 *
 * @param seed seed, even for taking turns
 * @return command
 */
static cmd_t choose(int seed) {
  bool bots_turn = seed % 2 == 0 && sim.tick / TURN_STEPS % 2 == 0;
  return bots_turn ? bot_think(&bot, &sim) : soak_command(&hands);
}

/**
 * @brief Play and check one step
 *
 * @param r result
 * @param level level from 0
 * @param seed seed
 * @return true while the run goes on
 */
static bool step(soak_result_t *r, int level, int seed) {
  cmd_t c = choose(seed);
  sim_tick(&sim, &c);
  ++r->steps, count_events(r);
  return !judge(r, level, seed) && sim.status == SIM_PLAYING;
}

void soak_run(soak_result_t *r, int level, int seed, int steps) {
  if (!sim_load(&sim, CAMPAIGN[level].file, seed % 3))
    return;
  memset(&bot, 0, sizeof(bot)), soak_hands(&hands, (unsigned)seed);
  while (steps > 0 && step(r, level, seed))
    --steps;
  r->done += sim.status == SIM_DONE, r->dead += sim.status == SIM_DEAD;
}
```

```c
// src/damage.h
#ifndef DAMAGE_H
#define DAMAGE_H

#include "savegame.h"

/**
 * @brief How the loader treated damaged files
 */
typedef struct {
  int refused;    // Files that were not loaded.
  int accepted;   // Files that were loaded.
  int impossible; // Loaded games that break a rule of the soak test.
} damage_t;

/**
 * @brief Damage a game many times and try to load it
 *
 * Every round changes one random bit. With repair the checksum is calculated
 * again, as somebody would do who edits a file by hand.
 *
 * @param f run
 * @param s simulation to save
 * @param rounds number of damaged files
 * @param repair true writes a matching checksum
 * @return counters
 */
damage_t damage_try(const flow_t *f, const sim_t *s, int rounds, bool repair);

#endif // DAMAGE_H
```

```c
// src/damage.c
#include "damage.h"
#include "codec.h"
#include "soak.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// Files of the test.
#define GOOD_FILE "build/good.sav"
#define BAD_FILE "build/bad.sav"
// Seed of the damage.
#define DAMAGE_SEED 2026u

// A good file, a damaged copy, and the game loaded from it.
static uint8_t good[SAVE_MAX], bad[SAVE_MAX];
static flow_t flow;
static sim_t loaded;

/**
 * @brief Save the game and read the file back as bytes
 *
 * @param f run
 * @param s simulation
 * @return number of bytes, 0 on failure
 */
static size_t take(const flow_t *f, const sim_t *s) {
  FILE *file = save_write(GOOD_FILE, f, s) ? fopen(GOOD_FILE, "rb") : NULL;
  if (file == NULL)
    return 0;
  size_t n = fread(good, 1, SAVE_MAX, file);
  return fclose(file) == 0 ? n : 0;
}

/**
 * @brief Write the damaged copy
 *
 * @param n number of bytes
 * @return true on success
 */
static bool put(size_t n) {
  FILE *file = fopen(BAD_FILE, "wb");
  if (file == NULL)
    return false;
  bool ok = fwrite(bad, 1, n, file) == n;
  return fclose(file) == 0 && ok;
}

/**
 * @brief Change one bit before the checksum
 *
 * @param r chance
 * @param n number of bytes in the file
 * @return none
 */
static void spoil(rng_t *r, size_t n) {
  memcpy(bad, good, n);
  int at = rng_range(r, 0, (int)n - 5), bit = rng_range(r, 0, 7);
  bad[at] ^= (uint8_t)(1u << bit);
}

/**
 * @brief Write a checksum that fits the damaged bytes
 *
 * @param n number of bytes in the file
 * @return none
 */
static void repair_crc(size_t n) {
  codec_t end = {bad, n, n - 4, true, true};
  uint32_t crc = codec_crc(bad, n - 4);
  codec_u32(&end, &crc);
}

/**
 * @brief Try to load the damaged file
 *
 * @param d counters
 * @param n number of bytes
 * @return none
 */
static void judge(damage_t *d, size_t n) {
  bool ok = put(n) && save_read(BAD_FILE, &flow, &loaded);
  d->refused += !ok, d->accepted += ok;
  d->impossible += ok && soak_broken(&loaded) != NULL;
}

damage_t damage_try(const flow_t *f, const sim_t *s, int rounds, bool repair) {
  damage_t d = {0};
  rng_t r = {DAMAGE_SEED};
  size_t n = take(f, s);
  for (int i = 0; n > 8 && i < rounds; ++i)
    spoil(&r, n), repair ? repair_crc(n) : (void)0, judge(&d, n);
  return d;
}
```

```c
// tools/final_qa.c
#include "damage.h"
#include "soakrun.h"
#include <stdio.h>

// Random games for each level, and the longest one in steps.
#define SEEDS 60
#define STEPS 12000
// Damaged files for each level.
#define ROUNDS 1000

/**
 * @brief Print the counters of one level
 *
 * @param name name of the level
 * @param r counters
 * @return none
 */
static void print_result(const char *name, const soak_result_t *r) {
  printf("%-14s %7ld steps %3d exits %3d deaths %6d shots %d broken\n", name,
         r->steps, r->done, r->dead, r->events[0], r->broken);
  if (r->rule != NULL)
    printf("  seed %d, step %d: %s\n", r->seed, r->tick, r->rule);
}

/**
 * @brief Play every game of one level and print a line
 *
 * @param level level from 0
 * @return number of broken games
 */
static int print_level(int level) {
  soak_result_t r = {0};
  for (int seed = 1; seed <= SEEDS; ++seed)
    soak_run(&r, level, seed, STEPS);
  print_result(CAMPAIGN[level].name, &r);
  return r.broken;
}

/**
 * @brief Damage the save of a level that has just begun
 *
 * @param level level from 0
 * @param repair true writes a matching checksum
 * @param all counters of all levels, added to
 * @return none
 */
static void add_level(int level, bool repair, damage_t *all) {
  static sim_t s;
  static flow_t f;
  flow_new(&f, 1), f.level = level, flow_enter(&f, &s);
  damage_t d = damage_try(&f, &s, ROUNDS, repair);
  all->refused += d.refused, all->accepted += d.accepted;
  all->impossible += d.impossible;
}

/**
 * @brief Damage the saves of every level and print a line
 *
 * @param repair true writes a matching checksum
 * @return files accepted
 */
static int print_damage(bool repair) {
  damage_t d = {0};
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    add_level(level, repair, &d);
  printf("Checksum %s: %d refused, %d accepted, %d of them impossible\n",
         repair ? "repaired" : "wrong", d.refused, d.accepted, d.impossible);
  return d.accepted;
}

/**
 * @brief Run the whole final test
 *
 * @param none
 * @return 0 when no rule was broken and no damaged file was accepted
 */
int main(void) {
  int bad = 0;
  SetTraceLogLevel(LOG_NONE);
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    bad += print_level(level);
  bad += print_damage(false), print_damage(true);
  return printf("%d problems\n", bad), bad == 0 ? 0 : 1;
}
```

```c
// tests/soak_test.c
#include "damage.h"
#include "mover.h"
#include "soakrun.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Random games for each level, and the longest one in steps.
#define SEEDS 6
#define STEPS 6000

// Level that the tests break on purpose.
static sim_t s;

/**
 * @brief A way to break a level
 */
typedef void (*break_fn)(void);

/**
 * @brief Give the player a number that is no number
 *
 * @param none
 * @return none
 */
static void nan_player(void) { s.player.yaw = NAN; }

/**
 * @brief Give a thing an infinite speed
 *
 * @param none
 * @return none
 */
static void inf_thing(void) { s.ents[0].vel.x = INFINITY; }

/**
 * @brief Put the player into a wall
 *
 * @param none
 * @return none
 */
static void wall_player(void) { s.player.pos = (Vector2){0.5f, 0.5f}; }

/**
 * @brief Put the player outside the map
 *
 * @param none
 * @return none
 */
static void lost_player(void) { s.player.pos = (Vector2){-5.0f, 500.0f}; }

/**
 * @brief First living enemy
 *
 * @param none
 * @return enemy
 */
static ent_t *enemy(void) {
  ent_t *e = s.ents;
  while (!kind_is_enemy(e->kind))
    ++e;
  return e;
}

/**
 * @brief Put an enemy into a wall
 *
 * @param none
 * @return none
 */
static void wall_enemy(void) { enemy()->pos = (Vector2){0.5f, 0.5f}; }

/**
 * @brief Lower the ceiling onto the player
 *
 * @param none
 * @return none
 */
static void squeeze(void) {
  for (int i = 0; i < DEF_MAX; ++i)
    s.level.live[i].ceil = 1.0f;
}

/**
 * @brief Give the player too much health
 *
 * @param none
 * @return none
 */
static void too_healthy(void) { s.player.health.hp = 101.0f; }

/**
 * @brief Take all health but let the player live
 *
 * @param none
 * @return none
 */
static void undead(void) { s.player.health.hp = 0.0f; }

/**
 * @brief Give the player less than no shells
 *
 * @param none
 * @return none
 */
static void minus_ammo(void) { s.player.ammo[AMMO_SHELLS] = -1; }

/**
 * @brief Give the player a weapon that was never found
 *
 * @param none
 * @return none
 */
static void stolen(void) { s.player.weapon = WEAPON_LAUNCHER; }

/**
 * @brief Remove an enemy without counting it
 *
 * @param none
 * @return none
 */
static void lose_enemy(void) { enemy()->kind = K_NONE; }

/**
 * @brief Count an item that is still there
 *
 * @param none
 * @return none
 */
static void extra_item(void) { ++s.tally.items; }

/**
 * @brief Find more secrets than exist
 *
 * @param none
 * @return none
 */
static void extra_secret(void) { s.tally.secrets = s.tally.secret_total + 1; }

/**
 * @brief Break one rule and expect its text
 *
 * @param change way to break it
 * @param text text of the rule
 * @return none
 */
static void expect(break_fn change, const char *text) {
  assert(sim_load(&s, CAMPAIGN[0].file, 1) && soak_broken(&s) == NULL);
  change();
  assert(soak_broken(&s) != NULL && strcmp(soak_broken(&s), text) == 0);
}

/**
 * @brief Every rule about places and numbers notices when it is broken
 *
 * @param none
 * @return none
 */
static void test_places(void) {
  expect(nan_player, "a number of the player is not finite");
  expect(inf_thing, "a number of a thing is not finite");
  expect(wall_player, "the player is in a wall");
  expect(lost_player, "the player is in a wall");
  expect(wall_enemy, "an enemy is in a wall");
  expect(squeeze, "the player is squeezed");
}

/**
 * @brief Every rule about the player's things and counters notices, too
 *
 * @param none
 * @return none
 */
static void test_counters(void) {
  expect(too_healthy, "health or armor is out of range");
  expect(undead, "dead and alive are mixed up");
  expect(minus_ammo, "ammunition is out of range");
  expect(stolen, "the weapon in hand is not owned");
  expect(lose_enemy, "the kills do not add up");
  expect(extra_item, "the items do not add up");
}

/**
 * @brief Count the steps in which two pairs of hands do the same
 *
 * @param one seed of the first hands
 * @param two seed of the second hands
 * @return 0 to 1000
 */
static int same_hands(unsigned one, unsigned two) {
  hands_t a, b;
  int same = 0;
  soak_hands(&a, one), soak_hands(&b, two);
  for (int i = 0; i < 1000; ++i)
    same += soak_command(&a).turn == soak_command(&b).turn;
  return same;
}

/**
 * @brief The same seed gives the same hands, another seed other ones
 *
 * @param none
 * @return none
 */
static void test_hands(void) {
  assert(same_hands(5, 5) == 1000);
  assert(same_hands(5, 6) < 100);
}

/**
 * @brief Play random games in every level
 *
 * @param none
 * @return counters of all games
 */
static soak_result_t soak(void) {
  soak_result_t r = {0};
  for (int i = 0; i < CAMPAIGN_COUNT * SEEDS; ++i)
    soak_run(&r, i % CAMPAIGN_COUNT, i / CAMPAIGN_COUNT + 1, STEPS);
  return r;
}

/**
 * @brief Random games break no rule in any level, and a lot happens in them
 *
 * @param none
 * @return none
 */
static void test_soak(void) {
  soak_result_t r = soak();
  printf("soak: %ld steps, %d exits, %d deaths, %d broken\n", r.steps, r.done,
         r.dead, r.broken);
  assert(r.broken == 0 && r.steps > 50000);
  assert(r.events[0] > 0 && r.events[3] > 0 && r.events[6] > 0);
}

/**
 * @brief The two games in which the soak test found the lift bug
 *
 * @param none
 * @return none
 */
static void test_found(void) {
  soak_result_t r = {0};
  soak_run(&r, 1, 54, 12000), soak_run(&r, 2, 36, 12000);
  assert(r.broken == 0 && r.steps > 8516);
}

/**
 * @brief Give the same command for some steps
 *
 * @param steps number of steps
 * @param c command
 * @return none
 */
static void hold(int steps, cmd_t c) {
  for (int i = 0; i < steps; ++i)
    sim_tick(&s, &c);
}

/**
 * @brief Lower the lift of the second level and step onto it
 *
 * @param walk steps toward the lift
 * @return none
 */
static void step_on(int walk) {
  assert(sim_load(&s, CAMPAIGN[1].file, 0));
  memset(s.ents, 0, sizeof(s.ents));
  s.player.pos = (Vector2){22.6f, 18.5f}, s.player.yaw = PI / 2.0f;
  hold(1, (cmd_t){.use = true}), hold(60, (cmd_t){0});
  hold(walk, (cmd_t){.forward = 1.0f});
}

/**
 * @brief Whether the player fits between floor and ceiling
 *
 * @param none
 * @return true when walking is possible
 */
static bool fits(void) {
  return level_fits(&s.level, s.player.pos, s.player.z, PLAYER_RADIUS,
                    PLAYER_HEIGHT);
}

/**
 * @brief Raise the lift like the game did before the fix
 *
 * Only doors looked for a body in their way.
 *
 * @param steps number of steps
 * @return none
 */
static void rise_old(int steps) {
  bool busy[DEF_MAX] = {false};
  for (int i = 0; i < steps; ++i) {
    mover_tick(&s.level, busy, SIM_DT);
    s.player.z = level_floor(&s.level, s.player.pos, PLAYER_RADIUS);
  }
}

/**
 * @brief The old lift traps the player, in the place where the new one does not
 *
 * @param none
 * @return none
 */
static void test_old_lift(void) {
  step_on(4), rise_old(600);
  assert(s.player.z == 1.5f && !fits());
}

/**
 * @brief A shoulder on a lift is no trap
 *
 * @param none
 * @return none
 */
static void test_shoulder(void) {
  step_on(4), hold(600, (cmd_t){0});
  assert(s.player.pos.x > 22.9f && s.player.pos.x < 23.0f && fits());
  hold(60, (cmd_t){.forward = -1.0f});
  assert(s.player.pos.x < 20.0f);
}

/**
 * @brief A player who stands on the lift with both feet still rides up
 *
 * @param none
 * @return none
 */
static void test_rider(void) {
  step_on(11), hold(600, (cmd_t){0});
  assert(s.player.pos.x > 23.3f && s.player.z == 1.5f && fits());
}

/**
 * @brief A file with one wrong bit is never loaded
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  static flow_t f;
  assert(flow_enter(&f, &s));
  damage_t d = damage_try(&f, &s, 500, false);
  printf("damage: %d refused, %d accepted\n", d.refused, d.accepted);
  assert(d.refused == 500 && d.accepted == 0);
}

/**
 * @brief With a repaired checksum some files are loaded
 *
 * @param none
 * @return none
 */
static void test_repaired(void) {
  static flow_t f;
  assert(flow_enter(&f, &s));
  damage_t d = damage_try(&f, &s, 100, true);
  assert(d.accepted > 0 && d.accepted + d.refused == 100);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_places(), test_counters(), test_hands();
  expect(extra_secret, "too many secrets were found");
  test_old_lift(), test_shoulder(), test_rider(), test_found();
  test_soak(), test_damage(), test_repaired();
  return 0;
}
```

## Build and run

```sh
make report
make test
```

`make report` plays 60 games in each level, which takes about 15 seconds here:

```text
The Gatehouse   144678 steps  25 exits  35 deaths   2075 shots 0 broken
The Cisterns    271128 steps  18 exits  39 deaths   2974 shots 0 broken
The Foundry     244595 steps  10 exits  49 deaths   3438 shots 0 broken
The Archive     387912 steps   7 exits  42 deaths   4285 shots 0 broken
The Pit         216222 steps   2 exits  50 deaths   4142 shots 0 broken
The Warden      267859 steps  16 exits  43 deaths   4993 shots 0 broken
Checksum wrong: 6000 refused, 0 accepted, 0 of them impossible
Checksum repaired: 553 refused, 5447 accepted, 76 of them impossible
0 problems
```

`make test` runs a short version:

```text
soak: 108782 steps, 3 exits, 24 deaths, 0 broken
damage: 500 refused, 0 accepted
```

Now with sanitizers. `-fsanitize` tells clang to build checks into the program. It stops at the first wrong memory access or impossible calculation:

```sh
clang -std=c11 -g -O1 -fsanitize=address,undefined \
  -fno-sanitize-recover=all -Isrc $(pkg-config --cflags raylib) \
  tools/final_qa.c $(ls src/*.c | grep -v -e /main.c -e /game.c) \
  $(pkg-config --libs raylib) -o build/final_qa_checked
./build/final_qa_checked
```

It printed the same lines, found nothing, and needed twice as long, 30 seconds.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### `soak_hands`, `any`, `press` and `soak_command`

`press` chooses new keys and a time between 1 and 60 steps. The weapon is a number from -1 to 5, although only 1 to 4 exist. That is on purpose: wrong input belongs to the test. `soak_command` counts the time down and presses `E` in one of ten steps.

### `finite_player` and `finite_things`

`isfinite` is false for infinity and for "not a number". `finite_things` adds several numbers and asks once. If one of them is infinite, the sum cannot be finite.

### `in_open`, `player_open`, `enemies_open` and `player_room`

`level_mark` marks the sectors under the four corners. Sector 0 means wall. `player_room` asks `level_fits` with a body that is 0.001 lower, so that a tiny rounding is no alarm.

### `health_range`, `death_right`, `ammo_range` and `weapon_owned`

`death_right` compares two answers with `==`. "Dead" and "no health" must both be true or both be false. A player with 0 health who walks on breaks it, and so does a dead one with 5.

### `left`, `kills_right`, `items_right` and `secrets_right`

`left` counts what is still there. It gets a function as its question, so it can count enemies or items. If a level has 9 enemies and 4 are killed, 5 must be alive.

### `soak_broken`

It asks all twelve rules in order and returns the text of the first broken one, or `NULL`. The rules about numbers come first. A place that is not a number would confuse all later rules.

### `count_events`, `judge`, `choose`, `step` and `soak_run`

`count_events` looks at the 11 event bits. `sim.events >> 6 & 1` is 1 when a door moved. Counting matters: a soak test in which nobody ever fired would prove little. `choose` decides who plays. At step 1300, 1300 / 600 is 2, an even number, so the bot plays. `soak_run` also uses the seed for the difficulty: seed 54 % 3 is 0, easy.

### `take`, `put`, `spoil`, `repair_crc`, `judge` and `damage_try`

`spoil` changes one bit of a good save. The last four bytes are the checksum and stay as they are. `repair_crc` calculates a new checksum, as a person would who wants to cheat. `damage_try` counts how the loader reacts.

### `print_result`, `print_level`, `add_level`, `print_damage` and `main`

They play 60 games of at most 12000 steps for each level, damage 1000 saves for each level in both ways, and print the results. Only broken rules and accepted damage are problems.

## Under the hood

- **What the last lines mean.** A damaged file never gets past the checksum: 6000 of 6000 were refused. With a repaired checksum 5447 of 6000 were loaded. That is right for most of them, because 57 points of health are as possible as 56. But 76 of them were games that break a rule, such as a player inside a wall. The checksum protects against accidents and not against a person with a plan. For a game on your own computer that is a fair decision. For a game with other people it would not be.
- **Undefined behavior.** When an `int` grows over its largest value, C promises nothing. The program may work for years and fail with the next compiler. A sanitizer says so at once.
- **No proof.** One and a half million steps without a broken rule do not prove that there is no bug. They say that bugs are rare and hard to reach.
- **Where the cat gets.** Bugs deep inside a level stay hidden if nobody gets there. That is why the bot takes turns with the random hands.

## Testing

`tests/soak_test.c` has three parts:

- **Can the rules see?** Thirteen small breaks, for example 101 points of health, a stolen launcher and a lost enemy. Each must be reported with the right text.
- **The lift.** The old lift, as a small copy, ends at 1.5 with a player who does not fit. The new one leaves the player free to walk away. A player with both feet on the lift still rides to the top. The two games with seeds 54 and 36 are played again, too.
- **A short soak.** 108782 steps and 600 damaged files.

I also put the old `sim.c` back. The test failed, and the long report showed the two squeezed players that you saw above.

## Common mistakes

- **Random numbers without a seed.** You find a bug and never see it again.
- **Checking only at the end.** The cause is thousands of steps earlier. Check every step.
- **Rules that are not always true.** "The player is on the floor" is wrong while falling.
- **Switching a rule off because it is annoying.** First find out who is right.
- **Repairing only the newest copy.** Carry a repair to every place where the bug lives.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` ends with "0 problems".
- You can explain with the numbers 3.0, 1.5 and 1.7 why the player was stuck.
- You can name five invariants of the game.
- You know what the sanitizer checks and what it does not.

## Exercises

1. Who plays at step 700 of a game with seed 8? And with seed 7?
2. Write a rule that the score never goes down. What must you remember for it?
3. A second hall has a ceiling of 3.4, and its lift rises to 1.5. Does the lift turn round when a shoulder is in the hall?
4. Let the random hands play alone with all seeds. How do the exits change?

## Answers

1. 700 / 600 is 1, an odd number, so with seed 8 the random hands play. With seed 7 they always play.
2. The rule needs the score of the step before, so it cannot be a question about one moment only. Keep the old score in `soakrun.c` and compare there.
3. No. 3.4 - 1.5 = 1.9, and that is more than 1.75.
4. Change `choose` so that it always calls `soak_command`, and run the report. Compare your numbers with the ones above. Then change it back.

## What you learned

- Random input finds what nobody thought of.
- Invariants tell a program what "wrong" means at any moment.
- A seed turns a strange accident into something you can study.
- Sanitizers watch what a normal run hides.
- A repair belongs into every copy of the code.

## Next

[Lesson 0xDD - Release Notes](chapter-0xDD-release-notes.md): tell the players what is new, from one small file that never forgets a change.
