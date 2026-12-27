# Lesson 0xD3 - Pacing

> **Before you start:** [Lesson 0xD2 - Ammo Balance](chapter-0xD2-ammo-balance.md)
>
> **Goal:** see the rhythm of a level on one line. A program follows the bot through the campaign and writes one letter for every two seconds: F for a fight, w for walking, l for looking around. Under it stands the health. Next to it stand the longest quiet time and the par time from `campaign.c`.
>
> **Files:** [`lessons/0xD3-pacing/`](../lessons/0xD3-pacing/)

By the end you will be able to explain what pacing is, how a long recording becomes a short line, and why a single run is a sample and not the truth.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- `0xC7` (campaign flow): the par time on the tally screen
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| pacing | the order and length of exciting and calm parts |
| timeline | a picture of what happens when, from left to right |
| slice | a short piece of time that becomes one letter: 2 seconds here |
| quiet time | time without an enemy in sight |
| par time | the time a good run takes, shown at the end of a level |
| majority | the largest group in a vote |
| sample | one example out of many possible ones |
| tension | the feeling that something may happen soon |

## Why quiet is part of the plan

A level with fights from start to end is tiring. A level without fights is boring. Good levels change between the two: a fight, a walk with a view, a surprise, a rest with a medkit. This order is called **pacing**.

You feel pacing while you play, but you cannot see it. And after the tenth test run you do not feel it any more, because you know every corner. So we draw it.

In each step the player is in one of three moods:

| Mood | Letter | Rule |
| --- | --- | --- |
| fight | F | a living enemy is in plain sight |
| walk | w | nobody in sight, and the player moves |
| look | l | nobody in sight, and the player stands: turning, or waiting for a door |

"In plain sight" is the same test that the bot and the enemies use: a straight line from the eyes to the chest that meets no wall.

## From thousands of steps to one line

Level five lasts 114 seconds. At 60 steps per second that is more than 6,800 moods. We cut the time into slices of two seconds, or 120 steps, and let each slice vote. If 70 steps were fights and 50 were walks, the letter is F. That gives 56 letters for the whole level:

```
One letter is 2 seconds: F fight, w walk, l look
1 The Gatehouse
  busy   wFFwwFwwwwwwFw
  health 99888888888879
2 The Cisterns
  busy   wFFFwwwwwwwFwwwwFwllwwwwFw
  health 99999999999999999999999999
3 The Foundry
  busy   wFFFFFFwwwwwwwwFFwFwllwwwwwFFFww
  health 99988888999999987999999999999888
4 The Archive
  busy   wwFFwwFwwwwwFFwwwwwFFFwwwwlFwwwwwFFFFwwwFFwwww
  health 8888888888888887799998888888888888888888877999
5 The Pit
  busy   wFFFFFwFFFlwwwwFFwwwwwwwFFwwwwwwwwwFFFwwwwwwwwlwwwwwFFww
  health 99999999999999999999999999999999999999999999999999999999
6 The Warden
  busy   wwFFFFFFFFwFFwwwwwwww
  health 999988654333366888888
```

The digits are the health in tens: 7 means 70 to 79. The 9 stands for 90 to 100.

Read level one aloud: a step, a fight, a short rest, a fight, a long walk, and one last fight near the exit. Level five starts with a long battle and has three longer walks after it. The health line of level six falls from 9 to 3 and climbs back: the only level in this run in which the bot was in real danger.

## The table, and what is wrong

```
Seconds per level, normal, carried player
level  fight  walk  look  total  par  par/t  quiet   at  lowest
    1      8    18     3     29   60   2.08   12.1   13      76
    2     13    33     6     53  105   2.00   12.8   34      90
    3     21    35     9     65  135   2.09   15.7   38      72
    4     26    60     7     94  175   1.87    9.6   13      77
    5     31    71    11    114  210   1.85   25.0   75      90
    6     17    24     3     44   90   2.07   18.2   25      37
```

"par/t" is the par time divided by the time of the bot. Six levels, and all ratios lie between 1.85 and 2.09. The bot knows the map, never stops to think and never looks at the walls. A person who does well may take about twice as long. The par times are **consistent**: no level is much stricter than another.

Two things are less good:

- **Level five has 25 seconds without an enemy**, from second 75 to second 100. It is the longest pause in the campaign, right before the finale.
- **Level five is too friendly in this run.** Its line in `campaign.c` promises "three keys, big fights", but the health never drops below 90, while it drops to 76 in level one.

But careful: this is one run. In `0xD7` we play ten campaigns on normal, and level five costs 47 health on average, about as much as levels three and four. The timeline shows you **where** to look. Averages tell you **if** it is true.

## Change one number

Every "l" is a moment of standing still, often in front of a door. How much of the campaign is waiting for doors? Doors move with 3 units per second. Double the speed in `src/mover.h`:

```
-#define DOOR_SPEED 3.0f
+#define DOOR_SPEED 6.0f
```

Run `make report`:

```
level  fight  walk  look  total  par  par/t  quiet   at  lowest
    1      8    17     2     27   60   2.21   11.0   12      83
    2     14    33     6     53  105   2.00   12.5   35      78
    3     20    41     7     69  135   1.97   17.7   39      75
    4     27    51     4     82  175   2.14   11.3    9      74
    5     32    60     5     97  210   2.16   22.2   27      66
    6     15    24     2     41   90   2.18   12.5   29      82
```

The column "look" fell from `3 + 6 + 9 + 7 + 11 + 3 = 39` seconds to `2 + 6 + 7 + 4 + 5 + 2 = 26`. That is the effect you wanted to see.

But other columns moved as well. Level three takes longer now, and the lowest health of level six went from 37 to 82. Did fast doors make the boss harmless? No. The bot arrived earlier at each fight, so the enemies stood elsewhere and the random numbers fell differently. From the first door on, it is another run. **Trust the column that your change acts on directly, and doubt the rest until you have more runs.**

Put 3 back afterwards. A slow door builds a little tension, and tension is worth 13 seconds.

## The code

```
src/
  pace.h, pace.c       <- new: moods, slices and quiet times
  ...                  <- the finished game, unchanged
tools/
  pacing_report.c      <- new: prints table and timelines
tests/
  pace_test.c          <- new: checks both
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
// src/pace.h
#ifndef PACE_H
#define PACE_H

#include "campaign.h"
#include "sim.h"

// Seconds behind one letter of the timeline.
#define PACE_SLICE 2
// Most letters in one timeline: ten minutes.
#define PACE_MAX 300

/**
 * @brief What the player is busy with
 */
typedef enum {
  PACE_FIGHT, // A living enemy is in sight.
  PACE_WALK,  // Nobody in sight, the feet move.
  PACE_LOOK,  // Nobody in sight, the feet rest: turning, waiting for a door.
  PACE_COUNT, // Number of moods.
} mood_t;

/**
 * @brief One level as a player lives through it
 */
typedef struct {
  float seconds[PACE_COUNT]; // Time spent in each mood.
  float total;               // Length of the level.
  float quiet;               // Longest time without an enemy in sight.
  float quiet_at;            // Second at which that time began.
  float low;                 // Lowest health.
  int slices;                // Letters used below.
  char mood[PACE_MAX + 1];   // F, w or l for each slice.
  char health[PACE_MAX + 1]; // Health in tens at the end of each slice, 0 to 9.
  bool done;                 // Whether the bot reached the exit.
} pace_t;

/**
 * @brief Play all levels with a carried player and draw their timelines
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @param out one entry per level
 * @return true when every level was finished
 */
bool pace_campaign(int skill, pace_t out[CAMPAIGN_COUNT]);

#endif // PACE_H
```

```c
// src/pace.c
#include "pace.h"
#include "bot.h"
#include "flow.h"
#include "player.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// Steps behind one letter.
#define SLICE_STEPS (PACE_SLICE * 60)
// Longest try for one level in steps, as long as the timeline.
#define LEVEL_STEPS (PACE_MAX * SLICE_STEPS)
// Height of an enemy's chest above its feet, as the bot sees it.
#define CHEST 0.9f
// Part of the full walking speed that counts as walking.
#define MOVING 0.25f

// Letter of each mood.
static const char LETTERS[PACE_COUNT] = {'F', 'w', 'l'};
// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Steps of each mood in the current slice, and steps since the last enemy.
static int votes[PACE_COUNT], calm;

/**
 * @brief Whether one thing is a living enemy in plain sight
 *
 * @param e thing
 * @return true when the player can see it
 */
static bool visible(const ent_t *e) {
  Vector3 chest = {e->pos.x, e->z + CHEST, e->pos.y};
  return kind_is_enemy(e->kind) && !e->dead &&
         level_sees(&sim.level, sim_eye(&sim), chest);
}

/**
 * @brief Whether any living enemy is in plain sight
 *
 * @param none
 * @return true when the player can see one
 */
static bool in_fight(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (visible(&sim.ents[i]))
      return true;
  return false;
}

/**
 * @brief Name what the player did in the last step
 *
 * @param before position before the step
 * @return mood
 */
static mood_t mood_of(Vector2 before) {
  float moved = Vector2Distance(before, sim.player.pos);
  if (in_fight())
    return PACE_FIGHT;
  return moved > MOVING * PLAYER_SPEED * SIM_DT ? PACE_WALK : PACE_LOOK;
}

/**
 * @brief Keep the longest time without an enemy
 *
 * @param p timeline
 * @param m mood of the last step
 * @return none
 */
static void note_quiet(pace_t *p, mood_t m) {
  calm = m == PACE_FIGHT ? 0 : calm + 1;
  if ((float)calm * SIM_DT <= p->quiet)
    return;
  p->quiet = (float)calm * SIM_DT;
  p->quiet_at = (float)(sim.tick - calm) * SIM_DT;
}

/**
 * @brief Mood with the most steps in the current slice
 *
 * @param none
 * @return mood, the earlier one on a tie
 */
static mood_t winner(void) {
  int best = PACE_FIGHT;
  for (int m = 1; m < PACE_COUNT; ++m)
    best = votes[m] > votes[best] ? m : best;
  return (mood_t)best;
}

/**
 * @brief Write one letter and one digit, then start a new slice
 *
 * @param p timeline
 * @return none
 */
static void close_slice(pace_t *p) {
  int tens = (int)(sim.player.health.hp / 10.0f);
  p->mood[p->slices] = LETTERS[winner()];
  p->health[p->slices++] = (char)('0' + (tens > 9 ? 9 : tens));
  memset(votes, 0, sizeof(votes));
}

/**
 * @brief Play one step and book it
 *
 * @param p timeline
 * @return none
 */
static void step(pace_t *p) {
  Vector2 before = sim.player.pos;
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  mood_t m = mood_of(before);
  p->seconds[m] += SIM_DT, ++votes[m], note_quiet(p, m);
  p->low = fminf(p->low, sim.player.health.hp);
}

/**
 * @brief Play one level that is already loaded
 *
 * @param p timeline to fill
 * @return none
 */
static void play(pace_t *p) {
  *p = (pace_t){.low = sim.player.health.hp}, calm = 0;
  memset(&bot, 0, sizeof(bot)), memset(votes, 0, sizeof(votes));
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(p), sim.tick % SLICE_STEPS == 0 ? close_slice(p) : (void)0;
  p->total = (float)sim.tick * SIM_DT, p->done = sim.status == SIM_DONE;
}

bool pace_campaign(int skill, pace_t out[CAMPAIGN_COUNT]) {
  flow_t f;
  bool all = true;
  for (flow_new(&f, skill); flow_enter(&f, &sim); flow_finish(&f, &sim))
    play(&out[f.level]), all = all && out[f.level].done;
  return all && f.level == CAMPAIGN_COUNT;
}
```

```c
// tools/pacing_report.c
#include "pace.h"
#include <stdio.h>

/**
 * @brief Print the numbers of one level
 *
 * @param i level number from 0
 * @param p timeline
 * @return none
 */
static void print_numbers(int i, const pace_t *p) {
  float par = (float)CAMPAIGN[i].par;
  printf("%5d%7.0f%6.0f%6.0f%7.0f%5.0f%7.2f%7.1f%5.0f%8.0f\n", i + 1,
         p->seconds[PACE_FIGHT], p->seconds[PACE_WALK], p->seconds[PACE_LOOK],
         p->total, par, par / p->total, p->quiet, p->quiet_at, p->low);
}

/**
 * @brief Print the two rows of one timeline
 *
 * @param i level number from 0
 * @param p timeline
 * @return none
 */
static void print_line(int i, const pace_t *p) {
  printf("%d %s\n", i + 1, CAMPAIGN[i].name);
  printf("  busy   %s\n  health %s\n", p->mood, p->health);
}

/**
 * @brief Print the table with one row per level
 *
 * @param p one entry per level
 * @return none
 */
static void print_table(const pace_t *p) {
  printf("Seconds per level, normal, carried player\n");
  printf("level  fight  walk  look  total  par  par/t  quiet   at  lowest\n");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    print_numbers(i, &p[i]);
}

/**
 * @brief Print the timelines
 *
 * @param p one entry per level
 * @return none
 */
static void print_lines(const pace_t *p) {
  printf("\nOne letter is %d seconds: F fight, w walk, l look\n", PACE_SLICE);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    print_line(i, &p[i]);
}

int main(void) {
  static pace_t p[CAMPAIGN_COUNT];
  bool done = pace_campaign(1, p);
  print_table(p), print_lines(p);
  return done ? 0 : 1;
}
```

```c
// tests/pace_test.c
#include "pace.h"
#include <assert.h>
#include <math.h>
#include <string.h>

// Two campaigns, to compare them.
static pace_t a[CAMPAIGN_COUNT], b[CAMPAIGN_COUNT];

/**
 * @brief The three moods fill the whole level
 *
 * @param p timeline
 * @return none
 */
static void check_sums(const pace_t *p) {
  float sum = 0.0f;
  for (int m = 0; m < PACE_COUNT; ++m)
    sum += p->seconds[m];
  assert(p->done && fabsf(sum - p->total) < 0.1f);
}

/**
 * @brief The longest quiet time fits into the level and into its quiet moods
 *
 * @param p timeline
 * @return none
 */
static void check_quiet(const pace_t *p) {
  assert(p->quiet > 0.0f && p->quiet_at >= 0.0f && p->quiet < 30.0f);
  assert(p->quiet_at + p->quiet <= p->total + 0.1f);
  assert(p->quiet <= p->seconds[PACE_WALK] + p->seconds[PACE_LOOK] + 0.1f);
}

/**
 * @brief Both rows have one sign for every two seconds
 *
 * @param p timeline
 * @return none
 */
static void check_rows(const pace_t *p) {
  assert(p->slices == (int)(p->total / PACE_SLICE + 0.001f));
  assert((int)strlen(p->mood) == p->slices);
  assert((int)strlen(p->health) == p->slices);
  assert((int)strspn(p->mood, "Fwl") == p->slices);
  assert((int)strspn(p->health, "0123456789") == p->slices);
  assert(strchr(p->mood, 'F') != NULL && strchr(p->mood, 'w') != NULL);
}

/**
 * @brief The digits never lie below the lowest health
 *
 * @param p timeline
 * @return none
 */
static void check_low(const pace_t *p) {
  assert(p->low > 0.0f && p->low <= 100.0f);
  for (int i = 0; i < p->slices; ++i)
    assert(p->health[i] - '0' >= (int)(p->low / 10.0f) || p->low > 90.0f);
}

/**
 * @brief The par leaves a person 1.5 to 2.5 times the time of the bot
 *
 * @param none
 * @return none
 */
static void test_par(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    float ratio = (float)CAMPAIGN[i].par / a[i].total;
    assert(ratio > 1.5f && ratio < 2.5f);
  }
}

/**
 * @brief Two campaigns from the same start are equal
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  assert(pace_campaign(1, b));
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(strcmp(a[i].mood, b[i].mood) == 0 && a[i].total == b[i].total);
}

int main(void) {
  assert(pace_campaign(1, a));
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    check_sums(&a[i]), check_quiet(&a[i]), check_rows(&a[i]), check_low(&a[i]);
  test_par(), test_repeat();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD3-pacing
make report
make test
make run
```

The report plays one campaign on normal with a carried player. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `pace.h`

`PACE_SLICE` is the length of a slice in seconds. `mood_t` lists the moods. `pace_t` holds everything about one level: seconds per mood, the total, the longest quiet time and when it began, the lowest health, and the two rows of letters and digits. The rows have one character more than `PACE_MAX`, for the zero that ends a string.

### `visible` and `in_fight`

`visible` looks at one thing: is it an enemy, is it alive, and does a straight line from the eyes to its chest meet nothing? `in_fight` asks this for every thing and stops at the first yes.

### `mood_of`

First the enemies, then the feet. A full step is `5 / 60 = 0.083` units. Whoever moves more than a quarter of that, 0.021 units, is walking. The limit is not zero, because the bot creeps the last bit up to a point.

### `note_quiet`

`calm` counts the steps since the last enemy was seen. An enemy in sight sets it back to 0. If the current pause is longer than the longest so far, it takes its place. The start is the current time minus the pause: at step 6,000 with `calm = 1500`, the pause began at `(6000 - 1500) / 60 = 75` seconds.

### `winner`

Counts the votes. With votes of 70, 50 and 0 the winner is 0, the fight. On a tie the earlier mood wins, because `>` is used and not `>=`. So a slice that is half fight counts as a fight.

### `close_slice`

Writes one letter and one digit. Health 87.5 gives `87.5 / 10 = 8.75`, cut to 8. Full health would give 10, which has two digits, so it becomes 9. Adding a small number to `'0'` gives the character of the digit. At the end the votes go back to zero.

### `step` and `play`

`step` remembers the position, plays one step, and books the mood three times: as seconds, as a vote and for the pause. `play` clears everything, repeats `step`, and closes a slice after every 120 steps. The last, unfinished slice gets no letter.

### `pace_campaign`

Runs all levels with the functions of `flow`, like the game does.

### `pacing_report.c`

`print_numbers` prints one row of the table, `print_line` the name of a level with its two rows. `print_table` and `print_lines` run over all levels.

## Under the hood

- **Voting loses short events.** An enemy that is seen for half a second and shot disappears in a slice of two seconds. The column "fight" still counts it. Table and timeline complete each other.
- **"Quiet" is about sight, not sound.** A hound behind the door can be heard, and the player may be tense although the letter is w. The simulation does not know what the player feels.
- **The rows are strings.** `p->mood` starts as all zeros, so after each letter there is always a zero that ends the text. `printf` can print it at any time.
- **Why no picture?** A row of letters can be pasted into a mail, compared with `diff`, and read by a test. It costs no drawing code.

## Testing

`make test` runs `tests/pace_test.c`:

- `check_sums`: the three moods add up to the length of the level
- `check_quiet`: the longest pause fits into the level and into its calm moods, and is shorter than 30 seconds
- `check_rows`: one letter and one digit for every full two seconds, and no other characters
- `check_low`: no digit lies below the lowest health
- `test_par`: every par time is 1.5 to 2.5 times the time of the bot
- `test_repeat`: a second campaign gives the same letters

If `note_quiet` forgets to go back to zero when an enemy appears, `check_quiet` fails.

## Common mistakes

- **Judging a level by its length.** Two minutes can be short or endless. Look at the changes between F and w.
- **Setting par times by hand.** Nobody guesses six of them consistently. Measure, then multiply.
- **Making a slice too long.** With ten seconds per letter every level reads "wwFw".
- **Believing one run.** The lowest health in level six was 37, then 82, and nobody had touched the boss.
- **Filling every pause.** A rest after a fight is a reward.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints the timelines shown here, letter by letter.
- You can point to the longest pause of level five in its row: letters 38 to 50.
- You can explain what 1.85 in the column "par/t" means.
- Doors move with 3 units per second again.

## Exercises

1. Print the campaign on hard. Which level gets closest to its par?
2. Let every level start with a new player.
3. Show short fights, too: write F as soon as a slice contains a quarter of fighting.
4. Work out a par time for a new level that the bot finishes in 80 seconds.

## Answers

1. Replace the `1` in `pace_campaign(1, p)` in the tool by `2`. Level three needs 86 seconds instead of 65, and its ratio falls to 1.58. The bot walks for 53 seconds instead of 35. In level six the health row shows a long line of ones: the lowest value is 19.
2. Set `f.carrying = false` after `flow_finish` in `pace_campaign`. The lowest health in levels three and four falls to 50. Weapons and armor from earlier levels are worth more than you may have thought.
3. In `winner`, begin with `if (votes[PACE_FIGHT] >= SLICE_STEPS / 4) return PACE_FIGHT;`. More letters turn into F. The table does not change, because it does not use the slices.
4. The six ratios lie around 2, so `80 * 2 = 160` seconds. Round it to a number that looks good on a screen.

## What you learned

- Pacing is the change between tension and rest.
- A vote per slice turns thousands of steps into one readable line.
- Par times are fair when their ratio to a measured run is the same everywhere.
- A changed number acts directly on one column. Everything after it is a new run.
- One run is a sample. Use it to find questions, not answers.

## Next

[Lesson 0xD4 - Secrets](chapter-0xD4-secrets.md): the calm parts are the best time to look for hidden rooms. We check that every secret can be found.
