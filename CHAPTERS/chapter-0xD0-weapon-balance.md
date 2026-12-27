# Lesson 0xD0 - Weapon Balance

> **Before you start:** [Lesson 0xCF - Shell Milestone](chapter-0xCF-shell-milestone.md)
>
> **Goal:** find out what each weapon really does. A program takes the weapons to a firing range, lets the bot aim, and prints damage per second and the time to kill for four distances. You will see that three numbers in the weapon table do not mean what they seem to mean.
>
> **Files:** [`lessons/0xD0-weapon-balance/`](../lessons/0xD0-weapon-balance/)

By the end you will be able to explain why a measured rate differs from a rate on paper, how spread turns into lost damage, and how to change one number and read what it did.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- `0x0E` (random numbers) and `0xC5` (the bot) fresh in your mind
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| balance | numbers chosen so that every choice in a game is worth something |
| damage per second, DPS | health a weapon takes away in one second of firing |
| time to kill | seconds from the first shot until an enemy falls |
| cooldown | seconds a weapon waits between two shots |
| pellet | one of several small bullets in a single shot |
| spread | the largest angle by which a pellet leaves the line of aim |
| radian | a unit for angles; a small angle in radians times the distance gives the sideways way |
| on paper | worked out from the table, without trying it |
| seed | the number a random generator starts from |
| average | the sum of all results divided by their number |

## Paper and range

The table in `defs.c` says that the chaingun does 11 damage every 0.10 seconds. On paper that is `11 / 0.10 = 110` damage per second. But a table is a plan, not a result. To know the result you have to fire.

So we build a **firing range**: the large flat arena of level six, with every enemy and item taken out. One target stands at a fixed distance. The bot from `0xC5` turns, aims and pulls the trigger, and the real `sim_tick` does everything else. The module contains no damage number of its own. If somebody edits `defs.c`, the report follows.

This is the first table that `make report` prints:

```
Damage per second against a grunt
weapon     table     2 units     5 units     9 units    14 units
pistol      34.3   34.8 100%   34.8 100%   34.8 100%   34.8 100%
shotgun     70.0   69.3 100%   52.2  75%   29.7  43%   25.2  36%
chaingun   110.0   94.6 100%   94.6 100%   91.3  97%   53.9  57%
launcher   112.5   97.7  84%  100.4  86%   99.3  85%  105.7  90%
```

The column "table" is the paper value. The other columns are measured: damage per second, and the part of each shot that arrived. Three surprises wait in here.

## Three surprises

**1. The chaingun is slower than its number.** It reaches 94.6, not 110. The simulation runs in steps of 1/60 second. After six steps, 0.1 seconds should be over. But 0.1 and 1/60 cannot be stored exactly, a tiny rest remains, and the shot waits for step seven. Seven steps are 0.1167 seconds, and `11 / 0.1167 = 94.3`. A measurement of ten seconds holds 86 shots, since the first one comes at second zero: `86 * 11 / 10 = 94.6`.

**2. The shotgun is a short-range weapon.** Each pellet leaves with a random angle of at most 0.09 radians. At 9 units that is up to `9 * 0.09 = 0.81` units to the side. A grunt is 0.35 units wide to each side, so `0.35 / 0.81 = 43` percent of the pellets should hit. Measured: 43 percent. At 14 units the same sum gives 28 percent, and the table shows 36. That is luck: ten seconds of shotgun are 11 shots, or 77 pellets, too few for an exact share.

**3. A rocket never does its 90 damage.** The explosion counts the distance from its center to the center of the enemy, and loses strength over 2.5 units. A rocket explodes at the skin, not at the center. The wider the enemy, the farther away its center:

```
Damage of one rocket that hits, 90 in the table
grunt       77.2
hound       75.7
imp         77.2
gunner      77.2
brute       77.6
warlock     77.4
boss        61.1
```

The boss is the widest target of all. The best weapon does its worst work against the enemy it was made for.

## Time to kill

Damage per second is not the whole story, because enemies fall in whole shots. A grunt has 30 health. The pistol does 12, so `30 / 12 = 2.5`, and you need three shots. The third one wastes 6 damage. Between three shots lie two pauses: `2 * 0.35 = 0.70` seconds, plus the step in which the last shot lands. The report says 0.72.

The second table has one row for each pair of weapon and enemy. Under each distance stand shots and seconds, averaged over 25 kills. These are the rows for the boss:

```
weapon   enemy       2 units     5 units     9 units    14 units
pistol   boss     75.0 25.92  75.0 25.92  75.0 25.92  75.0 25.92
shotgun  boss     15.0 12.85  15.0 12.85  15.0 12.85  22.7 19.89
chaingun boss     82.0  9.47  82.0  9.47  82.0  9.47  82.0  9.47
launcher boss     16.0 12.33  15.0 11.73  16.0 12.83  15.0 11.57
```

The chaingun needs 9.5 seconds. The rocket launcher, with the rarest ammunition in the game, needs about 12. That is **bad balance**: the player saves rockets for the boss and is punished for it.

A row such as 0.02 seconds means that a single shot was enough: one step, 1/60 second. And at 14 units the launcher shows 2 shots for a grunt that dies from one. The second rocket was already on its way when the first arrived.

## Change one number

Open `src/defs.c` and change the damage of the launcher from 90 to 120:

```
-    {"launcher", AMMO_ROCKETS, 1, 90.0f, 0.0f, 0.80f, 14.0f},
+    {"launcher", AMMO_ROCKETS, 1, 120.0f, 0.0f, 0.80f, 14.0f},
```

Run `make report` again and compare the rows of the launcher:

| Measured | with 90 | with 120 |
| --- | --- | --- |
| damage of one rocket to a grunt | 77.2 | 103.0 |
| damage of one rocket to the boss | 61.1 | 81.5 |
| rockets for the boss, 5 units | 15 | 12 |
| seconds for the boss, 5 units | 11.73 | 9.28 |
| rockets for a brute, 5 units | 3 | 2 |
| chaingun, boss | 9.47 s | 9.47 s |

Now the launcher is as fast as the chaingun. The row of the chaingun did not move, which tells you that you changed what you meant to change and nothing else.

Then put 90 back. The numbers of the finished game stay as they are in this part of the book. A change in one place has effects in others: with 120, the bot also wins far more often on hard, as you will be able to measure in `0xD5`. First we measure everything, then we decide.

## The code

```
src/
  gunrange.h, gunrange.c   <- new: the firing range
  ...                      <- the finished game, unchanged
tools/
  weapon_report.c          <- new: prints the tables
tests/
  gunrange_test.c          <- new: checks the measurements
```

Every other file is copied from the finished game without a change:

| File | What it does | Lesson |
| --- | --- | --- |
| `src/defs.c`, `src/defs.h` | tables of weapons, enemies, items and ammunition | `0xC0` |
| `src/level.c`, `src/level.h` | map with moving sectors, rays and collision | `0xC0` |
| `src/campaign.c`, `src/campaign.h` | names, files and par times of the levels | `0xC0` |
| `src/json.c`, `src/json.h` | reads JSON | `0x62` |
| `src/textfile.c`, `src/textfile.h` | reads and writes text files | `0x62` |
| `src/tiledmap.c`, `src/tiledmap.h` | reads a Tiled map | `0x62` |
| `src/sectors.c`, `src/sectors.h` | floors, ceilings and walls of cells | `0x62` |
| `src/sim.c`, `src/sim.h` | the rules, one step at a time | `0xC1` |
| `src/player.c`, `src/player.h` | walking, looking, being hurt | `0xC1` |
| `src/mover.c`, `src/mover.h` | doors and lifts | `0xC1` |
| `src/lines.c`, `src/lines.h` | what happens at a line | `0xC1` |
| `src/world.c`, `src/world.h` | draws the level | `0xC1` |
| `src/health.c`, `src/health.h` | health and armor | `0x8A` |
| `src/path.c`, `src/path.h` | steps to a goal on a grid | `0x36` |
| `src/rng.c`, `src/rng.h` | random numbers from a seed | `0x0E` |
| `src/ticker.c`, `src/ticker.h` | fixed steps from real time | `0x0B` |
| `src/item.c`, `src/item.h` | picking things up | `0xC2` |
| `src/sprites.c`, `src/sprites.h` | draws enemies and items | `0xC2` |
| `src/arms.c`, `src/arms.h` | trigger and weapon choice | `0xC3` |
| `src/shot.c`, `src/shot.h` | bullets, rockets and fireballs | `0xC3` |
| `src/hud.c`, `src/hud.h` | numbers and messages on the screen | `0xC3` |
| `src/view.c`, `src/view.h` | the weapon in the hand | `0xC3` |
| `src/enemy.c`, `src/enemy.h` | enemies that see, chase and attack | `0xC4` |
| `src/audio.c`, `src/audio.h` | sound effects | `0xC5` |
| `src/bot.c`, `src/bot.h` | a player made of code | `0xC5` |
| `src/flow.c`, `src/flow.h` | from level to level | `0xC7` |
| `src/intro.c`, `src/intro.h` | story text before a level | `0xC8` |
| `src/menu.c`, `src/menu.h` | a list to choose from | `0xC8` |
| `src/settings.c`, `src/settings.h` | options and their file | `0xCA` |
| `src/binds.c`, `src/binds.h` | keys and mouse | `0xCB` |
| `src/codec.c`, `src/codec.h` | bytes for the save file | `0xCC` |
| `src/savegame.c`, `src/savegame.h` | save slots | `0xCC` |
| `src/ending.c`, `src/ending.h` | the last screen | `0xCD` |
| `src/shell.c`, `src/shell.h` | which screen is on | `0xCE` |
| `src/game.c`, `src/game.h` | the window, all screens and the keys | `0xCF` |
| `src/main.c` | starts `game_run` | `0xCF` |

```c
// src/gunrange.h
#ifndef GUNRANGE_H
#define GUNRANGE_H

#include "sim.h"

// Number of distances in the tables.
#define RANGE_COUNT 4
// Runs averaged for one time to kill.
#define RANGE_RUNS 25

/**
 * @brief Distances of the tables, in units
 */
extern const float RANGE_AT[RANGE_COUNT];

/**
 * @brief What a weapon does when the trigger stays down
 */
typedef struct {
  float paper;    // Damage per second if every pellet hits, from the table.
  float real;     // Damage per second that arrived.
  float per_shot; // Damage of one shot that arrived.
  float share;    // Part of the table damage that arrived, 0 to 1.
} range_rate_t;

/**
 * @brief What it takes to kill one enemy
 */
typedef struct {
  float shots;   // Shots fired, averaged over the runs.
  float seconds; // Seconds from the first shot to the kill, averaged.
  int kills;     // Runs that ended with a kill, RANGE_RUNS when all did.
} range_kill_t;

/**
 * @brief Load the firing range: the arena of level six without its things
 *
 * @param none
 * @return false when the map cannot be loaded
 */
bool range_open(void);

/**
 * @brief Fire at a target that never falls for ten seconds
 *
 * @param weapon weapon_id_t
 * @param kind enemy that serves as the target, its size matters
 * @param distance units between player and target
 * @return measured rates
 */
range_rate_t range_rate(int weapon, kind_t kind, float distance);

/**
 * @brief Kill an enemy that is held in place, RANGE_RUNS times
 *
 * @param weapon weapon_id_t
 * @param kind enemy
 * @param distance units between player and enemy
 * @return averages
 */
range_kill_t range_kill(int weapon, kind_t kind, float distance);

#endif // GUNRANGE_H
```

```c
// src/gunrange.c
#include "gunrange.h"
#include "bot.h"
#include <string.h>

// Map with the largest open floor.
#define RANGE_MAP "assets/maps/level6.json"
// Steps to turn toward the target, and to let the last shot land.
#define AIM_STEPS 120
// Steps of one rate measurement: ten seconds.
#define RATE_STEPS 600
// Longest time for one kill: two minutes.
#define KILL_STEPS 7200
// Health of a target that never falls.
#define ENDLESS 100000.0f
// Rounds of each kind, more than any measurement uses.
#define PLENTY 10000
// Keeps a held enemy from attacking.
#define NEVER 1000.0f
// First seed of every measurement, the same as in the game.
#define SEED 1993u

const float RANGE_AT[RANGE_COUNT] = {2.0f, 5.0f, 9.0f, 14.0f};

// Where the player stands; the floor to the right is flat and free.
static const Vector2 STAND = {5.5f, 7.5f};
// The empty range, the copy in use, and the player.
static sim_t range, sim;
static bot_t bot;
// Generator that goes on from run to run, so that no two runs are alike.
static rng_t chance;

bool range_open(void) {
  bool loaded = sim_load(&range, RANGE_MAP, 1);
  memset(range.ents, 0, sizeof(range.ents));
  for (int w = 0; w < WEAPON_COUNT; ++w)
    range.player.owned[w] = true, range.player.ammo[WEAPONS[w].ammo] = PLENTY;
  range.player.pos = STAND;
  return loaded;
}

/**
 * @brief Put the target back and keep it calm
 *
 * @param at place of the target
 * @return none
 */
static void hold(Vector2 at) {
  ent_t *e = &sim.ents[0];
  e->pos = at, e->awake = false, e->wind = 0.0f, e->timer = NEVER;
}

/**
 * @brief Let the bot aim for one step, with a fixed weapon and still feet
 *
 * @param weapon weapon_id_t
 * @param fire false keeps the finger off the trigger
 * @return true when a shot was fired
 */
static bool step(int weapon, bool fire) {
  Vector2 at = sim.ents[0].pos;
  cmd_t c = bot_think(&bot, &sim);
  c.weapon = weapon + 1, c.fire = c.fire && fire;
  c.forward = 0.0f, c.strafe = 0.0f;
  sim_tick(&sim, &c), hold(at);
  return (sim.events & EV_SHOT) != 0;
}

/**
 * @brief Start a measurement: one target, a seed, and time to aim
 *
 * @param weapon weapon_id_t
 * @param target enemy with its health and its distance in pos.x
 * @return none
 */
static void prepare(int weapon, ent_t target) {
  sim = range, sim.rng = chance, memset(&bot, 0, sizeof(bot));
  target.pos = (Vector2){STAND.x + target.pos.x, STAND.y};
  sim.ents[0] = target, hold(target.pos);
  for (int i = 0; i < AIM_STEPS; ++i)
    step(weapon, false);
}

/**
 * @brief Turn counted shots and lost health into rates
 *
 * @param w weapon
 * @param shots shots fired
 * @param lost health the target lost
 * @return rates
 */
static range_rate_t rates(const weapon_def_t *w, int shots, float lost) {
  float full = w->damage * (float)w->pellets, n = shots > 0 ? (float)shots : 1;
  return (range_rate_t){full / w->cooldown, lost / (RATE_STEPS * SIM_DT),
                        lost / n, lost / n / full};
}

/**
 * @brief Hold the trigger for ten seconds, then wait for the last shot to land
 *
 * @param weapon weapon_id_t
 * @return shots fired
 */
static int burst(int weapon) {
  int shots = 0;
  for (int i = 0; i < RATE_STEPS; ++i)
    shots += step(weapon, true);
  for (int i = 0; i < AIM_STEPS; ++i)
    step(weapon, false);
  return shots;
}

range_rate_t range_rate(int weapon, kind_t kind, float distance) {
  ent_t e = {.kind = kind, .pos = {distance, 0}, .hp = ENDLESS};
  rng_seed(&chance, SEED), prepare(weapon, e);
  int shots = burst(weapon);
  return rates(&WEAPONS[weapon], shots, ENDLESS - sim.ents[0].hp);
}

/**
 * @brief Fire until the target falls and add the run to the sums
 *
 * The clock starts with the first shot. The next run goes on with the random
 * numbers where this one stopped.
 *
 * @param weapon weapon_id_t
 * @param sum sums over the runs
 * @return none
 */
static void shoot_down(int weapon, range_kill_t *sum) {
  int shots = 0, steps = 0;
  for (; steps < KILL_STEPS && !sim.ents[0].dead; steps += shots > 0)
    shots += step(weapon, true);
  sum->shots += (float)shots / RANGE_RUNS;
  sum->seconds += (float)steps * SIM_DT / RANGE_RUNS;
  sum->kills += sim.ents[0].dead, chance = sim.rng;
}

range_kill_t range_kill(int weapon, kind_t kind, float distance) {
  range_kill_t sum = {0};
  ent_t e = {.kind = kind, .pos = {distance, 0}, .hp = KINDS[kind].hp};
  rng_seed(&chance, SEED);
  for (int run = 0; run < RANGE_RUNS; ++run)
    prepare(weapon, e), shoot_down(weapon, &sum);
  return sum;
}
```

```c
// tools/weapon_report.c
#include "gunrange.h"
#include <stdio.h>

// Kinds of enemies.
#define ENEMIES (K_BOSS - K_GRUNT + 1)

// Enemies in table order.
static const char *const NAMES[ENEMIES] = {"grunt", "hound",   "imp", "gunner",
                                           "brute", "warlock", "boss"};

/**
 * @brief Print the measured damage of one weapon at every distance
 *
 * @param w weapon_id_t
 * @return none
 */
static void print_rate(int w) {
  printf("%-9s%7.1f", WEAPONS[w].name, range_rate(w, K_GRUNT, 2.0f).paper);
  for (int d = 0; d < RANGE_COUNT; ++d) {
    range_rate_t r = range_rate(w, K_GRUNT, RANGE_AT[d]);
    printf("%7.1f %3.0f%%", r.real, r.share * 100.0f);
  }
  printf("\n");
}

/**
 * @brief Print shots and seconds for one weapon against one enemy
 *
 * @param w weapon_id_t
 * @param e enemy number from 0
 * @return none
 */
static void print_kill(int w, int e) {
  printf("%-9s%-7s", WEAPONS[w].name, NAMES[e]);
  for (int d = 0; d < RANGE_COUNT; ++d) {
    range_kill_t r = range_kill(w, (kind_t)(K_GRUNT + e), RANGE_AT[d]);
    printf("%6.1f %5.2f", r.shots, r.seconds);
  }
  printf("\n");
}

/**
 * @brief Print what one rocket takes from each enemy
 *
 * @param none
 * @return none
 */
static void print_rockets(void) {
  printf("\nDamage of one rocket that hits, %.0f in the table\n",
         WEAPONS[WEAPON_LAUNCHER].damage);
  for (int e = 0; e < ENEMIES; ++e)
    printf("%-9s%7.1f\n", NAMES[e],
           range_rate(WEAPON_LAUNCHER, (kind_t)(K_GRUNT + e), 5.0f).per_shot);
}

/**
 * @brief Print a heading with one column per distance
 *
 * @param title text above the table
 * @param left text of the columns on the left
 * @return none
 */
static void heading(const char *title, const char *left) {
  printf("%s\n%s", title, left);
  for (int d = 0; d < RANGE_COUNT; ++d)
    printf("%6.0f units", RANGE_AT[d]);
  printf("\n");
}

/**
 * @brief Print the table of damage per second
 *
 * @param none
 * @return none
 */
static void print_rates(void) {
  heading("Damage per second against a grunt", "weapon     table");
  for (int w = 0; w < WEAPON_COUNT; ++w)
    print_rate(w);
}

/**
 * @brief Print the table of shots and seconds
 *
 * @param none
 * @return none
 */
static void print_kills(void) {
  heading("\nShots and seconds to kill", "weapon   enemy  ");
  for (int i = 0; i < WEAPON_COUNT * ENEMIES; ++i)
    print_kill(i / ENEMIES, i % ENEMIES);
}

int main(void) {
  if (!range_open())
    return 1;
  print_rates(), print_kills(), print_rockets();
  return 0;
}
```

```c
// tests/gunrange_test.c
#include "gunrange.h"
#include <assert.h>
#include <math.h>
#include <string.h>

/**
 * @brief Whether two numbers are close enough
 *
 * @param a first number
 * @param b second number
 * @param off largest difference
 * @return true when they differ by at most off
 */
static bool near(float a, float b, float off) { return fabsf(a - b) <= off; }

/**
 * @brief The pistol hits a grunt at every distance of the tables
 *
 * @param none
 * @return none
 */
static void test_pistol(void) {
  for (int d = 0; d < RANGE_COUNT; ++d) {
    range_rate_t r = range_rate(WEAPON_PISTOL, K_GRUNT, RANGE_AT[d]);
    assert(near(r.share, 1.0f, 0.001f) && near(r.per_shot, 12.0f, 0.01f));
    assert(near(r.paper, 12.0f / 0.35f, 0.01f) && near(r.real, r.paper, 1.0f));
  }
}

/**
 * @brief The shotgun loses damage with every step away
 *
 * @param none
 * @return none
 */
static void test_spread(void) {
  float last = 1.01f;
  for (int d = 0; d < RANGE_COUNT; ++d) {
    float share = range_rate(WEAPON_SHOTGUN, K_GRUNT, RANGE_AT[d]).share;
    assert(share < last), last = share;
  }
  assert(last < 0.5f);
}

/**
 * @brief The chaingun fires every seventh step instead of every sixth
 *
 * @param none
 * @return none
 */
static void test_rounding(void) {
  range_rate_t r = range_rate(WEAPON_CHAINGUN, K_GRUNT, 2.0f);
  assert(near(r.share, 1.0f, 0.001f));
  assert(near(r.real, 11.0f * 60.0f / 7.0f, 1.0f));
  assert(r.real < 0.9f * r.paper);
}

/**
 * @brief A wide target loses less to a rocket and more to a shotgun
 *
 * @param none
 * @return none
 */
static void test_rocket(void) {
  float grunt = range_rate(WEAPON_LAUNCHER, K_GRUNT, 5.0f).per_shot;
  float boss = range_rate(WEAPON_LAUNCHER, K_BOSS, 5.0f).per_shot;
  assert(grunt > 70.0f && grunt < 85.0f);
  assert(boss > 55.0f && boss < 67.0f);
  assert(range_rate(WEAPON_SHOTGUN, K_BOSS, 9.0f).share > 0.95f);
}

/**
 * @brief Shots to kill follow from health and damage
 *
 * @param none
 * @return none
 */
static void test_kill(void) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k) {
    range_kill_t r = range_kill(WEAPON_PISTOL, (kind_t)k, 5.0f);
    float shots = ceilf(KINDS[k].hp / WEAPONS[WEAPON_PISTOL].damage);
    assert(r.kills == RANGE_RUNS && near(r.shots, shots, 0.01f));
    assert(near(r.seconds, (shots - 1.0f) * 0.35f, 0.05f));
  }
}

/**
 * @brief The same question gets the same answer
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  range_kill_t a = range_kill(WEAPON_SHOTGUN, K_IMP, 9.0f);
  range_kill(WEAPON_CHAINGUN, K_HOUND, 14.0f);
  range_kill_t b = range_kill(WEAPON_SHOTGUN, K_IMP, 9.0f);
  assert(a.shots == b.shots && a.seconds == b.seconds && a.kills == b.kills);
}

int main(void) {
  assert(range_open());
  test_pistol(), test_spread(), test_rounding();
  test_rocket(), test_kill(), test_repeat();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD0-weapon-balance
make report
make test
make run
```

`make report` builds every program in `tools/` and starts it. No window opens. It takes a few seconds and prints the tables of this chapter. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `gunrange.h`

`RANGE_COUNT` and `RANGE_AT` name the four distances: 2, 5, 9 and 14 units. `range_rate_t` holds the results of ten seconds of firing, `range_kill_t` the averages of 25 kills. The module offers three functions: open the range, measure a rate, measure a kill.

### `range_open`

Loads level six and then clears `ents`, the list of enemies and items. The walls stay. The player gets all four weapons and 10,000 rounds of each kind, so that no measurement runs dry, and stands at (5.5, 7.5). To the right of that point the floor is flat and free for more than 20 units.

### `hold`

An enemy that wakes up walks and shoots back. The target must not. After each step `hold` puts it back in its place, lets it fall asleep again, and sets its attack timer to 1,000 seconds.

### `step`

Asks the bot for a command and then overrules a part of it. The weapon is the one we test, and the feet stand still. The bot keeps the aim and the decision when to fire. `c.fire && fire` means: fire only if the bot wants to and the caller allows it. The result says whether a shot left the barrel, which the event `EV_SHOT` tells us.

### `prepare`

Copies the empty range over the used one. This is much cheaper than reading the map file again. Then it places the target. `target.pos.x` comes in as a distance, so 9 becomes `5.5 + 9 = 14.5` on the map. 120 steps, two seconds, are enough for the bot to turn toward it with the finger off the trigger.

### `rates`

Pure arithmetic. For the chaingun, `full` is `11 * 1 = 11`. Suppose 86 shots took 946 health from the target. Paper: `11 / 0.10 = 110`. Real: `946 / 10 = 94.6`. Per shot: `946 / 86 = 11`. Share: `11 / 11 = 1`, so every bullet hit and the loss is only in the time. If nothing was fired, `n` is 1, and we never divide by zero.

### `burst` and `range_rate`

`burst` holds the trigger for 600 steps, ten seconds, then waits two more seconds. Without the wait, a rocket that is still in the air would count as fired but not as landed. The target has 100,000 health and never falls. `range_rate` ties it together.

### `shoot_down` and `range_kill`

`steps += shots > 0` starts the clock with the first shot: before it, `shots > 0` is 0 and nothing is added. Each run adds 1/25 of its result, so the sums are averages at the end. The limit of 7,200 steps ends the loop even if a weapon could not kill at all.

### `weapon_report.c`

`print_rate` and `print_kill` print one row each, `print_rockets` the last table, and `heading` a title with one column per distance. `print_rates` and `print_kills` run over all weapons. In `print_kills` one loop serves two counters: with 7 enemies, row 9 is weapon `9 / 7 = 1` and enemy `9 % 7 = 2`, the shotgun against the imp.

## Under the hood

- **One generator for all runs.** The runs must differ, or 25 of them are worth no more than one. A tempting way is to use the seeds 1, 2, 3 and so on. With our generator that fails: the first number it gives for seed 1 is 0.236, for seed 2 it is 0.237, for seed 5 it is 0.238. The first shot would always go the same way. So `chance` keeps the state: each run goes on where the last one stopped.
- **Still repeatable.** `range_kill` starts `chance` from the same seed each time. The same question gets the same answer, no matter what was measured before.
- **What the range leaves out.** The target does not move and does not shoot, and the bot has a steady hand. A person will be slower with every weapon. The table compares weapons; it does not predict your score.
- **Why copy half a megabyte?** `sim = range` copies the whole simulation. A computer moves gigabytes per second, so the copy takes a small part of a millisecond. It also guarantees that nothing of the last run is left.

## Testing

`make test` runs `tests/gunrange_test.c`:

- `test_pistol`: all shots hit at every distance, with 12 damage and the rate from the table
- `test_spread`: the shotgun loses with every distance and brings less than half at 14 units
- `test_rounding`: the chaingun fires every seventh step and stays below 90 percent of its paper value
- `test_rocket`: a rocket does 70 to 85 to a grunt and 55 to 67 to the boss; the wide boss catches nearly all pellets at 9 units
- `test_kill`: for every enemy, shots and seconds follow from health, damage and cooldown
- `test_repeat`: a second measurement gives the same answer, even with another one in between

The helper `near` compares two numbers with a tolerance. To see the test at work, set the spread of the shotgun to 0 and run it: `test_spread` stops with an error, because the share no longer falls.

## Common mistakes

- **Trusting the table.** The paper value is a plan. Rounding, spread and explosions change it.
- **Measuring a moving target.** Then you measure weapon, aim and enemy at once and cannot tell them apart.
- **Counting shots that have not landed.** The first version of this module did that, and a rocket seemed to do 71 instead of 77.
- **Seeds in a row.** Numbers next to each other can give nearly equal first results. Check it once with `printf`.
- **Changing two numbers at once.** You cannot know which one did it.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints the tables shown here.
- You can explain 94.6 to somebody who knows only the number 110.
- You can work out the share of the shotgun at 5 units on paper: `0.35 / (5 * 0.09)`, about 78 percent. The range says 75.
- After your experiment, the damage of the launcher is 90 again.

## Exercises

1. Set the cooldown of the chaingun to 0.095 and run the report. What happens to its damage per second, and why?
2. Add a fifth distance of 20 units.
3. Work out how many shotgun shots a brute needs at 2 units, then check the table.
4. Which weapon would you take against a gunner at 14 units, and which row tells you?

## Answers

1. It rises from 94.6 to 110.0 at 2 units. 0.095 seconds are over after six steps, because `6 / 60 = 0.1` is safely larger. The boss falls in 8.12 seconds instead of 9.47. The paper value becomes 115.8, so table and range still differ, but the weapon now does what 0.10 seemed to promise. A test fails, because it states the old behavior.
2. Set `RANGE_COUNT` to 5 and add `20.0f` to `RANGE_AT`. The report grows by a column without any other change. At 20 units the shotgun keeps 26 percent and the chaingun 42 percent of the table damage. The pistol still hits every time.
3. A brute has 160 health and is wider than a grunt, and all seven pellets hit: `7 * 9 = 63` damage per shot. `160 / 63 = 2.54`, so three shots. The table says 3.0 shots and 1.85 seconds.
4. The gunner rows at 14 units: pistol 1.77 seconds, shotgun 2.91, chaingun 1.24, launcher 0.98. The launcher is fastest but uses two rockets. The chaingun is the sensible choice, and the pistol beats the shotgun.

## What you learned

- A number in a table is a plan. The range shows the result.
- Time comes in steps, and a cooldown is rounded up to whole steps.
- Spread turns distance into lost damage.
- Enemies fall in whole shots, so the last shot often wastes damage.
- Change one number, run the report, compare the rows that should move and the rows that should not.

## Next

[Lesson 0xD1 - Enemy Balance](chapter-0xD1-enemy-balance.md): the enemies shoot back. We measure what each of them costs the player in health.
