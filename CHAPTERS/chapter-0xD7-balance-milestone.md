# Lesson 0xD7 - Balance Milestone

> **Before you start:** [Lesson 0xD6 - Playtest Notes](chapter-0xD6-playtest-notes.md)
>
> **Goal:** the balance milestone. We write down twelve promises about the finished game, each with a smallest and a largest value. A test plays 30 campaigns and checks them. Ten promises hold. Two do not, and they are marked, not hidden. At the end stands a list of numbers that we would change, with measurements.
>
> **Files:** [`lessons/0xD7-balance-milestone/`](../lessons/0xD7-balance-milestone/)

By the end you will be able to explain what makes a good target, how a test can live with a known fault, and why a repaired fault must make the test fail.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- The seven lessons before this one, `0xD0` to `0xD6`
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| target | a promise that can be measured, with a smallest and a largest value |
| milestone | a point where you check if the work so far is good |
| range | all values from the smallest to the largest one allowed |
| known miss | a target that is not met; we know it and wrote it down |
| regression | something that used to work and stopped working after a change |
| verdict | the answer at the end: met or missed |
| trade-off | a gain in one place that is paid for in another one |

## What makes a good target

"The game should be fair" is a wish. Nobody can test it. "On normal, the bot wins 90 to 100 percent of its campaigns" is a target. It has three parts: **what** is measured, **how**, and which **range** is good.

A range needs two ends. A win rate on hard of 100 percent would be as wrong as one of 0. If you only write "at least 40", nobody notices when hard becomes a walk in the park.

And a target should come from what you want, not from what you have. Here we must be honest: when we wrote this table, we had already seen the reports of the lessons before. The danger is to draw the range around the value that is there. If every target is met at the first try, be suspicious. Here two are missed.

## The verdict

```
Seconds / health lost per level, easy, normal, hard
    25/12     54/3      62/17     82/19    118/16     42/10 
    28/34     52/14     70/49     88/50    102/47     44/48 
    27/32     54/20     80/106    74/87    112/89     40/76 

target                                    min    max   value
easy: campaigns won, %                   95.0  100.0  100.00  ok
normal: campaigns won, %                 90.0  100.0  100.00  ok
hard: campaigns won, %                   40.0   90.0   50.00  ok
health lost, easy / normal                0.2    0.6    0.31  ok
health lost, hard / normal                1.4    2.5    1.68  ok
par / time, tightest level                1.5    2.5    1.92  ok
par / time, loosest level                 1.5    2.5    2.12  ok
enemies killed, %                       100.0  100.0  100.00  ok
secrets found, %                        100.0  100.0  100.00  ok
clicks without a round                    0.0    0.0    0.00  ok
bullets before level 6, % of the cap     25.0   75.0  100.00  MISS, known
boss fight, seconds                      20.0   60.0   13.77  MISS, known
12 of 12 as expected
```

The first three lines are averages per level, from level one to six: seconds, then lost health. In the third line you see hard: level four costs 87 health, level five 89.

Then come the targets. The two misses are old friends:

- **Bullets before level 6: 100 percent of the cap.** The target says 25 to 75. `0xD2` showed why: the levels hold far more than the player uses.
- **Boss fight: 13.77 seconds.** The target says 20 to 60. That is short for the last guard of a whole campaign.

"12 of 12 as expected" means: ten are met, and the two that we know about are still missed.

## Living with a known miss

What should a test do with a miss that we know about? There are three ways.

1. Let it fail. Then the test is red every day, and nobody looks at it any more. A new fault goes unnoticed.
2. Move the range until it fits. Then the table lies.
3. **Mark it.** Each target has a field `known`. The test expects a miss there.

The third way has a second half that is easy to forget: **if a known miss is suddenly met, the test fails as well.** That is good news, but someone has to take the mark off. Otherwise the fault could come back and nobody would hear about it.

| Value | `known` | Verdict |
| --- | --- | --- |
| in the range | no | ok |
| outside | no | the test fails: something broke |
| outside | yes | ok, it is on the list |
| in the range | yes | the test fails: take the mark off |

And `test_known` allows no more than two marks. A list of known faults must not grow quietly.

## Change one number, then measure everything

**The bullets.** In `src/defs.c`, set the bullets in a box from 20 to 5 and run `make report`:

```
bullets before level 6, % of the cap     25.0   75.0  100.00  MISS, known   <- box of 20
bullets before level 6, % of the cap     25.0   75.0   50.05  ok   <- box of 5
```

The other targets stay in their ranges, but hard moves from 50 to 90 percent, right to the edge. The report ends with "11 of 12 as expected" and an error, because the mark is now wrong. The test says the same: `surprise: bullets before level 6, % of the cap is 50.05`. If you keep the change, set `known` to `false` in that row.

**The boss.** Put the 20 back. The fight is too short, so give the boss more health: 1400 instead of 900.

```
boss fight, seconds                      20.0   60.0   21.34  ok   <- this target is met
hard: campaigns won, %                   40.0   90.0    0.00  MISS, NEW   <- and this one is lost
```

The fight lasts 21 seconds now, and the bot never wins on hard any more. This is a **trade-off**. A boss that lives longer also shoots longer. Health alone is the wrong number to turn. One would have to weaken its attacks at the same time, and then measure again. Without the other eleven targets we would have celebrated the 21 seconds.

Put both numbers back.

**The list of wishes.** The numbers of the game stay as they are for the rest of the book. This is what we would change next. "Hard" is the number of campaigns won out of 100, measured with `0xD5`; the unchanged game wins 63. Each row was measured alone.

| Change | Before | After | Hard |
| --- | --- | --- | --- |
| launcher damage 90 to 120 | 15 rockets and 11.7 s for the boss | 12 rockets and 9.3 s | 92 |
| bullets in a box 20 to 5 | 100 % of the cap before level 6 | 50 % | 82 |
| brute speed 2.4 to 3.0 | costs 0.9 health in a duel on normal | 6.2 | 54 |
| picture on the secret doors | same as the wall in 5 of 5 levels | a visible column | not measured |

Two warnings. The first two changes make the game easier for the bot, and you cannot add up their effects: with the launcher at 120 **and** boxes of 10 bullets, it won 82, less than with the launcher alone. And a stronger launcher makes the boss fight even shorter, which is a miss already. After each change, run all reports, and only then decide about the next one.

## The code

```
src/
  targets.h, targets.c   <- new: the promises and their values
  ...                    <- the finished game, unchanged
tools/
  target_report.c        <- new: prints the verdict
tests/
  targets_test.c         <- new: fails on every surprise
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
// src/targets.h
#ifndef TARGETS_H
#define TARGETS_H

#include "campaign.h"
#include "sim.h"

// Number of difficulties.
#define SKILLS 3
// Campaigns played on each difficulty.
#define TARGET_RUNS 10
// Number of targets.
#define TARGET_COUNT 12

/**
 * @brief Sums over the campaigns of one difficulty
 */
typedef struct {
  int won;                       // Campaigns that reached the end.
  int played[CAMPAIGN_COUNT];    // Times each level was entered.
  float seconds[CAMPAIGN_COUNT]; // Time spent in each level.
  float health[CAMPAIGN_COUNT];  // Health lost in each level.
  float bullets[CAMPAIGN_COUNT]; // Bullets at the entrance of each level.
  float boss;                    // Seconds between seeing and killing the boss.
  int empty;                     // Pulls of the trigger without a round.
  tally_t tally;                 // Kills, items and secrets.
} measure_t;

/**
 * @brief One promise about the finished game
 */
typedef struct {
  const char *text; // What is promised, with its unit.
  float min, max;   // Range that keeps the promise.
  bool known;       // True for a miss that is written down and accepted.
} target_t;

/**
 * @brief The targets of the finished game
 */
extern const target_t TARGETS[TARGET_COUNT];

/**
 * @brief Let the bot play TARGET_RUNS campaigns on every difficulty
 *
 * A campaign ends with the first death.
 *
 * @param m one entry per difficulty
 * @return false when a map cannot be loaded
 */
bool targets_measure(measure_t m[SKILLS]);

/**
 * @brief Value that belongs to one target
 *
 * @param m measurements of all difficulties
 * @param i target index
 * @return measured value
 */
float targets_value(const measure_t m[SKILLS], int i);

/**
 * @brief Whether a value keeps the promise of a target
 *
 * @param i target index
 * @param value measured value
 * @return true between min and max, both included
 */
bool targets_met(int i, float value);

#endif // TARGETS_H
```

```c
// src/targets.c
#include "targets.h"
#include "bot.h"
#include "flow.h"
#include <math.h>
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// First seed of the campaigns, the same as in the game.
#define SEED 1993u

const target_t TARGETS[TARGET_COUNT] = {
    {"easy: campaigns won, %", 95, 100, false},
    {"normal: campaigns won, %", 90, 100, false},
    {"hard: campaigns won, %", 40, 90, false},
    {"health lost, easy / normal", 0.2f, 0.6f, false},
    {"health lost, hard / normal", 1.4f, 2.5f, false},
    {"par / time, tightest level", 1.5f, 2.5f, false},
    {"par / time, loosest level", 1.5f, 2.5f, false},
    {"enemies killed, %", 100, 100, false},
    {"secrets found, %", 100, 100, false},
    {"clicks without a round", 0, 0, false},
    {"bullets before level 6, % of the cap", 25, 75, true},
    {"boss fight, seconds", 20, 60, true},
};

// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Generator that goes on from level to level, so that no two runs are alike.
static rng_t chance;

/**
 * @brief Whether the boss has noticed the player and still stands
 *
 * @param none
 * @return true while the boss fight lasts
 */
static bool boss_fight(void) {
  bool any = false;
  for (int i = 0; i < ENT_MAX; ++i)
    any |= sim.ents[i].kind == K_BOSS && sim.ents[i].awake && !sim.ents[i].dead;
  return any;
}

/**
 * @brief Play one step and book it
 *
 * @param m sums
 * @param level level number from 0
 * @return none
 */
static void step(measure_t *m, int level) {
  float health = sim.player.health.hp;
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  m->health[level] += fmaxf(0.0f, health - sim.player.health.hp);
  m->empty += (sim.events & EV_EMPTY) != 0;
  m->boss += boss_fight() ? SIM_DT : 0.0f;
}

/**
 * @brief Play the level that is loaded
 *
 * @param m sums
 * @param level level number from 0
 * @return true when the exit was reached
 */
static bool play(measure_t *m, int level) {
  sim.rng = chance, memset(&bot, 0, sizeof(bot)), ++m->played[level];
  m->bullets[level] += (float)sim.player.ammo[AMMO_BULLETS];
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(m, level);
  m->seconds[level] += (float)sim.tick * SIM_DT, chance = sim.rng;
  return sim.status == SIM_DONE;
}

/**
 * @brief Add the counters of a finished campaign
 *
 * @param m sums
 * @param t counters of the whole campaign
 * @return none
 */
static void add(measure_t *m, const tally_t *t) {
  m->tally.kills += t->kills, m->tally.enemies += t->enemies;
  m->tally.secrets += t->secrets, m->tally.secret_total += t->secret_total;
}

/**
 * @brief Play one campaign to its end or to the first death
 *
 * @param m sums
 * @param skill difficulty
 * @return false when the first map cannot be loaded
 */
static bool play_campaign(measure_t *m, int skill) {
  flow_t f;
  flow_new(&f, skill);
  while (flow_enter(&f, &sim) && play(m, f.level))
    flow_finish(&f, &sim);
  m->won += f.level == CAMPAIGN_COUNT, add(m, &f.total);
  return sim.level.map.error == TILED_OK;
}

bool targets_measure(measure_t m[SKILLS]) {
  bool loaded = true;
  rng_seed(&chance, SEED), memset(m, 0, SKILLS * sizeof(*m));
  for (int i = 0; i < SKILLS * TARGET_RUNS; ++i)
    loaded = play_campaign(&m[i / TARGET_RUNS], i / TARGET_RUNS) && loaded;
  return loaded;
}

/**
 * @brief Percentage
 *
 * @param part part
 * @param whole whole, 0 gives 0
 * @return 0 to 100
 */
static float percent(int part, int whole) {
  return whole > 0 ? 100.0f * (float)part / (float)whole : 0.0f;
}

/**
 * @brief Health lost in one campaign, as the sum of the level averages
 *
 * A lost campaign skips levels, so the average of each level is taken first.
 *
 * @param m measurements of one difficulty
 * @return health points
 */
static float lost(const measure_t *m) {
  float sum = 0.0f;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    sum += m->health[i] / fmaxf(1.0f, (float)m->played[i]);
  return sum;
}

/**
 * @brief Compare the par times with the time the bot needs on normal
 *
 * @param m measurements of normal
 * @param loosest true for the largest ratio, false for the smallest
 * @return par divided by time
 */
static float par_ratio(const measure_t *m, bool loosest) {
  float best = loosest ? 0.0f : 1000.0f;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    float r = (float)(CAMPAIGN[i].par * m->played[i]) / m->seconds[i];
    best = loosest ? fmaxf(best, r) : fminf(best, r);
  }
  return best;
}

/**
 * @brief Bullets carried into the last level
 *
 * @param m measurements of normal
 * @return percentage of the largest amount
 */
static float stock(const measure_t *m) {
  int last = CAMPAIGN_COUNT - 1, visits = m->played[last];
  float cap = (float)(AMMO_MAX[AMMO_BULLETS] * visits);
  return visits > 0 ? 100.0f * m->bullets[last] / cap : 0.0f;
}

/**
 * @brief Average length of the fight against the boss
 *
 * @param m measurements of normal
 * @return seconds
 */
static float fight_time(const measure_t *m) {
  return m->boss / fmaxf(1.0f, (float)m->played[CAMPAIGN_COUNT - 1]);
}

/**
 * @brief Clicks without a round on all difficulties
 *
 * @param m measurements of all difficulties
 * @return clicks
 */
static float clicks(const measure_t m[SKILLS]) {
  return (float)(m[0].empty + m[1].empty + m[2].empty);
}

/**
 * @brief Values of the targets that count something in all campaigns
 *
 * @param m measurements of all difficulties
 * @param i target index from 7
 * @return measured value
 */
static float counted(const measure_t m[SKILLS], int i) {
  if (i == 7)
    return percent(m[1].tally.kills, m[1].tally.enemies);
  if (i == 8)
    return percent(m[1].tally.secrets, m[1].tally.secret_total);
  return i == 9 ? clicks(m) : (i == 10 ? stock(&m[1]) : fight_time(&m[1]));
}

float targets_value(const measure_t m[SKILLS], int i) {
  if (i < SKILLS)
    return percent(m[i].won, TARGET_RUNS);
  if (i < 5)
    return lost(&m[i == 3 ? 0 : 2]) / fmaxf(lost(&m[1]), 1.0f);
  return i < 7 ? par_ratio(&m[1], i == 6) : counted(m, i);
}

bool targets_met(int i, float value) {
  return value >= TARGETS[i].min && value <= TARGETS[i].max;
}
```

```c
// tools/target_report.c
#include "targets.h"
#include <stdio.h>

/**
 * @brief Print one target, its range, its value and the verdict
 *
 * @param m measurements
 * @param i target index
 * @return true when the result is the expected one
 */
static bool print_target(const measure_t *m, int i) {
  const target_t *t = &TARGETS[i];
  float v = targets_value(m, i);
  bool met = targets_met(i, v);
  printf("%-38s%7.1f%7.1f%8.2f  %s\n", t->text, t->min, t->max, v,
         met ? "ok" : (t->known ? "MISS, known" : "MISS, NEW"));
  return met != t->known;
}

/**
 * @brief Print the averages per level on one difficulty
 *
 * @param m measurements
 * @return none
 */
static void print_levels(const measure_t *m) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    float n = m->played[i] > 0 ? (float)m->played[i] : 1.0f;
    printf("%6.0f/%-3.0f", m->seconds[i] / n, m->health[i] / n);
  }
  printf("\n");
}

/**
 * @brief Print all targets
 *
 * @param m measurements
 * @return number of targets with the expected result
 */
static int print_targets(const measure_t *m) {
  int expected = 0;
  printf("\n%-38s%7s%7s%8s\n", "target", "min", "max", "value");
  for (int i = 0; i < TARGET_COUNT; ++i)
    expected += print_target(m, i);
  printf("%d of %d as expected\n", expected, TARGET_COUNT);
  return expected;
}

int main(void) {
  static measure_t m[SKILLS];
  if (!targets_measure(m))
    return 1;
  printf("Seconds / health lost per level, easy, normal, hard\n");
  print_levels(&m[0]), print_levels(&m[1]), print_levels(&m[2]);
  return print_targets(m) == TARGET_COUNT ? 0 : 1;
}
```

```c
// tests/targets_test.c
#include "targets.h"
#include <assert.h>
#include <stdio.h>

/**
 * @brief Whether a target is missed that should be met, or the other way round
 *
 * @param m measurements
 * @param i target index
 * @return true after printing the surprise
 */
static bool surprise(const measure_t *m, int i) {
  float v = targets_value(m, i);
  bool wrong = targets_met(i, v) == TARGETS[i].known;
  if (wrong)
    printf("surprise: %s is %.2f\n", TARGETS[i].text, v);
  return wrong;
}

/**
 * @brief Every target is met, and every known miss is still a miss
 *
 * A known miss that is met now fails, too: somebody repaired the game and has
 * to take the mark off the table.
 *
 * @param m measurements
 * @return none
 */
static void check_targets(const measure_t *m) {
  int wrong = 0;
  for (int i = 0; i < TARGET_COUNT; ++i)
    wrong += surprise(m, i);
  assert(wrong == 0);
}

/**
 * @brief The limits belong to the range
 *
 * @param none
 * @return none
 */
static void test_limits(void) {
  for (int i = 0; i < TARGET_COUNT; ++i) {
    assert(TARGETS[i].min <= TARGETS[i].max);
    assert(targets_met(i, TARGETS[i].min) && targets_met(i, TARGETS[i].max));
    assert(!targets_met(i, TARGETS[i].max + 1.0f) &&
           !targets_met(i, TARGETS[i].min - 1.0f));
  }
}

/**
 * @brief The campaigns were really played
 *
 * @param m measurements
 * @return none
 */
static void check_played(const measure_t *m) {
  for (int s = 0; s < SKILLS; ++s) {
    assert(m[s].played[0] == TARGET_RUNS && m[s].won <= TARGET_RUNS);
    for (int i = 1; i < CAMPAIGN_COUNT; ++i)
      assert(m[s].played[i] <= m[s].played[i - 1]);
    assert(m[s].tally.kills > 0 && m[s].seconds[0] > 0.0f);
  }
}

/**
 * @brief At most two targets are marked as known misses
 *
 * @param none
 * @return none
 */
static void test_known(void) {
  int known = 0;
  for (int i = 0; i < TARGET_COUNT; ++i)
    known += TARGETS[i].known;
  assert(known <= 2);
}

int main(void) {
  static measure_t m[SKILLS];
  test_limits(), test_known();
  assert(targets_measure(m));
  check_played(m), check_targets(m);
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD7-balance-milestone
make report
make test
make run
```

The report plays 30 campaigns in about four seconds. If something is not as expected, it ends with an error, so that it can be used in a script. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `targets.h`

`measure_t` holds the sums of ten campaigns on one difficulty. `target_t` is one promise: a text, two limits and the mark.

### `TARGETS`

The table of promises. This is the part of the file that a designer edits. Everything below it only serves it.

### `boss_fight`

True while a boss is awake and alive. The clock of the fight starts when the boss notices the player and stops when it falls.

### `step` and `play`

`step` plays one step and books lost health, empty clicks and the time of the boss fight. `play` notes the bullets at the entrance, plays the level, and adds its time.

### `add` and `play_campaign`

`play_campaign` goes from level to level until one is lost. `add` takes over the kills and secrets that `flow` has collected from the finished levels.

### `targets_measure`

One loop for 30 campaigns. `i / 10` gives the difficulty: campaigns 0 to 9 are easy, 10 to 19 normal, 20 to 29 hard.

### `percent` and `lost`

`percent(5, 10)` is 50. `lost` adds the averages of the levels. Suppose level one was played ten times and cost 320 health in total, and level six was played seven times and cost 532. The averages are 32 and 76. If we divided both by ten, level six would look cheaper than it is.

### `par_ratio`

The par time times the number of visits, divided by the total time. Level one: 60 seconds of par and 28 of play give about 2.1. The function returns the smallest or the largest ratio of the six.

### `stock`, `fight_time` and `clicks`

`stock` compares the bullets with the cap: 2,000 bullets in ten visits against `200 * 10` are 100 percent. `fight_time` divides by the visits. `clicks` adds all three difficulties.

### `counted` and `targets_value`

They connect the number of a target with its value. Targets 0 to 2 are win rates, 3 and 4 compare health, 5 and 6 the par times, and `counted` does the rest. If you add a row to the table, add its value here.

### `targets_met`

Both limits belong to the range.

### `target_report.c`

`print_target` prints a row with "ok", "MISS, known" or "MISS, NEW" and says if this was expected. `print_levels` prints the averages. `main` returns 0 only if there was no surprise.

## Under the hood

- **Ten campaigns are few.** For a win rate near 50 percent, the usual error is `sqrt(10 * 0.25) = 1.6` campaigns, or 16 percent. That is why the range for hard is wide, from 40 to 90. With 100 campaigns the win rate is 63.
- **But the test does not flicker.** The generator starts from the same seed. The same code gives the same 50 percent today and tomorrow. Only a change in the game or in the bot moves it. That is what a test for regressions needs.
- **A small change can cause a jump.** If someone changes the order in which random numbers are drawn, all 30 campaigns run differently. A target may then fall out of its range by chance. Raise `TARGET_RUNS` to 100 and look again before you search for a fault.
- **Printing before failing.** `surprise` prints the name and the value, and only then comes the `assert`. An `assert` alone would say `wrong == 0`, which helps nobody.

## Testing

`make test` runs `tests/targets_test.c`:

- `test_limits`: smallest and largest value belong to the range, one step further out does not
- `test_known`: no more than two known misses
- `check_played`: ten campaigns on each difficulty, and no level is entered more often than the one before
- `check_targets`: every target is met or marked, and every marked one is still missed

We tried it with 1,400 health for the boss and with boxes of 5 bullets. Both times the test printed the surprise and stopped.

## Common mistakes

- **A target with one end only.** "At least" lets the other side run away.
- **Moving the range after a miss.** Change the game or mark the miss.
- **Marks without a limit.** Soon everything is "known".
- **Repairing one number and running one report.** The boss with 1,400 health shows why all targets have to run together.
- **Taking the bot for a player.** The targets protect you from accidents. Only people can tell you if the game is fun.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints twelve targets and "12 of 12 as expected".
- You can name the two known misses, and you know which numbers they depend on.
- You can say what happens when somebody repairs a known miss.
- All numbers in `defs.c` are as they were.

## Exercises

1. Add a target: the health lost in the most expensive level on normal, at most 60.
2. Set the bullets in a box to 10. Is the target met?
3. Give the boss 1,400 health and set the damage factor for hard to 1.25. What do the targets say?
4. Which target would have found the harmless hound of `0xD1`?

## Answers

1. Raise `TARGET_COUNT` to 13 and add `{"dearest level on normal, health", 0, 60, false}`. In `counted`, return the largest `health[l] / played[l]` for `i == 12`. The six averages are 34, 14, 49, 50, 47 and 48, so the value is about 50, and the target is met.
2. No. The value falls from 100 to 86.45 percent, still above 75. With 10 bullets in a box and 20 instead of 40 in the chaingun on the floor, it is 67.55, and the target is met.
3. The boss fight is long enough, and hard is won in 10 percent of the campaigns. That is better than 0, but far below 40. The boss still needs weaker or slower attacks.
4. None of the twelve. All of them look at whole campaigns. You would need a target for the duel, such as "a hound costs at least 1 health on normal", marked as known.

## What you learned

- A target says what is measured, how, and which range is good.
- A known miss is marked, limited in number, and makes the test fail when it is repaired.
- All targets run together, because a change has more than one effect.
- An honest table with two misses is worth more than a perfect one that nobody checked.

## Next

[Lesson 0xD8 - QA Checklist](chapter-0xD8-qa-checklist.md): balance is one part of quality. The next lesson makes a checklist for all the rest.
