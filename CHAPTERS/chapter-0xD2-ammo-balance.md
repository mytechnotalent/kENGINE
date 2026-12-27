# Lesson 0xD2 - Ammo Balance

> **Before you start:** [Lesson 0xD1 - Enemy Balance](chapter-0xD1-enemy-balance.md)
>
> **Goal:** find out if the levels hold the right amount of ammunition. A report counts every round that lies in a level, every round the bot takes, and every round it fires. It does this for a new player in each level and for a player who keeps everything from the levels before.
>
> **Files:** [`lessons/0xD2-ammo-balance/`](../lessons/0xD2-ammo-balance/)

By the end you will be able to explain supply and demand in a level, why a fresh and a carried player need separate tables, and why too much ammunition is a problem, too.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- `0xC7` (campaign flow): what is carried from level to level
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| supply | what a level offers |
| demand | what a level asks for |
| round | one unit of ammunition: a bullet, a shell or a rocket |
| cap | the largest amount a player can carry: 200 bullets, 50 shells, 30 rockets |
| fresh player | someone who starts the level with 50 bullets, the pistol and nothing else |
| carried player | someone who brings everything from the last level |
| cover | how many times over the rounds on offer are enough |
| bookkeeping | writing down what comes in and what goes out, so that the sum fits |
| scarce | so rare that you have to think about using it |

## Two players, two problems

Two people enter level five. The first one starts right there, as a tester does, and owns 50 bullets. The second one played through levels one to four and owns 200 bullets, 47 shells and 9 rockets. The same level must work for both.

- For the **fresh player** the question is: can the level be won with what lies in it? Too little means a dead end.
- For the **carried player** the question is: does any box still matter? Too much means that nobody looks for ammunition, and nobody chooses a weapon with care.

A designer usually tests one of them and forgets the other. The report prints both.

## Counting rounds

We never look into the rules to see what is taken. We compare the player before and after each step. That is bookkeeping:

```
rounds after = rounds before + found - used
found        = rounds after - rounds before + used
```

The event `EV_SHOT` tells us that one round was used. Suppose the player has 80 bullets, fires one, and walks over a box of 20 in the same step. After it there are 99. So `99 - 80 + 1 = 20` were found. Without the "+ 1" we would have written 19.

One more trap: a player with 190 bullets who takes a box of 20 ends at 200. The report counts 10 found, because 10 were wasted at the cap. That is why "found" can be smaller than "placed" even if every box is gone.

## Reading the tables

This is level five, first for the fresh and then for the carried player:

```
level ammo     start placed found  used left  cover
    5 bullets     50    120   120    39  131    4.4
    5 shells       0     40    40    33    7    1.2
    5 rockets      0     14    14     5    9    2.8

    5 bullets    200    120    49    49  200    6.5
    5 shells      47     40    16    17   46    5.1
    5 rockets      9     14     8    17    0    1.4
```

**Cover** is `(start + placed) / used`. For the shells of the fresh player: `(0 + 40) / 33 = 1.2`. That is tight, and it should be: shells are the best tool for the brutes in this level. Bullets have a cover of 4.4 and serve as the safety net.

The second kind of table compares damage with health. For each level, `make report` adds the health of all enemies and the damage of all rounds, if every one hit:

```
level  enemy health  damage on offer  ratio
    1           275             2592    9.4
    2           555             3600    6.5
    3           955             4176    4.4
    4          1345             5844    4.3
    5          1825             5820    3.2
    6          1120             5556    5.0
```

This is the fresh player. The ratio falls from 9.4 to 3.2 and rises again for the last guard. Nobody hits with every round, so a ratio of 2 would be thin and below 1 the level could not be won with guns. The lowest is 3.2. **The first question is answered: a new player can win every level.**

Now the carried player. The bullets at the entrance of the six levels are 50, 80, 109, 186, 200, 200. From level five on the pocket is full. In level six the cover is 20. The bot leaves the level with as many bullets as it brought. **The second answer is bad: from level four on, bullets mean nothing.** The only scarce ammunition is rockets, with a cover between 1.4 and 2.0.

## Change one number

A box holds 20 bullets. Try 10. In `src/defs.c`:

```
-    [K_BULLETS] = {"item_bullets", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 20},
+    [K_BULLETS] = {"item_bullets", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 10},
```

Run the report and compare the bullets at the entrance of each level, and the tightest cover of the fresh player:

| Bullets in a box | Carried player, start of level 1 to 6 | Fresh player, level 5 |
| --- | --- | --- |
| 20 | 50, 80, 109, 186, 200, 200 | 4.4 |
| 10 | 50, 60, 69, 116, 132, 183 | 3.3 |
| 5 | 50, 50, 49, 81, 77, 108 | 2.8 |

With 10 the pocket still fills up, only later. With 5 the number stays near 100, half of the cap, and the fresh player still has 2.8 times what the bot fires. The table points to 5.

That is a large cut, and the bot hits more often than you do. A person who misses half of the shots needs twice the bullets, and `2.8 / 2 = 1.4` is still enough. This is how a cover becomes a decision. Put 20 back when you are done; the wish goes on the list for `0xD7`.

## The code

```
src/
  supply.h, supply.c   <- new: counts rounds
  ...                  <- the finished game, unchanged
tools/
  ammo_report.c        <- new: prints the tables
tests/
  supply_test.c        <- new: checks the books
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
// src/supply.h
#ifndef SUPPLY_H
#define SUPPLY_H

#include "campaign.h"
#include "sim.h"

/**
 * @brief One kind of ammunition during one level
 */
typedef struct {
  int start;  // Rounds at the entrance.
  int placed; // Rounds that lie in the level, weapons included.
  int found;  // Rounds that the bot could take.
  int used;   // Rounds that the bot fired.
  int left;   // Rounds at the exit.
} rounds_t;

/**
 * @brief All ammunition during one level
 */
typedef struct {
  rounds_t ammo[AMMO_COUNT]; // By kind.
  float need;                // Health of all enemies together.
  float have;                // Damage in start and placed, if all hits.
  int empty;                 // Pulls of the trigger without a round.
  bool done;                 // Whether the bot reached the exit.
} supply_t;

/**
 * @brief Play all levels and count every round
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @param fresh true starts every level with a new player, false carries on
 * @param out one entry per level
 * @return true when every level was finished
 */
bool supply_campaign(int skill, bool fresh, supply_t out[CAMPAIGN_COUNT]);

/**
 * @brief How many times over the rounds on offer cover the rounds used
 *
 * @param r one kind of ammunition
 * @return start and placed divided by used, 0 when none was used
 */
float supply_cover(const rounds_t *r);

#endif // SUPPLY_H
```

```c
// src/supply.c
#include "supply.h"
#include "bot.h"
#include "flow.h"
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000

// Damage of one round if everything hits: pistol, shotgun, launcher.
static const weapon_id_t BEST[AMMO_COUNT] = {WEAPON_PISTOL, WEAPON_SHOTGUN,
                                             WEAPON_LAUNCHER};
// The level in play and its player.
static sim_t sim;
static bot_t bot;

/**
 * @brief Kind of ammunition inside an item
 *
 * @param k item kind
 * @return ammunition, AMMO_COUNT when the item holds none
 */
static ammo_t inside(kind_t k) {
  if (k >= K_BULLETS && k <= K_ROCKETS)
    return (ammo_t)(k - K_BULLETS);
  if (k >= K_SHOTGUN && k <= K_LAUNCHER)
    return WEAPONS[WEAPON_SHOTGUN + k - K_SHOTGUN].ammo;
  return AMMO_COUNT;
}

/**
 * @brief Count one thing of the level as demand or as supply
 *
 * @param s counters
 * @param e thing
 * @return none
 */
static void survey_one(supply_t *s, const ent_t *e) {
  ammo_t a = inside(e->kind);
  s->need += kind_is_enemy(e->kind) ? e->hp : 0.0f;
  if (a < AMMO_COUNT)
    s->ammo[a].placed += KINDS[e->kind].amount;
}

/**
 * @brief Book the rounds at the entrance and the damage on offer
 *
 * @param s counters, placed is known already
 * @param a ammunition
 * @return none
 */
static void take_stock(supply_t *s, int a) {
  const weapon_def_t *w = &WEAPONS[BEST[a]];
  s->ammo[a].start = sim.player.ammo[a];
  int pellets = (s->ammo[a].start + s->ammo[a].placed) * w->pellets;
  s->have += (float)pellets * w->damage;
}

/**
 * @brief Count what the level asks for and what it offers
 *
 * @param s counters, all zero before
 * @return none
 */
static void survey(supply_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    survey_one(s, &sim.ents[i]);
  for (int a = 0; a < AMMO_COUNT; ++a)
    take_stock(s, a);
}

/**
 * @brief Book the rounds that came and went in one step
 *
 * A fired round is known from the event, so the rest of the change was found.
 *
 * @param s counters
 * @param before rounds before the step
 * @return none
 */
static void book(supply_t *s, const int before[AMMO_COUNT]) {
  rounds_t *hand = &s->ammo[WEAPONS[sim.player.weapon].ammo];
  if (sim.events & EV_SHOT)
    ++hand->used, ++hand->found;
  for (int a = 0; a < AMMO_COUNT; ++a)
    s->ammo[a].found += sim.player.ammo[a] - before[a];
  s->empty += (sim.events & EV_EMPTY) != 0;
}

/**
 * @brief Play one step
 *
 * @param s counters
 * @return none
 */
static void step(supply_t *s) {
  int before[AMMO_COUNT];
  memcpy(before, sim.player.ammo, sizeof(before));
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c), book(s, before);
}

/**
 * @brief Play one level that is already loaded
 *
 * @param s counters to fill
 * @return none
 */
static void play(supply_t *s) {
  memset(s, 0, sizeof(*s)), memset(&bot, 0, sizeof(bot)), survey(s);
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(s);
  for (int a = 0; a < AMMO_COUNT; ++a)
    s->ammo[a].left = sim.player.ammo[a];
  s->done = sim.status == SIM_DONE;
}

/**
 * @brief Load the next level
 *
 * @param f run
 * @param fresh true takes away what was carried
 * @return false when the campaign is over
 */
static bool enter(flow_t *f, bool fresh) {
  f->carrying = f->carrying && !fresh;
  return flow_enter(f, &sim);
}

bool supply_campaign(int skill, bool fresh, supply_t out[CAMPAIGN_COUNT]) {
  flow_t f;
  bool all = true;
  for (flow_new(&f, skill); enter(&f, fresh); flow_finish(&f, &sim))
    play(&out[f.level]), all = all && out[f.level].done;
  return all && f.level == CAMPAIGN_COUNT;
}

float supply_cover(const rounds_t *r) {
  return r->used > 0 ? (float)(r->start + r->placed) / (float)r->used : 0.0f;
}
```

```c
// tools/ammo_report.c
#include "supply.h"
#include <stdio.h>

// Short names of the ammunition.
static const char *const NAMES[AMMO_COUNT] = {"bullets", "shells", "rockets"};

/**
 * @brief Print one kind of ammunition of one level
 *
 * @param level level number from 1
 * @param a ammunition
 * @param r counters
 * @return none
 */
static void print_rounds(int level, int a, const rounds_t *r) {
  printf("%5d %-8s%6d%7d%6d%6d%5d%7.1f\n", level, NAMES[a], r->start, r->placed,
         r->found, r->used, r->left, supply_cover(r));
}

/**
 * @brief Print the damage on offer against the health of the enemies
 *
 * @param s one entry per level
 * @return none
 */
static void print_damage(const supply_t *s) {
  printf("level  enemy health  damage on offer  ratio\n");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    printf("%5d%14.0f%17.0f%7.1f\n", i + 1, s[i].need, s[i].have,
           s[i].have / s[i].need);
}

/**
 * @brief Print both tables for one kind of player
 *
 * @param title text above the tables
 * @param fresh true for a new player in every level
 * @return none
 */
static void print_campaign(const char *title, bool fresh) {
  static supply_t s[CAMPAIGN_COUNT];
  printf("%s, normal%s\n", title, supply_campaign(1, fresh, s) ? "" : ", LOST");
  printf("level ammo     start placed found  used left  cover\n");
  for (int i = 0; i < CAMPAIGN_COUNT * AMMO_COUNT; ++i)
    print_rounds(i / 3 + 1, i % 3, &s[i / 3].ammo[i % 3]);
  print_damage(s);
}

int main(void) {
  print_campaign("Fresh player", true), printf("\n");
  print_campaign("Carried player", false);
  return 0;
}
```

```c
// tests/supply_test.c
#include "supply.h"
#include <assert.h>

// One campaign with new players and one with a carried player.
static supply_t fresh[CAMPAIGN_COUNT], carried[CAMPAIGN_COUNT];

/**
 * @brief No round appears or vanishes in the books
 *
 * @param s campaign
 * @return none
 */
static void check_books(const supply_t *s) {
  for (int i = 0; i < CAMPAIGN_COUNT * AMMO_COUNT; ++i) {
    const rounds_t *r = &s[i / AMMO_COUNT].ammo[i % AMMO_COUNT];
    assert(r->start + r->found - r->used == r->left);
    assert(r->found >= 0 && r->found <= r->placed && r->used >= 0);
    assert(r->left >= 0 && r->left <= AMMO_MAX[i % AMMO_COUNT]);
  }
}

/**
 * @brief A new player has 50 bullets, a carried one what was left
 *
 * @param none
 * @return none
 */
static void test_start(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(fresh[i].ammo[AMMO_BULLETS].start == 50);
  for (int i = 1; i < CAMPAIGN_COUNT; ++i)
    for (int a = 0; a < AMMO_COUNT; ++a)
      assert(carried[i].ammo[a].start == carried[i - 1].ammo[a].left);
}

/**
 * @brief The level itself is the same for both players
 *
 * @param none
 * @return none
 */
static void test_placed(void) {
  assert(fresh[0].ammo[AMMO_BULLETS].placed == 40);
  assert(fresh[0].ammo[AMMO_SHELLS].placed == 24 && fresh[0].need == 275.0f);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    for (int a = 0; a < AMMO_COUNT; ++a)
      assert(fresh[i].ammo[a].placed == carried[i].ammo[a].placed);
}

/**
 * @brief Nobody runs dry: the levels offer at least twice the damage needed
 *
 * @param none
 * @return none
 */
static void test_enough(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    assert(fresh[i].empty == 0 && carried[i].empty == 0);
    assert(fresh[i].have > 2.0f * fresh[i].need);
  }
}

/**
 * @brief The finding of the chapter: bullets are at the cap before level five
 *
 * When this fails, bullets have become scarcer. Update the chapter then.
 *
 * @param none
 * @return none
 */
static void test_too_many(void) {
  assert(carried[4].ammo[AMMO_BULLETS].start == AMMO_MAX[AMMO_BULLETS]);
  assert(carried[5].ammo[AMMO_BULLETS].start == AMMO_MAX[AMMO_BULLETS]);
}

/**
 * @brief The cover is a plain division that survives a zero
 *
 * @param none
 * @return none
 */
static void test_cover(void) {
  assert(supply_cover(&(rounds_t){.start = 10, .placed = 20, .used = 10}) == 3);
  assert(supply_cover(&(rounds_t){.start = 10}) == 0.0f);
}

int main(void) {
  assert(supply_campaign(1, true, fresh) && supply_campaign(1, false, carried));
  check_books(fresh), check_books(carried);
  test_start(), test_placed(), test_enough(), test_too_many(), test_cover();
  assert(supply_campaign(0, true, fresh) && supply_campaign(2, true, carried));
  check_books(fresh), check_books(carried);
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD2-ammo-balance
make report
make test
make run
```

The report plays the campaign twice on normal and prints four tables. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `supply.h`

`rounds_t` is one line of the books: start, placed, found, used, left. `supply_t` holds one such line for each kind of ammunition, plus the health of all enemies, the damage on offer, the clicks of an empty weapon, and whether the exit was reached.

### `inside`

Which ammunition is in an item? A box of shells holds shells. A shotgun on the floor holds shells, too, because every weapon comes loaded. For anything else the answer is `AMMO_COUNT`, which stands for "none".

### `survey_one`

Looks at one thing before the level starts. An enemy adds its health to `need`. An item with ammunition adds its amount to `placed`. The amounts come from `KINDS`, so your change of 20 to 10 arrives here without any work.

### `take_stock`

Writes down the rounds at the entrance and turns rounds into damage. Take 24 shells in level one: `24 * 7 pellets * 9 = 1512`. The 90 bullets add `90 * 12 = 1080`. Together `2592`, the first number in the column "damage on offer".

### `survey`

Runs over all things, then over the three kinds of ammunition. The order matters: `take_stock` needs `placed`.

### `book`

The bookkeeping from above. `hand` points to the line of the weapon in hand. After a shot, both `used` and `found` grow by one. Then the change of the pocket is added to `found`. A shot without a find gives `+1` and then `-1`, which leaves `found` as it was.

### `step` and `play`

`step` keeps a copy of the pocket, plays one step and calls `book`. `play` clears the counters, surveys the level, and repeats `step` until the level ends or ten minutes are over.

### `enter` and `supply_campaign`

`enter` loads the next level. For a fresh player it first sets `carrying` to false, so that `flow_enter` hands over nothing. `supply_campaign` runs through all levels with the same `flow` functions as the game.

### `supply_cover`

`(80 + 40) / 11 = 10.9` for the bullets of the carried player in level two. If nothing was used, the answer is 0. That is not a true cover, but it is a number that can be printed, and "used" stands next to it.

### `ammo_report.c`

`print_rounds` prints one line, `print_damage` the short table, and `print_campaign` both for one kind of player. The loop runs over 18 lines: `i / 3` is the level and `i % 3` the ammunition.

## Under the hood

- **The bot decides what is used.** It takes the shotgun when an enemy is closer than 8 units and the launcher for big enemies. A person who loves the chaingun has other numbers. The report answers: is there enough for one sensible way to play?
- **A box can be left behind.** An item is refused when the pocket is full. It stays on the floor, and the player can come back for it. The bot only walks to an item if there is room for at least one round.
- **Health is not the same as demand.** A brute with 160 health needs three shells, which do `3 * 63 = 189` damage. The rest is wasted. That is why the ratio should be well above 1.
- **Cap or box?** You could also lower `AMMO_MAX` from 200 to 100. Then the carried player starts levels three to six with exactly 100, which is again a full pocket. A lower cap hides the problem. A smaller box solves it.
- **A surprise from `0xD5`.** We ran 100 campaigns on hard. With boxes of 20 the bot won 63, with boxes of 5 it won 82. Fewer bullets made the game easier for it. We did not find out why. One guess: it spends less time on the way to boxes that it does not need. A measurement can raise a new question, and an honest report says so.

## Testing

`make test` runs `tests/supply_test.c`:

- `check_books`: in all levels, for all ammunition, `start + found - used` equals `left`; nobody finds more than was placed or carries more than the cap
- `test_start`: a fresh player begins with 50 bullets, a carried one with what was left
- `test_placed`: level one holds 40 bullets and 24 shells against 275 health, and both players see the same level
- `test_enough`: no weapon ever clicks empty, and every level offers more than twice the damage it needs
- `test_too_many`: states the finding that the pocket is full before levels five and six; it fails when you repair it
- `test_cover`: the division, with and without a zero

The books are checked for normal, easy and hard. The first version of `supply_campaign` forgot to empty the pocket of the fresh player: both tables were equal. `test_start` catches that.

## Common mistakes

- **Counting boxes instead of rounds.** A box that is taken with 199 bullets gives one round.
- **Testing the carried player only.** The level then depends on luck in earlier levels.
- **Testing the fresh player only.** Then nobody notices that the pockets are full by level five.
- **Two equal tables.** If two measurements that should differ are the same, look for the bug in the measurement first.
- **A ratio near 1.** It assumes that nobody ever misses.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints four tables, and the last bullets line of the carried player has a cover of 20.0.
- You can work out the 2592 of level one on paper.
- You can explain why "found" is smaller than "placed" for the carried player.
- A box holds 20 bullets again.

## Exercises

1. Print the tables for hard instead of normal.
2. Lower the cap for bullets to 100. What happens to the carried player?
3. Work out the damage on offer for the fresh player in level three.
4. The fresh player in level six fires one shell and 14 rockets. Why?

## Answers

1. Replace the `1` in `supply_campaign(1, fresh, s)` in the tool by `2`. "Placed" and "enemy health" stay the same, because no difficulty changes the level. The fresh player in level three now fires 25 bullets instead of 11. The carried player still enters levels five and six with 200.
2. Change `AMMO_MAX` to `{100, 50, 30}`. The bullets at the entrances become 50, 80, 100, 100, 100, 100. The pocket is full even earlier, and "found" shrinks to 17 of 100 in level three. The waste grows.
3. 50 bullets at the start and 100 placed: `150 * 12 = 1800`. 32 shells: `32 * 63 = 2016`. 4 rockets: `4 * 90 = 360`. Together 4176, as in the table.
4. The boss is a big enemy, so `weapon_for` in `bot.c` prefers the launcher as long as there are rockets and the distance is more than 3 units.

## What you learned

- A level has a supply and a demand, and both can be counted.
- Found rounds follow from the change in the pocket and the shots.
- Test each level for a fresh and for a carried player.
- Full pockets are a balance problem, too: what is never scarce has no value.
- A cover below 1 is a dead end, and a cover of 20 is waste.

## Next

[Lesson 0xD3 - Pacing](chapter-0xD3-pacing.md): from numbers per level to time inside a level: when do you fight, when do you walk, and when is nothing happening?
