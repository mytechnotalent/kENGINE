# Lesson 0xF3 - A Second Game

> **Before you start:** [Lesson 0xF2 - The Engine Library](chapter-0xF2-engine-library.md)
>
> **Goal:** build a small, complete game on the library, and not another shooter. *Lantern Cave* is seen from above and played in turns. You light every lamp in a dark cave and find the way out, before the oil is used up and before the shades catch you.
>
> **Files:** [`lessons/0xF3-a-second-game/`](../lessons/0xF3-a-second-game/)

Controls of Lantern Cave: the arrow keys or `W` `A` `S` `D` take one step, `Space` waits one turn, `Enter` goes on after the end of a cave. Close the window to stop. The controls of kENGINE did not change.

## What you need

- Lesson `0xF2` finished, because the game is built on that library

## New words

| Word | Meaning |
| --- | --- |
| turn-based | nothing moves until the player does something |
| top-down | seen from above, like a map |
| procedural | made by a program and not drawn by a person |
| drunkard's walk | a way of making caves: stagger around and dig wherever you go |
| seed | the number that decides every "random" choice |
| solver | a program that looks for a way to win |
| reskin | the same game with other pictures |

## The rules

A cave has 24 by 14 cells. This one was printed by the game itself, with `./lantern --show 7 3`:

```text
########################
#########..##..........#
#########...#..........#
#########......S...>..o#
##########.............#
########o..............#
#######....S...........#
#######.......S.##....@#
########......#.##.....#
#########......##o.#...#
#########...#..o......##
#########.........#...##
#############......#####
########################
```

`@` is you, `o` a dark lamp, `S` a shade and `>` the way out.

- Each step and each wait costs 1 oil. You begin with 60.
- A lamp lights up when you step on it, and gives 30 oil. More than 99 does not fit.
- A shade takes one step toward you in each turn and rests in every third one.
- A lamp that is lit keeps the shades away from its cell and the eight cells around it.
- The way out opens when every lamp is lit. The next cave is deeper: one more lamp, one more shade, until there are 6 lamps and 5 shades.

A lamp counts 10 points. Oil that is left counts 1 point each. So a short way is worth something.

Why the rest? You and a shade are equally fast. Without the rest it would stay on your heels for ever. With it you gain one step every three turns. A shade that is 2 cells behind you is 4 cells behind after 6 turns.

## A cave out of chance

Nobody draws these caves. The digger starts in the middle of solid rock. In each turn it takes one step in a direction by chance and digs. After 150 cells of floor it stops. That is the drunkard's walk.

It has a wonderful property: the digger never jumps, so all floor hangs together. We never have to check whether a lamp is cut off.

## Never sell a cave that cannot be won

Chance can put three shades between you and the lamps. We do not want to guess how often. So the game has its own solver, the *guide*. Each new cave is first given to the guide. If it does not win, the cave is thrown away and the next one is dug.

What if the guide loses again and again? After 20 caves without a win there is one shade less, after 40 two less. With no shade at all only the oil can be a problem. We let it dig 8,000 caves once, 1,000 seeds with 8 depths each. All of them ended with a cave that can be won, the longest search took 87 caves, and the longest way out had 160 turns.

A second gift comes for free: the seed decides everything. The same seed and the same depth give the same cave on every start.

## What comes from the library

| From the library | Used for |
| --- | --- |
| `path` | the way of the shades and of the guide |
| `rng` | the digger |
| `codec` | the file with the best score, with its checksum |
| `paths` | a user folder of its own, called "Lantern Cave" |
| `appicon` | the picture in the Dock |

What is *not* used is as telling: no level, no doors, no 3D view, no health. If the game were a reskin, it would need them.

## The code

```text
src/
  cave.h, cave.c               <- new: the rules
  dig.h, dig.c                 <- new: digs caves that can be won
  guide.h, guide.c             <- new: the solver
  lantern.h, lantern.c         <- new: window, keys, command line
  lantern_main.c               <- new: calls lantern_run
  run.h, run.c                 <- new: points and the best score
  scene.h, scene.c             <- new: draws a cave
tests/
  cave_test.c                  <- new: every rule, 60 caves
  lantern_test.sh              <- new: the finished program, and nm
tools/
  caveshot.c                   <- new: a picture without a window
Makefile                       <- changed: builds the program lantern
```

These files in `src/` did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62`, `0xF1` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0`, `0xF2` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0`, `0xF1` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6`, `0xF2` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1`, `0xF2` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1`, `0xF2`, `0xF0` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2`, `0xF0` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3`, `0xF0` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5`, `0xF0` |
| `bot.h`, `bot.c` | a program that plays | `0xC5`, `0xF2` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7`, `0xF1`, `0xF0` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, `0xDE`, `0xEC`, `0xF1` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `game.h` | names `game_run` | `0xC0`, `0xEA`, `0xF0`, `0xF1` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA`, `0xF0` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE`, `0xF0` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF`, `0xF1` |
| `game.c` | the game loop | `0xCE`, `0xE0` to `0xE8`, `0xEC`, `0xF0`, `0xF1`, `0xF2` |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |
| `shape.h`, `shape.c` | the level as triangles | `0xE5` |
| `goals.h`, `goals.c` | the limits the game keeps | `0xE6` |
| `review.h`, `review.c` | compares two measurements | `0xE7` |
| `manifest.h`, `manifest.c` | the list of all files | `0xE8` |
| `plist.h`, `plist.c` | turns name, version and icon into an `Info.plist` | `0xEA` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `paths.h`, `paths.c` | finds the assets and the user folder | `0xEC`, `0xF2` |
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |
| `parcel.h`, `parcel.c` | name and checksum of a release | `0xEE` |
| `selfcheck.h`, `selfcheck.c` | checks the files, and lets the bot play | `0xEA`, `0xEF`, `0xF1` |
| `safepath.h`, `safepath.c` | finds files inside a folder and refuses every way out | `0xF0` |
| `modcheck.h`, `modcheck.c` | checks a picture, sound or map of a mod | `0xF0`, `0xF1` |
| `mods.h`, `mods.c` | lists the mods and chooses between their files and ours | `0xF0` |
| `reach.h`, `reach.c` | looks for a way from the start to an exit | `0xF1`, `0xF2` |
| `mapcheck.h`, `mapcheck.c` | checks a map and explains what is wrong | `0xF1`, `0xF2` |
| `packs.h`, `packs.c` | reads and checks the map packs | `0xF1` |
| `kengine.h` | names every header of the library | `0xF2` |
| `special.h` | names what a line can do | `0xF2` |

```c
// src/cave.h
#ifndef CAVE_H
#define CAVE_H

#include "kengine.h"

// Size of a cave in cells.
#define CAVE_COLS 24
#define CAVE_ROWS 14
#define CAVE_CELLS (CAVE_COLS * CAVE_ROWS)
// Most lamps and most shades in one cave.
#define LAMPS_MAX 6
#define SHADES_MAX 5
// Oil at the start, oil in one lamp, and the most the player can carry.
#define OIL_START 60
#define OIL_LAMP 30
#define OIL_MAX 99

/**
 * @brief Whether a cave goes on
 */
typedef enum {
  CAVE_PLAYING, // The player walks.
  CAVE_WON,     // The way out was reached with every lamp lit.
  CAVE_DARK,    // The oil is used up.
  CAVE_CAUGHT,  // A shade caught the player.
} cave_end_t;

/**
 * @brief One lamp
 */
typedef struct {
  cell_t at; // Its cell.
  bool lit;  // Light keeps the shades away.
} lamp_t;

/**
 * @brief A cave and everything in it
 */
typedef struct {
  char rock[CAVE_ROWS][CAVE_COLS + 1]; // '#' rock, '.' floor.
  cell_t player;                       // Cell of the player.
  cell_t out;                          // The way out.
  lamp_t lamps[LAMPS_MAX];             // Lamps.
  int lamp_count;                      // Lamps used.
  cell_t shades[SHADES_MAX];           // Shades.
  int shade_count;                     // Shades used.
  int oil;                             // Turns until it is dark.
  int turn;                            // Turns played.
  cave_end_t end;                      // Whether the cave goes on.
} cave_t;

/**
 * @brief Says for one cell whether a walk may pass: '.' yes, '#' no
 */
typedef char (*view_fn)(const cave_t *c, cell_t at);

/**
 * @brief Steps from one cell to every other one
 *
 * @param c cave
 * @param view who walks, and what that walker sees as a wall
 * @param from first cell
 * @param f receives the steps, -1 where there is no way
 * @return none
 */
void cave_field(const cave_t *c, view_fn view, cell_t from, field_t *f);

/**
 * @brief Whether a cell is floor
 *
 * @param c cave
 * @param at cell
 * @return false for rock and outside
 */
bool cave_open(const cave_t *c, cell_t at);

/**
 * @brief Whether two cells are the same
 *
 * @param a first cell
 * @param b second cell
 * @return true when they are
 */
bool cave_same(cell_t a, cell_t b);

/**
 * @brief Steps of a shade from one cell to every other one
 *
 * Shades never walk through light.
 *
 * @param c cave
 * @param from cell, in the light nothing can be reached from it
 * @param f receives the steps, -1 where there is no way
 * @return none
 */
void cave_measure(const cave_t *c, cell_t from, field_t *f);

/**
 * @brief Play one turn
 *
 * The player walks one cell or waits, then the shades walk. Rock in the way
 * is no turn. Nothing happens after the end.
 *
 * @param c cave
 * @param dx step to the right, -1 to 1
 * @param dy step down, -1 to 1, only one of both may differ from 0
 * @return true when a turn was played
 */
bool cave_step(cave_t *c, int dx, int dy);

/**
 * @brief Whether a cell is in the light of a lamp
 *
 * @param c cave
 * @param at cell
 * @return true up to one cell beside a lamp that is lit
 */
bool cave_light(const cave_t *c, cell_t at);

/**
 * @brief Number of lamps that are still dark
 *
 * @param c cave
 * @return count
 */
int cave_left(const cave_t *c);

/**
 * @brief Letter for a cell, to print a cave or to choose a picture
 *
 * @param c cave
 * @param at cell
 * @return '#' rock, '.' floor, '+' floor in the light, 'o' dark lamp, 'O' lit
 * lamp, '>' way out, 'S' shade, '@' player
 */
char cave_mark(const cave_t *c, cell_t at);

#endif // CAVE_H
```

```c
// src/cave.c
#include "cave.h"
#include <stdlib.h>
#include <string.h>

// A shade rests in every third turn, so the player can get away.
#define REST 3

// Neighbor steps.
static const cell_t DIRS[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

bool cave_same(cell_t a, cell_t b) { return a.x == b.x && a.y == b.y; }

bool cave_open(const cave_t *c, cell_t at) {
  return at.x >= 0 && at.y >= 0 && at.x < CAVE_COLS && at.y < CAVE_ROWS &&
         c->rock[at.y][at.x] == '.';
}

bool cave_light(const cave_t *c, cell_t at) {
  for (const lamp_t *l = c->lamps; l < c->lamps + c->lamp_count; ++l)
    if (l->lit && abs(l->at.x - at.x) <= 1 && abs(l->at.y - at.y) <= 1)
      return true;
  return false;
}

int cave_left(const cave_t *c) {
  int n = 0;
  for (int i = 0; i < c->lamp_count; ++i)
    n += !c->lamps[i].lit;
  return n;
}

/**
 * @brief Number of a cell, counted row by row
 *
 * @param at cell
 * @return 0 to CAVE_CELLS - 1
 */
static int index_of(cell_t at) { return at.y * CAVE_COLS + at.x; }

// What a walker sees, cell by cell, with the cells of each row side by side.
static char text[CAVE_CELLS];
static const char *rows[CAVE_ROWS];

void cave_field(const cave_t *c, view_fn view, cell_t from, field_t *f) {
  for (int i = 0; i < CAVE_CELLS; ++i)
    text[i] = view(c, (cell_t){i % CAVE_COLS, i / CAVE_COLS});
  for (int y = 0; y < CAVE_ROWS; ++y)
    rows[y] = text + y * CAVE_COLS;
  path_field(f, &(grid_t){CAVE_COLS, CAVE_ROWS, rows}, from);
}

/**
 * @brief What a shade sees on a cell
 *
 * @param c cave
 * @param at cell
 * @return '#' for rock and light, '.' for dark floor
 */
static char shade_view(const cave_t *c, cell_t at) {
  return cave_open(c, at) && !cave_light(c, at) ? '.' : '#';
}

void cave_measure(const cave_t *c, cell_t from, field_t *f) {
  cave_field(c, shade_view, from, f);
}

/**
 * @brief Light the lamp under the player and take its oil
 *
 * @param c cave
 * @return none
 */
static void light_lamp(cave_t *c) {
  for (lamp_t *l = c->lamps; l < c->lamps + c->lamp_count; ++l)
    if (!l->lit && cave_same(l->at, c->player)) {
      l->lit = true;
      c->oil = c->oil + OIL_LAMP > OIL_MAX ? OIL_MAX : c->oil + OIL_LAMP;
    }
}

/**
 * @brief Whether a shade stands on a cell
 *
 * @param c cave
 * @param at cell
 * @return true when one does
 */
static bool haunted(const cave_t *c, cell_t at) {
  for (int i = 0; i < c->shade_count; ++i)
    if (cave_same(c->shades[i], at))
      return true;
  return false;
}

/**
 * @brief Steps from a cell to the player
 *
 * @param c cave
 * @param f steps measured from the player
 * @param at cell
 * @return steps, a large number when there is no way or a shade is there
 */
static int steps_at(const cave_t *c, const field_t *f, cell_t at) {
  int d = cave_open(c, at) ? f->dist[index_of(at)] : -1;
  return d < 0 || haunted(c, at) ? CAVE_CELLS : d;
}

/**
 * @brief Best cell for a shade that wants the player
 *
 * @param c cave
 * @param f steps measured from the player
 * @param from cell of the shade
 * @return a neighbor that is nearer, or the same cell
 */
static cell_t creep(const cave_t *c, const field_t *f, cell_t from) {
  cell_t best = from;
  for (int d = 0; d < 4; ++d) {
    cell_t to = {from.x + DIRS[d].x, from.y + DIRS[d].y};
    best = steps_at(c, f, to) < f->dist[index_of(best)] ? to : best;
  }
  return best;
}

/**
 * @brief Let every shade walk, except in the turns they rest
 *
 * @param c cave
 * @return none
 */
static void creep_all(cave_t *c) {
  static field_t f;
  cave_measure(c, c->player, &f);
  for (int i = 0; c->turn % REST != 0 && i < c->shade_count; ++i)
    c->shades[i] = creep(c, &f, c->shades[i]);
}

/**
 * @brief How the turn has ended
 *
 * @param c cave after the player and the shades have walked
 * @return state
 */
static cave_end_t judge(const cave_t *c) {
  if (haunted(c, c->player))
    return CAVE_CAUGHT;
  if (cave_left(c) == 0 && cave_same(c->player, c->out))
    return CAVE_WON;
  return c->oil <= 0 ? CAVE_DARK : CAVE_PLAYING;
}

/**
 * @brief Let everything happen that follows the player's step
 *
 * @param c cave
 * @return none
 */
static void pass_turn(cave_t *c) {
  --c->oil, ++c->turn, light_lamp(c), c->end = judge(c);
  if (c->end == CAVE_PLAYING)
    creep_all(c), c->end = judge(c);
}

bool cave_step(cave_t *c, int dx, int dy) {
  cell_t to = {c->player.x + dx, c->player.y + dy};
  if (c->end != CAVE_PLAYING || abs(dx) + abs(dy) > 1 || !cave_open(c, to))
    return false;
  c->player = to;
  return pass_turn(c), true;
}

/**
 * @brief Sign for the thing on a cell of floor
 *
 * @param c cave
 * @param at cell
 * @return sign, '.' or '+' when there is nothing
 */
static char thing_mark(const cave_t *c, cell_t at) {
  for (int i = 0; i < c->lamp_count; ++i)
    if (cave_same(at, c->lamps[i].at))
      return c->lamps[i].lit ? 'O' : 'o';
  if (cave_same(at, c->out))
    return '>';
  return cave_light(c, at) ? '+' : '.';
}

char cave_mark(const cave_t *c, cell_t at) {
  if (!cave_open(c, at))
    return '#';
  if (haunted(c, at))
    return 'S';
  return cave_same(at, c->player) ? '@' : thing_mark(c, at);
}
```

```c
// src/dig.h
#ifndef DIG_H
#define DIG_H

#include "cave.h"

/**
 * @brief Dig a cave that can be won
 *
 * The same numbers always give the same cave. The guide plays every new cave
 * once, and one that it cannot win is thrown away.
 *
 * @param c cave, replaced
 * @param seed number of the run
 * @param depth level from 1, deeper caves have more lamps and more shades
 * @return number of caves that were dug, 1 when the first was good
 */
int dig_cave(cave_t *c, unsigned seed, int depth);

#endif // DIG_H
```

```c
// src/dig.c
#include "dig.h"
#include "guide.h"
#include <string.h>

// Cells of floor in a cave, out of 24 * 14 = 336.
#define FLOOR 150
// Fewest steps between the player and a shade at the start.
#define FAR_AWAY 8
// After this many bad caves there is one shade less.
#define PATIENCE 20

// Neighbor steps.
static const cell_t DIRS[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

/**
 * @brief Fill a cave with rock
 *
 * @param c cave, everything else is set to 0
 * @return none
 */
static void fill(cave_t *c) {
  memset(c, 0, sizeof(*c));
  for (int y = 0; y < CAVE_ROWS; ++y)
    memset(c->rock[y], '#', CAVE_COLS);
}

/**
 * @brief Take one step by chance, but never onto the edge
 *
 * @param r chance
 * @param at cell
 * @return next cell
 */
static cell_t stagger(rng_t *r, cell_t at) {
  cell_t d = DIRS[rng_range(r, 0, 3)], to = {at.x + d.x, at.y + d.y};
  bool ok = to.x > 0 && to.x < CAVE_COLS - 1 && to.y > 0;
  return ok && to.y < CAVE_ROWS - 1 ? to : at;
}

/**
 * @brief Dig the floor by staggering through the rock
 *
 * One walk makes one connected cave, so there is a way to every cell.
 *
 * @param c cave full of rock
 * @param r chance
 * @return none
 */
static void tunnel(cave_t *c, rng_t *r) {
  cell_t at = {CAVE_COLS / 2, CAVE_ROWS / 2};
  for (int dug = 0; dug < FLOOR; at = stagger(r, at)) {
    dug += c->rock[at.y][at.x] == '#';
    c->rock[at.y][at.x] = '.';
  }
}

/**
 * @brief Find a cell of floor with nothing on it
 *
 * @param c cave
 * @param r chance
 * @return cell
 */
static cell_t somewhere(const cave_t *c, rng_t *r) {
  cell_t at = {0, 0};
  while (cave_mark(c, at) != '.') {
    at.x = rng_range(r, 1, CAVE_COLS - 2);
    at.y = rng_range(r, 1, CAVE_ROWS - 2);
  }
  return at;
}

/**
 * @brief Place the player, the way out and the lamps
 *
 * @param c cave with floor
 * @param r chance
 * @param lamps number of lamps
 * @return none
 */
static void furnish(cave_t *c, rng_t *r, int lamps) {
  c->oil = OIL_START;
  c->player = somewhere(c, r), c->out = somewhere(c, r);
  for (int i = 0; i < lamps; ++i)
    c->lamps[i].at = somewhere(c, r), c->lamp_count = i + 1;
}

/**
 * @brief Place the shades away from the player
 *
 * @param c cave with everything else
 * @param r chance
 * @param shades number of shades
 * @return none
 */
static void haunt(cave_t *c, rng_t *r, int shades) {
  static field_t f;
  cave_measure(c, c->player, &f);
  while (c->shade_count < shades) {
    cell_t at = c->shades[c->shade_count] = somewhere(c, r);
    c->shade_count += f.dist[at.y * CAVE_COLS + at.x] >= FAR_AWAY;
  }
}

/**
 * @brief The smaller of two numbers
 *
 * @param a first number
 * @param b second number
 * @return the smaller one
 */
static int least(int a, int b) { return a < b ? a : b; }

/**
 * @brief Dig one cave and let the guide try it
 *
 * @param c cave, replaced
 * @param r chance
 * @param depth level from 1
 * @param shades number of shades
 * @return true when the guide has won
 */
static bool dig_once(cave_t *c, rng_t *r, int depth, int shades) {
  int turns;
  fill(c), tunnel(c, r);
  furnish(c, r, least(depth + 1, LAMPS_MAX)), haunt(c, r, shades);
  return guide_wins(c, &turns);
}

int dig_cave(cave_t *c, unsigned seed, int depth) {
  int tries = 0, shades = least(depth, SHADES_MAX);
  rng_t r;
  rng_seed(&r, seed * 977u + (unsigned)depth);
  while (!dig_once(c, &r, depth, shades - tries++ / PATIENCE))
    ;
  return tries;
}
```

```c
// src/guide.h
#ifndef GUIDE_H
#define GUIDE_H

#include "cave.h"

/**
 * @brief Decide the next step
 *
 * The guide sees what the player sees. It walks to the nearest dark lamp, then
 * to the way out, and keeps away from the shades.
 *
 * @param c cave
 * @return step, 0 and 0 to wait
 */
cell_t guide_step(const cave_t *c);

/**
 * @brief Whether the guide wins a cave
 *
 * @param c cave, not changed
 * @param turns receives the turns it took
 * @return true when it reached the way out
 */
bool guide_wins(const cave_t *c, int *turns);

#endif // GUIDE_H
```

```c
// src/guide.c
#include "guide.h"

// Steps to a shade that are too few.
#define DANGER 2
// More steps than any way has.
#define FAR_AWAY 999

// The five choices of a turn, the last one is to wait.
static const cell_t CHOICES[5] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0, 0}};
// Steps from the nearest shade to every cell.
static int threat[CAVE_CELLS];

/**
 * @brief Number of a cell, counted row by row
 *
 * @param at cell
 * @return 0 to CAVE_CELLS - 1
 */
static int index_of(cell_t at) { return at.y * CAVE_COLS + at.x; }

/**
 * @brief Measure how near one shade is to every cell
 *
 * @param c cave
 * @param shade its cell
 * @return none
 */
static void feel(const cave_t *c, cell_t shade) {
  static field_t f;
  cave_measure(c, shade, &f);
  for (int i = 0; i < CAVE_CELLS; ++i)
    if (f.dist[i] >= 0 && f.dist[i] < threat[i])
      threat[i] = f.dist[i];
}

/**
 * @brief What the guide sees on a cell
 *
 * @param c cave
 * @param at cell
 * @return '.' for floor that no shade can reach soon, '#' for all else
 */
static char guide_view(const cave_t *c, cell_t at) {
  bool ok = cave_same(at, c->player) || threat[index_of(at)] > DANGER;
  return cave_open(c, at) && ok ? '.' : '#';
}

/**
 * @brief Whether a cell is a better goal than another one
 *
 * @param f steps from the player
 * @param at cell
 * @param found false when there is no other goal yet
 * @param goal the other goal
 * @return true when it is
 */
static bool nearer(const field_t *f, cell_t at, bool found, cell_t goal) {
  int d = f->dist[index_of(at)];
  return d > 0 && (!found || d < f->dist[index_of(goal)]);
}

/**
 * @brief Find the nearest place worth going to
 *
 * @param c cave
 * @param f steps from the player
 * @param goal receives a dark lamp, or the way out when all are lit
 * @return true when there is a safe way
 */
static bool choose(const cave_t *c, const field_t *f, cell_t *goal) {
  bool found = cave_left(c) == 0 && nearer(f, c->out, false, c->out);
  *goal = c->out;
  for (int i = 0; i < c->lamp_count; ++i)
    if (!c->lamps[i].lit && nearer(f, c->lamps[i].at, found, *goal))
      found = true, *goal = c->lamps[i].at;
  return found;
}

/**
 * @brief Steps between the player and the shades after one choice
 *
 * @param c cave
 * @param step choice
 * @return steps, -1 when there is rock
 */
static int safety(const cave_t *c, cell_t step) {
  cell_t to = {c->player.x + step.x, c->player.y + step.y};
  return cave_open(c, to) ? threat[index_of(to)] : -1;
}

/**
 * @brief Step to the neighbor that is farthest from every shade
 *
 * @param c cave
 * @return step
 */
static cell_t flee(const cave_t *c) {
  cell_t best = CHOICES[4];
  for (int i = 0; i < 4; ++i)
    if (safety(c, CHOICES[i]) > safety(c, best))
      best = CHOICES[i];
  return best;
}

/**
 * @brief Measure how near the shades are to every cell
 *
 * @param c cave
 * @return none
 */
static void feel_all(const cave_t *c) {
  for (int i = 0; i < CAVE_CELLS; ++i)
    threat[i] = FAR_AWAY;
  for (int i = 0; i < c->shade_count; ++i)
    feel(c, c->shades[i]);
}

/**
 * @brief First step on the way to a goal
 *
 * @param c cave
 * @param f steps from the player
 * @param goal cell that can be reached
 * @return step
 */
static cell_t toward(const cave_t *c, const field_t *f, cell_t goal) {
  static cell_t way[CAVE_CELLS];
  path_route(f, goal, way, CAVE_CELLS);
  return (cell_t){way[1].x - c->player.x, way[1].y - c->player.y};
}

cell_t guide_step(const cave_t *c) {
  static field_t f;
  cell_t goal;
  feel_all(c), cave_field(c, guide_view, c->player, &f);
  return choose(c, &f, &goal) ? toward(c, &f, goal) : flee(c);
}

bool guide_wins(const cave_t *c, int *turns) {
  cave_t copy = *c;
  cell_t step = guide_step(&copy);
  while (cave_step(&copy, step.x, step.y))
    step = guide_step(&copy);
  *turns = copy.turn;
  return copy.end == CAVE_WON;
}
```

```c
// src/lantern_main.c
#include "lantern.h"

/**
 * @brief Start Lantern Cave
 *
 * @param argc number of words on the command line
 * @param argv the words, the first one is the program
 * @return exit code
 */
int main(int argc, char **argv) { return lantern_run(argc, argv); }
```

```c
// src/lantern.h
#ifndef LANTERN_H
#define LANTERN_H

/**
 * @brief Run the program until the window is closed
 *
 * "--check" lets the guide play 50 caves without a window, and
 * "--show 7 1" prints the first cave of run 7.
 *
 * @param argc number of words on the command line
 * @param argv the words, the first one is the program
 * @return exit code, 0 on success
 */
int lantern_run(int argc, char **argv);

#endif // LANTERN_H
```

```c
// src/lantern.c
#include "lantern.h"
#include "dig.h"
#include "guide.h"
#include "scene.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// File for the best score, in the user folder of this game.
#define BEST_FILE "best.dat"
// Caves that --check plays.
#define CAVES 50

// The run, too large to live on the stack of a function.
static run_t run;

/**
 * @brief Whether a key was pressed, or is held long enough to repeat
 *
 * @param key key
 * @param other second key for the same step
 * @return 1 or 0
 */
static int hit(int key, int other) {
  return IsKeyPressed(key) || IsKeyPressedRepeat(key) || IsKeyPressed(other) ||
         IsKeyPressedRepeat(other);
}

/**
 * @brief Read the keys and play a turn when one was asked for
 *
 * @param none
 * @return none
 */
static void control(void) {
  int dx = hit(KEY_RIGHT, KEY_D) - hit(KEY_LEFT, KEY_A);
  int dy = dx != 0 ? 0 : hit(KEY_DOWN, KEY_S) - hit(KEY_UP, KEY_W);
  if (dx != 0 || dy != 0 || IsKeyPressed(KEY_SPACE))
    run_turn(&run, dx, dy);
  if (IsKeyPressed(KEY_ENTER))
    run_save(&run, paths_user(BEST_FILE)), run_next(&run, (unsigned)time(NULL));
}

/**
 * @brief Draw one picture
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  scene_draw(&run, GetScreenWidth(), GetScreenHeight());
  EndDrawing();
}

/**
 * @brief Open the window and show the icon
 *
 * @param none
 * @return none
 */
static void open_window(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(1100, 780, "Lantern Cave"), SetTargetFPS(60);
  appicon_set("assets/icon.png");
}

/**
 * @brief Play in a window
 *
 * @param none
 * @return exit code
 */
static int play(void) {
  open_window();
  run_load(&run, paths_user(BEST_FILE)), run_start(&run, (unsigned)time(NULL));
  for (; !WindowShouldClose(); draw())
    control();
  return CloseWindow(), run_save(&run, paths_user(BEST_FILE)) ? 0 : 1;
}

/**
 * @brief Let the guide play caves of growing depth, without a window
 *
 * @param none
 * @return exit code, 0 when it won every one
 */
static int check(void) {
  int won = 0, turns, sum = 0;
  for (int i = 0; i < CAVES; ++i, sum += turns) {
    dig_cave(&run.cave, (unsigned)i, 1 + i % 8);
    won += guide_wins(&run.cave, &turns);
  }
  return printf("lantern: %d caves won in %d turns\n", won, sum), won != CAVES;
}

/**
 * @brief Print a cave
 *
 * @param seed number of the run
 * @param depth level, at least 1
 * @return exit code
 */
static int show(int seed, int depth) {
  dig_cave(&run.cave, (unsigned)seed, depth < 1 ? 1 : depth);
  for (int i = 0; i < CAVE_CELLS; ++i)
    printf("%c%s", cave_mark(&run.cave, (cell_t){i % CAVE_COLS, i / CAVE_COLS}),
           (i + 1) % CAVE_COLS == 0 ? "\n" : "");
  return 0;
}

int lantern_run(int argc, char **argv) {
  const char *word = argc > 1 ? argv[1] : "";
  SetTraceLogLevel(LOG_WARNING);
  paths_app("Lantern Cave", "assets/icon.png"), paths_start();
  if (strcmp(word, "--show") == 0 && argc == 4)
    return show(atoi(argv[2]), atoi(argv[3]));
  return strcmp(word, "--check") == 0 ? check() : play();
}
```

```c
// src/run.h
#ifndef RUN_H
#define RUN_H

#include "cave.h"

// Points for every lamp that is lit. Oil that is left counts one point each.
#define RUN_LAMP 10

/**
 * @brief One run, from the first cave until the player is lost
 */
typedef struct {
  cave_t cave;   // The current cave.
  unsigned seed; // Number that decides every cave of the run.
  int depth;     // Level, from 1.
  int score;     // Points of this run.
  int best;      // Most points of all runs.
} run_t;

/**
 * @brief Begin a run; the best score is kept
 *
 * @param r run
 * @param seed number that decides every cave
 * @return none
 */
void run_start(run_t *r, unsigned seed);

/**
 * @brief Play one turn and count the points
 *
 * @param r run
 * @param dx step to the right, -1 to 1
 * @param dy step down, -1 to 1
 * @return true when a turn was played
 */
bool run_turn(run_t *r, int dx, int dy);

/**
 * @brief Go on after the end of a cave
 *
 * After a win the next cave is one level deeper. After a loss a new run
 * begins. Nothing happens while the cave goes on.
 *
 * @param r run
 * @param seed number for a new run
 * @return none
 */
void run_next(run_t *r, unsigned seed);

/**
 * @brief Keep the best score in a file
 *
 * @param r run
 * @param path file, "" when there is none
 * @return true on success
 */
bool run_save(const run_t *r, const char *path);

/**
 * @brief Read the best score, 0 when the file is missing or damaged
 *
 * @param r run
 * @param path file
 * @return true when the file was good
 */
bool run_load(run_t *r, const char *path);

#endif // RUN_H
```

```c
// src/run.c
#include "run.h"
#include "dig.h"

// First four bytes of the file, the letters L, A, N and T.
#define MAGIC 0x544E414Cu
// Bytes of the file: the letters, the score and a checksum.
#define BYTES 12
// More points than anybody can get; more must be damage.
#define SCORE_MAX 1000000

void run_start(run_t *r, unsigned seed) {
  r->seed = seed, r->depth = 1, r->score = 0;
  dig_cave(&r->cave, seed, 1);
}

bool run_turn(run_t *r, int dx, int dy) {
  int before = cave_left(&r->cave);
  bool played = cave_step(&r->cave, dx, dy);
  r->score += (before - cave_left(&r->cave)) * RUN_LAMP;
  r->score += played && r->cave.end == CAVE_WON ? r->cave.oil : 0;
  r->best = r->score > r->best ? r->score : r->best;
  return played;
}

void run_next(run_t *r, unsigned seed) {
  if (r->cave.end == CAVE_WON)
    dig_cave(&r->cave, r->seed, ++r->depth);
  else if (r->cave.end != CAVE_PLAYING)
    run_start(r, seed);
}

/**
 * @brief Write or read the three numbers of the file
 *
 * @param data 12 bytes
 * @param best score
 * @param writing true writes, false reads
 * @return true when the numbers make sense
 */
static bool pass(uint8_t *data, int *best, bool writing) {
  codec_t c = {data, BYTES, 0, writing, true};
  uint32_t magic = MAGIC, crc;
  codec_u32(&c, &magic), codec_int(&c, best);
  uint32_t sum = crc = codec_crc(data, c.pos);
  codec_u32(&c, &crc);
  return c.ok && magic == MAGIC && crc == sum;
}

bool run_save(const run_t *r, const char *path) {
  uint8_t data[BYTES];
  int best = r->best;
  return path[0] != '\0' && pass(data, &best, true) &&
         SaveFileData(path, data, BYTES);
}

bool run_load(run_t *r, const char *path) {
  int size = 0, best = 0;
  uint8_t *data = FileExists(path) ? LoadFileData(path, &size) : NULL;
  bool ok = data != NULL && size == BYTES && pass(data, &best, false);
  ok = ok && best >= 0 && best <= SCORE_MAX;
  r->best = ok ? best : 0;
  return UnloadFileData(data), ok;
}
```

```c
// src/scene.h
#ifndef SCENE_H
#define SCENE_H

#include "run.h"

/**
 * @brief Draw the cave from above, the points and the oil
 *
 * @param r run
 * @param width width of the picture in pixels
 * @param height height of the picture in pixels
 * @return none
 */
void scene_draw(const run_t *r, int width, int height);

/**
 * @brief Size of a cell so that the whole cave fits
 *
 * @param width width of the picture in pixels
 * @param height height of the picture in pixels
 * @return pixels
 */
int scene_cell(int width, int height);

#endif // SCENE_H
```

```c
// src/scene.c
#include "scene.h"
#include <stdlib.h>

// Rows above the cave for the points, and in all.
#define TOP_ROWS 2
#define ALL_ROWS (CAVE_ROWS + TOP_ROWS + 1)
// Cells around the player that are lit by the lantern.
#define GLOW 4

// Colors of rock and floor, near and far.
static const Color ROCK = {52, 44, 64, 255};
static const Color FLOOR_COLOR = {122, 98, 72, 255};
static const Color LAMP_FLOOR = {214, 168, 84, 255};

int scene_cell(int width, int height) {
  int across = width / (CAVE_COLS + 1), down = height / ALL_ROWS;
  return across < down ? across : down;
}

/**
 * @brief How bright a cell is
 *
 * @param c cave
 * @param at cell
 * @return 1 beside a lit lamp or the player, less farther away
 */
static float bright(const cave_t *c, cell_t at) {
  int far = abs(at.x - c->player.x) + abs(at.y - c->player.y);
  float near = 1.0f - (float)far / (float)(GLOW + 2);
  if (cave_light(c, at))
    return 1.0f;
  return near < 0.35f ? 0.35f : near;
}

/**
 * @brief Draw rock or floor
 *
 * @param c cave
 * @param at cell
 * @param x pixels from the left
 * @param y pixels from the top
 * @param size pixels of a cell
 * @return none
 */
static void draw_ground(const cave_t *c, cell_t at, int x, int y, int size) {
  Color k = cave_light(c, at) ? LAMP_FLOOR : FLOOR_COLOR;
  k = cave_open(c, at) ? k : ROCK;
  DrawRectangle(x, y, size, size, ColorBrightness(k, bright(c, at) - 1.0f));
}

/**
 * @brief Draw a shade: a dark body with two eyes
 *
 * @param x middle, pixels from the left
 * @param y middle, pixels from the top
 * @param r half the size of a cell
 * @return none
 */
static void draw_shade(int x, int y, float r) {
  DrawCircle(x, y, r * 0.8f, (Color){28, 14, 48, 255});
  DrawCircle(x - (int)(r * 0.3f), y, r * 0.16f, RED);
  DrawCircle(x + (int)(r * 0.3f), y, r * 0.16f, RED);
}

/**
 * @brief Draw a lamp or the way out
 *
 * @param mark letter from cave_mark
 * @param x middle, pixels from the left
 * @param y middle, pixels from the top
 * @param r half the size of a cell
 * @return none
 */
static void draw_place(char mark, int x, int y, float r) {
  Vector2 middle = {(float)x, (float)y};
  if (mark == 'o' || mark == 'O')
    DrawPoly(middle, 6, r * 0.6f, 0.0f, mark == 'O' ? YELLOW : GRAY);
  if (mark == '>')
    DrawPoly(middle, 3, r * 0.8f, 0.0f, SKYBLUE);
}

/**
 * @brief Draw the thing on a cell
 *
 * @param mark letter from cave_mark
 * @param x middle, pixels from the left
 * @param y middle, pixels from the top
 * @param r half the size of a cell
 * @return none
 */
static void draw_thing(char mark, int x, int y, float r) {
  draw_place(mark, x, y, r);
  if (mark == 'S')
    draw_shade(x, y, r);
  if (mark == '@')
    DrawCircle(x, y, r * 0.7f, ORANGE), DrawCircle(x, y, r * 0.35f, WHITE);
}

/**
 * @brief Draw every cell of a cave
 *
 * @param c cave
 * @param left pixels from the left
 * @param size pixels of a cell
 * @return none
 */
static void draw_cells(const cave_t *c, int left, int size) {
  for (int i = 0; i < CAVE_CELLS; ++i) {
    cell_t at = {i % CAVE_COLS, i / CAVE_COLS};
    int x = left + at.x * size, y = (at.y + TOP_ROWS) * size;
    draw_ground(c, at, x, y, size);
    draw_thing(cave_mark(c, at), x + size / 2, y + size / 2, (float)size / 2);
  }
}

// Text below the cave, one for every state.
static const char *const TEXTS[] = {
    [CAVE_PLAYING] = "Arrows walk, SPACE waits. Light every lamp, then go out.",
    [CAVE_WON] = "You are out! ENTER goes deeper.",
    [CAVE_DARK] = "The oil is used up. ENTER begins again.",
    [CAVE_CAUGHT] = "A shade caught you. ENTER begins again."};

/**
 * @brief The points and the oil in one line
 *
 * @param r run
 * @return text, good until it is asked for again
 */
static const char *numbers(const run_t *r) {
  return TextFormat("Depth %d   Oil %d   Lamps left %d   Score %d   Best %d",
                    r->depth, r->cave.oil, cave_left(&r->cave), r->score,
                    r->best);
}

void scene_draw(const run_t *r, int width, int height) {
  int size = scene_cell(width, height), text = size * 2 / 3;
  int left = (width - CAVE_COLS * size) / 2;
  draw_cells(&r->cave, left, size);
  DrawText(numbers(r), left, size, text, r->cave.oil < 15 ? RED : RAYWHITE);
  DrawText(TEXTS[r->cave.end], left, height - size, text, LIGHTGRAY);
}
```

```c
// tests/cave_test.c
#include "dig.h"
#include "guide.h"
#include "run.h"
#include "scene.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Runs that are dug and played by the test.
#define SEEDS 10
// Levels of every run.
#define DEPTHS 6
// File for the best score of the test.
#define BEST "build/best.dat"

// A cave of one corridor, 10 cells long: columns 1 to 10 of row 1.
static cave_t hall;
// The run.
static run_t run;

/**
 * @brief Make the corridor with the player at the left and the way out
 * at the right
 *
 * @param lamp column of a lamp
 * @param shade column of a shade, 0 for none
 * @return none
 */
static void corridor(int lamp, int shade) {
  hall = (cave_t){.player = {1, 1}, .out = {10, 1}, .oil = 20};
  for (int i = 0; i < CAVE_CELLS; ++i)
    hall.rock[i / CAVE_COLS][i % CAVE_COLS] = '#';
  memset(&hall.rock[1][1], '.', 10);
  hall.lamps[0].at = (cell_t){lamp, 1}, hall.lamp_count = 1;
  hall.shades[0] = (cell_t){shade, 1}, hall.shade_count = shade > 0;
}

/**
 * @brief Walk to the right
 *
 * @param steps number of steps
 * @return none
 */
static void walk(int steps) {
  for (int i = 0; i < steps; ++i)
    cave_step(&hall, 1, 0);
}

/**
 * @brief Rock costs nothing, a step costs one oil
 *
 * @param none
 * @return none
 */
static void test_oil(void) {
  corridor(3, 0);
  assert(!cave_step(&hall, 0, 1) && !cave_step(&hall, 1, 1));
  assert(hall.oil == 20 && hall.turn == 0);
  walk(1), assert(hall.oil == 19 && cave_left(&hall) == 1);
}

/**
 * @brief A lamp gives 30 oil, once, and nobody carries more than 99
 *
 * @param none
 * @return none
 */
static void test_lamp(void) {
  corridor(3, 0), walk(2);
  assert(hall.oil == 18 + OIL_LAMP && cave_left(&hall) == 0);
  assert(cave_step(&hall, -1, 0) && cave_step(&hall, 1, 0));
  assert(hall.oil == 16 + OIL_LAMP);
  corridor(3, 0), hall.oil = 90, walk(2), assert(hall.oil == OIL_MAX);
}

/**
 * @brief The way out opens after the last lamp only, and then all is over
 *
 * @param none
 * @return none
 */
static void test_out(void) {
  corridor(3, 0), walk(9);
  assert(hall.end == CAVE_WON && !cave_step(&hall, -1, 0));
  corridor(2, 0), hall.lamps[0].at.x = 12, walk(9);
  assert(hall.end == CAVE_PLAYING && hall.player.x == 10);
}

/**
 * @brief Without a lamp it is dark after 20 turns
 *
 * @param none
 * @return none
 */
static void test_dark(void) {
  corridor(9, 0);
  for (int i = 0; i < 19; ++i)
    cave_step(&hall, 0, 0);
  assert(hall.end == CAVE_PLAYING && hall.oil == 1);
  assert(cave_step(&hall, 0, 0) && hall.end == CAVE_DARK);
}

/**
 * @brief A shade walks two turns, rests in the third, and catches the player
 *
 * @param none
 * @return none
 */
static void test_shade(void) {
  const int columns[] = {5, 4, 4, 3, 2, 2, 1};
  corridor(9, 6);
  for (int i = 0; i < 7; ++i)
    assert(hall.end == CAVE_PLAYING && cave_step(&hall, 0, 0) &&
           hall.shades[0].x == columns[i]);
  assert(hall.end == CAVE_CAUGHT);
}

/**
 * @brief A shade cannot come into the light
 *
 * @param none
 * @return none
 */
static void test_light(void) {
  corridor(2, 6), walk(1);
  for (int i = 0; i < 9; ++i)
    cave_step(&hall, 0, 0);
  assert(hall.end == CAVE_PLAYING && hall.shades[0].x > 3);
  assert(cave_light(&hall, (cell_t){3, 1}));
  assert(!cave_light(&hall, (cell_t){4, 1}));
}

/**
 * @brief Walking into a shade is the end
 *
 * @param none
 * @return none
 */
static void test_bump(void) {
  corridor(9, 2), walk(1);
  assert(hall.end == CAVE_CAUGHT && !cave_step(&hall, -1, 0));
}

/**
 * @brief Check one cave that was dug
 *
 * @param seed run
 * @param depth level
 * @return turns the guide needed
 */
static int check_cave(unsigned seed, int depth) {
  static cave_t a, b;
  int turns, tries = dig_cave(&a, seed, depth);
  assert(dig_cave(&b, seed, depth) == tries && tries < 100);
  assert(memcmp(&a, &b, sizeof(a)) == 0 && guide_wins(&a, &turns));
  assert(a.lamp_count == (depth < LAMPS_MAX ? depth + 1 : LAMPS_MAX));
  return turns;
}

/**
 * @brief Every cave can be won, and equal numbers give equal caves
 *
 * @param none
 * @return none
 */
static void test_dig(void) {
  int sum = 0;
  for (int i = 0; i < SEEDS * DEPTHS; ++i)
    sum += check_cave((unsigned)(i / DEPTHS), 1 + i % DEPTHS);
  printf("cave: %d caves can be won, in %d turns each\n", SEEDS * DEPTHS,
         sum / (SEEDS * DEPTHS));
}

/**
 * @brief Let the guide play the cave of the run to its end
 *
 * @param none
 * @return none
 */
static void play_cave(void) {
  for (cell_t s; run.cave.end == CAVE_PLAYING;) {
    s = guide_step(&run.cave);
    assert(run_turn(&run, s.x, s.y));
  }
}

/**
 * @brief Points: 10 for each lamp, 1 for each oil left
 *
 * @param none
 * @return none
 */
static void test_points(void) {
  run.best = 5, run_start(&run, 3), play_cave();
  int first = 2 * RUN_LAMP + run.cave.oil;
  assert(run.score == first && run.best == first && run.depth == 1);
  assert(!run_turn(&run, 0, 0) && run.score == first);
}

/**
 * @brief After a win one level deeper, after a loss from the beginning
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  int first = run.score;
  run_next(&run, 9), assert(run.depth == 2 && run.score == first);
  run_next(&run, 9), assert(run.depth == 2);
  run.cave.end = CAVE_DARK, run_next(&run, 9);
  assert(run.depth == 1 && run.score == 0 && run.seed == 9);
  assert(run.best == first);
}

/**
 * @brief The best score comes back
 *
 * @param none
 * @return none
 */
static void test_best(void) {
  run.best = 1234, assert(run_save(&run, BEST) && !run_save(&run, ""));
  run.best = 0, assert(run_load(&run, BEST) && run.best == 1234);
  assert(!run_load(&run, "build/none.dat") && !run_load(&run, ""));
}

/**
 * @brief One changed bit in the file counts as no score
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  int size;
  unsigned char *data = LoadFileData(BEST, &size);
  data[4] ^= 1, SaveFileData(BEST, data, size), UnloadFileData(data);
  run.best = 7, assert(!run_load(&run, BEST) && run.best == 0);
}

/**
 * @brief The whole cave fits into windows of any shape
 *
 * @param none
 * @return none
 */
static void test_fits(void) {
  const int sizes[][2] = {{1100, 780}, {640, 480}, {400, 900}, {1920, 300}};
  for (int i = 0; i < 4; ++i) {
    int cell = scene_cell(sizes[i][0], sizes[i][1]);
    assert(cell > 0 && cell * CAVE_COLS <= sizes[i][0]);
    assert(cell * (CAVE_ROWS + 3) <= sizes[i][1]);
  }
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_oil(), test_lamp(), test_out(), test_dark(), test_shade();
  test_light(), test_bump(), test_dig(), test_points(), test_next();
  test_best(), test_damage(), test_fits();
  printf("cave: every test passed\n");
  return 0;
}
```

```sh
#!/bin/sh
# tests/lantern_test.sh
# Run the finished second game without a window, in a home folder of its own.
set -eu

fail() {
  echo "second game: $*"
  exit 1
}

home=$PWD/build/lantern_home
mkdir -p "$home"
ask() { env HOME="$home" XDG_DATA_HOME= APPDATA="$home" ./lantern "$@"; }

ask --check || fail "the guide lost a cave"
ask --show 7 3 >build/cave1.txt
ask --show 7 3 >build/cave2.txt
cmp -s build/cave1.txt build/cave2.txt || fail "the same numbers, two caves"
[ "$(grep -c . build/cave1.txt)" -eq 14 ] || fail "a cave has 14 rows"
[ "$(tr -cd 'S' <build/cave1.txt | wc -c)" -eq 3 ] || fail "depth 3, 3 shades"

# Not one name of the first game may be inside.
nm -g build/game/*.o | awk '$2 ~ /^[TDSBR]$/ {print $3}' | grep -v '^_*main$' |
  sort -u >build/first.txt
nm lantern | awk 'NF == 3 {print $3}' | sort -u >build/second.txt
[ -s build/first.txt ] && [ -s build/second.txt ] || fail "nm shows nothing"
both=$(comm -12 build/first.txt build/second.txt)
[ -z "$both" ] || fail "it holds parts of the first game: $both"
echo "second game: complete, repeatable, and nothing from the first"
```

```c
// tools/caveshot.c
#include "canvas.h"
#include "guide.h"
#include "rlgl.h"
#include "scene.h"
#include <stdio.h>

// Turns the guide plays before the picture is taken.
#define TURNS 24

// raylib loads its letters when it opens a window. There is no window here, so
// the tool calls the same function itself; raylib.h does not list it.
extern void LoadFontDefault(void);

// The run in the picture.
static run_t run;

/**
 * @brief Let the guide play the first turns
 *
 * @param none
 * @return none
 */
static void play(void) {
  run_start(&run, 7);
  for (int i = 0; i < TURNS; ++i) {
    cell_t s = guide_step(&run.cave);
    run_turn(&run, s.x, s.y);
  }
}

/**
 * @brief Draw the run as the program does
 *
 * @param none
 * @return none
 */
static void draw(void) {
  canvas_begin((Camera3D){.position = {0, 0, 1}, .up = {0, 1, 0}, .fovy = 60});
  EndMode3D();
  scene_draw(&run, CANVAS_W, CANVAS_H_PX);
  EndTextureMode();
}

/**
 * @brief Write the picture into a file
 *
 * @param path file
 * @return true on success
 */
static bool keep(const char *path) {
  Image picture = canvas_copy();
  bool ok = ExportImage(picture, path);
  return UnloadImage(picture), ok;
}

int main(void) {
  if (!canvas_open())
    return 1;
  LoadFontDefault(), play(), draw();
  bool ok = keep("build/cave.png");
  printf("caveshot: build/cave.png %s\n", ok ? "written" : "FAILED");
  return ok ? 0 : 1;
}
```

```make
# Makefile
# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# raylib location: Homebrew on macOS, pkg-config elsewhere
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES := $(if $(RAYLIB),-I$(RAYLIB)/include,$(shell pkg-config --cflags raylib))
LDFLAGS := $(if $(RAYLIB),-L$(RAYLIB)/lib -lraylib,$(shell pkg-config --libs raylib)) -lm

# On macOS: put raylib into the program, and name the parts of macOS it uses
ifeq ($(shell uname -s),Darwin)
  ARCHIVE := $(wildcard $(RAYLIB)/lib/libraylib.a)
  PARTS := OpenGL Cocoa IOKit QuartzCore CoreAudio CoreVideo
endif
ifneq ($(ARCHIVE),)
  LDFLAGS := $(ARCHIVE) $(foreach p,$(PARTS),-framework $(p))
  # Oldest macOS that this raylib was built for
  MACOS_MIN ?= $(shell otool -l $(ARCHIVE) | awk '/minos/ {print $$2; exit}')
endif
ifneq ($(MACOS_MIN),)
  LDFLAGS += -mmacosx-version-min=$(MACOS_MIN)
  # Object files are made for the same system as the program they end up in
  INCLUDES += -mmacosx-version-min=$(MACOS_MIN)
endif

# On macOS: the icon in the Dock is set through the Objective-C library
ifeq ($(shell uname -s),Darwin)
  LDFLAGS += -lobjc
endif

# The modules of the library. They know nothing about the game.
ENGINE := appicon codec frametime health json laps level manifest memuse \
  menu mover panel path paths prof rng safepath \
  sectors shape stopwatch textfile ticker tiledmap world

# The modules of the second game, Lantern Cave
SECOND := cave dig guide lantern lantern_main run scene

# Sources of the game, and an object file for each of them
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
GAME := $(filter-out $(ENGINE:%=src/%.c) $(SECOND:%=src/%.c),$(SRC))
OBJ := $(GAME:src/%.c=build/game/%.o)

# The library, and the only headers its users see
KLIB := build/libkengine.a
PUBLIC := build/include/kengine.h $(ENGINE:%=build/include/%.h)

# The second game: its objects see their own headers and those of the library
CAVEOBJ := $(SECOND:%=build/second/%.o)
CAVELIB := $(filter-out build/second/lantern_main.o,$(CAVEOBJ)) $(KLIB)
CAVEHEADERS := $(patsubst %,src/%.h,$(filter-out lantern_main,$(SECOND)))

# LIB is everything a test may use, without the window code
LIB := $(filter-out build/game/main.o build/game/game.o,$(OBJ)) $(KLIB)

# Words for the linker that take every module, whether it is used or not
ifeq ($(shell uname -s),Darwin)
  WHOLE := -Wl,-force_load,$(KLIB)
else
  WHOLE := -Wl,--whole-archive $(KLIB) -Wl,--no-whole-archive
endif

# Programs that are not the game. HELPERS are parts of every tool.
HELPERS := tools/canvas.c tools/replay.c tools/oldwalls.c
TESTS := $(patsubst tests/%.c,build/%,$(wildcard tests/*_test.c))
TOOLS := $(patsubst tools/%.c,build/%,$(filter-out $(HELPERS),$(wildcard tools/*.c)))
CANVAS_LIBS := $(if $(filter Darwin,$(shell uname -s)),-framework OpenGL)

# Tools that measure this computer; they need up to a minute
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile build/compare build/goals

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := kengine.exe
  CAVE := lantern.exe
else
  BIN := kengine
  CAVE := lantern
endif

# The application folder, and the folders inside it
APP := build/kENGINE.app
CONTENTS := $(APP)/Contents
# Tools that belong to packing
PACKING := build/mkplist build/iconinfo build/libcheck build/parcel

# The icon, and the picture it is made from
ICON := build/kENGINE.icns
PICTURE ?= ../../kENGINE.png

# A home folder for checks, so that no file of the player is touched
HOUSE := $(CURDIR)/build/home
TRIAL := env HOME="$(HOUSE)" XDG_DATA_HOME= APPDATA="$(HOUSE)"

# Phony targets
.PHONY: all clean run test library lantern-run report measure before review manifest release \
	check app doubleclick icon libs \
	sign gatekeeper zip

# Default target
all: $(BIN) $(CAVE)

# Executable rule
$(BIN): $(OBJ) $(KLIB)
	$(CC) $(CFLAGS) $(OBJ) $(KLIB) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools, and those for the parts of the library
build build/game build/engine build/include build/second build/cave:
	mkdir -p $@

# Object rule for the game
$(OBJ): build/game/%.o: src/%.c $(HEADERS) | build/game
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Header rule: the library comes with copies of its headers and no others
$(PUBLIC): build/include/%.h: src/%.h | build/include
	cp $< $@

# Object rule for the library. A copy is compiled in a folder without any other
# header, so a module that needs the game cannot be compiled at all.
$(ENGINE:%=build/engine/%.o): build/engine/%.o: src/%.c $(PUBLIC) | build/engine
	cp $< build/engine/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include -c build/engine/$*.c -o $@

# Library rule: all object files in one file
$(KLIB): $(ENGINE:%=build/engine/%.o)
	rm -f $@
	ar rcs $@ $^

# Second game rules. Its headers are copied to a folder of their own, so an
# include of the first game cannot be found.
$(CAVEHEADERS:src/%=build/cave/%): build/cave/%.h: src/%.h | build/cave
	cp $< $@

$(CAVEOBJ): build/second/%.o: src/%.c $(CAVEHEADERS:src/%=build/cave/%) $(PUBLIC) \
	  | build/second
	cp $< build/second/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include \
	  -c build/second/$*.c -o $@

$(CAVE): $(CAVEOBJ) $(KLIB)
	$(CC) $(CFLAGS) $(CAVEOBJ) $(KLIB) -o $(CAVE) $(LDFLAGS)

build/cave_test: tests/cave_test.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include $< $(CAVELIB) -o $@ $(LDFLAGS)

build/caveshot: tools/caveshot.c tools/canvas.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include -Itools \
	  $< tools/canvas.c $(CAVELIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Library target
library: $(KLIB)

# Proof rule: this test sees the library only, and takes all of it
build/engine_test: tests/engine_test.c $(KLIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include $< $(WHOLE) -o $@ $(LDFLAGS)

# Test rule (no window is opened)
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Tool rule (no window is opened)
build/%: tools/%.c $(HELPERS) $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc -Itools $< $(HELPERS) $(LIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Test target, in a home of its own: every test in C, then the scripts
test: $(TESTS) $(BIN) $(CAVE) build/manifest build/relnotes
	@for t in $(TESTS); do $(TRIAL) ./$$t || exit 1; done
	@$(TRIAL) sh tests/missing_test.sh
	@$(TRIAL) sh tests/build_test.sh
	@$(TRIAL) sh tests/loaders_test.sh
	@$(TRIAL) CC="$(CC)" sh tests/library_test.sh "$(INCLUDES)"
	@$(TRIAL) sh tests/modrun_test.sh
	@$(TRIAL) sh tests/lantern_test.sh

# Manifest target: write the list of files again after a change in assets/
manifest: build/manifest
	./build/manifest write

# Report target: run every tool that does not measure or pack
report: $(filter-out $(MEASURE) $(PACKING) build/review,$(TOOLS))
	@for t in $^; do ./$$t || exit 1; done

# Measure target: how fast is the game on this computer?
measure: $(MEASURE)
	@for t in $(MEASURE); do ./$$t || exit 1; done

# Before target: keep the results of today
before: build/review
	./build/review save

# Review target: compare the game with the results that were kept
review: build/review
	./build/review

# Release target. On a Mac: test, build, sign, zip, unpack elsewhere and start.
# On other systems build.sh makes the package.
ifeq ($(shell uname -s),Darwin)
release: test zip
	sh pack/trial.sh build/mac/*.zip
else
release:
	sh build.sh
endif

# Check target: try files and saving without a window, in a home of its own
check: $(BIN) | build
	mkdir -p "$(HOUSE)"
	$(TRIAL) ./$(BIN) --check

# Library target: no library may come from outside macOS (macOS)
libs: $(BIN) build/libcheck
	otool -L $(BIN) | ./build/libcheck

# Icon rule: ten pictures in one file (macOS)
$(ICON): $(PICTURE) pack/icon.sh | build
	sh pack/icon.sh $(PICTURE) $(ICON)

# Icon target: make the icon and list what is inside
icon: $(ICON) build/iconinfo
	./build/iconinfo

# App target: put program, assets and Info.plist into one folder (macOS)
app: $(BIN) build/mkplist icon libs
	rm -rf $(APP)
	mkdir -p $(CONTENTS)/MacOS $(CONTENTS)/Resources
	cp $(BIN) $(CONTENTS)/MacOS/kengine
	cp -R assets $(CONTENTS)/Resources/
	rm -f $(CONTENTS)/Resources/assets/sfx/build.sh
	cp $(ICON) $(CONTENTS)/Resources/
	./build/mkplist > $(CONTENTS)/Info.plist
	plutil -replace LSMinimumSystemVersion -string \
	  "$$(otool -l $(BIN) | awk '/minos/ {print $$2; exit}')" $(CONTENTS)/Info.plist
	plutil -lint $(CONTENTS)/Info.plist

# Sign target: seal the app without an identity, and check the seal
sign: app
	codesign --force --sign - $(APP)
	codesign --verify --strict --verbose=2 $(APP)

# Gatekeeper target: ask what another Mac would say; it says rejected
gatekeeper: sign
	-spctl --assess --verbose=2 $(APP)

# Zip target: one file to hand out, and its checksum
zip: sign build/parcel
	sh pack/zip.sh $(APP) build/mac

# Double-click target: let macOS open the app, and show what it printed
doubleclick: sign
	sh pack/doubleclick.sh $(APP)

# Run target
run: $(BIN)
	./$(BIN)

# Second game target
lantern-run: $(CAVE)
	./$(CAVE)

# Clean target
clean:
	rm -rf build $(BIN) $(CAVE)
```

## Build and run

```sh
make
make lantern-run
```

The best score is kept in a user folder of its own. Look at any cave without a window with `./lantern --show 7 3`, where 7 is the seed and 3 the depth. And let the guide play fifty of them:

```sh
./lantern --check
```

```text
lantern: 50 caves won in 2495 turns
```

That is 50 turns for each cave. Can you do better than the guide?

## Line by line

### `cave.c`: one turn

`cave_step` refuses steps into rock, two steps at once, and steps after the end. Such a step costs nothing. Otherwise the player moves and `pass_turn` does the rest in a fixed order: one oil less, `light_lamp`, `judge`, then the shades with `creep_all`, and `judge` again. The first `judge` matters. Whoever reaches the way out has won, even with a shade next to him.

`light_lamp` lights the lamp under the player and stops at 99 oil: 90 - 2 steps + 30 would be 118, so you get 99.

`judge` asks in this order: caught, won, dark, or still playing. `haunted` says whether a shade stands on a cell.

### `cave.c`: the shades

`path_field` from the library counts the steps from one cell to all others. It reads a grid of letters: `.` is free, `#` is not. `cave_field` writes such a grid. What is free depends on who looks, so it receives a function, the *view*. For a shade that is `shade_view`: light is like rock. `cave_measure` is the short way to ask with the eyes of a shade.

The counting starts at the player. `creep` then looks at the four neighbors of a shade and takes the one with the smallest number. With 5 steps left on its own cell and 4 and 6 beside it, it takes the 4. `steps_at` gives a very large number to rock and to cells with another shade. In every third turn `creep_all` does nothing.

### `cave.c`: questions

`cave_open` means floor, `cave_light` means at most one cell away from a lamp that is lit, `cave_left` counts the dark lamps, `cave_same` compares two cells. `index_of` turns a cell into a number: column 3 of row 2 is 2 * 24 + 3 = 51. `cave_mark` and `thing_mark` give the letter for a cell.

### `dig.c`

`fill` makes solid rock, `tunnel` digs, and `stagger` is one step of the digger that never enters the edge. `somewhere` tries cells by chance until one is empty floor. `furnish` places player, way out and lamps. `haunt` places the shades at least 8 steps away from you: the counter only rises when the distance is right, otherwise the same shade gets another place.

`least` returns the smaller number, for "one more lamp each time, but at most 6". `dig_once` makes one cave and asks the guide. `dig_cave` repeats that. In `shades - tries++ / PATIENCE` the division cuts off the rest: tries 0 to 19 give 0, 20 to 39 give 1.

### `guide.c`

The guide thinks about one turn at a time:

1. `feel_all` and `feel` count for every cell how near the nearest shade is.
2. `guide_view` treats cells that a shade reaches within 2 steps like rock.
3. `choose` looks for the nearest dark lamp on the safe ground, or for the way out when all are lit. `nearer` compares two goals.
4. `toward` returns the first step of the way there.
5. Is there no safe goal? Then `flee` takes the neighbor that is farthest from all shades, and `safety` measures that.

`guide_step` does this for one turn. `guide_wins` plays a *copy* of the cave to the end, so that your cave is untouched.

### `run.c`

`run_start` begins at depth 1. `run_turn` plays a turn and counts points: the number of dark lamps before minus the number after, times 10. `run_next` goes deeper after a win and starts again after a loss.

`pass` writes or reads the 12 bytes of the file: the letters `LANT`, the score and a checksum. `run_save` and `run_load` use it. Remember `codec` from `0xCC`: the same lines work in both directions. A damaged file counts as "no best score yet".

### `scene.c`

`scene_cell` finds the largest cell with which everything fits. In our window of 1,100 by 780 pixels that is 1,100 / 25 = 44 across and 780 / 17 = 45 down, so 44. `bright` makes cells darker the farther they are from you. `draw_ground`, `draw_place`, `draw_shade` and `draw_thing` draw one cell, `draw_cells` all of them, and `numbers` builds the line at the top. `scene_draw` puts it together. It uses circles and polygons only, so the game has no picture files besides its icon.

### `lantern.c`

`hit` is 1 when a key was pressed or is held. `control` subtracts: right minus left gives 1, 0 or -1. `draw` draws one frame, `open_window` opens a window whose size stays fixed and sets the icon, and `play` is the loop. `check` and `show` do the jobs without a window. `lantern_run` names the program for the library and chooses.

### `caveshot.c`

This tool makes a picture without a window, on the canvas from `0xE3`. `play` lets the guide take 24 turns, `draw` draws, `keep` writes `build/cave.png`.

## Under the hood

- **The guide is no genius.** It never plans more than one goal ahead. So "the guide loses" does not mean "nobody can win". We throw away some caves that a clever player could win. That is fine: we need good caves, not all of them.
- **Two shades cannot share a cell.** They would look like one. `steps_at` makes the cell of another shade as bad as rock.
- **The same trick as in kENGINE.** The rules know neither window nor keys. That is why the tests, the solver and the digger can all play the game, thousands of turns in a moment.
- **Two programs, one folder.** Headers of the second game are copied to `build/cave`, and it is compiled without seeing the first. This is the wall from `0xF2` once more.

## Testing

```text
cave: 60 caves can be won, in 46 turns each
cave: every test passed
lantern: 50 caves won in 2495 turns
second game: complete, repeatable, and nothing from the first
```

`cave_test.c` checks the rules in a corridor 10 cells long, where every result can be counted on fingers. A shade starts in column 6, the player waits in column 1. The columns of the shade must be 5, 4, 4, 3, 2, 2, 1, and then you are caught. The repeated numbers are its rests.

`lantern_test.sh` asks for the same cave twice, and compares. Then it lists all names of the program with `nm` and looks for one that the shooter defines. There is none.

Four broken versions failed as they should: shades without a rest, shades that walk through light, a way out that is open from the start, and a digger that does not ask the guide.

We played it in a hidden window as well: the guide pressed the keys, won four caves and we looked at the pictures. Whether it is fun, no test can measure. That part is yours.

## Common mistakes

- **Moving the shades before looking for the win.** Then you are caught on the last step, and it feels unfair.
- **Placing things first and digging later.** A lamp in the rock cannot be reached.
- **Taking the seed from the clock inside the digger.** Then no cave can be repeated and no bug can be found again. Only `lantern.c` looks at the clock, once for each run.
- **Copying the shooter and changing pictures.** Then you test nothing about the library.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You finished at least one cave and know why you lost the others.
- `./lantern --check` wins 50 caves.
- You can explain why all floor of a cave hangs together.
- You can name five modules of the library that the game uses.
- `make test` passes.

## Exercises

1. You have 88 oil and take one step onto a dark lamp. How much do you have then?
2. A shade is 5 steps away and you stand still. In which turn can it reach you at the latest? Use the list 5, 4, 4, 3, 2, 2, 1.
3. Let a lamp give 20 oil and run `make test`. What happens to the digger?
4. Add a treasure that gives 25 points but lies far away from all lamps. Which files do you have to change?

## Answers

1. 88 - 1 + 30 = 117, but the most is 99.
2. The seventh turn, as in the list: five steps and two rests.
3. `test_lamp` still passes, because it uses the name `OIL_LAMP`. The digger throws away more caves, since the guide runs out of oil more often.
4. `cave.h` and `cave.c` for the rule and the letter, `dig.c` for the place, `run.c` for the points and `scene.c` for the picture. And `cave_test.c`.

## What you learned

- A second user shows whether a library is one.
- Rules without window and keys can be tested, solved and repeated.
- A solver turns "I hope this level can be won" into "I know it".
- Small games are finished games.

## Next

Two games use the library now, and soon somebody will ask "what does this function do?". In [Lesson 0xF4](chapter-0xF4-api-documentation.md) a program writes the answer book.
