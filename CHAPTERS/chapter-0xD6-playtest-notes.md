# Lesson 0xD6 - Playtest Notes

> **Before you start:** [Lesson 0xD5 - Difficulty Tuning](chapter-0xD5-difficulty-tuning.md)
>
> **Goal:** write a playtest log. Every important event of a run becomes one row in a file: a shot, a kill, a hit, an item. Then the file is read back, checked line by line, and turned into a summary. The file can be opened in any spreadsheet.
>
> **Files:** [`lessons/0xD6-playtest-notes/`](../lessons/0xD6-playtest-notes/)

By the end you will be able to explain what a CSV file is, how to read a file that somebody may have damaged, and how rows become a summary.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- `0x62` (Tiled maps): `file_read`, `file_write` and `text_lines` from `textfile.c`
- `clang-format` for the format check
- A spreadsheet program, if you want to look at the file in columns

## New words

| Word | Meaning |
| --- | --- |
| playtest | someone plays, and somebody else watches and takes notes |
| log | a list of events in the order they happened |
| CSV | comma-separated values: a text file with one row per line and commas between the columns |
| heading | the first line, with the names of the columns |
| parse | to turn text into values |
| round trip | writing something and reading it back, to see if it is still the same |
| summary | a few numbers that stand for many rows |
| buffer | a piece of memory in which text is collected |

## Watching without asking

A good playtest has one rule: do not help and do not ask during the game. Watch. But you cannot note 271 shots by hand. The game can.

The simulation already tells the rest of the program what happened in each step: `EV_SHOT`, `EV_KILL`, `EV_HURT` and so on. The sound effects live from it. We use the same events and write down four things for each: **when, where, what, and how the player was.**

These are the first rows of a run by the bot on hard:

```
level,tick,event,x,y,health,armor
1,1,start,2.58,16.50,100.0,0.0
1,59,pickup,6.34,15.14,100.0,0.0
1,135,shot,11.90,16.65,100.0,0.0
1,156,shot,10.38,16.23,100.0,0.0
1,184,shot,10.77,16.51,100.0,0.0
1,205,shot,12.29,16.78,100.0,0.0
1,205,kill,12.29,16.78,100.0,0.0
```

You can read it like a story. After one second the player picks up something. After `135 / 60 = 2.25` seconds comes the first shot. At step 205 a shot and a kill happen together, so they get two rows with the same number.

## From 499 rows to six

The whole run has 499 rows. Nobody wants to read them all. The report sums them up:

```
build/playtest.csv: 499 rows, 0 dropped
level seconds shots kills  hurt items  lowest  silence  worst hit
    1    26.0    11     8     4     8      73      5.7       9 at 14.8,14.5
    2    48.6    29    13     2    10      82      7.6       4 at 14.9, 7.7
    3    85.7    56    16    21    16      46      7.8       8 at 27.3,12.9
    4    93.0    62    16    11    18      66     10.8      11 at 19.1,19.3
    5   102.4    77    19     7    16      56      9.3      17 at  7.7,22.3
    6    47.2    36     4     6    16      19      4.4      14 at 15.3,25.8
Hard, finished
```

- **silence** is the longest time without any row. In `0xD3` we asked how long no enemy was in sight. Here we ask how long nothing happened at all.
- **worst hit** is the largest loss at once, and the place. In level five the bot lost 17 health at (7.7, 22.3). That is an exact place on the map. Open it in Tiled and look at what waits there.
- **kills** can be smaller than the number of enemies. Level five has 20 enemies, and the log shows 19 rows. The tally says that all 20 are dead. An event only says "at least one in this step", so two that fall together make one row.

The log has a limit, and it is better to know it. If you need exact numbers, take the tally of the simulation.

## Never trust a file

A program that reads a log cannot know who touched it. Someone may have opened the file in an editor, cut it in half, or sent the wrong one. So each row has to pass three gates:

1. **Seven values, no more and no fewer.** `1,60,shot,2,3,100` has six. `1,60,shot,2,3,100,0,9` has eight.
2. **A known word.** `dance` is no event.
3. **Possible numbers.** Level 9 does not exist, step -5 does not exist, and nobody has 900 health. `nan` is a special value that means "not a number", and it is refused, too.

A bad row is left out and **counted**. The report prints "0 dropped". If it printed 40, you would know that something is wrong with the file. To leave out rows silently would be the worst choice: the summary would look fine and be false.

If the heading is different, the whole file is refused. It is no log of ours.

## Change one number

The log makes two versions of the game easy to compare. Change the last factor of `SKILL_DAMAGE` in `src/player.c` from 1.5 to 1.25, as in `0xD5`, but keep the old file first:

```sh
make report
cp build/playtest.csv build/before.csv
# change the number, then
make report
diff build/before.csv build/playtest.csv | head
```

The summary after the change:

```
build/playtest.csv: 497 rows, 0 dropped
level seconds shots kills  hurt items  lowest  silence  worst hit
    1    26.0    11     8     4     8      78      5.7       8 at 14.8,14.5
    2    48.6    29    13     2    10      86      7.6       4 at 14.9, 7.7
    3    72.9    56    16    21    15      59      7.8       6 at 26.5,12.7
    4    93.0    62    16    11    18      66     10.8       9 at 19.1,19.3
    5   102.4    77    19     7    16      63      9.3      14 at  6.5,22.3
    6    46.9    36     4     6    15      32      7.4      11 at 16.7,25.6
```

Compare the column "lowest": `73, 82, 46, 66, 56, 19` became `78, 86, 59, 66, 63, 32`. The worst hit in level one fell from 9 to 8: `6 * 1.25 = 7.5`, printed without the digit after the point. Shots and kills are equal in all six levels, so the bot fought nearly the same fights. The time in level three fell from 85.7 to 72.9 seconds.

With two logs you can do more than compare averages: `diff` shows the first row in which the two runs part. Put 1.5 back when you are done.

## The code

```
src/
  playlog.h, playlog.c   <- new: rows, file, summary
  ...                    <- the finished game, unchanged
tools/
  playtest_report.c      <- new: records, writes, reads, sums up
tests/
  playlog_test.c         <- new: round trip and damaged files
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
// src/playlog.h
#ifndef PLAYLOG_H
#define PLAYLOG_H

#include "campaign.h"
#include "sim.h"

// Most rows in one log.
#define LOG_MAX 8192

/**
 * @brief Events worth a row, in the order of their names
 */
typedef enum {
  LOG_START,  // A level begins.
  LOG_SHOT,   // The player fired.
  LOG_EMPTY,  // The trigger clicked without a round.
  LOG_KILL,   // An enemy died.
  LOG_HURT,   // The player was hurt.
  LOG_PICKUP, // An item was taken.
  LOG_SECRET, // A secret was found.
  LOG_DENIED, // A door or the exit refused.
  LOG_EXIT,   // The level was finished.
  LOG_DEATH,  // The player died.
  LOG_COUNT,  // Number of events.
} log_event_t;

/**
 * @brief One row: what happened, when, where, and how the player was
 */
typedef struct {
  int level;         // Level number from 1.
  int tick;          // Step in the level, 60 per second.
  log_event_t event; // What happened.
  float x, y;        // Place of the player.
  float health;      // Health after the step.
  float armor;       // Armor after the step.
} log_row_t;

/**
 * @brief A whole playtest
 */
typedef struct {
  log_row_t rows[LOG_MAX]; // Rows in the order they happened.
  int count;               // Rows stored.
  int dropped;             // Rows that did not fit or could not be read.
} playlog_t;

/**
 * @brief One level as the log tells it
 */
typedef struct {
  int events[LOG_COUNT]; // How often each event happened.
  float seconds;         // Time of the last row.
  float low;             // Lowest health in any row.
  float silence;         // Longest time between two rows.
  float hurt_x, hurt_y;  // Place where one step cost the most health.
  float hurt_most;       // Health lost there since the row before.
} log_summary_t;

/**
 * @brief Name of an event in the file
 *
 * @param e event
 * @return lowercase word, "?" when out of range
 */
const char *playlog_name(int e);

/**
 * @brief Add the rows of one step
 *
 * Call it after every sim_tick, for a bot or for a person.
 *
 * @param g log
 * @param level level number from 1
 * @param s simulation after the step
 * @return none
 */
void playlog_note(playlog_t *g, int level, const sim_t *s);

/**
 * @brief Let the bot play the campaign and log it
 *
 * @param g log, emptied first
 * @param skill 0 easy, 1 normal, 2 hard
 * @return true when the campaign was finished
 */
bool playlog_record(playlog_t *g, int skill);

/**
 * @brief Write the log as a table with commas
 *
 * @param g log
 * @param path file
 * @return false when the file cannot be written
 */
bool playlog_write(const playlog_t *g, const char *path);

/**
 * @brief Read a log back
 *
 * A row that makes no sense is counted in dropped and left out.
 *
 * @param g log, emptied first
 * @param path file
 * @return false when the file is missing, too large, or has another heading
 */
bool playlog_read(playlog_t *g, const char *path);

/**
 * @brief Sum up the rows of one level
 *
 * @param g log
 * @param level level number from 1
 * @return summary, all zero when the level has no rows
 */
log_summary_t playlog_sum(const playlog_t *g, int level);

#endif // PLAYLOG_H
```

```c
// src/playlog.c
#include "playlog.h"
#include "bot.h"
#include "flow.h"
#include "textfile.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// Most characters in one row, and the largest log file in bytes.
#define ROW_MAX 80
#define FILE_MAX ((LOG_MAX + 2) * ROW_MAX)
// First line of every log file.
#define HEADING "level,tick,event,x,y,health,armor"

// Words in the file, in the order of log_event_t.
static const char *const NAMES[LOG_COUNT] = {
    "start",  "shot",   "empty",  "kill", "hurt",
    "pickup", "secret", "denied", "exit", "death"};
// Bits of the simulation behind the events, 0 for the ones it does not send.
static const unsigned BITS[LOG_COUNT] = {
    0,         EV_SHOT,   EV_EMPTY,  EV_KILL, EV_HURT,
    EV_PICKUP, EV_SECRET, EV_DENIED, 0,       0};
// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Text and lines of a file.
static char text[FILE_MAX];
static char *lines[LOG_MAX + 2];

const char *playlog_name(int e) {
  return e >= 0 && e < LOG_COUNT ? NAMES[e] : "?";
}

/**
 * @brief Append one row, or count it as dropped
 *
 * @param g log
 * @param r row
 * @return none
 */
static void append(playlog_t *g, log_row_t r) {
  if (g->count < LOG_MAX)
    g->rows[g->count++] = r;
  else
    ++g->dropped;
}

/**
 * @brief Whether an event happened in the last step
 *
 * @param s simulation after the step
 * @param e event
 * @return true when it belongs in the log
 */
static bool happened(const sim_t *s, log_event_t e) {
  if (e == LOG_START)
    return s->tick == 1;
  if (e == LOG_EXIT || e == LOG_DEATH)
    return s->status == (e == LOG_EXIT ? SIM_DONE : SIM_DEAD);
  return (s->events & BITS[e]) != 0;
}

void playlog_note(playlog_t *g, int level, const sim_t *s) {
  const player_t *p = &s->player;
  log_row_t r = {level,    s->tick,      LOG_START,      p->pos.x,
                 p->pos.y, p->health.hp, p->health.armor};
  for (int e = 0; e < LOG_COUNT; ++e)
    if (r.event = (log_event_t)e, happened(s, r.event))
      append(g, r);
}

/**
 * @brief Let the bot play the loaded level and log every step
 *
 * @param g log
 * @param level level number from 1
 * @return true when the exit was reached
 */
static bool play(playlog_t *g, int level) {
  memset(&bot, 0, sizeof(bot));
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS) {
    cmd_t c = bot_think(&bot, &sim);
    sim_tick(&sim, &c), playlog_note(g, level, &sim);
  }
  return sim.status == SIM_DONE;
}

bool playlog_record(playlog_t *g, int skill) {
  flow_t f;
  memset(g, 0, sizeof(*g)), flow_new(&f, skill);
  while (flow_enter(&f, &sim) && play(g, f.level + 1))
    flow_finish(&f, &sim);
  return f.level == CAMPAIGN_COUNT;
}

/**
 * @brief Write one row into the text
 *
 * @param at first free character, with room for ROW_MAX
 * @param r row
 * @return characters written
 */
static int print_row(char *at, const log_row_t *r) {
  int n =
      snprintf(at, ROW_MAX, "%d,%d,%s,%.2f,%.2f,%.1f,%.1f\n", r->level, r->tick,
               playlog_name(r->event), r->x, r->y, r->health, r->armor);
  return n < ROW_MAX ? n : ROW_MAX - 1;
}

bool playlog_write(const playlog_t *g, const char *path) {
  int n = snprintf(text, sizeof(text), "%s\n", HEADING);
  for (int i = 0; i < g->count; ++i)
    n += print_row(text + n, &g->rows[i]);
  return file_write(path, text);
}

/**
 * @brief Find an event by its word
 *
 * @param word word from the file
 * @return event, LOG_COUNT when unknown
 */
static log_event_t find_event(const char *word) {
  int e = 0;
  while (e < LOG_COUNT && strcmp(word, NAMES[e]) != 0)
    ++e;
  return (log_event_t)e;
}

/**
 * @brief Whether the numbers of a row are possible
 *
 * @param r row
 * @return false for a level, a step or an amount outside the game
 */
static bool sane(const log_row_t *r) {
  return r->level >= 1 && r->level <= CAMPAIGN_COUNT && r->tick >= 0 &&
         r->event < LOG_COUNT && r->health >= 0.0f && r->health <= HEALTH_MAX &&
         r->armor >= 0.0f && r->armor <= ARMOR_MAX && isfinite(r->x) &&
         isfinite(r->y);
}

/**
 * @brief Read one line of the file
 *
 * @param line text
 * @param r receives the row
 * @return false when a value is missing, too many, or impossible
 */
static bool parse(const char *line, log_row_t *r) {
  char word[12], more;
  int n = sscanf(line, "%d,%d,%11[a-z],%f,%f,%f,%f%c", &r->level, &r->tick,
                 word, &r->x, &r->y, &r->health, &r->armor, &more);
  r->event = n == 7 ? find_event(word) : LOG_COUNT;
  return n == 7 && sane(r);
}

/**
 * @brief Read a file and cut it into lines
 *
 * @param path file
 * @return number of lines, 0 when it is no log or too large
 */
static int read_lines(const char *path) {
  int size = file_read(path, text, FILE_MAX);
  bool whole = size > 0 && size < FILE_MAX - 1;
  int n = whole ? text_lines(text, lines, LOG_MAX + 2) : 0;
  return n > 0 && strcmp(lines[0], HEADING) == 0 ? n : 0;
}

bool playlog_read(playlog_t *g, const char *path) {
  log_row_t r;
  int n = read_lines(path);
  memset(g, 0, sizeof(*g));
  for (int i = 1; i < n; ++i)
    parse(lines[i], &r) ? append(g, r) : (void)++g->dropped;
  return n > 0;
}

/**
 * @brief Note the place when a step cost more health than any before
 *
 * @param u summary
 * @param r row of a hurt event
 * @param lost health lost since the row before
 * @return none
 */
static void note_hurt(log_summary_t *u, const log_row_t *r, float lost) {
  if (r->event == LOG_HURT && lost > u->hurt_most)
    u->hurt_most = lost, u->hurt_x = r->x, u->hurt_y = r->y;
}

/**
 * @brief Add one row to a summary
 *
 * @param u summary
 * @param r row
 * @param last row before it in the same level, or r itself
 * @return none
 */
static void add(log_summary_t *u, const log_row_t *r, const log_row_t *last) {
  float gap = (float)(r->tick - last->tick) * SIM_DT;
  u->low = r == last ? r->health : fminf(u->low, r->health);
  u->silence = fmaxf(u->silence, gap);
  u->seconds = (float)r->tick * SIM_DT, ++u->events[r->event];
  note_hurt(u, r, last->health - r->health);
}

log_summary_t playlog_sum(const playlog_t *g, int level) {
  log_summary_t u = {0};
  const log_row_t *last = NULL;
  for (const log_row_t *r = g->rows; r < g->rows + g->count; ++r)
    if (r->level == level)
      add(&u, r, last != NULL ? last : r), last = r;
  return u;
}
```

```c
// tools/playtest_report.c
#include "playlog.h"
#include <stdio.h>

// File between recording and reading.
#define LOG_FILE "build/playtest.csv"

// The log, once recorded and once read back.
static playlog_t playlog;

/**
 * @brief Print the summary of one level
 *
 * @param level level number from 1
 * @return none
 */
static void print_level(int level) {
  log_summary_t u = playlog_sum(&playlog, level);
  printf("%5d%8.1f%6d%6d%6d%6d%8.0f%9.1f", level, u.seconds, u.events[LOG_SHOT],
         u.events[LOG_KILL], u.events[LOG_HURT], u.events[LOG_PICKUP], u.low,
         u.silence);
  printf("%8.0f at %4.1f,%4.1f\n", u.hurt_most, u.hurt_x, u.hurt_y);
}

/**
 * @brief Print what the file holds
 *
 * @param none
 * @return none
 */
static void print_log(void) {
  printf("%s: %d rows, %d dropped\n", LOG_FILE, playlog.count, playlog.dropped);
  printf("level seconds shots kills  hurt items  lowest  silence  worst hit\n");
  for (int i = 1; i <= CAMPAIGN_COUNT; ++i)
    print_level(i);
}

int main(void) {
  bool done = playlog_record(&playlog, 2);
  if (!playlog_write(&playlog, LOG_FILE) || !playlog_read(&playlog, LOG_FILE))
    return 1;
  print_log(), printf("Hard, %s\n", done ? "finished" : "lost");
  return 0;
}
```

```c
// tests/playlog_test.c
#include "playlog.h"
#include "textfile.h"
#include <assert.h>
#include <math.h>
#include <string.h>

// File used by the tests, and the heading of every log.
#define PATH "build/test.csv"
#define HEADING "level,tick,event,x,y,health,armor\n"

// Three good rows, and one good row before eight bad ones.
static const char HAND[] = HEADING "1,60,shot,2.0,3.0,100,0\n"
                                   "1,120,hurt,4.0,5.0,91,0\n"
                                   "1,300,hurt,6.0,7.0,70,0\n";
static const char BAD[] = HEADING "1,60,shot,2,3,100,0\n"
                                  "1,60,shot,2,3,100\n"
                                  "1,60,shot,2,3,100,0,9\n"
                                  "1,60,dance,2,3,100,0\n"
                                  "9,60,shot,2,3,100,0\n"
                                  "1,-5,shot,2,3,100,0\n"
                                  "1,60,shot,nan,3,100,0\n"
                                  "1,60,shot,2,3,900,0\nhello\n";
// Enemies in each level.
static const int ENEMIES[CAMPAIGN_COUNT] = {8, 13, 16, 16, 20, 4};
// A recorded log and the same log read back.
static playlog_t out, in;

/**
 * @brief Whether a row survived the file
 *
 * The file keeps two digits of the place and one digit of the health.
 *
 * @param a row before
 * @param b row after
 * @return true when equal up to the rounding
 */
static bool same_row(const log_row_t *a, const log_row_t *b) {
  return a->level == b->level && a->tick == b->tick && a->event == b->event &&
         fabsf(a->x - b->x) < 0.006f && fabsf(a->y - b->y) < 0.006f &&
         fabsf(a->health - b->health) < 0.051f &&
         fabsf(a->armor - b->armor) < 0.051f;
}

/**
 * @brief A whole campaign goes into the file and comes back
 *
 * @param none
 * @return none
 */
static void test_round_trip(void) {
  assert(playlog_record(&out, 1) && out.count > 100 && out.dropped == 0);
  assert(playlog_write(&out, PATH) && playlog_read(&in, PATH));
  assert(in.count == out.count && in.dropped == 0);
  for (int i = 0; i < in.count; ++i)
    assert(same_row(&out.rows[i], &in.rows[i]));
}

/**
 * @brief The summary agrees with what the campaign contains
 *
 * @param none
 * @return none
 */
static void test_summary(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    log_summary_t u = playlog_sum(&in, i + 1);
    assert(u.events[LOG_KILL] > 0 && u.events[LOG_KILL] <= ENEMIES[i]);
    assert(u.events[LOG_START] == 1 && u.events[LOG_EXIT] == 1);
    assert(u.low > 0.0f && u.silence < u.seconds);
  }
}

/**
 * @brief Three rows written by hand, summed up by hand
 *
 * @param none
 * @return none
 */
static void test_by_hand(void) {
  assert(file_write(PATH, HAND) && playlog_read(&in, PATH) && in.count == 3);
  log_summary_t u = playlog_sum(&in, 1);
  assert(u.events[LOG_HURT] == 2 && u.low == 70.0f && u.hurt_most == 21.0f);
  assert(u.hurt_x == 6.0f && u.hurt_y == 7.0f);
  assert(playlog_sum(&in, 2).seconds == 0.0f);
  assert(fabsf(u.silence - 3.0f) < 0.001f && fabsf(u.seconds - 5) < 0.001f);
}

/**
 * @brief Rows without sense are counted and left out
 *
 * @param none
 * @return none
 */
static void test_bad_rows(void) {
  assert(file_write(PATH, BAD));
  assert(playlog_read(&in, PATH) && in.count == 1 && in.dropped == 8);
}

/**
 * @brief Files that are no log are refused
 *
 * @param none
 * @return none
 */
static void test_bad_files(void) {
  assert(!playlog_read(&in, "build/nothing.csv") && in.count == 0);
  assert(file_write(PATH, "") && !playlog_read(&in, PATH));
  assert(file_write(PATH, "name,score\n") && !playlog_read(&in, PATH));
  assert(!playlog_write(&out, "build/no/folder.csv"));
}

/**
 * @brief A full log counts what it cannot keep
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  static sim_t s;
  s.tick = 2, s.events = EV_SHOT | EV_KILL, memset(&out, 0, sizeof(out));
  while (out.dropped < LOG_MAX)
    playlog_note(&out, 1, &s);
  assert(playlog_write(&out, PATH) && playlog_read(&in, PATH));
  assert(in.count == LOG_MAX && in.dropped == 0);
}

/**
 * @brief Events have names, other numbers a question mark
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(strcmp(playlog_name(LOG_HURT), "hurt") == 0);
  assert(strcmp(playlog_name(-1), "?") == 0);
  assert(strcmp(playlog_name(LOG_COUNT), "?") == 0);
}

int main(void) {
  test_round_trip(), test_summary(), test_by_hand();
  test_bad_rows(), test_bad_files(), test_full(), test_names();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD6-playtest-notes
make report
make test
make run
```

`make report` plays the campaign on hard, writes `build/playtest.csv`, reads it back and prints the summary. `make clean` deletes the file together with the folder. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `playlog.h`

`log_event_t` lists ten events. `log_row_t` is one row. `playlog_t` is a fixed array of 8,192 rows with two counters. `log_summary_t` is one line of the report.

### `NAMES` and `BITS`

Two tables in the order of `log_event_t`. `BITS` says which bit of the simulation stands behind an event. Start, exit and death have no bit. They have a 0 and are recognized in another way.

### `playlog_name`

Returns the word, or "?" for a number outside the table.

### `append`

Stores a row if there is room. If not, `dropped` grows. The array never overflows.

### `happened`

Three questions: is it the first step of a level, did the level end in this step, or is the bit of the event set?

### `playlog_note`

Fills in a row once, then goes through all ten events and appends the row with each event that happened. It takes any simulation. It does not know if a bot or a person plays.

### `play` and `playlog_record`

The bot plays the campaign with `flow`, as in the lessons before. After each step `playlog_note` is called.

### `print_row` and `playlog_write`

`snprintf` writes one row and returns its length. `text + n` is the first free character. The heading has 34 characters with its line end, so the first row starts at position 34. The whole text goes to the disk with one call.

### `find_event`

Compares the word with all names. If none fits, `e` ends at `LOG_COUNT`, which `sane` refuses.

### `sane`

The third gate: level, step, event, health, armor and place must be possible.

### `parse`

`sscanf` returns how many values it could read. `%11[a-z]` reads at most 11 lowercase letters, which fits into `word[12]` with the final zero. The trick is the `%c` at the end: after a good row nothing is left, so it reads nothing and `n` is 7. If something is left, `n` is 8, and the row is refused.

### `read_lines` and `playlog_read`

`read_lines` loads the file, cuts it into lines and checks the heading. A file that fills the buffer to the end may have been cut off, so it is refused. `playlog_read` parses each line after the heading.

### `note_hurt` and `add`

Take three rows: health 100 at step 60, health 91 at step 120, health 70 at step 300. The losses are 9 and 21, so the worst hit is 21, at the place of the third row. The gaps are 1 and `180 / 60 = 3` seconds, so the silence is 3. The lowest health is 70. This is `test_by_hand`.

### `playlog_sum`

Goes through all rows and adds the ones of the level. `last` points to the row before. For the first row there is none, so it is compared with itself, which gives a gap of 0.

### `playtest_report.c`

`print_level` prints one row and `print_log` the table. `main` prints what came back from the file, not what was recorded. If the file were broken, you would see it.

## Under the hood

- **Size.** 499 rows make a file of about 17 kilobytes, or 34 characters per row. The limit of 8,192 rows has room for sixteen such campaigns.
- **Rounding.** The file keeps two digits of the place and one digit of the health. The round trip is therefore not exact: 2.5833 comes back as 2.58. The test allows half of the last digit.
- **Health is written after the step.** The loss is worked out from two rows. If a medkit and a hit fall into the same step, the difference is smaller than the hit. That is why the comment in the code says "since the row before".
- **How to log a person.** In `game.c`, call `playlog_note` after each `sim_tick`, and `playlog_write` when the level ends. We did not do it here, because the game stays as it is in this part. And tell people that you write a log, and what is in it. This one holds no name, no date and no address.

## Testing

`make test` runs `tests/playlog_test.c`:

- `test_round_trip`: a campaign is written, read, and compared row by row
- `test_summary`: every level has one start, one exit, and no more kill rows than enemies
- `test_by_hand`: the three rows from above
- `test_bad_rows`: one good row and eight bad ones; one is kept, eight are counted
- `test_bad_files`: a missing file, an empty file, a foreign file, and a folder that does not exist
- `test_full`: more than 8,192 rows; the log stays full, and the file is still readable
- `test_names`: names inside and outside the table

If `sane` allows 1,000 health, or `parse` accepts seven **or more** values, `test_bad_rows` fails. We tried both.

## Common mistakes

- **Reading without checking the count.** `sscanf` leaves a value untouched if it could not read it. You would work with the row before.
- **`%s` without a limit.** A long word in the file would write past the end of `word`.
- **Leaving out bad rows silently.** Count them and show the number.
- **Logging everything.** The position in every step makes about 24,000 rows in one campaign, and the events drown in it.
- **Explaining the game to the tester.** The log then shows your knowledge, not theirs.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints 499 rows and 0 dropped.
- `build/playtest.csv` opens in a text editor, and you can read the first ten rows as a story.
- You can explain what the `%c` in `parse` is good for.
- The factor in `player.c` is 1.5 again.

## Exercises

1. Record the campaign on easy. What stands out in the summary?
2. Print the kills per shot of each level.
3. Write a damaged file by hand and read it.
4. Add an event for a changed weapon.

## Answers

1. Replace the `2` in `playlog_record(&playlog, 2)` by `0`. The log has 460 rows. The lowest health is 76, in level four. Level two shows a worst hit of 0 at (0, 0): the bot was not hurt there at all.
2. Divide `u.events[LOG_KILL]` by `u.events[LOG_SHOT]`, but only if there was a shot. Level one: `8 / 11 = 0.73`. Level six: `4 / 36 = 0.11`, because the boss needs many.
3. Copy `playtest.csv`, delete half of a line and change the event in another one to a word that does not exist. In a small test, `playlog_read` returns true and `dropped` is 2.
4. Add `LOG_WEAPON` before `LOG_COUNT`, a name, and a 0 in `BITS`. The simulation sends no event for it, so `happened` needs to know the weapon of the last step. Keep it in `playlog_t` and compare.

## What you learned

- The events of the simulation are enough for a playtest log.
- CSV is text: easy to write, easy to read, easy to compare with `diff`.
- Check the number of values, the words and the ranges of every row.
- Count what you leave out.
- A summary tells you where to look, and the rows tell you what happened.

## Next

[Lesson 0xD7 - Balance Milestone](chapter-0xD7-balance-milestone.md): we put all measurements together and write down what we promise about the finished game.
