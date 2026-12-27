# Lesson 0xD5 - Difficulty Tuning

> **Before you start:** [Lesson 0xD4 - Secrets](chapter-0xD4-secrets.md)
>
> **Goal:** find out what "easy", "normal" and "hard" change. Two small tables in the code do all the work. A report measures what each of them does to a single attack, proves that every level starts the same, and then lets the bot play 40 whole campaigns on each difficulty.
>
> **Files:** [`lessons/0xD5-difficulty-tuning/`](../lessons/0xD5-difficulty-tuning/)

By the end you will be able to explain which table changes what, why hard is more than 1.5 times as hard, and why forty runs are better than one.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- `0xD1` (enemy balance): what an enemy costs in a duel
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| difficulty | easy, normal or hard; `skill` 0, 1 or 2 in the code |
| factor | a number that another number is multiplied with |
| interval | the time from one attack to the next |
| win rate | the share of campaigns that reach the end |
| campaign | all six levels in a row |
| noise | differences between runs that come from chance alone |
| tuning | changing numbers in small steps until the game feels right |
| isolate | to change one thing and keep the rest, so that its effect can be seen |

## Two tables

When you choose a difficulty, the game stores a number: 0, 1 or 2. Two tables use it as an index:

```c
static const float SKILL_DAMAGE[3] = {0.5f, 1.0f, 1.5f}; // player.c
static const float SKILL_WAIT[3] = {1.4f, 1.0f, 0.75f};  // enemy.c
```

The first one multiplies every hit on the player. The second one multiplies the pause of an enemy between two attacks. Normal has the factor 1 in both, so the tables of `0xC0` hold for normal.

To see their effect we place an enemy in front of a player who stands still for a minute:

```
health lost per hit   seconds between attacks
enemy      easy normal   hard     easy normal   hard
grunt       3.0    6.0    9.0     2.22   1.58   1.20
hound       4.5    9.0   13.5     1.25   0.91   0.68
imp         5.0   10.0   15.0     2.50   1.76   1.36
gunner      2.5    5.0    7.5     0.85   0.60   0.45
brute      11.0   22.0   33.0     1.67   1.20   0.91
warlock     7.0   14.0   21.0     1.82   1.30   0.97
boss        9.0   18.0   27.0     1.94   1.40   1.05
```

Take the imp. A hit costs 5, 10 or 15: `10 * 0.5`, `10 * 1`, `10 * 1.5`. Its cooldown is 1.8 seconds. On hard that is `1.8 * 0.75 = 1.35`, and the report says 1.36, because it counts whole attacks in one minute.

**Every level starts the same.** The report loads each level on all three difficulties and compares the player and every enemy and item. "6 of 6" means: same enemies, same health, same medkits, same ammunition. Hard does not add enemies, and easy does not add medkits.

## What the factors multiply to

Hits are 1.5 times as large and come `1 / 0.75 = 1.33` times as often. Together that is `1.5 * 1.33 = 2`. An enemy on hard does twice the damage per second of normal. On easy it is `0.5 / 1.4 = 0.36`.

That holds for a player who stands still. What about a whole campaign?

```
Per campaign, average of 40                           deaths in level
level    won  seconds  hits  health  armor  lowest  medkits    1  2  3  4  5  6
easy      40      385  36.5      79     70      66      6.9    0  0  0  0  0  0
normal    40      391  54.4     245    217      32     12.1    0  0  0  0  0  0
hard      22      383  61.0     427    342       0     16.3    0  0  0  3  0 15
```

- **Easy** costs 79 health, normal 245. The ratio is `79 / 245 = 0.32`, close to 0.36.
- **Hard** costs 427, and `427 / 245 = 1.74`. That is less than 2. One reason is that lost campaigns stop early and cannot lose any more health.
- **Medkits** grow from 7 to 16 per campaign. The levels are the same, but on easy most medkits stay on the floor. They are a reserve that grows with the need.
- **Won:** 40, 40 and 22 of 40. On hard, 15 of the 18 deaths happen in level six.

A win rate of 55 percent for a player with perfect aim means that hard deserves its name. But nearly all deaths in one place is a warning: five levels are won, and the last one is close to a coin toss.

## Which table is stronger?

Isolate them. First we set `SKILL_WAIT` to `{1, 1, 1}`, so that only the damage changes. Then we put it back and set `SKILL_DAMAGE` to `{1, 1, 1}`, so that only the pauses change. These are the rows for hard:

| Tables in use on hard | Won of 40 | Health lost | Hits |
| --- | --- | --- | --- |
| both | 22 | 427 | 61.0 |
| damage only | 13 | 392 | 56.6 |
| pauses only | 40 | 280 | 63.0 |
| none, which is normal | 40 | 245 | 54.4 |

The damage decides. Shorter pauses alone cost a little health and never a campaign. Larger hits alone kill.

But the first two rows look strange: with one table fewer, the bot won **less** often. Is the game easier when enemies attack faster? That is hard to believe. It may be **noise**. Somebody who tosses a fair coin 40 times will get 17 heads one time and 23 the next. A gap of nine wins in 40 is large for chance, but not impossible. We did not play enough campaigns to be sure. So do not build a theory on it. Trust the large gap, 13 against 40.

## Change one number

Suppose you want a milder hard mode. In `src/player.c`:

```
-static const float SKILL_DAMAGE[3] = {0.5f, 1.0f, 1.5f};
+static const float SKILL_DAMAGE[3] = {0.5f, 1.0f, 1.25f};
```

Run `make report` and read the rows for hard:

```
level    won  seconds  hits  health  armor  lowest  medkits    1  2  3  4  5  6
hard      22      383  61.0     427    342       0     16.3    0  0  0  3  0 15   <- 1.5
hard      39      396  62.3     350    305       0     15.1    0  0  0  1  0  0   <- 1.25
```

The rows for easy and normal must not change, and they do not: the difference is one table entry that only hard reads.

The factor is one sixth smaller, and 22 wins become 39. The number is very sensitive. With 100 campaigns per value we measured 63 wins at 1.5, 89 at 1.35 and 96 at 1.25. So if you want a hard mode that a perfect aimer wins nine times out of ten, 1.35 is the one to try. Is that better? The numbers cannot say it. They tell you what you get. What you want is your decision. Put 1.5 back when you have seen it.

## The code

```
src/
  tuning.h, tuning.c   <- new: attacks, level starts, campaigns
  ...                  <- the finished game, unchanged
tools/
  skill_report.c       <- new: prints the tables
tests/
  tuning_test.c        <- new: checks both tables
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
// src/tuning.h
#ifndef TUNING_H
#define TUNING_H

#include "campaign.h"
#include "sim.h"

// Number of difficulties.
#define SKILLS 3

/**
 * @brief How one enemy hits a player who stands still
 */
typedef struct {
  float hurt;     // Health lost by one hit.
  float interval; // Seconds between two attacks.
} attack_t;

/**
 * @brief One difficulty over whole campaigns, averages per campaign
 */
typedef struct {
  int won;                  // Campaigns that reached the end.
  int lost[CAMPAIGN_COUNT]; // Campaigns that ended with a death, by level.
  float seconds;            // Playing time.
  float hits;               // Steps in which the player was hurt.
  float health;             // Health lost.
  float armor;              // Armor lost.
  float low;                // Lowest health in any campaign.
  float medkits;            // Medkits taken.
} campaign_run_t;

/**
 * @brief Measure one enemy against a player who does not move
 *
 * @param kind enemy
 * @param skill 0 easy, 1 normal, 2 hard
 * @return size and pace of the attacks
 */
attack_t tuning_attack(kind_t kind, int skill);

/**
 * @brief Whether a level starts the same on every difficulty
 *
 * @param level 0 to CAMPAIGN_COUNT - 1
 * @return true when player, things and heights are equal
 */
bool tuning_same_start(int level);

/**
 * @brief Let the bot play several campaigns
 *
 * A campaign ends with the first death. The bot would only repeat the lost
 * fight: from the same start it makes the same decisions again.
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @param runs number of campaigns, at least 1
 * @return averages
 */
campaign_run_t tuning_campaign(int skill, int runs);

#endif // TUNING_H
```

```c
// src/tuning.c
#include "tuning.h"
#include "bot.h"
#include "flow.h"
#include <math.h>
#include <string.h>

// Map with the largest open floor.
#define ARENA_MAP "assets/maps/level6.json"
// Steps of one attack measurement: one minute.
#define ATTACK_STEPS 3600
// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// First seed of the campaigns.
#define SEED 1993u

// The level in play, a second one to compare, and the player.
static sim_t sim, other;
static bot_t bot;
// Generator that goes on from level to level, so that no two runs are alike.
static rng_t chance;

/**
 * @brief Put one enemy in front of a player in the empty arena
 *
 * @param kind enemy
 * @param skill difficulty
 * @return none
 */
static void face_off(kind_t kind, int skill) {
  sim_load(&sim, ARENA_MAP, skill);
  memset(sim.ents, 0, sizeof(sim.ents));
  sim.player.pos = (Vector2){5.5f, 7.5f};
  sim.ents[0] = (ent_t){.kind = kind, .pos = {6.4f, 7.5f}, .awake = true};
  sim.ents[0].hp = KINDS[kind].hp;
}

/**
 * @brief Let the enemy act for one step and note what it did
 *
 * @param a hurt keeps the largest hit, interval counts the attacks
 * @return none
 */
static void suffer(attack_t *a) {
  float timer = sim.ents[0].timer;
  sim_tick(&sim, &(cmd_t){0});
  a->interval += sim.ents[0].timer > timer ? 1.0f : 0.0f;
  a->hurt = fmaxf(a->hurt, HEALTH_MAX - sim.player.health.hp);
  sim.player.health.hp = HEALTH_MAX;
}

attack_t tuning_attack(kind_t kind, int skill) {
  attack_t a = {0};
  face_off(kind, skill);
  for (int i = 0; i < ATTACK_STEPS; ++i)
    suffer(&a);
  a.interval = ATTACK_STEPS * SIM_DT / fmaxf(a.interval, 1.0f);
  return a;
}

/**
 * @brief Whether two things start the same
 *
 * @param a first thing
 * @param b second thing
 * @return true when kind, place and health are equal
 */
static bool same_thing(const ent_t *a, const ent_t *b) {
  return a->kind == b->kind && a->hp == b->hp && a->pos.x == b->pos.x &&
         a->pos.y == b->pos.y && a->z == b->z;
}

/**
 * @brief Whether two players start the same
 *
 * @param a first player
 * @param b second player
 * @return true when health, armor, weapon and ammunition are equal
 */
static bool same_player(const player_t *a, const player_t *b) {
  return a->health.hp == b->health.hp && a->health.armor == b->health.armor &&
         a->weapon == b->weapon &&
         memcmp(a->ammo, b->ammo, sizeof(a->ammo)) == 0;
}

/**
 * @brief Compare the start of a level on easy with another difficulty
 *
 * @param level level number from 0
 * @param skill difficulty
 * @return true when nothing differs
 */
static bool same_as_easy(int level, int skill) {
  bool same = sim_load(&sim, CAMPAIGN[level].file, 0) &&
              sim_load(&other, CAMPAIGN[level].file, skill) &&
              same_player(&sim.player, &other.player);
  for (int i = 0; i < ENT_MAX; ++i)
    same = same && same_thing(&sim.ents[i], &other.ents[i]);
  return same;
}

bool tuning_same_start(int level) {
  return same_as_easy(level, 1) && same_as_easy(level, 2);
}

/**
 * @brief Count the medkits that still lie in the level
 *
 * @param none
 * @return number of medkits
 */
static int medkits(void) {
  int n = 0;
  for (int i = 0; i < ENT_MAX; ++i)
    n += sim.ents[i].kind == K_MEDKIT;
  return n;
}

/**
 * @brief Play one step and book what the player lost
 *
 * @param r sums
 * @return none
 */
static void step(campaign_run_t *r) {
  health_t was = sim.player.health;
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c), r->hits += (sim.events & EV_HURT) != 0;
  r->health += fmaxf(0.0f, was.hp - sim.player.health.hp);
  r->armor += fmaxf(0.0f, was.armor - sim.player.health.armor);
  r->low = fminf(r->low, sim.player.health.hp);
}

/**
 * @brief Get ready for the level that is loaded
 *
 * @param r sums, the medkits left at the end are taken off again later
 * @return none
 */
static void begin(campaign_run_t *r) {
  sim.rng = chance, memset(&bot, 0, sizeof(bot));
  r->medkits += (float)medkits();
}

/**
 * @brief Play the level that is loaded
 *
 * @param r sums
 * @return true when the exit was reached
 */
static bool play(campaign_run_t *r) {
  begin(r);
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(r);
  chance = sim.rng, r->medkits -= (float)medkits();
  r->seconds += (float)sim.tick * SIM_DT;
  return sim.status == SIM_DONE;
}

/**
 * @brief Play one campaign to its end or to the first death
 *
 * @param r sums
 * @param skill difficulty
 * @return none
 */
static void play_campaign(campaign_run_t *r, int skill) {
  flow_t f;
  flow_new(&f, skill);
  while (flow_enter(&f, &sim) && play(r))
    flow_finish(&f, &sim);
  f.level == CAMPAIGN_COUNT ? ++r->won : ++r->lost[f.level];
}

/**
 * @brief Turn sums into averages
 *
 * @param r sums, updated
 * @param n number of campaigns
 * @return none
 */
static void average(campaign_run_t *r, float n) {
  r->seconds /= n, r->hits /= n, r->health /= n;
  r->armor /= n, r->medkits /= n;
}

campaign_run_t tuning_campaign(int skill, int runs) {
  campaign_run_t r = {.low = HEALTH_MAX};
  rng_seed(&chance, SEED);
  for (int run = 0; run < runs; ++run)
    play_campaign(&r, skill);
  return average(&r, (float)runs), r;
}
```

```c
// tools/skill_report.c
#include "tuning.h"
#include <stdio.h>

// Campaigns averaged for one difficulty.
#define RUNS 40

// Enemies in table order, and the difficulties.
static const char *const NAMES[] = {"grunt", "hound",   "imp", "gunner",
                                    "brute", "warlock", "boss"};
static const char *const LEVELS[SKILLS] = {"easy", "normal", "hard"};

/**
 * @brief Print hit and interval of one enemy on every difficulty
 *
 * @param k enemy
 * @return none
 */
static void print_attack(kind_t k) {
  attack_t a[SKILLS];
  for (int s = 0; s < SKILLS; ++s)
    a[s] = tuning_attack(k, s);
  printf("%-8s", NAMES[k - K_GRUNT]);
  printf("%7.1f%7.1f%7.1f", a[0].hurt, a[1].hurt, a[2].hurt);
  printf("%9.2f%7.2f%7.2f\n", a[0].interval, a[1].interval, a[2].interval);
}

/**
 * @brief Print whether every level starts the same on every difficulty
 *
 * @param none
 * @return none
 */
static void print_starts(void) {
  int same = 0;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    same += tuning_same_start(i);
  printf("\nLevels that start the same on every difficulty: %d of %d\n\n", same,
         CAMPAIGN_COUNT);
}

/**
 * @brief Print the averages of one difficulty
 *
 * @param skill difficulty
 * @return none
 */
static void print_campaign(int skill) {
  campaign_run_t r = tuning_campaign(skill, RUNS);
  printf("%-7s%5d%9.0f%6.1f%8.0f%7.0f%8.0f%9.1f  ", LEVELS[skill], r.won,
         r.seconds, r.hits, r.health, r.armor, r.low, r.medkits);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    printf("%3d", r.lost[i]);
  printf("\n");
}

/**
 * @brief Print the table of single attacks
 *
 * @param none
 * @return none
 */
static void print_attacks(void) {
  printf("            health lost per hit   seconds between attacks\n");
  printf("enemy      easy normal   hard     easy normal   hard\n");
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    print_attack((kind_t)k);
}

/**
 * @brief Print the table of whole campaigns
 *
 * @param none
 * @return none
 */
static void print_campaigns(void) {
  printf("Per campaign, average of %d%42s\n", RUNS, "deaths in level");
  printf("level    won  seconds  hits  health  armor  lowest  medkits  ");
  printf("  1  2  3  4  5  6\n");
  for (int s = 0; s < SKILLS; ++s)
    print_campaign(s);
}

int main(void) {
  print_attacks(), print_starts(), print_campaigns();
  return 0;
}
```

```c
// tests/tuning_test.c
#include "tuning.h"
#include <assert.h>
#include <math.h>

// Factors of the damage table in player.c and the pause table in enemy.c.
static const float DAMAGE[SKILLS] = {0.5f, 1.0f, 1.5f};
static const float PAUSE[SKILLS] = {1.4f, 1.0f, 0.75f};

/**
 * @brief The first table changes the size of a hit and nothing else
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    for (int s = 0; s < SKILLS; ++s) {
      float hurt = tuning_attack((kind_t)k, s).hurt;
      assert(fabsf(hurt - KINDS[k].damage * DAMAGE[s]) < 0.01f);
    }
}

/**
 * @brief The second table changes the time between attacks
 *
 * Attacks start on whole steps, so up to two steps may be added.
 *
 * @param none
 * @return none
 */
static void test_pause(void) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    for (int s = 0; s < SKILLS; ++s) {
      float want = KINDS[k].cooldown * PAUSE[s];
      float got = tuning_attack((kind_t)k, s).interval;
      assert(got > want * 0.97f && got < want * 1.03f + 2.0f * SIM_DT);
    }
}

/**
 * @brief Player, enemies and items are the same on every difficulty
 *
 * @param none
 * @return none
 */
static void test_same_start(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(tuning_same_start(i));
}

/**
 * @brief Every campaign ends once, won or lost
 *
 * @param r averages over four campaigns
 * @return none
 */
static void check_ends(const campaign_run_t *r) {
  int ends = r->won;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    ends += r->lost[i];
  assert(ends == 4 && r->hits > 0.0f && r->medkits > 0.0f);
}

/**
 * @brief Harder means more health lost
 *
 * @param none
 * @return none
 */
static void test_campaigns(void) {
  campaign_run_t r[SKILLS];
  for (int s = 0; s < SKILLS; ++s)
    r[s] = tuning_campaign(s, 4), check_ends(&r[s]);
  assert(r[0].won == 4 && r[1].won == 4);
  assert(r[0].health < r[1].health && r[1].health < r[2].health);
}

/**
 * @brief The same campaigns give the same averages
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  campaign_run_t a = tuning_campaign(1, 2), b = tuning_campaign(1, 2);
  assert(a.health == b.health && a.seconds == b.seconds && a.low == b.low);
}

int main(void) {
  test_damage(), test_pause(), test_same_start();
  test_campaigns(), test_repeat();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD5-difficulty-tuning
make report
make test
make run
```

The report plays 120 campaigns, almost thirteen hours of game time. On our computer it takes 15 seconds. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `tuning.h`

`attack_t` describes one enemy on one difficulty: the size of a hit and the time between attacks. `campaign_run_t` is one row of the last table. `lost` has one counter per level.

### `face_off`

The empty arena once more. The enemy stands `6.4 - 5.5 = 0.9` units in front of the player. The brute reaches 1.3 units and the hound 1.1, so at this distance everybody can attack.

### `suffer`

One step with an empty command: the player does nothing. An enemy that attacks sets its timer to a new pause. In all other steps the timer does not rise. So "the timer went up" means "a new attack". The largest single loss is the size of a hit. Then the health is filled up again.

### `tuning_attack`

3,600 steps are 60 seconds. If the imp attacks 44 times on hard, the interval is `60 / 44 = 1.36`. For a while, the field `interval` holds the count, and the last line turns it into seconds.

### `same_thing`, `same_player`, `same_as_easy`, `tuning_same_start`

They compare the start of a level on two difficulties. `memcmp` compares the ammunition as one block of memory. This is allowed because it is an array of `int` without gaps. `tuning_same_start` compares easy with normal and easy with hard; then normal and hard are equal, too.

### `medkits`

Counts the medkits on the floor. Before a level the number is added, after it the rest is subtracted. If 6 lie there at the start and 2 at the end, 4 were taken.

### `step`, `begin` and `play`

`step` adds what the player lost. `fmaxf(0, ...)` keeps a medkit out of the sum: from 60 to 85 is a loss of -25, and that counts as 0. `begin` hands the generator to the level, and `play` takes it back at the end. So each campaign continues with new random numbers.

### `play_campaign`

Plays from level to level until one is lost. If all six are done, `won` grows, else the counter of the level that ended it.

### `average` and `tuning_campaign`

Divide the sums by the number of campaigns. `won`, `lost` and `low` stay as they are: they are counts and a minimum.

### `skill_report.c`

One function per table and one per row. `RUNS` sets how many campaigns are played.

## Under the hood

- **Why a campaign ends with the first death.** The first version tried the level again. It counted 22 deaths, and 20 of them were copies of one: same start, same random numbers, same bot, same end. A person learns from a death. The bot does not. A copy is not new information.
- **How large is the noise?** For `n` runs with a win rate `p`, the usual error of the count is the square root of `n * p * (1 - p)`. With 40 runs and one half: `sqrt(40 * 0.25) = 3.2` wins, or 8 percent. With 100 runs it is 5 wins, or 5 percent. Four times the runs cut the error in half.
- **One run says little about hard.** The campaign with the seeds of the game itself is won on hard, as you will see in `0xD6`. Whoever tests once would write "hard is fine".
- **Runs are not people.** The bot aims better than you and knows the map. Its win rate is no forecast. It is a ruler: hold it to the game before and after a change.

## Testing

`make test` runs `tests/tuning_test.c`:

- `test_damage`: every hit equals the value from `KINDS` times 0.5, 1 or 1.5, for all seven enemies
- `test_pause`: every interval equals the cooldown times 1.4, 1 or 0.75, up to the rounding to steps
- `test_same_start`: all six levels start the same on all difficulties
- `test_campaigns`: four campaigns on each difficulty; easy and normal are always won, and harder costs more health
- `test_repeat`: the same campaigns give the same averages

The factors are written in the test a second time, on purpose. If somebody swaps two entries in `enemy.c`, `test_pause` fails. When you change a factor because you want to, change the test with it.

## Common mistakes

- **Changing both tables at once.** You cannot tell which one did it.
- **Believing small gaps.** Three wins more in 40 mean nothing.
- **More health for enemies on hard.** That makes fights longer and changes the ammunition need of every level. See `0xD2`.
- **Tuning hard for yourself.** The author of a game knows every corner of it.
- **Forgetting easy.** Many people play for the story. Easy is made for them.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints 40, 40 and 22 in the column "won".
- You can say which table stands in which file and what it multiplies.
- You can explain why hard is twice normal for a player who stands still.
- `SKILL_DAMAGE` ends with 1.5 again.

## Exercises

1. Set `RUNS` to 100 and run the report. What changes?
2. Work out the damage per second of a gunner on easy and on hard, against a player who stands still.
3. Design a fourth difficulty, "nightmare". Which places must you touch?
4. Someone proposes to remove half of the medkits on hard. How would you test it?

## Answers

1. Hard is won 63 times of 100, with 10 deaths in level four, 1 in level five and 26 in level six. In percent that is 63 instead of 55, a gap that fits the noise. The report takes two and a half times as long.
2. Easy: `2.5 / 0.85 = 2.9`. Hard: `7.5 / 0.45 = 16.7`. That is almost six times as much. The factors alone give `2 / 0.36 = 5.6`; the rest is rounding to whole steps.
3. A fourth entry in `SKILL_DAMAGE` and `SKILL_WAIT`, a fourth line in the menu table of `shell.c`, and every place that checks if a difficulty is valid, such as reading a saved game. In this lesson: `SKILLS`, the names in the report, and both tables in the test.
4. Let `sim_load` skip some medkits when the skill is 2. Then run the report. "6 of 6" becomes a smaller number, `test_same_start` fails, and the column "won" for hard tells the price.

## What you learned

- Difficulty here is two factors: size of a hit, and time between attacks.
- Factors multiply: 1.5 and 1.33 make 2.
- Isolate a table to see its share.
- Chance makes noise. More runs make it smaller, but never zero.
- Measurements say what is. The designer says what should be.

## Next

[Lesson 0xD6 - Playtest Notes](chapter-0xD6-playtest-notes.md): the bot has told us a lot. Now we write down what happens in a run, so that a person can be measured, too.
