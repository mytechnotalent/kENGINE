# Lesson 0xD4 - Secrets

> **Before you start:** [Lesson 0xD3 - Pacing](chapter-0xD3-pacing.md)
>
> **Goal:** check the secrets of the campaign. For every level a program finds the hidden door in the map, lists what lies behind it, and sends the bot in. Then it walls the door up and plays again, to see if the level can be won without its secret. At the end you will know something uncomfortable: nothing on the screen tells the player where the secrets are.
>
> **Files:** [`lessons/0xD4-secrets/`](../lessons/0xD4-secrets/)

By the end you will be able to explain how a flood fill finds a hidden room, what makes a secret fair, and how to give a hint by changing one number in a map.

## What you need

- Lessons `0xC0` to `0xCF` finished: this folder holds the complete game
- `0xC0` (campaign design): layers, sectors and lines of a map
- `clang-format` for the format check
- [Tiled](https://www.mapeditor.org) if you want to change the map with the mouse; a text editor works, too

## New words

| Word | Meaning |
| --- | --- |
| secret | a hidden place with a reward |
| reward | what the player gets for finding it |
| hint | something the player can see or hear that points to a secret |
| fair | possible to find by thinking, not only by luck |
| flood fill | starting at one cell and spreading to all neighbors until walls stop it |
| recursion | a function that calls itself |
| sealed | closed for good; here: the hidden door is turned into a wall |
| optional | good to have, but not needed |
| tile | the number of a picture for one wall or floor cell |

## What a secret needs

A good secret keeps four promises:

1. **It can be reached.** Every secret counts on the tally screen. "Secrets 0 of 1" is only fair if 1 is possible.
2. **It is worth the walk.** There is a reward.
3. **It is optional.** Whoever misses it can still finish.
4. **It can be noticed.** Something is a little different from the rest.

The first three are easy to measure with the bot. The bot cannot help with the fourth, because it does not look at pictures. It reads the map and knows every hidden door. When the report says "found at 17", it does not mean that a person would find it. So for the fourth promise we compare the pictures on the walls.

## Finding the room

In the map, a secret is a line that you cross, and next to it is a hidden door. A door is a sector with a tag, a number that lines can point to. What belongs to the secret room? Pour water on the secret line. It spreads from cell to cell. Walls stop it, and the closed door stops it. Every wet cell is part of the room. This is a **flood fill**.

Here are rows 2 to 4 in the northwest corner of level one. `?` is the cell with the secret line, `Z` the hidden door, `.` is floor, `#` is wall:

```
#####...##..
#####...?Z..
#####...##..
```

The water covers ten cells: `3 * 3 = 9` of the small room and the one with the line. Armor, bullets and shells lie in it. The door at column 9 stays dry, and so does the hall behind it.

The report prints this for every level:

```
level  hidden door  tile  wall  cells  items
    1   9.5, 3.5     1     1     10  armor bullets shells
    2  28.5,10.5     2     2      7  medkit armor shells
    3   4.5,18.5     3     3     16  medkit armor rockets
    4   4.5, 7.5     4     4     21  medkit armor rockets
    5  38.5,21.5     3     3     21  armor rockets launcher
    6  no secret
```

Every room holds two or three useful things. In level five there is even a rocket launcher. The last level has no secret, and that is fine: nobody searches walls while the boss is awake.

## With and without

The second table compares two runs on normal, each with a new player:

```
New player, normal     door open                 door walled up
level found at    done health armor  closest in view  done health armor
    1       17     yes    100    44      2.2       5   yes     95     0
    2       16     yes    100   100      3.0       4   yes     92    42
    3       26     yes     82    82      2.8       3   yes     98    38
    4       15     yes     95     0      2.2       3   yes     81     0
    5       60     yes     86    86      2.0       3   yes     98    45
```

- **Reached:** "found at" shows a second for every level. The test repeats this for easy and hard.
- **Optional:** with the door walled up the bot still finishes all five levels on normal.
- **The reward shows** in most rows: in level two the bot leaves with 58 more armor, in level one with 44 more. In levels three and five it leaves with less health than without the secret. That is chance, because the two runs go different ways after the door.
- **On the way:** in the sealed run, the bot comes within 3 units of every hidden door and has it in view for 3 to 5 seconds. The secrets lie next to the main path. A person walks past them, too.

One warning. On **hard**, with a new player, the sealed level three ends with the death of the bot. A single run proves little, but it shows that a medkit and armor behind a wall can be part of the balance. The player who carries health and weapons from level two has more in reserve.

## The missing hint, and one number

Now the columns "tile" and "wall" of the first table. They hold the number of the picture on the hidden door and on the wall beside it: 1 and 1, 2 and 2, 3 and 3, 4 and 4, 3 and 3. **They are always the same.** We looked at the door in level one from three units away: no line, no shadow, no crack. The bricks run through. The only ways to find a secret are to press "use" along every wall, to see the empty corner in the shape of the map, or to wonder about "Secrets 0 of 1" on the tally screen. That is luck, not thinking.

The cure is one number. Open `assets/maps/level1.json` in a text editor and find the layer with the name `walls`. Its `data` has one row of 28 numbers for each row of the map. Go to the fourth row, tenth number, which is column 9 and row 3 when you count from 0:

```
-    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
+    1,1,1,1,1,1,1,1,1,5,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
```

In Tiled, select the layer `walls` and paint the first tile of the second row on that cell. Picture 5 is the floor of this level: the same gray stone, but in large slabs. Run `make report`:

```
level  hidden door  tile  wall  cells  items
    1   9.5, 3.5     5     1     10  armor bullets shells
```

Start the game with `make run` and walk to the north room. Between the small bricks stands a column of large slabs, one unit wide. Nobody shouts "door", but a careful eye stops there. That is a hint.

The test `test_no_hint` now fails, on purpose. It states the finding of this chapter. Change the map back, or keep the hint and change the test. In levels two, three and four, the matching slab is also the wall picture plus 4: 6, 7 and 8. In level five it is 7.

## The code

```
src/
  secrets.h, secrets.c   <- new: finds rooms and plays both ways
  ...                    <- the finished game, unchanged
tools/
  secret_report.c        <- new: prints both tables
tests/
  secrets_test.c         <- new: checks the promises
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
// src/secrets.h
#ifndef SECRETS_H
#define SECRETS_H

#include "campaign.h"
#include "sim.h"

/**
 * @brief The secret of one level, as the map describes it
 */
typedef struct {
  int line;           // Index of the secret line, -1 when there is none.
  Vector2 at;         // Middle of the secret line.
  Vector2 door;       // Middle of the hidden door.
  int cells;          // Floor cells behind the door.
  int gives[K_COUNT]; // Items behind the door, by kind.
  int door_tile;      // Picture on the hidden door.
  int wall_tile;      // Picture on the walls next to it.
} secret_t;

/**
 * @brief One run through a level, with or without its secret
 */
typedef struct {
  bool done;      // Whether the bot reached the exit.
  float found_at; // Second at which the secret was found, -1 for never.
  float closest;  // Shortest distance to the door while it was unopened.
  float in_view;  // Seconds with the unopened door in view, at most 8 units.
  float health;   // Health at the exit.
  float armor;    // Armor at the exit.
} secret_run_t;

/**
 * @brief Read the secret of a level from its map
 *
 * @param level 0 to CAMPAIGN_COUNT - 1
 * @param out receives the description, line is -1 without a secret
 * @return false when the map cannot be loaded
 */
bool secret_survey(int level, secret_t *out);

/**
 * @brief Let the bot play a level with a new player
 *
 * @param level 0 to CAMPAIGN_COUNT - 1
 * @param skill 0 easy, 1 normal, 2 hard
 * @param sealed true turns the hidden door into a wall first
 * @return what happened
 */
secret_run_t secret_play(int level, int skill, bool sealed);

#endif // SECRETS_H
```

```c
// src/secrets.c
#include "secrets.h"
#include "bot.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// Distance at which a player can study a wall, in units.
#define STUDY 8.0f
// How far in front of the door the view test ends, in units.
#define IN_FRONT 0.6f

// Neighbor steps.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Cells behind the hidden door, and the cell of the door, -1 for none.
static bool room[MAP_MAX];
static int door;

/**
 * @brief Center of a cell
 *
 * @param c cell index
 * @return point on the map
 */
static Vector2 center(int c) {
  int w = sim.level.map.width;
  return (Vector2){(float)(c % w) + 0.5f, (float)(c / w) + 0.5f};
}

/**
 * @brief Add a cell to the secret room, then its neighbors
 *
 * A sector with a tag is a door: it ends the room. Walls end it, too.
 *
 * @param c cell index
 * @return none
 */
static void fill(int c) {
  int id = sim.level.map.cells[c], w = sim.level.map.width;
  bool shut = sim.level.map.defs[id].tag != 0;
  door = shut ? c : door;
  if (id == 0 || room[c] || shut)
    return;
  room[c] = true, fill(c - 1), fill(c + 1), fill(c - w), fill(c + w);
}

/**
 * @brief Find the first secret line
 *
 * @param none
 * @return line index, -1 when the level has none
 */
static int find_line(void) {
  for (int i = 0; i < sim.level.map.line_count; ++i)
    if (sim.level.map.lines[i].special == SP_SECRET)
      return i;
  return -1;
}

/**
 * @brief Middle of a line
 *
 * @param line line index
 * @return point on the map
 */
static Vector2 middle(int line) {
  const linedef_t *l = &sim.level.map.lines[line];
  return Vector2Lerp(l->a, l->b, 0.5f);
}

/**
 * @brief Find the room and the door behind a secret line
 *
 * @param line line index, -1 leaves both empty
 * @return middle of the line
 */
static Vector2 explore(int line) {
  memset(room, 0, sizeof(room)), door = -1;
  if (line < 0)
    return (Vector2){0};
  Vector2 at = middle(line);
  fill((int)at.y * sim.level.map.width + (int)at.x);
  return at;
}

/**
 * @brief Whether a cell belongs to the walls around the level
 *
 * @param c cell index
 * @return true for solid rock
 */
static bool solid(int c) { return sim.level.map.cells[c] == 0; }

/**
 * @brief Note the pictures on the door and on the wall beside it
 *
 * @param s description
 * @return none
 */
static void compare(secret_t *s) {
  const tiled_map_t *m = &sim.level.map;
  s->door = center(door), s->door_tile = m->walls[door];
  for (int d = 0; d < 4; ++d) {
    int c = door + DIRS[d][0] + DIRS[d][1] * m->width;
    s->wall_tile = solid(c) ? m->walls[c] : s->wall_tile;
  }
}

/**
 * @brief Count the items that lie in the secret room
 *
 * @param s description
 * @return none
 */
static void list_items(secret_t *s) {
  int w = sim.level.map.width;
  for (int i = 0; i < MAP_MAX; ++i)
    s->cells += room[i];
  for (const ent_t *e = sim.ents; e < sim.ents + ENT_MAX; ++e)
    if (kind_is_item(e->kind) && room[(int)e->pos.y * w + (int)e->pos.x])
      ++s->gives[e->kind];
}

bool secret_survey(int level, secret_t *out) {
  *out = (secret_t){.line = -1};
  if (!sim_load(&sim, CAMPAIGN[level].file, 1))
    return false;
  out->line = find_line(), out->at = explore(out->line);
  return door >= 0 ? compare(out), list_items(out) : (void)0, true;
}

/**
 * @brief Whether the player could study the hidden door now
 *
 * @param none
 * @return true when it is near and nothing stands in between
 */
static bool door_in_view(void) {
  Vector2 to = Vector2MoveTowards(center(door), sim.player.pos, IN_FRONT);
  Vector3 front = {to.x, sim_eye(&sim).y, to.y};
  return Vector2Distance(sim.player.pos, to) < STUDY &&
         level_sees(&sim.level, sim_eye(&sim), front);
}

/**
 * @brief Watch how the player passes the unopened door
 *
 * @param r run
 * @return none
 */
static void watch(secret_run_t *r) {
  if (door < 0 || r->found_at >= 0.0f)
    return;
  float gap = Vector2Distance(center(door), sim.player.pos);
  r->closest = fminf(r->closest, gap),
  r->in_view += door_in_view() ? SIM_DT : 0.0f;
  r->found_at = sim.events & EV_SECRET ? (float)sim.tick * SIM_DT : -1.0f;
}

/**
 * @brief Play one step and watch it
 *
 * @param r run
 * @return none
 */
static void step(secret_run_t *r) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c), watch(r);
}

/**
 * @brief Load a level and find its hidden door
 *
 * @param level level number from 0
 * @param skill difficulty
 * @param sealed true fills the door with rock
 * @return none
 */
static void prepare(int level, int skill, bool sealed) {
  sim_load(&sim, CAMPAIGN[level].file, skill);
  explore(find_line()), memset(&bot, 0, sizeof(bot));
  if (sealed && door >= 0)
    sim.level.map.cells[door] = 0;
}

secret_run_t secret_play(int level, int skill, bool sealed) {
  secret_run_t r = {.found_at = -1.0f, .closest = 1000.0f};
  prepare(level, skill, sealed);
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(&r);
  r.health = sim.player.health.hp, r.armor = sim.player.health.armor;
  return r.done = sim.status == SIM_DONE, r;
}
```

```c
// tools/secret_report.c
#include "secrets.h"
#include <stdio.h>

// Short names of the items, starting at K_MEDKIT.
static const char *const NAMES[] = {
    "medkit",   "armor",    "bullets", "shells",   "rockets",   "shotgun",
    "chaingun", "launcher", "red key", "blue key", "yellow key"};

/**
 * @brief Print the items behind a hidden door
 *
 * @param s secret
 * @return none
 */
static void print_items(const secret_t *s) {
  if (s->cells > 0)
    printf("%7d ", s->cells);
  for (int k = K_MEDKIT; k <= K_KEY_YELLOW; ++k)
    if (s->gives[k] > 0)
      printf(" %s", NAMES[k - K_MEDKIT]);
  printf("\n");
}

/**
 * @brief Print where a secret is and what lies in it
 *
 * @param level level number from 0
 * @param s secret
 * @return none
 */
static void print_secret(int level, const secret_t *s) {
  printf("%5d%s", level + 1, s->line < 0 ? "  no secret" : "");
  if (s->line >= 0)
    printf("%6.1f,%4.1f%6d%6d", s->door.x, s->door.y, s->door_tile,
           s->wall_tile);
  print_items(s);
}

/**
 * @brief Print one level played with the secret and without it
 *
 * @param level level number from 0
 * @return none
 */
static void print_runs(int level) {
  secret_run_t open = secret_play(level, 1, false);
  secret_run_t shut = secret_play(level, 1, true);
  printf("%5d%9.0f%8s%7.0f%6.0f", level + 1, open.found_at,
         open.done ? "yes" : "NO", open.health, open.armor);
  printf("%9.1f%8.0f%6s%7.0f%6.0f\n", shut.closest, shut.in_view,
         shut.done ? "yes" : "NO", shut.health, shut.armor);
}

/**
 * @brief Print what the maps say about the secrets
 *
 * @param s receives one entry per level
 * @return none
 */
static void print_maps(secret_t *s) {
  printf("level  hidden door  tile  wall  cells  items\n");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    secret_survey(i, &s[i]), print_secret(i, &s[i]);
}

/**
 * @brief Print the heading of the second table
 *
 * @param none
 * @return none
 */
static void heading(void) {
  printf("\nNew player, normal%14s%31s\n", "door open", "door walled up");
  printf("level found at    done health armor");
  printf("  closest in view  done health armor\n");
}

int main(void) {
  secret_t s[CAMPAIGN_COUNT];
  print_maps(s), heading();
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    s[i].line >= 0 ? print_runs(i) : (void)0;
  return 0;
}
```

```c
// tests/secrets_test.c
#include "secrets.h"
#include <assert.h>

/**
 * @brief Number of items behind the hidden door
 *
 * @param s secret
 * @return sum over all kinds
 */
static int items(const secret_t *s) {
  int n = 0;
  for (int k = 0; k < K_COUNT; ++k)
    n += s->gives[k];
  return n;
}

/**
 * @brief Levels one to five hide a closed room with something in it
 *
 * A room of 40 cells or more would mean that the search got out of the door.
 *
 * @param none
 * @return none
 */
static void test_rooms(void) {
  for (int i = 0; i < CAMPAIGN_COUNT - 1; ++i) {
    secret_t s;
    assert(secret_survey(i, &s) && s.line >= 0);
    assert(s.cells > 5 && s.cells < 40 && items(&s) >= 2);
  }
}

/**
 * @brief The last level has no secret, and the reader says so
 *
 * @param none
 * @return none
 */
static void test_none(void) {
  secret_t s;
  assert(secret_survey(CAMPAIGN_COUNT - 1, &s));
  assert(s.line == -1 && s.cells == 0 && items(&s) == 0);
}

/**
 * @brief The gatehouse, checked against its plan
 *
 * @param none
 * @return none
 */
static void test_gatehouse(void) {
  secret_t s;
  assert(secret_survey(0, &s));
  assert(s.door.x == 9.5f && s.door.y == 3.5f && s.cells == 10);
  assert(s.at.x == 8.5f && s.at.y == 3.5f && items(&s) == 3);
  assert(s.gives[K_ARMOR] == 1 && s.gives[K_BULLETS] == 1);
  assert(s.gives[K_SHELLS] == 1);
}

/**
 * @brief Every secret can be reached on every difficulty
 *
 * @param none
 * @return none
 */
static void test_reached(void) {
  for (int i = 0; i < 3 * (CAMPAIGN_COUNT - 1); ++i) {
    secret_run_t r = secret_play(i / 3, i % 3, false);
    assert(r.done && r.found_at > 0.0f);
  }
}

/**
 * @brief No level needs its secret, and the way leads past the hidden door
 *
 * @param none
 * @return none
 */
static void test_sealed(void) {
  for (int i = 0; i < CAMPAIGN_COUNT - 1; ++i) {
    secret_run_t r = secret_play(i, 1, true);
    assert(r.done && r.found_at < 0.0f);
    assert(r.closest < 4.0f && r.in_view > 1.0f);
  }
}

/**
 * @brief The finding of the chapter: no picture gives a secret away
 *
 * When this fails, somebody drew a hint. Update the chapter then.
 *
 * @param none
 * @return none
 */
static void test_no_hint(void) {
  for (int i = 0; i < CAMPAIGN_COUNT - 1; ++i) {
    secret_t s;
    assert(secret_survey(i, &s) && s.door_tile == s.wall_tile);
  }
}

int main(void) {
  test_rooms(), test_none(), test_gatehouse();
  test_reached(), test_sealed(), test_no_hint();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xD4-secrets
make report
make test
make run
```

The report plays ten levels, five with open and five with sealed doors. `make run` starts the finished game, the same one as in `0xCF`. Nothing on the screen is new in this lesson. The new part is the report.

## Line by line

### `secrets.h`

`secret_t` describes a secret as the map knows it: the line, the door, the size of the room, the items, and the two pictures. `secret_run_t` describes one run: finished or not, when the secret was found, how near the player came to the unopened door, how long it was in view, and health and armor at the end.

### `center`

Turns a cell number into a point. In a map 28 cells wide, cell 93 is column `93 % 28 = 9` and row `93 / 28 = 3`. Its center is (9.5, 3.5), the hidden door of level one.

### `fill`

The flood fill. `shut` is true for a sector with a tag, the door. Then the function notes the door and stops. It also stops at walls, which have sector number 0, and at cells that are wet already. Otherwise it marks the cell and calls itself for the four neighbors: left, right, up and down. The outer walls of every map stop the water before it leaves the array.

### `find_line` and `middle`

`find_line` returns the first line with the action `SP_SECRET`, or -1. `middle` gives the point halfway between the two ends of a line.

### `explore`

Clears the room and the door, then starts the fill at the cell under the secret line.

### `solid` and `compare`

A cell with sector 0 is `solid`. `compare` stores the picture of the door, then looks at its four neighbors. Two are open, two are solid walls, and the picture of a solid one is what the door has to be compared with.

### `list_items`

Counts the wet cells, then all items that lie on one.

### `secret_survey`

Loads the map and does all of the above. Without a secret, `line` stays -1 and everything else 0.

### `door_in_view`

A closed door is a wall, so a straight line to its center would never be free. The function takes a point 0.6 units in front of the center, on the side of the player, and asks if that one is visible and closer than 8 units.

### `watch`

Runs after each step until the secret is found. It keeps the shortest distance, adds 1/60 second when the door is in view, and writes down the time when the event `EV_SECRET` arrives. As long as it does not arrive, `found_at` stays -1.

### `step`, `prepare` and `secret_play`

`prepare` loads the level, finds the door, and turns it into rock if `sealed` is true: sector 0 means wall. `step` plays one step and watches. `secret_play` repeats it and reads health and armor at the end.

### `secret_report.c`

`print_items` lists the names of the items, `print_secret` one row of the first table, `print_runs` one row of the second. `print_maps` and `heading` print the rest.

## Under the hood

- **How deep does the recursion go?** Each call waits for the calls it made. In the worst case there are as many open calls as cells, and the largest room has 21. For a whole map of 4,096 cells a list of open cells would be safer, as in the search of the bot.
- **Why seal the cell and not the line?** The bot plans its way over cells. If only the door stopped working, it would stand in front of it and press "use" until the time runs out.
- **The program sees more than the player.** `secret_survey` reads the map file. It could find a secret that nobody can walk to. Only the run with the bot proves the way.
- **What "in view" means.** The door is close and nothing stands in between. The player may still look the other way. Read the number as "could have seen it".

## Testing

`make test` runs `tests/secrets_test.c`:

- `test_rooms`: five closed rooms with 6 to 39 cells and at least two items
- `test_none`: the last level reports that it has no secret
- `test_gatehouse`: level one, compared with the plan by hand: door at (9.5, 3.5), ten cells, three items
- `test_reached`: the bot finds all five secrets on all three difficulties
- `test_sealed`: on normal every level can be finished without its secret, and the way leads within 4 units of the door
- `test_no_hint`: states the finding that the pictures are equal

If `fill` ignores the door, the water runs through the whole level, and `test_rooms` fails.

## Common mistakes

- **"The bot found it" does not mean "it can be noticed".** The bot has read the map.
- **Hiding something that is needed.** A key behind a hidden door makes a dead end.
- **A hint that is too loud.** An arrow on the wall is a door sign, not a secret.
- **A reward that nobody needs.** With 200 bullets in the pocket, a box of bullets is no reward. See `0xD2`.
- **Forgetting the count.** If a line cannot be crossed, the tally shows "0 of 1" forever.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make report` prints five rooms and "no secret" for level six.
- You can follow the flood fill in the small plan with a pencil.
- With tile 5 on the door, you can see the slabs in the game.
- `level1.json` is back as it was, or your test knows about the hint.

## Exercises

1. Give the other four levels a hint, and look at each one in the game.
2. Run the second table on hard.
3. Write a test that fails if a key lies in a secret room.
4. Give a hint with sound instead of a picture.

## Answers

1. Hidden doors are at column 28 row 10, column 4 row 18, column 4 row 7 and column 38 row 21, counted from 0. Paint the tiles 6, 7, 8 and 7. The report then shows a different number in the columns "tile" and "wall" of every row.
2. Replace `1` by `2` in both calls of `secret_play` in the tool. All secrets are found. In the sealed run of level three the column "done" says NO.
3. In `test_rooms`, add `assert(s.gives[K_KEY_RED] + s.gives[K_KEY_BLUE] + s.gives[K_KEY_YELLOW] == 0);`. All five levels pass.
4. In `game.c`, play a quiet sound when the player presses "use" next to a hidden door that is still closed, or let a steady hum grow louder near it. `watch` shows how to work out the distance.

## What you learned

- A secret must be reachable, worth it, optional and noticeable.
- A flood fill finds everything that belongs to a room.
- Playing with and without a thing shows what it is worth.
- A bot proves that a way exists. It does not prove that a person sees it.
- One number in a map can be a hint.

## Next

[Lesson 0xD5 - Difficulty Tuning](chapter-0xD5-difficulty-tuning.md): easy, normal and hard. We find out which table changes what.
