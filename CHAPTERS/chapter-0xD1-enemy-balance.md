# Lesson 0xD1 - Enemy Balance

> **Before you start:** [Lesson 0xD0 - Weapon Balance](chapter-0xD0-weapon-balance.md)
>
> **Goal:** measure how dangerous each enemy is. The bot fights every enemy alone, 25 times on each difficulty, and a report prints the health it lost. Two enemies turn out to be harmless, and the reason is a surprise.
>
> **Files:** [`lessons/0xD1-enemy-balance/`](../lessons/0xD1-enemy-balance/)

By the end you will be able to explain what a fair duel needs, how to read an average next to a worst case, and why a change has to be checked in the whole game and not in the duel alone.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- Lesson `0xD0` (weapon balance): this lesson uses the same arena and the same way to repeat runs
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| duel | a fight of one against one |
| cost | the health a fight takes from the player |
| kit | the weapons the player carries into a fight |
| worst case | the largest cost in any of the fights |
| average | the sum of all costs divided by the number of fights |
| strafing | walking sideways while looking at the enemy |
| closing speed | how fast the distance between two things shrinks |
| wind-up | the short time between the start of an attack and the hit |
| difficulty | easy, normal or hard: 0, 1 or 2 in the code |

## What a fair duel needs

"The gunner is dangerous" is an opinion. "The gunner takes 9 of 100 health" is a measurement. To get there, every enemy must have the same conditions:

- **The same place.** The strip along the west wall of the last arena is flat and free. The first version of this lesson used a spot next to a pillar. The bot stepped behind it, and the grunt never hit once in 25 fights. The report looked fine and was wrong.
- **The same starting points.** The enemy starts 5 to 10 units away, at 25 different points. Every enemy gets the same list.
- **The same player.** The bot dodges sideways and steps back, always by the same rules.
- **No early end.** Lost health is written down and given back in the same step. If the player died after losing 100, a boss that takes 270 would look like one that takes 100.

Every fight is played twice over: with the pistol only, and with all four weapons.

## Reading the table

```
Pistol only: health lost in one duel, average of 25
enemy      easy  normal    hard   worst   hits  seconds  closest
grunt       1.6     3.1     4.7       9    0.5      0.8      4.5
hound       0.0     0.0     0.0       0    0.0      1.1      3.4
imp         2.2     4.4     6.6      15    0.4      2.0      3.9
gunner      2.9     9.2    18.3      30    1.8      1.8      4.0
brute       0.4     0.9     1.3      33    0.0      4.6      0.9
warlock     3.1     6.2     9.2      21    0.4      3.7      3.2
boss       57.6   147.6   271.1     378    8.0     26.8      0.4

All weapons: health lost in one duel, average of 25
enemy      easy  normal    hard   worst   hits  seconds  closest
grunt       0.7     1.4     2.2       9    0.2      0.5      4.9
hound       0.0     0.0     0.0       0    0.0      0.4      3.9
imp         0.0     0.0     0.0       0    0.0      2.1      4.0
gunner      2.4     6.2     9.9      22    1.2      1.1      4.8
brute       0.0     0.0     0.0       0    0.0      1.9      4.0
warlock     3.1     6.2     9.2      21    0.4      1.5      3.6
boss       32.0   102.2   157.7     270    5.0     12.4      0.5
```

The first three columns are averages per fight. "Worst" is the worst fight on hard. "Hits", "seconds" and "closest" belong to normal: how often the player was hurt, how long the fight lasted, and the shortest distance between the two.

Look at the gunner with the pistol: 2.9, 9.2, 18.3. From normal to hard the cost doubles. One hit on hard does 1.5 times the damage, and the pauses are shorter, so there are more hits as well. `0xD5` takes these two effects apart.

An average hides things. The brute costs 1.3 on hard, which sounds like nothing. But its worst fight cost 33, because one blow does `22 * 1.5 = 33`. In 24 of 25 fights nothing happened, and once it hurt a lot. Always look at both columns.

The boss with the pistol costs 147.6 on normal. That is more than the 100 health a player has. Without medkits, armor or better weapons nobody survives it, and that is right for a last guard.

## The harmless hound

The hound costs 0.0 in every column. A fast biter that never bites? The last column explains it: the hound came no closer than 3.4 units, and its bite reaches 1.1.

Do the sum. The bot walks 5 units per second and steps back at 70 percent of that as soon as an enemy is closer than 4 units: `5 * 0.7 = 3.5`. The hound runs at 3.6. The gap shrinks by `3.6 - 3.5 = 0.1` units per second. That is the **closing speed**. And the hound has 40 health, so the pistol needs 1.1 seconds. It dies on the way.

Is one number enough to repair it? We tried:

| Change | Cost on normal, pistol | Closest |
| --- | --- | --- |
| none | 0.0 | 3.4 |
| speed 3.6 to 6.0 | 0.0 | 1.2 |
| health 40 to 80, speed 6.0 | 0.0 | 0.8 |
| health 80, speed 6.0, and reach 0.4 to 1.3 in `enemy.c` | 5.8 | 0.8 |

With more speed the hound arrives, but it still bites into the air. An attack has a wind-up of 0.35 seconds, and in that time the player steps back `3.5 * 0.35 = 1.2` units. The bite forgives only 0.4. Three numbers would have to change together. Remember this when somebody says "make it a bit faster".

A word of care: the bot aims without a mistake and always steps back. A person in a narrow corridor will be bitten. The table says that the hound is harmless to a calm player in the open, and no more than that.

## Change one number

The brute has the same illness: it walks 2.4 units per second and hardly ever arrives. Here one number helps. Change the speed in `src/defs.c`:

```
-    [K_BRUTE] = {"enemy_brute", 160, 2.4f, 1.3f, 22, 1.2f, 0, 0.45f, 1.9f, 400},
+    [K_BRUTE] = {"enemy_brute", 160, 4.0f, 1.3f, 22, 1.2f, 0, 0.45f, 1.9f, 400},
```

Then run `make report` and compare the row of the brute in the first table:

```
enemy      easy  normal    hard   worst   hits  seconds  closest
brute       0.4     0.9     1.3      33    0.0      4.6      0.9   <- speed 2.4
brute       3.1     6.2     9.2      66    0.3      4.6      0.7   <- speed 3.0
brute       6.2    14.1    34.3      66    0.6      4.6      0.5   <- speed 4.0
```

All other rows stay the same. 4.0 looks good: the brute has become a threat. But a duel is not a game. With the report of `0xD5`, set to 100 whole campaigns on hard, we measured this:

| Speed of the brute | Campaigns won on hard | Deaths in level 5 |
| --- | --- | --- |
| 2.4 | 63 of 100 | 1 |
| 3.0 | 54 of 100 | 0 |
| 3.2 | 17 of 100 | 53 |
| 4.0 | 23 of 100 | 48 |

At 3.0 the brute costs seven times as much as before in the duel, and the campaign stays playable. At 3.2, level five becomes a wall. A small step can fall off a cliff. Test a change where it will be used. Then put 2.4 back.

## The code

```
src/
  duel.h, duel.c      <- new: fights of one against one
  ...                 <- the finished game, unchanged
tools/
  enemy_report.c      <- new: prints the tables
tests/
  duel_test.c         <- new: checks the duels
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
// src/duel.h
#ifndef DUEL_H
#define DUEL_H

#include "sim.h"

// Fights averaged for one line of the table.
#define DUEL_RUNS 25

/**
 * @brief What the player carries into a duel
 */
typedef enum {
  KIT_PISTOL, // Only the weapon of a new game.
  KIT_ALL,    // All four weapons, the bot chooses.
  KIT_COUNT,  // Number of kits.
} kit_t;

/**
 * @brief Where the player starts: the free strip along the west wall
 */
extern const Vector2 DUEL_HERE;

/**
 * @brief Corners of the field in which the enemy starts, 5 to 10 units away
 */
extern const Vector2 DUEL_MIN, DUEL_MAX;

/**
 * @brief Averages over DUEL_RUNS fights
 */
typedef struct {
  float cost;    // Health lost, may be more than 100.
  float worst;   // Health lost in the worst fight.
  float hits;    // Steps in which the player was hurt.
  float seconds; // Length of the fight.
  float closest; // Shortest distance between the two in any fight.
  int wins;      // Fights in which the enemy fell in time.
} duel_t;

/**
 * @brief Load the arena of level six without its things
 *
 * @param none
 * @return false when the map cannot be loaded
 */
bool duel_open(void);

/**
 * @brief Let the bot fight one enemy, DUEL_RUNS times
 *
 * Lost health is counted and given back at once, so a fight never ends early.
 *
 * @param kind enemy
 * @param skill 0 easy, 1 normal, 2 hard
 * @param kit weapons
 * @return averages
 */
duel_t duel_fight(kind_t kind, int skill, kit_t kit);

#endif // DUEL_H
```

```c
// src/duel.c
#include "duel.h"
#include "bot.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// Map with the largest open floor.
#define DUEL_MAP "assets/maps/level6.json"
// Longest fight in steps: two minutes.
#define DUEL_STEPS 7200
// Longer than any distance in the arena.
#define FAR 1000.0f
// Rounds of each kind, more than any fight uses.
#define PLENTY 10000
// First seed of every measurement, the same as in the game.
#define SEED 1993u

const Vector2 DUEL_HERE = {4.7f, 19.5f};
const Vector2 DUEL_MIN = {4.8f, 9.5f}, DUEL_MAX = {7.8f, 14.5f};

// The empty arena, the copy in use, and the player.
static sim_t arena, sim;
static bot_t bot;
// Generator of a fight, which goes on from fight to fight, and generator of
// the starting places, which are the same list for every enemy.
static rng_t chance, places;

bool duel_open(void) {
  bool loaded = sim_load(&arena, DUEL_MAP, 1);
  memset(arena.ents, 0, sizeof(arena.ents));
  arena.player.pos = DUEL_HERE, arena.player.yaw = 0.0f;
  for (int a = 0; a < AMMO_COUNT; ++a)
    arena.player.ammo[a] = PLENTY;
  return loaded;
}

/**
 * @brief Next starting place of the enemy
 *
 * @param none
 * @return point between DUEL_MIN and DUEL_MAX
 */
static Vector2 next_place(void) {
  float x = rng_float(&places), y = rng_float(&places);
  return (Vector2){DUEL_MIN.x + x * (DUEL_MAX.x - DUEL_MIN.x),
                   DUEL_MIN.y + y * (DUEL_MAX.y - DUEL_MIN.y)};
}

/**
 * @brief Set up one fight
 *
 * @param kind enemy
 * @param skill difficulty
 * @param kit weapons
 * @return none
 */
static void prepare(kind_t kind, int skill, kit_t kit) {
  sim = arena, memset(&bot, 0, sizeof(bot));
  sim.skill = skill, sim.rng = chance;
  for (int w = WEAPON_SHOTGUN; w < WEAPON_COUNT; ++w)
    sim.player.owned[w] = kit == KIT_ALL;
  sim.ents[0] = (ent_t){.kind = kind, .hp = KINDS[kind].hp, .awake = true};
  sim.ents[0].pos = next_place();
}

/**
 * @brief Whether the enemy or one of its fireballs can still hurt
 *
 * @param none
 * @return true while the fight goes on
 */
static bool danger(void) {
  bool any = !sim.ents[0].dead;
  for (int i = 1; i < ENT_MAX; ++i)
    any |= sim.ents[i].kind == K_FIREBALL;
  return any;
}

/**
 * @brief Shorter of a distance and the gap between the two fighters
 *
 * @param closest shortest gap so far
 * @return shortest gap
 */
static float gap(float closest) {
  return fminf(closest, Vector2Distance(sim.player.pos, sim.ents[0].pos));
}

/**
 * @brief Play one step and give lost health back
 *
 * @param d sums of this fight
 * @return none
 */
static void step(duel_t *d) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  d->cost += HEALTH_MAX - sim.player.health.hp;
  d->hits += (sim.events & EV_HURT) != 0;
  sim.player.health.hp = HEALTH_MAX, d->closest = gap(d->closest);
}

/**
 * @brief Play one fight to its end
 *
 * @param none
 * @return sums of this fight
 */
static duel_t one_fight(void) {
  duel_t d = {.closest = FAR};
  while (sim.tick < DUEL_STEPS && danger())
    step(&d);
  d.seconds = (float)sim.tick * SIM_DT, d.wins = sim.ents[0].dead;
  return chance = sim.rng, d;
}

/**
 * @brief Add one fight to the averages
 *
 * @param sum averages so far
 * @param d one fight
 * @return none
 */
static void add(duel_t *sum, duel_t d) {
  sum->cost += d.cost / DUEL_RUNS, sum->hits += d.hits / DUEL_RUNS;
  sum->seconds += d.seconds / DUEL_RUNS, sum->wins += d.wins;
  sum->worst = fmaxf(sum->worst, d.cost);
  sum->closest = fminf(sum->closest, d.closest);
}

duel_t duel_fight(kind_t kind, int skill, kit_t kit) {
  duel_t sum = {.closest = FAR};
  rng_seed(&chance, SEED), rng_seed(&places, SEED);
  for (int run = 0; run < DUEL_RUNS; ++run)
    prepare(kind, skill, kit), add(&sum, one_fight());
  return sum;
}
```

```c
// tools/enemy_report.c
#include "duel.h"
#include <stdio.h>

// Enemies in table order.
static const char *const NAMES[] = {"grunt", "hound",   "imp", "gunner",
                                    "brute", "warlock", "boss"};
// Titles of the two tables.
static const char *const TITLES[KIT_COUNT] = {"Pistol only", "All weapons"};

/**
 * @brief Print one enemy on the three difficulties
 *
 * @param k enemy
 * @param kit weapons
 * @return none
 */
static void print_enemy(kind_t k, kit_t kit) {
  duel_t d[3] = {duel_fight(k, 0, kit), duel_fight(k, 1, kit),
                 duel_fight(k, 2, kit)};
  printf("%-8s%7.1f%8.1f", NAMES[k - K_GRUNT], d[0].cost, d[1].cost);
  printf("%8.1f%8.0f%7.1f%9.1f%9.1f\n", d[2].cost, d[2].worst, d[1].hits,
         d[1].seconds, d[1].closest);
}

/**
 * @brief Print the table of one kit
 *
 * @param kit weapons
 * @return none
 */
static void print_kit(kit_t kit) {
  printf("%s: health lost in one duel, average of %d\n", TITLES[kit],
         DUEL_RUNS);
  printf("enemy      easy  normal    hard   worst   hits  seconds  closest\n");
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    print_enemy((kind_t)k, kit);
}

int main(void) {
  if (!duel_open())
    return 1;
  print_kit(KIT_PISTOL), printf("\n"), print_kit(KIT_ALL);
  return 0;
}
```

```c
// tests/duel_test.c
#include "duel.h"
#include "player.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Whether the player sees all four corners of the enemy's field
 *
 * @param s simulation with the arena
 * @param x place of the player from west to east
 * @return true when nothing stands in between
 */
static bool sees_field(const sim_t *s, float x) {
  Vector3 eye = {x, PLAYER_EYE, DUEL_HERE.y}, a = {DUEL_MIN.x, 1, DUEL_MIN.y},
          b = {DUEL_MAX.x, 1, DUEL_MIN.y}, c = {DUEL_MIN.x, 1, DUEL_MAX.y},
          d = {DUEL_MAX.x, 1, DUEL_MAX.y};
  const level_t *l = &s->level;
  return level_sees(l, eye, a) && level_sees(l, eye, b) &&
         level_sees(l, eye, c) && level_sees(l, eye, d);
}

/**
 * @brief Nothing blocks the view during the longest sidestep
 *
 * The bot walks 45 steps to one side, which is 3.75 units.
 *
 * @param none
 * @return none
 */
static void test_free_view(void) {
  static sim_t s;
  assert(sim_load(&s, "assets/maps/level6.json", 1));
  for (int i = 0; i <= 45; ++i)
    assert(sees_field(&s, DUEL_HERE.x + (float)i * PLAYER_SPEED * SIM_DT));
}

/**
 * @brief Every enemy falls, and a harder difficulty costs at least as much
 *
 * @param kit weapons
 * @return none
 */
static void check_kit(kit_t kit) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k) {
    duel_t d[3];
    for (int s = 0; s < 3; ++s)
      d[s] = duel_fight((kind_t)k, s, kit), assert(d[s].wins == DUEL_RUNS);
    assert(d[0].cost <= d[1].cost && d[1].cost <= d[2].cost);
  }
}

/**
 * @brief More health for the enemy and better weapons matter
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  duel_t grunt = duel_fight(K_GRUNT, 1, KIT_PISTOL);
  duel_t boss = duel_fight(K_BOSS, 1, KIT_PISTOL);
  assert(grunt.cost > 0.0f && grunt.worst >= grunt.cost);
  assert(boss.cost > 10.0f * grunt.cost && boss.seconds > 20.0f);
  assert(duel_fight(K_BOSS, 1, KIT_ALL).seconds < boss.seconds);
}

/**
 * @brief The finding of the chapter: the hound never comes within reach
 *
 * When this fails, the hound has become dangerous. Update the chapter then.
 *
 * @param none
 * @return none
 */
static void test_hound(void) {
  duel_t d = duel_fight(K_HOUND, 2, KIT_PISTOL);
  assert(d.cost == 0.0f && d.closest > KINDS[K_HOUND].range);
}

/**
 * @brief The same duel gives the same answer
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  duel_t a = duel_fight(K_GUNNER, 1, KIT_ALL);
  duel_fight(K_IMP, 2, KIT_PISTOL);
  duel_t b = duel_fight(K_GUNNER, 1, KIT_ALL);
  assert(a.cost == b.cost && a.seconds == b.seconds && a.hits == b.hits);
}

int main(void) {
  assert(duel_open());
  test_free_view(), check_kit(KIT_PISTOL), check_kit(KIT_ALL);
  test_order(), test_hound(), test_repeat();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD1-enemy-balance
make report
make test
make run
```

The report plays 1,050 duels: 7 enemies, 3 difficulties, 2 kits, 25 fights each. That takes about a second, because nothing is drawn. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `duel.h`

`kit_t` names the two sets of weapons. `duel_t` holds the results. `DUEL_HERE` is the place of the player, and `DUEL_MIN` and `DUEL_MAX` are two corners of the field in which the enemy starts. They are public, so that the test can check that nothing stands in the way.

### `duel_open`

Loads level six, removes all things, and places the player at (4.7, 19.5) with yaw 0, which looks north. Health is 100, armor is 0, and there are 10,000 rounds of everything.

### `next_place`

Draws two numbers from 0 to 1 and stretches them over the field. With `x = 0.5` the enemy stands at `4.8 + 0.5 * (7.8 - 4.8) = 6.3`. The generator `places` is separate from `chance`, which feeds the fight. A fight uses more or fewer random numbers, but the list of places stays the same for every enemy.

### `prepare`

Copies the empty arena, sets the difficulty, and gives the kit. The pistol is always owned, so the loop starts with the shotgun. The enemy is awake from the start. A sleeping enemy would measure how long the bot can sneak, not how the two fight.

### `danger`

A fight is over when the enemy lies on the floor and no fireball is left in the air. A warlock can hit you after its death. That hit belongs to the warlock.

### `gap`

The distance between the two, if it is shorter than the shortest so far.

### `step`

One step of the real game. Then the lost health is added to the cost and given back. If a hit left 94, the cost grows by `100 - 94 = 6`. `hits` counts the steps with the event `EV_HURT`.

### `one_fight`, `add` and `duel_fight`

`one_fight` loops until the danger is over or two minutes have passed. `add` puts 1/25 of each result into the averages, and keeps the largest cost and the shortest gap as they are. `duel_fight` starts both generators from the same seed and plays the 25 fights.

### `enemy_report.c`

`print_enemy` measures one enemy on three difficulties and prints a row. `print_kit` prints a title and all seven rows. `main` does it for both kits.

## Under the hood

- **Why the seed starts again for every enemy.** Each cell of the table begins from the same state. You can delete a row or change the order, and the other rows keep their values. That makes two reports comparable line by line.
- **25 fights are few.** The brute with the pistol hit once in 25. With other luck it could have been none or three. For a rare event the average is a rough guess. Raise `DUEL_RUNS` when a decision depends on it.
- **The imp and the strong kit.** With all weapons the imp costs nothing but the fight lasts longer than with the pistol: 2.1 seconds on normal. With the shotgun in hand some pellets miss, as you saw in `0xD0`. But the bot steps aside in time from nearly every fireball. An enemy whose attack can be dodged gives small and uneven numbers.
- **A fireball is slow.** It flies 7 units per second for the imp and 10 for the warlock. From 7 units away that is one second or less to step aside. A gunner has no flight time at all, so sidesteps do not help against it. That is why the smallest hit, 5 damage, belongs to the enemy that costs the most against the pistol, apart from the boss.

## Testing

`make test` runs `tests/duel_test.c`:

- `test_free_view`: along the whole sidestep of 45 steps, `sees_field` finds all four corners of the enemy's field in plain sight. With the old spot beside the pillar this test fails.
- `check_kit`: every enemy falls in every fight, and hard costs at least as much as normal, and normal at least as much as easy
- `test_order`: the boss costs more than ten times as much as a grunt, and better weapons shorten the fight
- `test_hound`: states the finding that the hound never gets within reach. If you repair the hound, this test fails and reminds you to update the chapter.
- `test_repeat`: the same duel gives the same answer

## Common mistakes

- **A pillar in the arena.** Zeros are suspicious. Ask for the reason before you believe them; the column "closest" was added for that.
- **Letting the player die in the measurement.** Then every strong enemy costs 100.
- **Reading only the average.** One terrible fight in 25 disappears in it.
- **Judging with a perfect player.** The bot never panics. Use the table to compare enemies with each other.
- **Stopping after the duel.** The brute at 4.0 shows what happens then.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints the two tables shown here.
- You can explain why the hound costs nothing, with the closing speed.
- You can explain why "worst" and "average" of the brute are so far apart.
- The brute walks at 2.4 again.

## Exercises

1. Set `DUEL_RUNS` to 100 and run the report. Which values move, and which stay?
2. Let the player start with 100 armor. What do you expect for the gunner?
3. Give the hound 80 health, a speed of 6.0, and in `enemy.c` change the `0.4f` in `reaches` to `1.3f`. What does the report say?
4. Rank the enemies by cost per second of fighting, on normal with the pistol.

## Answers

1. On normal, the gunner against all weapons moves from 6.2 to 4.7, the imp against the pistol from 4.4 to 3.7, and the grunt against all weapons from 1.4 to 0.8. The gunner against the pistol stays at 9.2 and the hound at 0. The order of the enemies does not change. So 25 fights are enough to rank them, but the digit after the point is not to be trusted.
2. Set `arena.player.health.armor = 100` in `duel_open`, and give the armor back in `step` like the health. Armor takes half of each hit as long as it lasts, so all costs are cut in half.
3. With the pistol the hound costs 2.9, 5.8 and 8.6, and its worst fight on hard costs 14. With all weapons it still costs 0, because it dies after 1.1 seconds. In 100 campaigns on hard the bot won 56, close to the 63 of the unchanged game.
4. Divide "normal" by "seconds": boss `147.6 / 26.8 = 5.5`, gunner `9.2 / 1.8 = 5.1`, grunt `3.1 / 0.8 = 3.9`, imp 2.2, warlock 1.7, brute 0.2, hound 0. While it stands, a gunner is almost as dangerous as the boss.

## What you learned

- A fair comparison gives every enemy the same place, the same start and the same opponent.
- An average needs a worst case beside it.
- An enemy that cannot arrive is harmless, however strong its bite.
- One number is sometimes not enough, and one step too far can break a level.
- Measure a change in the duel first, then in the whole game.

## Next

[Lesson 0xD2 - Ammo Balance](chapter-0xD2-ammo-balance.md): every fight costs ammunition, too. We count each round that is found and fired.
