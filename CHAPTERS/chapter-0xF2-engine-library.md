# Lesson 0xF2 - The Engine Library

> **Before you start:** [Lesson 0xF1 - Map Packs](chapter-0xF1-map-packs.md)
>
> **Goal:** cut the reusable part out of the game. At the end there is one file, `libkengine.a`, and a folder with 25 headers. Another program can use them without a single line of our shooter. We do not only claim that. A test program and the linker prove it.
>
> **Files:** [`lessons/0xF2-engine-library/`](../lessons/0xF2-engine-library/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xF1` finished
- The word *header*: a `.h` file that tells other files which functions exist

## New words

| Word | Meaning |
| --- | --- |
| library | code that other programs use |
| static library | an archive of compiled files that the linker copies into a program; it ends in `.a` |
| object file | one compiled `.c` file, not yet a program; it ends in `.o` |
| linker | the program that joins object files to one program |
| symbol | a name in an object file, such as `level_load` |
| dependency | something that another thing needs |
| public header | a header that belongs to the library and that its users see |
| umbrella header | one header that includes all the others |

## Which way do the arrows point?

Two files depend on each other when one uses the other. Draw an arrow from the user to the used:

```text
game.c  ->  sim.c  ->  mover.c  ->  level.c  ->  tiledmap.c  ->  json.c
```

If all arrows go from left to right, we can cut the row at any place. The right half works alone. If only one arrow goes back, from `level.c` to `sim.c` for example, there is no cut: whoever takes `level.c` gets the whole game with it.

So the work of this lesson is not writing. It is finding arrows that point back, and turning them around.

## Three arrows that pointed back

We sorted all modules into two groups. 24 of them look reusable: maps, heights, paths, doors, menus, files, clocks. Three of these knew things they should not know.

| Module | What it knew | How we turned the arrow |
| --- | --- | --- |
| `world.c` | `mods_file` and the name of our wall picture | the game hands over the file name: `world_load(const char *tiles)` |
| `paths.c` | the name "kENGINE" and our proof file | the game says both at the start: `paths_app("kENGINE", "assets/tiles.png")` |
| `level.h` | red keys, exits and secrets | the list moved into a header of the game, `special.h` |

The trick is the same each time. The lower module does not *know* the value, it *receives* it. In `paths.c` that looks harmless, but think of the second game in the next lesson: with "kENGINE" built in, it would write its results into the folder of the first.

## A library that cannot cheat

We could write "please do not include `sim.h` here" into a file, and in a year somebody would do it anyway. It is better if the mistake is impossible.

The `Makefile` copies the 25 public headers into `build/include`. Then it copies each module of the library to `build/engine` and compiles it there. The compiler looks for headers in the folder of the file and in `build/include`, and `sim.h` is in neither. We tried it:

```text
build/smuggle/bad.c:1:10: fatal error: 'sim.h' file not found
```

A second way to cheat needs no header. C lets you write `extern int sim_eye(void);` and call it. The compiler believes you, and in the finished game it works, because `sim.c` is there. Only the library alone would fail. We need a proof for that, too.

## A proof with `nm`

The tool `nm` lists the names in an object file. `nm -u` shows those that are used but not defined. We make two lists:

- everything the library is looking for
- everything the game defines

`comm -12` prints the lines that two sorted lists share. If there is even one, the library needs the game.

The second proof is a program. `engine_test.c` is linked with the library and raylib and nothing else, and the option `-force_load` makes the linker take all 24 modules, whether they are used or not. If one of them needed something from the game, there would be no program.

## The code

```text
src/
  kengine.h                    <- new: includes every public header
  special.h                    <- new: what a line can do, moved out of level.h
  bot.c                        <- changed: includes special.h
  game.c                       <- changed: hands over both
  level.h                      <- changed: no longer knows keys and exits
  lines.c                      <- changed: includes special.h
  mapcheck.c                   <- changed: includes special.h
  paths.h, paths.c             <- changed: receives the name of the program
  reach.c                      <- changed: includes special.h
  sim.c                        <- changed: includes special.h
  world.h, world.c             <- changed: receives the name of the picture
tests/
  engine_test.c                <- new: uses the library alone
  library_test.sh              <- new: looks at the names inside
  loaders_test.sh              <- changed: world_load is called by the game now
  paths_test.c                 <- changed: says the name first
tools/
  compare.c                    <- changed: world_load with a name
  frames.c                     <- changed: world_load with a name
  goals.c                      <- changed: world_load with a name
  loadtime.c                   <- changed: world_load with a name
  memory.c                     <- changed: world_load with a name
  profile.c                    <- changed: world_load with a name
  review.c                     <- changed: world_load with a name
  shares.c                     <- changed: world_load with a name
Makefile                       <- changed: builds library and game from object files
changes.txt                    <- changed: one more line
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
| `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0`, `0xF1` |
| `sim.h` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h` | what happens when a line is used or crossed | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2`, `0xF0` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3`, `0xF0` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5`, `0xF0` |
| `bot.h` | a program that plays | `0xC5` |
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
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |
| `parcel.h`, `parcel.c` | name and checksum of a release | `0xEE` |
| `selfcheck.h`, `selfcheck.c` | checks the files, and lets the bot play | `0xEA`, `0xEF`, `0xF1` |
| `safepath.h`, `safepath.c` | finds files inside a folder and refuses every way out | `0xF0` |
| `modcheck.h`, `modcheck.c` | checks a picture, sound or map of a mod | `0xF0`, `0xF1` |
| `mods.h`, `mods.c` | lists the mods and chooses between their files and ours | `0xF0` |
| `reach.h` | looks for a way from the start to an exit | `0xF1` |
| `mapcheck.h` | checks a map and explains what is wrong | `0xF1` |
| `packs.h`, `packs.c` | reads and checks the map packs | `0xF1` |

```c
// src/kengine.h
#ifndef KENGINE_H
#define KENGINE_H

// Changes when a program must be changed to work with a new library.
#define KENGINE_LIBRARY 1

// Files, names and numbers.
#include "codec.h"
#include "json.h"
#include "manifest.h"
#include "paths.h"
#include "safepath.h"
#include "textfile.h"

// Worlds made of cells.
#include "health.h"
#include "level.h"
#include "mover.h"
#include "path.h"
#include "rng.h"
#include "sectors.h"
#include "ticker.h"
#include "tiledmap.h"

// Pictures.
#include "appicon.h"
#include "menu.h"
#include "panel.h"
#include "shape.h"
#include "world.h"

// Measuring.
#include "frametime.h"
#include "laps.h"
#include "memuse.h"
#include "prof.h"
#include "stopwatch.h"

#endif // KENGINE_H
```

```c
// src/special.h
#ifndef SPECIAL_H
#define SPECIAL_H

/**
 * @brief What a linedef does, stored in its special property
 */
typedef enum {
  SP_NONE,        // Nothing.
  SP_DOOR,        // Use: open the door with this tag.
  SP_LIFT,        // Use or walk: lower the lift with this tag.
  SP_EXIT,        // Use or walk: finish the level.
  SP_DOOR_RED,    // Use: open with the red key.
  SP_DOOR_BLUE,   // Use: open with the blue key.
  SP_DOOR_YELLOW, // Use: open with the yellow key.
  SP_SECRET,      // Walk: count a secret once.
  SP_TELEPORT,    // Walk: go to the sector with this tag.
} special_t;

#endif // SPECIAL_H
```

```c
// src/bot.c
#include "bot.h"
#include "raymath.h"
#include "special.h"
#include <math.h>
#include <stddef.h>

// Fastest turn per step in radians, about four radians per second.
#define TURN_MAX 0.07f
// Aim error that still counts as on target, in radians.
#define AIM_OK 0.05f
// Steps between two decisions about where to walk.
#define THINK_TICKS 10
// Height of an enemy's chest above its feet.
#define CHEST 0.9f

// Neighbor steps.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Queue of cells for the search.
static int queue[MAP_MAX];

/**
 * @brief First line action that works on a sector tag
 *
 * @param s simulation
 * @param tag sector tag
 * @return special, SP_NONE for tag 0 or no line
 */
static int action_for(const sim_t *s, int tag) {
  for (int i = 0; tag != 0 && i < s->level.map.line_count; ++i)
    if (s->level.map.lines[i].tag == tag &&
        s->level.map.lines[i].special != SP_TELEPORT)
      return s->level.map.lines[i].special;
  return SP_NONE;
}

/**
 * @brief Whether the player holds what a door asks for
 *
 * @param s simulation
 * @param special line action
 * @return false only for a locked door without its key
 */
static bool unlocked(const sim_t *s, int special) {
  int key = special - SP_DOOR_RED;
  return key < 0 || key > 2 || s->player.keys[key];
}

/**
 * @brief Whether the bot can get from one cell to the next
 *
 * @param s simulation
 * @param a cell index
 * @param b neighbor cell index
 * @return true when doors, keys, steps and lifts allow it
 */
static bool passable(const sim_t *s, int a, int b) {
  const tiled_map_t *m = &s->level.map;
  sector_def_t x = m->defs[m->cells[a]], y = m->defs[m->cells[b]];
  int do_a = action_for(s, x.tag), do_b = action_for(s, y.tag);
  bool lift = do_a == SP_LIFT || do_b == SP_LIFT;
  return m->cells[b] != 0 && unlocked(s, do_b) &&
         (lift || y.floor - x.floor <= STEP_UP);
}

/**
 * @brief Reach the free neighbors of one cell
 *
 * @param b bot
 * @param s simulation
 * @param c cell index
 * @param tail end of the queue, updated
 * @return none
 */
static void spread(bot_t *b, const sim_t *s, int c, int *tail) {
  int w = s->level.map.width, n = w * s->level.map.height;
  for (int d = 0; d < 4; ++d) {
    int to = c + DIRS[d][0] + DIRS[d][1] * w;
    if (to >= 0 && to < n && b->dist[to] < 0 && passable(s, c, to))
      b->dist[to] = b->dist[c] + 1, b->from[to] = c, queue[(*tail)++] = to;
  }
}

/**
 * @brief Cell index of a point
 *
 * @param s simulation
 * @param p point
 * @return cell index
 */
static int cell_of(const sim_t *s, Vector2 p) {
  return (int)p.y * s->level.map.width + (int)p.x;
}

/**
 * @brief Measure the way to every cell
 *
 * @param b bot
 * @param s simulation
 * @return none
 */
static void explore(bot_t *b, const sim_t *s) {
  int head = 0, tail = 1, start = cell_of(s, s->player.pos);
  for (int i = 0; i < MAP_MAX; ++i)
    b->dist[i] = -1;
  b->dist[start] = 0, queue[0] = start, b->target = -1, b->ready = true;
  while (head < tail)
    spread(b, s, queue[head++], &tail);
}

/**
 * @brief Whether a medkit or armor would help now
 *
 * @param h health
 * @param k item kind
 * @return true when it is worth the walk, false for any other kind
 */
static bool hurting(const health_t *h, kind_t k) {
  if (k == K_MEDKIT)
    return h->hp < HEALTH_MAX - 20.0f;
  return k == K_ARMOR && h->armor < ARMOR_MAX;
}

/**
 * @brief Whether an item would help now
 *
 * @param p player
 * @param k item kind
 * @return true when it is worth the walk
 */
static bool wanted(const player_t *p, kind_t k) {
  if (k >= K_SHOTGUN && k <= K_LAUNCHER)
    return !p->owned[WEAPON_SHOTGUN + k - K_SHOTGUN];
  if (k >= K_BULLETS && k <= K_ROCKETS)
    return p->ammo[k - K_BULLETS] < AMMO_MAX[k - K_BULLETS];
  return k <= K_ARMOR ? hurting(&p->health, k) : kind_is_item(k);
}

/**
 * @brief Walk to a cell when it is closer than the target so far
 *
 * @param b bot
 * @param cell cell index
 * @return none
 */
static void offer(bot_t *b, int cell) {
  if (b->dist[cell] >= 0 &&
      (b->target < 0 || b->dist[cell] < b->dist[b->target]))
    b->target = cell;
}

/**
 * @brief Offer every wanted item, or every living enemy
 *
 * @param b bot
 * @param s simulation
 * @param items true for items, false for enemies
 * @return none
 */
static void offer_things(bot_t *b, const sim_t *s, bool items) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (items ? wanted(&s->player, e->kind)
              : kind_is_enemy(e->kind) && !e->dead)
      offer(b, cell_of(s, e->pos));
}

/**
 * @brief Offer the cells with lines of one action
 *
 * @param b bot
 * @param s simulation
 * @param special line action
 * @return none
 */
static void offer_lines(bot_t *b, const sim_t *s, int special) {
  for (int i = 0; i < s->level.map.line_count; ++i) {
    linedef_t l = s->level.map.lines[i];
    if (l.special == special)
      offer(b, cell_of(s, Vector2Lerp(l.a, l.b, 0.5f)));
  }
}

/**
 * @brief Choose where to walk: items, enemies, exit, teleporter
 *
 * @param b bot
 * @param s simulation
 * @return none
 */
static void choose(bot_t *b, const sim_t *s) {
  offer_things(b, s, true);
  if (b->target < 0)
    offer_things(b, s, false);
  if (b->target < 0)
    offer_lines(b, s, SP_EXIT), offer_lines(b, s, SP_TELEPORT);
}

/**
 * @brief Distance from the player to a thing on the map
 *
 * @param s simulation
 * @param e thing
 * @return distance
 */
static float range_to(const sim_t *s, const ent_t *e) {
  return Vector2Distance(e->pos, s->player.pos);
}

/**
 * @brief Whether a thing is a living enemy with nothing in between
 *
 * @param s simulation
 * @param e thing
 * @return true when the bot can shoot at it
 */
static bool in_sight(const sim_t *s, const ent_t *e) {
  Vector3 chest = {e->pos.x, e->z + CHEST, e->pos.y};
  return kind_is_enemy(e->kind) && !e->dead &&
         level_sees(&s->level, sim_eye(s), chest);
}

/**
 * @brief Nearest living enemy in plain sight
 *
 * @param s simulation
 * @return enemy, or NULL
 */
static const ent_t *threat(const sim_t *s) {
  const ent_t *best = NULL;
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (in_sight(s, e) && (best == NULL || range_to(s, e) < range_to(s, best)))
      best = e;
  return best;
}

/**
 * @brief Shortest signed turn from one angle to another
 *
 * @param from angle in radians
 * @param to angle in radians
 * @return turn between -PI and PI
 */
static float turn_to(float from, float to) {
  return remainderf(to - from, 2.0f * PI);
}

/**
 * @brief Turn toward a point as fast as allowed
 *
 * @param s simulation
 * @param c command to fill
 * @param at point, y is height
 * @return angle that was missing before the turn
 */
static float face(const sim_t *s, cmd_t *c, Vector3 at) {
  Vector3 d = Vector3Subtract(at, sim_eye(s));
  float yaw = turn_to(s->player.yaw, atan2f(d.x, -d.z));
  float pitch = atan2f(d.y, hypotf(d.x, d.z)) - s->player.pitch;
  c->turn = Clamp(yaw, -TURN_MAX, TURN_MAX);
  c->tilt = Clamp(pitch, -TURN_MAX, TURN_MAX);
  return fmaxf(fabsf(yaw), fabsf(pitch));
}

/**
 * @brief Walk toward a point, whatever the view direction
 *
 * @param s simulation
 * @param c command to fill
 * @param to point on the map
 * @return none
 */
static void walk_to(const sim_t *s, cmd_t *c, Vector2 to) {
  Vector2 d = Vector2Subtract(to, s->player.pos);
  float slow = fminf(1.0f, Vector2Length(d) / 0.08f);
  d = Vector2Rotate(Vector2Scale(Vector2Normalize(d), slow), -s->player.yaw);
  c->strafe = d.x, c->forward = -d.y;
}

/**
 * @brief Pick a weapon for a distance
 *
 * @param p player
 * @param k enemy kind
 * @param d distance in units
 * @return weapon number from 1
 */
static int weapon_for(const player_t *p, kind_t k, float d) {
  bool big = k == K_BOSS || k == K_BRUTE || k == K_WARLOCK;
  if (big && p->owned[WEAPON_LAUNCHER] && p->ammo[AMMO_ROCKETS] > 0 && d > 3)
    return WEAPON_LAUNCHER + 1;
  if (p->owned[WEAPON_SHOTGUN] && p->ammo[AMMO_SHELLS] > 0 && d < 8)
    return WEAPON_SHOTGUN + 1;
  return p->owned[WEAPON_CHAINGUN] ? WEAPON_CHAINGUN + 1 : WEAPON_PISTOL + 1;
}

/**
 * @brief Aim at an enemy, fire, and step from side to side
 *
 * @param s simulation
 * @param c command to fill
 * @param e enemy
 * @return none
 */
static void fight(const sim_t *s, cmd_t *c, const ent_t *e) {
  Vector3 at = {e->pos.x, e->z + KINDS[e->kind].height * 0.6f, e->pos.y};
  float d = range_to(s, e);
  c->weapon = weapon_for(&s->player, e->kind, d);
  c->fire = face(s, c, at) < AIM_OK + 0.2f / fmaxf(d, 1.0f);
  c->strafe = s->tick / 45 % 2 == 0 ? 1.0f : -1.0f;
  c->forward = d < 4.0f ? -0.7f : 0.0f;
}

/**
 * @brief First cell on the way to the target
 *
 * @param b bot
 * @param here cell of the player
 * @return cell index
 */
static int next_step(const bot_t *b, int here) {
  int c = b->target < 0 ? here : b->target;
  while (c != here && b->from[c] != here)
    c = b->from[c];
  return c;
}

/**
 * @brief Walk one step along the way, using doors and lifts
 *
 * @param b bot
 * @param s simulation
 * @param c command to fill
 * @return none
 */
static void travel(const bot_t *b, const sim_t *s, cmd_t *c) {
  int w = s->level.map.width, n = next_step(b, cell_of(s, s->player.pos));
  Vector2 to = {(float)(n % w) + 0.5f, (float)(n / w) + 0.5f};
  Vector3 at = {to.x, sim_eye(s).y, to.y};
  bool open = level_fits(&s->level, to, s->player.z, 0.3f, PLAYER_HEIGHT);
  walk_to(s, c, to);
  c->use = face(s, c, at) < 0.2f && !open && s->tick % 20 == 0;
}

/**
 * @brief Whether it is time to look for a new target
 *
 * @param b bot
 * @param s simulation
 * @return true at first, every THINK_TICKS steps, and in every new cell
 */
static bool stale(const bot_t *b, const sim_t *s) {
  return !b->ready || s->tick % THINK_TICKS == 0 ||
         b->dist[cell_of(s, s->player.pos)] != 0;
}

cmd_t bot_think(bot_t *b, const sim_t *s) {
  cmd_t c = {0};
  if (stale(b, s))
    explore(b, s), choose(b, s);
  threat(s) != NULL ? fight(s, &c, threat(s)) : travel(b, s, &c);
  return c;
}
```

```c
// src/game.c
#include "game.h"
#include "appicon.h"
#include "audio.h"
#include "binds.h"
#include "credits.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "manifest.h"
#include "menu.h"
#include "paths.h"
#include "meter.h"
#include "mods.h"
#include "packs.h"
#include "polish_draw.h"
#include "prof.h"
#include "savegame.h"
#include "selfcheck.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "version.h"
#include "view.h"
#include "world.h"
#include "rlgl.h"
#include <stdio.h>
#include <string.h>

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Files in the user folder.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Menus.
static shell_t shell;
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// Story.
static intro_t intro;
// Names after the ending.
static credits_t credits;
// Fixed steps.
static ticker_t ticker;
// Shaking, flashes, sparks and footsteps.
static polish_t polish;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// True while the keys screen waits for a key.
static bool waiting;
// False after the player chose to quit.
static bool running;
// True after a level could not be loaded.
static bool failed;
// Line below the menus.
static const char *note = "";

/**
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
  polish_volume(settings.value[OPT_VOLUME]);
  if (IsWindowFullscreen() != (settings.value[OPT_FULLSCREEN] == 1))
    ToggleFullscreen();
  settings_save(&settings, paths_user(SETTINGS_FILE));
}

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT), polish_reset(&polish, &sim);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), note = "";
  shell_go(&shell, SCR_PLAY);
}

/**
 * @brief Map file of the current level
 *
 * @param none
 * @return path
 */
static const char *level_file(void) {
  const campaign_t *c = campaign_now();
  return flow.level < c->count ? c->stages[flow.level].file : "no level";
}

/**
 * @brief Load the current level of the run and play it
 *
 * A level that cannot be loaded ends the game with an error, and says why.
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  meter_load(), running = flow_enter(&flow, &sim), meter_loaded("level");
  resume();
  if (!running)
    failed = true, fprintf(stderr, "cannot load: %s\n", level_file());
}

/**
 * @brief Load or save the slot of a row
 *
 * @param command CMD_LOAD or CMD_SAVE
 * @param path file of the slot
 * @return none
 */
static void use_slot(command_t command, const char *path) {
  if (command == CMD_SAVE)
    note = save_write(path, &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(path, &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Choose the campaign of a row, and say why when it cannot be played
 *
 * @param row row, 0 for the main campaign
 * @return none
 */
static void choose_pack(int row) {
  const pack_t *p = packs_get(row - 1);
  bool ok = row == 0 || (p != NULL && p->why[0] == '\0');
  if (ok)
    campaign_use(row == 0 ? NULL : &p->campaign);
  note = ok ? "Chosen. Now start a new game." : p != NULL ? p->why : "No pack";
}

/**
 * @brief Do what a menu row asks for when it concerns the level in play
 *
 * The story belongs to the main campaign, so a pack begins with its level.
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  bool pack = campaign_now()->id[0] != '\0';
  if (command == CMD_RETRY || (command == CMD_NEW && pack))
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, paths_user(save_path(row)));
  command == CMD_PACK ? choose_pack(row) : (void)0;
}

/**
 * @brief Do what a menu row asks for when it concerns the program
 *
 * @param command command
 * @param row row it belongs to
 * @param step direction of a change
 * @return none
 */
static void execute(command_t command, int row, int step) {
  if (command == CMD_NEW)
    flow_new(&flow, row), intro = (intro_t){0};
  if (command == CMD_CHANGE && row < OPT_COUNT)
    settings_change(&settings, (option_t)row, step), apply_settings();
  waiting = command == CMD_BIND, running = running && command != CMD_QUIT;
}

/**
 * @brief Read the menu keys
 *
 * @param none
 * @return keys pressed on this frame
 */
static press_t read_press(void) {
  return (press_t){IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP),
                   IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT),
                   IsKeyPressed(KEY_ENTER), IsKeyPressed(KEY_ESCAPE)};
}

/**
 * @brief Give the picked action a key and store all keys
 *
 * @param key raylib key
 * @return none
 */
static void take_key(int key) {
  binds_set(&binds, (action_t)shell.pick, key);
  binds_save(&binds, paths_user(KEYS_FILE));
}

/**
 * @brief Give the picked action the next key that goes down
 *
 * @param none
 * @return none
 */
static void update_binding(void) {
  int key = GetKeyPressed();
  if (key == 0)
    return;
  if (key != KEY_ESCAPE)
    take_key(key);
  waiting = false;
}

/**
 * @brief Update a menu screen
 *
 * @param none
 * @return none
 */
static void update_menu(void) {
  int row;
  press_t p = read_press();
  command_t command = shell_input(&shell, p, &row);
  if (p.move != 0 || p.step != 0 || p.enter || p.back)
    audio_click(), note = "";
  execute(command, row, p.step), execute_level(command, row);
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = binds_read(&binds, settings.value[OPT_SENSITIVITY], GetFrameTime());
  c.turn += pending.turn, c.tilt += pending.tilt;
  c.use = c.use || pending.use;
  c.weapon = c.weapon != 0 ? c.weapon : pending.weapon;
  pending = c;
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  rng_t chance = sim.rng;
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending), polish_step(&polish, &sim, chance);
  audio_events(sim.events, sim.player.weapon), polish_sound(&polish);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Leave the level when it is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_DEAD)
    shell_go(&shell, SCR_DEAD);
  if (sim.status == SIM_DONE)
    shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
}

/**
 * @brief Update the running game
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  if (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())
    shell_go(&shell, SCR_PAUSE);
  check_end();
}

/**
 * @brief Move the story or the credits
 *
 * @param press true on the frame Enter went down
 * @return true when the page is over
 */
static bool turn_page(bool press) {
  if (shell.screen == SCR_INTRO)
    return intro_tick(&intro, press, GetFrameTime());
  if (shell.screen != SCR_CREDITS)
    return press;
  return credits_tick(&credits, IsKeyDown(KEY_DOWN), GetFrameTime()) || press ||
         IsKeyPressed(KEY_ESCAPE);
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  if (!turn_page(IsKeyPressed(KEY_ENTER)))
    return;
  screen_t to = shell_next(shell.screen);
  credits = (credits_t){0};
  to == SCR_PLAY ? enter_level() : shell_go(&shell, to);
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update_screen(void) {
  if (shell.screen < SCR_INTRO)
    waiting ? update_binding() : update_menu();
  else
    shell.screen == SCR_PLAY ? update_play() : update_pages();
}

/**
 * @brief Name of the pack in a row
 *
 * @param row row, 0 for the main campaign
 * @return name, or a word when there is no pack to play
 */
static const char *pack_value(int row) {
  const pack_t *p = packs_get(row - 1);
  if (p == NULL)
    return row == 0 ? "The Keep" : "-";
  return p->why[0] == '\0' ? p->name : "damaged";
}

/**
 * @brief Text on the right side of a menu row
 *
 * @param row row number
 * @return value, empty for rows without one
 */
static const char *row_value(int row) {
  if (shell.screen == SCR_OPTIONS && row < OPT_COUNT)
    return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
  if (shell.screen == SCR_KEYS)
    return waiting && row == shell.pick ? "press a key"
                                        : binds_key(binds.key[row]);
  return shell.screen == SCR_PACKS ? pack_value(row) : "";
}

/**
 * @brief Draw a menu
 *
 * @param none
 * @return none
 */
static void draw_menu(void) {
  int count;
  const row_t *rows = shell_rows(shell.screen, &count);
  menu_title(shell_title(shell.screen));
  for (int i = 0; i < count; ++i)
    menu_row(i, rows[i].text, row_value(i), i == shell.pick);
  menu_note(0.92f, note);
}

/**
 * @brief Draw the results of a level
 *
 * @param none
 * @return none
 */
static void draw_tally(void) {
  const stage_t *stages = campaign_now()->stages;
  ending_draw(stages[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", stages[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  const campaign_t *c = campaign_now();
  ending_draw(c->id[0] == '\0' ? "The keep is dark again" : c->name,
              &flow.total, flow.ticks);
  menu_note(0.8f, TextFormat("Rank: %s", ending_rank(&flow.total)));
}

/**
 * @brief Draw the level, the sparks, the HUD and the flashes
 *
 * @param c camera that already shakes
 * @return none
 */
static void draw_level(Camera3D c) {
  BeginMode3D(c), prof_begin("walls"), world_draw(&sim.level, c.position);
  prof_next("sprites"), sprites_draw(&sim, c.position);
  polish_sparks(&polish), EndMode3D();
  prof_next("hud"), hud_draw(&sim), polish_flash(&polish);
  prof_end();
}

/**
 * @brief Draw the level behind the menus while a run is going on
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = shell.screen == SCR_PLAY ? ticker_alpha(&ticker) : 1.0f;
  Camera3D c = view_camera(&sim, last_eye, alpha, angle);
  if (sim.tick > 0 && (shell.playing || shell.screen == SCR_DEAD))
    draw_level(polish_camera(&polish, c));
}

/**
 * @brief Draw a page without a menu
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  if (shell.screen == SCR_INTRO)
    intro_draw(&intro);
  if (shell.screen == SCR_TALLY)
    draw_tally();
  if (shell.screen >= SCR_ENDING)
    shell.screen == SCR_ENDING ? draw_ending() : credits_draw(&credits);
}

/**
 * @brief Draw the menu, story, results or credits of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (shell.screen < SCR_INTRO)
    draw_menu();
  else
    draw_page();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing(), ClearBackground(BLACK);
  draw_game(), draw_screen(), meter_draw();
  rlDrawRenderBatchActive(), meter_part(PART_DRAW);
  EndDrawing(), meter_part(PART_WAIT);
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = shell.screen == SCR_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Everything that happens before the picture is drawn
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_screen(), update_cursor();
  meter_part(PART_UPDATE);
}

/**
 * @brief Read the options and keys, or use the start values
 *
 * @param none
 * @return none
 */
static void load_options(void) {
  settings_reset(&settings),
      settings_load(&settings, paths_user(SETTINGS_FILE));
  binds_reset(&binds), binds_load(&binds, paths_user(KEYS_FILE));
  apply_settings();
}

/**
 * @brief Open the window
 *
 * @param none
 * @return none
 */
static void open_window(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, VERSION_TITLE), SetExitKey(KEY_NULL);
  appicon_set(mods_file("assets/icon.png"));
  meter_loaded("window");
}

/**
 * @brief Load every picture, those of the mods first
 *
 * @param none
 * @return true when every file was found
 */
static bool load_pictures(void) {
  bool ok = world_load(mods_file("assets/tiles.png"));
  ok = sprites_load() && ok, ok = hud_load() && ok;
  return meter_loaded("pictures"), ok;
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  meter_load(), open_window();
  bool ok = audio_load();
  ok = polish_load() && ok, meter_loaded("sounds");
  ok = load_pictures() && ok, load_options();
  return meter_loaded("options"), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload();
  polish_unload(), audio_unload();
  CloseWindow();
}

/**
 * @brief Remember the length of the last frame and look at the F3 key
 *
 * @param none
 * @return none
 */
static void measure(void) {
  meter_frame(GetFrameTime() * 1000.0f);
  if (IsKeyPressed(KEY_F3) && !waiting)
    meter_toggle();
}

/**
 * @brief Show one picture after the other until the player leaves
 *
 * @param none
 * @return none
 */
static void loop(void) {
  shell_go(&shell, SCR_TITLE);
  note = mods_count() > 0 ? "Playing with mods" : "";
  while (running && !WindowShouldClose())
    measure(), update(), draw();
}

/**
 * @brief Open the window and play until the player quits
 *
 * @param none
 * @return 0 on success, 1 when a file is missing
 */
static int play(void) {
  bool ok = running = start();
  loop();
  return stop(), ok && !failed ? 0 : 1;
}

/**
 * @brief Whether the first word of the command line is a certain one
 *
 * @param argc number of words
 * @param argv words
 * @param word word to look for
 * @return true when it is there
 */
static bool asked(int argc, char **argv, const char *word) {
  return argc > 1 && strcmp(argv[1], word) == 0;
}

/**
 * @brief Find the mods and the packs
 *
 * @param mods false plays without mods
 * @return none
 */
static void open_extras(bool mods) {
  if (mods)
    mods_open(paths_user(MODS_FOLDER), stderr);
  packs_open(PACKS_SHIPPED, paths_user(PACKS_FOLDER));
}

/**
 * @brief List the packs or the mods when the command line asks for it
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when it does not
 */
static int list_extras(int argc, char **argv) {
  if (asked(argc, argv, "--packs"))
    return packs_report(stdout) == 0 ? 0 : 1;
  return asked(argc, argv, "--mods") ? mods_report(stdout), 0 : -1;
}

/**
 * @brief Do something without a window when the command line asks for it
 *
 * The files of the game are checked before anything in the user folder is
 * touched, so a broken game leaves no folder behind.
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when the game should be played
 */
static int run_tool(int argc, char **argv) {
  if (asked(argc, argv, "--check"))
    return selfcheck_run();
  if (!manifest_ready(".", stderr))
    return 1;
  open_extras(!asked(argc, argv, "--no-mods"));
  return list_extras(argc, argv);
}

int game_run(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE);
  paths_app("kENGINE", "assets/tiles.png"), paths_start();
  int code = run_tool(argc, argv);
  SetTraceLogLevel(LOG_INFO);
  return code >= 0 ? code : play();
}
```

```c
// src/level.h
#ifndef LEVEL_H
#define LEVEL_H

#include "raylib.h"
#include "sectors.h"
#include "tiledmap.h"
#include <stdbool.h>

// Highest ledge a body can walk up, in units.
#define STEP_UP 0.55f

/**
 * @brief How a sector is moving
 */
typedef enum {
  MOVE_NONE, // Standing still.
  MOVE_AWAY, // Leaving its rest position.
  MOVE_WAIT, // Holding still before the way back.
  MOVE_BACK, // Returning.
} move_t;

/**
 * @brief Movement of one sector
 */
typedef struct {
  move_t state; // What it does now.
  bool lift;    // True moves the floor, false moves the ceiling.
  float goal;   // Height to reach before waiting.
  float wait;   // Seconds left to hold.
} mover_t;

/**
 * @brief A level ready to play
 */
typedef struct {
  tiled_map_t map;         // The file as loaded, never changed in play.
  sector_t live[DEF_MAX];  // Current heights.
  mover_t movers[DEF_MAX]; // Movement per sector.
} level_t;

/**
 * @brief Load a Tiled map and put every sector at rest
 *
 * @param l level
 * @param path file path
 * @return true on success, l->map.error says why not
 */
bool level_load(level_t *l, const char *path);

/**
 * @brief Current heights as a sector map
 *
 * @param l level, must outlive the view
 * @return view for the sector functions
 */
sectormap_t level_view(const level_t *l);

/**
 * @brief Highest floor under a square body
 *
 * @param l level
 * @param p center
 * @param r half width
 * @return floor height
 */
float level_floor(const level_t *l, Vector2 p, float r);

/**
 * @brief Mark every sector a square body touches
 *
 * @param l level
 * @param p center
 * @param r half width
 * @param marks one flag per sector id, only ever set to true
 * @return none
 */
void level_mark(const level_t *l, Vector2 p, float r, bool marks[DEF_MAX]);

/**
 * @brief Whether a square body can stand at a point
 *
 * @param l level
 * @param p center
 * @param z height of the feet
 * @param r half width
 * @param h body height
 * @return false in walls, above steps and under low ceilings
 */
bool level_fits(const level_t *l, Vector2 p, float z, float r, float h);

/**
 * @brief Move a body along both axes and stop at obstacles
 *
 * @param l level
 * @param p start
 * @param move wanted movement
 * @param z height of the feet
 * @param r half width
 * @param h body height
 * @return new position
 */
Vector2 level_slide(const level_t *l, Vector2 p, Vector2 move, float z, float r,
                    float h);

/**
 * @brief Distance a straight ray travels before it meets the level
 *
 * @param l level
 * @param from start, y is height
 * @param dir unit direction
 * @param max longest distance
 * @return distance, max when nothing is in the way
 */
float level_trace(const level_t *l, Vector3 from, Vector3 dir, float max);

/**
 * @brief Whether nothing solid lies between two points
 *
 * @param l level
 * @param a first point
 * @param b second point
 * @return true when the line is free
 */
bool level_sees(const level_t *l, Vector3 a, Vector3 b);

/**
 * @brief Next line crossed by a movement
 *
 * @param l level
 * @param a start
 * @param b end
 * @param from first line index to test
 * @return line index, or -1
 */
int level_crossed(const level_t *l, Vector2 a, Vector2 b, int from);

/**
 * @brief Center of the first cell of the sector with a tag
 *
 * @param l level
 * @param tag sector tag
 * @param out receives the center
 * @return false when no sector has the tag
 */
bool level_tag_center(const level_t *l, int tag, Vector2 *out);

/**
 * @brief Yaw from the spawn toward the longest free view
 *
 * @param l level
 * @return yaw in radians, 0 looks toward smaller y
 */
float level_start_yaw(const level_t *l);

#endif // LEVEL_H
```

```c
// src/lines.c
#include "lines.h"
#include "mover.h"
#include "raymath.h"
#include "special.h"
#include <math.h>

// How far the player can reach, in units.
#define REACH 1.4f

// Messages for the red, blue and yellow door.
static const char *const KEY_TEXT[3] = {
    "You need the red key", "You need the blue key", "You need the yellow key"};

/**
 * @brief Refuse an action with a message
 *
 * @param s simulation
 * @param text message
 * @return none
 */
static void deny(sim_t *s, const char *text) {
  s->events |= EV_DENIED;
  sim_say(s, text);
}

/**
 * @brief Open a door, asking for its key first
 *
 * @param s simulation
 * @param line line used
 * @return none
 */
static void open_door(sim_t *s, const linedef_t *line) {
  int key = line->special == SP_DOOR ? -1 : line->special - SP_DOOR_RED;
  if (key >= 0 && !s->player.keys[key])
    deny(s, KEY_TEXT[key]);
  else if (mover_start(&s->level, line->tag, false))
    s->events |= EV_DOOR;
}

/**
 * @brief Whether a boss still guards the exit
 *
 * @param s simulation
 * @return true while one lives
 */
static bool boss_alive(const sim_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (s->ents[i].kind == K_BOSS && !s->ents[i].dead)
      return true;
  return false;
}

/**
 * @brief Finish the level unless a boss lives
 *
 * @param s simulation
 * @return none
 */
static void leave(sim_t *s) {
  if (boss_alive(s))
    deny(s, "The Warden still stands");
  else
    s->status = SIM_DONE;
}

/**
 * @brief Do what a lift or exit line does, by use or by walking
 *
 * @param s simulation
 * @param line line
 * @return none
 */
static void act_both(sim_t *s, const linedef_t *line) {
  if (line->special == SP_EXIT)
    leave(s);
  if (line->special == SP_LIFT && mover_start(&s->level, line->tag, true))
    s->events |= EV_DOOR;
}

/**
 * @brief Whether a line opens a door
 *
 * @param line line
 * @return true for every kind of door
 */
static bool is_door(const linedef_t *line) {
  return line->special == SP_DOOR ||
         (line->special >= SP_DOOR_RED && line->special <= SP_DOOR_YELLOW);
}

/**
 * @brief Point the player can just touch
 *
 * @param p player
 * @return point REACH units ahead
 */
static Vector2 hand(const player_t *p) {
  Vector2 dir = {sinf(p->yaw), -cosf(p->yaw)};
  return Vector2Add(p->pos, Vector2Scale(dir, REACH));
}

void lines_use(sim_t *s) {
  int i = level_crossed(&s->level, s->player.pos, hand(&s->player), 0);
  if (i >= 0 && is_door(&s->level.map.lines[i]))
    open_door(s, &s->level.map.lines[i]);
  else if (i >= 0)
    act_both(s, &s->level.map.lines[i]);
}

/**
 * @brief Count a secret the first time
 *
 * @param s simulation
 * @param i line index
 * @return none
 */
static void secret(sim_t *s, int i) {
  if (s->found[i])
    return;
  s->found[i] = true, ++s->tally.secrets;
  s->events |= EV_SECRET;
  sim_say(s, "A secret is revealed!");
}

/**
 * @brief Move the player to the sector with a tag
 *
 * @param s simulation
 * @param tag sector tag
 * @return none
 */
static void teleport(sim_t *s, int tag) {
  Vector2 to;
  if (!level_tag_center(&s->level, tag, &to))
    return;
  s->player.pos = to, s->player.vz = 0.0f;
  s->player.z = level_floor(&s->level, to, PLAYER_RADIUS);
  s->events |= EV_TELEPORT;
}

/**
 * @brief Trigger one crossed line
 *
 * @param s simulation
 * @param i line index
 * @return none
 */
static void walk_line(sim_t *s, int i) {
  const linedef_t *line = &s->level.map.lines[i];
  if (line->special == SP_SECRET)
    secret(s, i);
  if (line->special == SP_TELEPORT)
    teleport(s, line->tag);
  act_both(s, line);
}

void lines_walk(sim_t *s, Vector2 before) {
  Vector2 now = s->player.pos;
  if (before.x == now.x && before.y == now.y)
    return;
  int i = level_crossed(&s->level, before, now, 0);
  for (; i >= 0; i = level_crossed(&s->level, before, now, i + 1))
    walk_line(s, i);
}
```

```c
// src/mapcheck.c
#include "mapcheck.h"
#include "reach.h"
#include "sim.h"
#include "special.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>

// Longest side of a map, because enemies find their way on 64 by 64 cells.
#define SIDE_MAX 64
// Highest and lowest floor or ceiling in units.
#define HEIGHT_MAX 64.0f
// Number of pictures in assets/tiles.png.
#define PICTURES 16

// Map that is being checked, and the place for the explanation.
static level_t level;
static char *reason;

/**
 * @brief Replace every letter that could confuse a terminal
 *
 * @param text text that may contain names from the file
 * @return none
 */
static void clean(char *text) {
  for (; *text != '\0'; ++text)
    *text = isprint((unsigned char)*text) ? *text : '?';
}

/**
 * @brief Write down a problem
 *
 * @param format text as for printf
 * @param ... values
 * @return false, so that a check can end with it
 */
static bool fail(const char *format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(reason, MAPCHECK_TEXT, format, args);
  va_end(args), clean(reason);
  return false;
}

/**
 * @brief The map is not too large and nothing in it was left out
 *
 * @param m map
 * @return true when all is well
 */
static bool check_size(const tiled_map_t *m) {
  if (m->width > SIDE_MAX || m->height > SIDE_MAX)
    return fail("%d by %d cells, at most 64 by 64", m->width, m->height);
  return m->dropped == 0 ||
         fail("%d objects have no type or are too many", m->dropped);
}

/**
 * @brief Every sector has its floor below its ceiling, at a sensible height
 *
 * @param m map
 * @return true when all is well
 */
static bool check_sectors(const tiled_map_t *m) {
  for (int i = 1; i < m->def_count; ++i) {
    float low = m->defs[i].floor, high = m->defs[i].ceil;
    if (low < -HEIGHT_MAX || high > HEIGHT_MAX || high < low)
      return fail("sector %d: floor %g and ceiling %g", i, low, high);
  }
  return true;
}

/**
 * @brief Every cell of a layer uses a picture that exists
 *
 * @param m map
 * @param layer walls, floors or ceilings
 * @return true when all is well
 */
static bool check_pictures(const tiled_map_t *m, const int *layer) {
  int w = m->width;
  for (int i = 0; i < w * m->height; ++i)
    if (layer[i] < 1 || layer[i] > PICTURES)
      return fail("cell %d,%d: there is no picture %d", i % w, i / w, layer[i]);
  return true;
}

/**
 * @brief Whether the player can stand in the middle of a cell
 *
 * @param at any point of the cell
 * @return true when there is a floor and enough room
 */
static bool standing(Vector2 at) {
  Vector2 p = {floorf(at.x) + 0.5f, floorf(at.y) + 0.5f};
  float z = level_floor(&level, p, PLAYER_RADIUS);
  return level_fits(&level, p, z, PLAYER_RADIUS, PLAYER_HEIGHT);
}

/**
 * @brief The player can stand where the level begins
 *
 * @param m map
 * @return true when all is well
 */
static bool check_start(const tiled_map_t *m) {
  int x = (int)m->spawn.x, y = (int)m->spawn.y;
  return standing(m->spawn) ||
         fail("player_start at %d,%d: no room to stand", x, y);
}

/**
 * @brief A thing is known and stands on a floor
 *
 * @param t thing
 * @return true when all is well
 */
static bool check_thing(const thing_t *t) {
  sectormap_t v = level_view(&level);
  if (kind_find(t->type) == K_NONE)
    return fail("thing at %d,%d: unknown type %s", t->x, t->y, t->type);
  return sector_id(&v, t->x, t->y) != 0 ||
         fail("%s at %d,%d: not on a floor", t->type, t->x, t->y);
}

/**
 * @brief Whether a point is inside the map or on its edge
 *
 * @param p point
 * @return true inside
 */
static bool inside(Vector2 p) {
  return p.x >= 0.0f && p.y >= 0.0f && p.x <= (float)level.map.width &&
         p.y <= (float)level.map.height;
}

/**
 * @brief Whether a line acts on a sector
 *
 * @param special what the line does
 * @return true for doors, lifts and teleporters
 */
static bool needs_tag(int special) {
  return special != SP_NONE && special != SP_EXIT && special != SP_SECRET;
}

/**
 * @brief A line that needs a sector finds one, a teleporter finds room
 *
 * @param n number of the line, from 1
 * @param l line
 * @return true when all is well
 */
static bool check_tag(int n, const linedef_t *l) {
  Vector2 to;
  bool found = level_tag_center(&level, l->tag, &to);
  if (needs_tag(l->special) && !found)
    return fail("line %d: no sector has the tag %d", n, l->tag);
  bool room = l->special != SP_TELEPORT || standing(to);
  return room || fail("line %d: no room to land", n);
}

/**
 * @brief A line lies on the map and does something we know
 *
 * @param n number of the line, from 1
 * @param l line
 * @return true when all is well
 */
static bool check_line(int n, const linedef_t *l) {
  if (!inside(l->a) || !inside(l->b))
    return fail("line %d: not on the map", n);
  if (l->special < SP_NONE || l->special > SP_TELEPORT)
    return fail("line %d: unknown special %d", n, l->special);
  return check_tag(n, l);
}

/**
 * @brief Every thing and every line is fine
 *
 * @param m map
 * @return true when all is well
 */
static bool check_objects(const tiled_map_t *m) {
  bool ok = true;
  for (int i = 0; ok && i < m->thing_count; ++i)
    ok = check_thing(&m->things[i]);
  for (int i = 0; ok && i < m->line_count; ++i)
    ok = check_line(i + 1, &m->lines[i]);
  return ok;
}

/**
 * @brief The cells of the map make sense
 *
 * @param m map
 * @return true when all is well
 */
static bool check_cells(const tiled_map_t *m) {
  return check_size(m) && check_sectors(m) && check_pictures(m, m->walls) &&
         check_pictures(m, m->floors) && check_pictures(m, m->ceilings);
}

bool mapcheck_file(const char *path, char *why) {
  const tiled_map_t *m = &level.map;
  reason = why, why[0] = '\0';
  if (!level_load(&level, path))
    return fail("%s", tiled_error_name(m->error));
  return check_cells(m) && check_start(m) && check_objects(m) &&
         (reach_exit(&level) || fail("no way from the start to an exit"));
}
```

```c
// src/paths.h
#ifndef PATHS_H
#define PATHS_H

#include <stdbool.h>
#include <stddef.h>

// Longest folder name we accept, with the end of the text.
#define PATHS_MAX 512

/**
 * @brief Systems the game is made for
 */
typedef enum {
  OS_MACOS,   // Apple computers.
  OS_LINUX,   // Linux and similar systems.
  OS_WINDOWS, // Windows.
} os_t;

// Function that looks up an environment variable, NULL when it is not set.
typedef const char *(*env_fn)(const char *name);
// Function that renames a file and returns 0 on success.
typedef int (*rename_fn)(const char *from, const char *to);

/**
 * @brief System this program was built for
 *
 * @param none
 * @return system
 */
os_t paths_os(void);

/**
 * @brief Name the program, before any other function of this module is called
 *
 * @param name name of its folder for saves, such as "kENGINE"
 * @param proof a file that is there when the assets are there, NULL when the
 * program has none
 * @return none
 */
void paths_app(const char *name, const char *proof);

/**
 * @brief Work out the folder for saves, options and keys
 *
 * Nothing is created. Any system can be asked for on any other.
 *
 * @param os system
 * @param env looks up environment variables
 * @param out receives the folder without a slash at the end
 * @param size room in out
 * @return false when no variable helps or the name is too long
 */
bool paths_user_folder(os_t os, env_fn env, char *out, size_t size);

/**
 * @brief Go to the assets and remember where the user folder belongs
 *
 * No folder is created yet. A program without assets stays where it is.
 *
 * @param os system
 * @param env looks up environment variables
 * @param program folder of the program, with a slash at the end
 * @return true when the assets were found
 */
bool paths_begin(os_t os, env_fn env, const char *program);

/**
 * @brief The same for the system and the program that are running
 *
 * @param none
 * @return true when the assets were found
 */
bool paths_start(void);

/**
 * @brief Full name of a file in the user folder
 *
 * The folder is created if it does not exist.
 *
 * @param name name such as "slot1.sav"
 * @return path, valid until the next call, empty when there is no folder
 */
const char *paths_user(const char *name);

/**
 * @brief Give a new file the name of an old one, which it replaces
 *
 * @param from new file
 * @param to name of the old file, which may exist or not
 * @return true on success, on failure the old file is still there
 */
bool paths_replace(const char *from, const char *to);

/**
 * @brief The same with another function for renaming, for tests
 *
 * @param move renames one file
 * @param from new file
 * @param to name of the old file
 * @return true on success
 */
bool paths_replace_with(rename_fn move, const char *from, const char *to);

#endif // PATHS_H
```

```c
// src/paths.c
#include "paths.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// System this program was built for. Only one of the three lines is used.
#if defined(_WIN32)
#define OS_HERE OS_WINDOWS
#elif defined(__APPLE__)
#define OS_HERE OS_MACOS
#else
#define OS_HERE OS_LINUX
#endif
// Number of rows in the table of user folders.
#define PLACES 4

/**
 * @brief One way to find the user folder
 */
typedef struct {
  os_t os;              // System it belongs to.
  const char *variable; // Environment variable with a folder.
  const char *rest;     // Way from there to the folder of the program.
} place_t;

// User folders. The first row that fits the system and has a value wins.
static const place_t PLACE[PLACES] = {
    {OS_MACOS, "HOME", "/Library/Application Support/"},
    {OS_LINUX, "XDG_DATA_HOME", "/"},
    {OS_LINUX, "HOME", "/.local/share/"},
    {OS_WINDOWS, "APPDATA", "\\"},
};
// Name of the program, and a file that is there when the assets are there.
static const char *app = "kengine-program", *sign;
// The user folder, empty when there is none.
static char user[PATHS_MAX];

os_t paths_os(void) { return OS_HERE; }

void paths_app(const char *name, const char *proof) {
  app = name, sign = proof;
}

/**
 * @brief Whether a folder name is complete, from the root of the disk on
 *
 * @param os system
 * @param path folder name, NULL when there is none
 * @return true for names such as "/home/ana" or "C:\\Users\\Ana"
 */
static bool absolute(os_t os, const char *path) {
  if (path == NULL || path[0] == '\0')
    return false;
  if (os != OS_WINDOWS)
    return path[0] == '/';
  return path[1] == ':' || strncmp(path, "\\\\", 2) == 0;
}

bool paths_user_folder(os_t os, env_fn env, char *out, size_t size) {
  for (const place_t *p = PLACE; p < PLACE + PLACES; ++p) {
    const char *base = p->os == os ? env(p->variable) : NULL;
    if (absolute(os, base))
      return (size_t)snprintf(out, size, "%s%s%s", base, p->rest, app) < size;
  }
  return false;
}

/**
 * @brief Make a folder the working folder if the assets are in it
 *
 * @param program folder of the program
 * @param rest way from there to the folder to try
 * @return true when the assets were found
 */
static bool enter(const char *program, const char *rest) {
  const char *folder = TextFormat("%s%s", program, rest);
  return FileExists(TextFormat("%s%s", folder, sign)) &&
         ChangeDirectory(folder) == 0;
}

bool paths_begin(os_t os, env_fn env, const char *program) {
  if (!paths_user_folder(os, env, user, sizeof(user)))
    user[0] = '\0';
  return sign == NULL || enter(program, "../Resources/") ||
         enter(program, "") || FileExists(sign);
}

/**
 * @brief Look up an environment variable
 *
 * @param name name
 * @return value, NULL when it is not set
 */
static const char *lookup(const char *name) { return getenv(name); }

bool paths_start(void) {
  return paths_begin(paths_os(), lookup, GetApplicationDirectory());
}

const char *paths_user(const char *name) {
  static char path[PATHS_MAX + 32];
  int n = snprintf(path, sizeof(path), "%s/%s", user, name);
  bool ok = user[0] != '\0' && n < (int)sizeof(path);
  return ok && MakeDirectory(user) == 0 ? path : "";
}

/**
 * @brief Swap two files in three steps, and undo the first if a later one fails
 *
 * @param move renames one file
 * @param from new file
 * @param to name of the old file
 * @return true on success
 */
static bool swap(rename_fn move, const char *from, const char *to) {
  const char *old = TextFormat("%s.old", to);
  remove(old);
  if (move(to, old) != 0)
    return false;
  bool ok = move(from, to) == 0;
  return (ok ? remove(old) : move(old, to)) == 0 && ok;
}

bool paths_replace_with(rename_fn move, const char *from, const char *to) {
  return move(from, to) == 0 || swap(move, from, to);
}

bool paths_replace(const char *from, const char *to) {
  return paths_replace_with(rename, from, to);
}
```

```c
// src/reach.c
#include "reach.h"
#include "defs.h"
#include "sim.h"
#include "special.h"
#include <math.h>
#include <string.h>

// How far beside a line a cell is looked up, in cells.
#define BESIDE 0.1f

// Neighbor steps.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Cells that can be reached, and keys that were found on the way.
static bool seen[MAP_MAX];
static bool keys[3];

/**
 * @brief First action of a line on a sector
 *
 * @param l level
 * @param id sector id
 * @return special, SP_NONE when no line moves the sector
 */
static int action_on(const level_t *l, int id) {
  int tag = l->map.defs[id].tag;
  for (int i = 0; tag != 0 && i < l->map.line_count; ++i)
    if (l->map.lines[i].tag == tag && l->map.lines[i].special != SP_TELEPORT)
      return l->map.lines[i].special;
  return SP_NONE;
}

/**
 * @brief Whether a door can be opened with the keys found so far
 *
 * @param special action
 * @return false for a locked door without its key
 */
static bool unlocked(int special) {
  int key = special - SP_DOOR_RED;
  return key < 0 || key > 2 || keys[key];
}

/**
 * @brief Ceiling of a sector as somebody meets it who walks through
 *
 * A door opens as high as the sector next to it.
 *
 * @param l level
 * @param id sector id
 * @param next sector id on the other side
 * @return height
 */
static float open_ceiling(const level_t *l, int id, int next) {
  int s = action_on(l, id);
  bool door = s == SP_DOOR || (s >= SP_DOOR_RED && s <= SP_DOOR_YELLOW);
  return l->live[door ? next : id].ceil;
}

/**
 * @brief Whether a body fits through from one sector to the next
 *
 * @param l level
 * @param a sector id that is left
 * @param b sector id that is entered
 * @return true when an open door, a lift or a low step allows it
 */
static bool passes(const level_t *l, int a, int b) {
  bool lift = action_on(l, a) == SP_LIFT || action_on(l, b) == SP_LIFT;
  float top = fminf(open_ceiling(l, a, b), open_ceiling(l, b, a));
  float from = l->live[a].floor, to = l->live[b].floor;
  bool room = top - fmaxf(from, to) >= PLAYER_HEIGHT;
  return unlocked(action_on(l, b)) && (lift || (to - from <= STEP_UP && room));
}

/**
 * @brief Mark a cell
 *
 * @param cell cell index
 * @return 1 when it is new, 0 otherwise
 */
static int mark(int cell) {
  int fresh = !seen[cell];
  seen[cell] = true;
  return fresh;
}

/**
 * @brief Mark one neighbor when it can be entered
 *
 * @param l level
 * @param from sector id that is left
 * @param x column of the neighbor
 * @param y row of the neighbor
 * @return 1 when it is new, 0 otherwise
 */
static int enter(const level_t *l, int from, int x, int y) {
  sectormap_t v = level_view(l);
  int to = sector_id(&v, x, y);
  return to != 0 && passes(l, from, to) ? mark(y * v.width + x) : 0;
}

/**
 * @brief Mark every neighbor that can be entered from one cell
 *
 * @param l level
 * @param x column
 * @param y row
 * @return number of new cells
 */
static int spread(const level_t *l, int x, int y) {
  int found = 0, here = l->map.cells[y * l->map.width + x];
  for (int d = 0; d < 4; ++d)
    found += enter(l, here, x + DIRS[d][0], y + DIRS[d][1]);
  return found;
}

/**
 * @brief Spread from every cell found so far
 *
 * @param l level
 * @return number of new cells
 */
static int walk(const level_t *l) {
  int found = 0, w = l->map.width;
  for (int i = 0; i < w * l->map.height; ++i)
    found += seen[i] ? spread(l, i % w, i / w) : 0;
  return found;
}

/**
 * @brief Take a thing when it is a new key on a cell found so far
 *
 * @param l level
 * @param t thing
 * @return 1 for a new key, 0 otherwise
 */
static int take(const level_t *l, const thing_t *t) {
  int key = (int)kind_find(t->type) - K_KEY_RED;
  if (key < 0 || key > 2 || keys[key] || !seen[t->y * l->map.width + t->x])
    return 0;
  return keys[key] = true, 1;
}

/**
 * @brief Whether the cell at a point was found
 *
 * @param l level
 * @param x column with its fraction
 * @param y row with its fraction
 * @return false in walls and outside
 */
static bool seen_at(const level_t *l, float x, float y) {
  sectormap_t v = level_view(l);
  int cx = (int)floorf(x), cy = (int)floorf(y);
  return sector_id(&v, cx, cy) != 0 && seen[cy * v.width + cx];
}

/**
 * @brief Whether the player can get to the middle of a line
 *
 * @param l level
 * @param i line
 * @return true when a cell on one of its sides was found
 */
static bool touched(const level_t *l, const linedef_t *i) {
  float x = (i->a.x + i->b.x) / 2.0f, y = (i->a.y + i->b.y) / 2.0f;
  return seen_at(l, x + BESIDE, y) || seen_at(l, x - BESIDE, y) ||
         seen_at(l, x, y + BESIDE) || seen_at(l, x, y - BESIDE);
}

/**
 * @brief Go through a line when it is a teleporter that was found
 *
 * @param l level
 * @param i line
 * @return 1 when it led to a new cell, 0 otherwise
 */
static int jump(const level_t *l, const linedef_t *i) {
  Vector2 to;
  bool ok = i->special == SP_TELEPORT && touched(l, i) &&
            level_tag_center(l, i->tag, &to);
  return ok ? mark((int)to.y * l->map.width + (int)to.x) : 0;
}

/**
 * @brief Walk, take keys and use teleporters once
 *
 * @param l level
 * @return true when something new was found
 */
static bool explore(const level_t *l) {
  int found = walk(l);
  for (int i = 0; i < l->map.thing_count; ++i)
    found += take(l, &l->map.things[i]);
  for (int i = 0; i < l->map.line_count; ++i)
    found += jump(l, &l->map.lines[i]);
  return found > 0;
}

/**
 * @brief Whether an exit is among the cells that were found
 *
 * @param l level
 * @return true when there is one
 */
static bool found_exit(const level_t *l) {
  for (int i = 0; i < l->map.line_count; ++i)
    if (l->map.lines[i].special == SP_EXIT && touched(l, &l->map.lines[i]))
      return true;
  return false;
}

bool reach_exit(const level_t *l) {
  memset(seen, 0, sizeof(seen)), memset(keys, 0, sizeof(keys));
  mark((int)l->map.spawn.y * l->map.width + (int)l->map.spawn.x);
  while (explore(l))
    continue;
  return found_exit(l);
}
```

```c
// src/sim.c
#include "sim.h"
#include "arms.h"
#include "enemy.h"
#include "item.h"
#include "lines.h"
#include "mover.h"
#include "player.h"
#include "prof.h"
#include "shot.h"
#include "special.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Seconds a message stays on the HUD.
#define MESSAGE_TIME 3.0f
// Seed of every level, so that the same input gives the same game.
#define SEED 1993u
// Room above the head at which a rising lift turns round, in units. A lift
// rises 0.033 units per step.
#define HEAD_ROOM 0.05f

/**
 * @brief Count one placed thing in the totals
 *
 * @param s simulation
 * @param k kind
 * @return none
 */
static void count_thing(sim_t *s, kind_t k) {
  if (kind_is_enemy(k))
    ++s->tally.enemies;
  if (kind_is_item(k))
    ++s->tally.item_total;
}

/**
 * @brief Place one thing from the map
 *
 * @param s simulation
 * @param i thing index
 * @return none
 */
static void place(sim_t *s, int i) {
  const thing_t *t = &s->level.map.things[i];
  Vector2 pos = {(float)t->x + 0.5f, (float)t->y + 0.5f};
  kind_t k = kind_find(t->type);
  s->ents[i] = (ent_t){.kind = k, .pos = pos, .hp = KINDS[k].hp};
  s->ents[i].z = level_floor(&s->level, pos, 0.1f);
  count_thing(s, k);
}

/**
 * @brief Count the secret lines
 *
 * @param s simulation
 * @return none
 */
static void count_secrets(sim_t *s) {
  for (int i = 0; i < s->level.map.line_count; ++i)
    if (s->level.map.lines[i].special == SP_SECRET)
      ++s->tally.secret_total;
}

/**
 * @brief Place every thing and count the secrets
 *
 * @param s simulation
 * @return none
 */
static void populate(sim_t *s) {
  count_secrets(s);
  for (int i = 0; i < s->level.map.thing_count; ++i)
    place(s, i);
}

bool sim_load(sim_t *s, const char *path, int skill) {
  memset(s, 0, sizeof(*s));
  if (!level_load(&s->level, path))
    return false;
  s->skill = skill < 0 ? 0 : (skill > 2 ? 2 : skill);
  rng_seed(&s->rng, SEED), player_spawn(s), populate(s);
  return enemy_navigate(s), true;
}

void sim_carry(sim_t *s, const player_t *from) {
  s->player.health = from->health;
  s->player.weapon = from->weapon;
  memcpy(s->player.ammo, from->ammo, sizeof(from->ammo));
  memcpy(s->player.owned, from->owned, sizeof(from->owned));
}

/**
 * @brief Mark the sectors touched by the player or a living enemy
 *
 * @param s simulation
 * @param busy flags per sector id
 * @return none
 */
static void mark_bodies(const sim_t *s, bool busy[DEF_MAX]) {
  level_mark(&s->level, s->player.pos, PLAYER_RADIUS, busy);
  for (int i = 0; i < ENT_MAX; ++i)
    if (kind_is_enemy(s->ents[i].kind) && !s->ents[i].dead)
      level_mark(&s->level, s->ents[i].pos, PLAYER_RADIUS, busy);
}

/**
 * @brief Send every returning lift under the player down again
 *
 * @param s simulation
 * @return none
 */
static void turn_lifts(sim_t *s) {
  bool under[DEF_MAX] = {false};
  level_mark(&s->level, s->player.pos, PLAYER_RADIUS, under);
  for (int i = 1; i < DEF_MAX; ++i)
    if (under[i] && s->level.movers[i].lift &&
        s->level.movers[i].state == MOVE_BACK)
      s->level.movers[i].state = MOVE_AWAY;
}

/**
 * @brief Whether a rising lift is about to press the player against a ceiling
 *
 * A player who stands half on a lift keeps the ceiling next to it above one
 * shoulder.
 *
 * @param s simulation
 * @return true when less than HEAD_ROOM is left
 */
static bool pinched(const sim_t *s) {
  const player_t *p = &s->player;
  return !level_fits(&s->level, p->pos, p->z, PLAYER_RADIUS,
                     PLAYER_HEIGHT + HEAD_ROOM);
}

/**
 * @brief Move the doors, lifts and the message clock
 *
 * @param s simulation
 * @return none
 */
static void tick_world(sim_t *s) {
  bool busy[DEF_MAX] = {false};
  mark_bodies(s, busy);
  pinched(s) ? turn_lifts(s) : (void)0;
  mover_tick(&s->level, busy, SIM_DT);
  s->message_time = fmaxf(0.0f, s->message_time - SIM_DT);
  ++s->tick;
}

/**
 * @brief Let everything act once, one zone of the profiler after the other
 *
 * @param s simulation
 * @param c player intent
 * @return none
 */
static void act(sim_t *s, const cmd_t *c) {
  Vector2 before = s->player.pos;
  prof_begin("doors"), tick_world(s);
  prof_next("player"), player_tick(s, c), lines_walk(s, before);
  prof_next("items"), item_tick(s), prof_next("weapons"), arms_tick(s, c);
  prof_next("enemies"), enemy_tick(s), prof_next("shots"), shot_tick(s);
  prof_end();
}

void sim_tick(sim_t *s, const cmd_t *c) {
  s->events = 0;
  if (s->status == SIM_PLAYING)
    prof_begin("step"), act(s, c), prof_end();
}

void sim_say(sim_t *s, const char *text) {
  snprintf(s->message, sizeof(s->message), "%s", text);
  s->message_time = MESSAGE_TIME;
}

Vector3 sim_eye(const sim_t *s) {
  return (Vector3){s->player.pos.x, s->player.z + PLAYER_EYE, s->player.pos.y};
}

Vector3 sim_look(const sim_t *s) {
  float c = cosf(s->player.pitch);
  return (Vector3){sinf(s->player.yaw) * c, sinf(s->player.pitch),
                   -cosf(s->player.yaw) * c};
}
```

```c
// src/world.h
#ifndef WORLD_H
#define WORLD_H

#include "level.h"

/**
 * @brief Load the tile picture
 *
 * @param tiles file with 4 by 4 tiles
 * @return true on success
 */
bool world_load(const char *tiles);

/**
 * @brief Free the tile picture
 *
 * @param none
 * @return none
 */
void world_unload(void);

/**
 * @brief Draw every floor, ceiling and wall at its current height
 *
 * Call it between BeginMode3D and EndMode3D. The triangles stay in the memory
 * of the graphics card until a height changes or another level comes.
 *
 * @param l level
 * @param eye viewer, far surfaces are drawn darker
 * @return none
 */
void world_draw(const level_t *l, Vector3 eye);

/**
 * @brief Corners of the triangles that the graphics card keeps
 *
 * @param none
 * @return count
 */
int world_corners(void);

/**
 * @brief Brightness of a surface at a distance
 *
 * @param d distance in units
 * @return 0.12 far away to 1 at the eye
 */
float world_light(float d);

#endif // WORLD_H
```

```c
// src/world.c
#include "world.h"
#include "raymath.h"
#include "shape.h"
#include <string.h>

// Distance at which light has faded.
#define FADE 20.0f
// Smallest brightness.
#define DARKEST 0.12f
// Place of the colors among the buffers of a mesh.
#define COLORS 3

// Tile picture, drawn with the normal shader of raylib.
static Material material;
// Triangles of the level, and the level they were made from.
static shape_t shape;
static level_t drawn;
// The same triangles in the memory of the graphics card.
static Mesh mesh;

bool world_load(const char *tiles) {
  Texture2D picture = LoadTexture(tiles);
  SetTextureFilter(picture, TEXTURE_FILTER_POINT);
  material = LoadMaterialDefault();
  SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, picture);
  return picture.id != 0;
}

/**
 * @brief Free the triangles on the graphics card
 *
 * The arrays belong to shape, so UnloadMesh must not free them.
 *
 * @param none
 * @return none
 */
static void unload_mesh(void) {
  mesh.vertices = mesh.texcoords = NULL, mesh.colors = NULL;
  if (mesh.vboId != NULL)
    UnloadMesh(mesh);
  mesh = (Mesh){0};
}

void world_unload(void) {
  unload_mesh(), shape_free(&shape);
  UnloadMaterial(material);
}

float world_light(float d) { return Clamp(1.0f - d / FADE, DARKEST, 1.0f); }

int world_corners(void) { return shape.count; }

/**
 * @brief Copy the triangles to the graphics card
 *
 * @param none
 * @return none
 */
static void send_mesh(void) {
  unload_mesh();
  mesh.vertexCount = shape.count, mesh.triangleCount = shape.count / 3;
  mesh.vertices = (float *)shape.pos, mesh.texcoords = (float *)shape.uv;
  mesh.colors = (unsigned char *)shape.color;
  UploadMesh(&mesh, true);
}

/**
 * @brief Whether the triangles fit the level as it is now
 *
 * @param l level
 * @return false after another level was loaded and while something moves
 */
static bool current(const level_t *l) {
  return memcmp(drawn.live, l->live, sizeof(l->live)) == 0 &&
         memcmp(&drawn.map, &l->map, sizeof(l->map)) == 0;
}

/**
 * @brief Collect all triangles of a level that has changed and send them
 *
 * @param l level
 * @param eye viewer
 * @return none
 */
static void renew(const level_t *l, Vector3 eye) {
  memcpy(&drawn, l, sizeof(drawn)), shape_build(&shape, l);
  shape_light(&shape, eye);
  shape.count > 0 ? send_mesh() : unload_mesh();
}

/**
 * @brief Send only the light, for a level that has not changed
 *
 * @param eye viewer
 * @return none
 */
static void relight(Vector3 eye) {
  shape_light(&shape, eye);
  int size = shape.count * (int)sizeof(Color);
  if (size > 0)
    UpdateMeshBuffer(mesh, COLORS, shape.color, size, 0);
}

void world_draw(const level_t *l, Vector3 eye) {
  current(l) ? relight(eye) : renew(l, eye);
  if (shape.count > 0)
    DrawMesh(mesh, material, MatrixIdentity());
}
```

```c
// tests/engine_test.c
#include "kengine.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A map of the pack that comes with the game. Any Tiled map would do.
#define MAP "assets/packs/annex/store.json"

// Level of the test and its triangles.
static level_t level;
static shape_t shape;

/**
 * @brief A map becomes a level with walls, floors and a way through it
 *
 * @param none
 * @return none
 */
static void test_level(void) {
  Vector2 start = {1.5f, 1.5f}, east = {1.0f, 0.0f};
  assert(level_load(&level, MAP) && level.map.width == 20);
  assert(level_floor(&level, start, 0.3f) == 0.0f);
  Vector2 p = level_slide(&level, start, east, 0.0f, 0.3f, 1.7f);
  assert(p.x == 2.5f && !level_fits(&level, (Vector2){0, 0}, 0, 0.3f, 1.7f));
}

/**
 * @brief Triangles of the level at its current heights
 *
 * @param none
 * @return number of corners
 */
static int corners(void) {
  assert(shape_build(&shape, &level));
  return shape.count;
}

/**
 * @brief A door opens, and the triangles follow it
 *
 * @param none
 * @return none
 */
static void test_door(void) {
  const bool busy[DEF_MAX] = {false};
  int closed = corners(), tag = 1;
  assert(closed > 0 && mover_start(&level, tag, false));
  for (int i = 0; i < 60; ++i)
    mover_tick(&level, busy, 1.0f / 60.0f);
  assert(corners() != closed), shape_free(&shape);
}

/**
 * @brief A way around a wall is found
 *
 * @param none
 * @return none
 */
static void test_path(void) {
  static field_t f;
  const char *const rows[] = {"...", ".#.", ".#."};
  cell_t way[9];
  path_field(&f, &(grid_t){3, 3, rows}, (cell_t){0, 2});
  assert(path_route(&f, (cell_t){2, 2}, way, 9) == 7);
}

/**
 * @brief A number survives the way into bytes and back
 *
 * @param none
 * @return none
 */
static void test_codec(void) {
  uint8_t bytes[4];
  uint32_t in = 0xCAFE1234u, back = 0;
  codec_t w = {bytes, 4, 0, true, true}, r = {bytes, 4, 0, false, true};
  codec_u32(&w, &in), codec_u32(&r, &back);
  assert(w.ok && r.ok && back == in && bytes[0] == 0x34);
}

/**
 * @brief Pretended environment with one home folder
 *
 * @param name name of a variable
 * @return value, NULL when it is not set
 */
static const char *fake_env(const char *name) {
  return strcmp(name, "HOME") == 0 ? "/home/ana" : NULL;
}

/**
 * @brief Another program gets a user folder of its own
 *
 * @param none
 * @return none
 */
static void test_paths(void) {
  char out[PATHS_MAX];
  paths_app("Other Game", NULL);
  assert(paths_user_folder(OS_LINUX, fake_env, out, sizeof(out)));
  assert(strcmp(out, "/home/ana/.local/share/Other Game") == 0);
  assert(paths_begin(OS_LINUX, fake_env, "/nowhere/"));
}

/**
 * @brief Chance, clock, health and menu work without any setup
 *
 * @param none
 * @return none
 */
static void test_small(void) {
  rng_t a, b;
  ticker_t t;
  rng_seed(&a, 7), rng_seed(&b, 7), ticker_init(&t, 1.0f / 60.0f);
  assert(rng_next(&a) == rng_next(&b) && ticker_update(&t, 0.051f, 5) == 3);
  assert(menu_move(2, 3, 1) == 0 && safepath_name("a/b") &&
         !safepath_name("/"));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_level(), test_door(), test_path(), test_codec(), test_paths();
  test_small();
  printf("engine: library %d works alone\n", KENGINE_LIBRARY);
  return 0;
}
```

```sh
#!/bin/sh
# tests/library_test.sh
# Look at the finished library from the outside: which names does it need, and
# which headers does it bring along? Then try to smuggle the game in.
set -eu

fail() {
  echo "library: $*"
  exit 1
}

# Every header of the library may include only headers that come with it.
for name in $(sed -n 's/^#include "\(.*\)"/\1/p' build/include/*.h | sort -u); do
  [ "$name" = raylib.h ] || [ -f "build/include/$name" ] ||
    fail "a public header needs $name"
done

# No name that the library looks for may be defined by the game.
nm -u build/libkengine.a | awk 'NF && !/:$/ {print $NF}' | sort -u >build/needs.txt
nm -g build/game/*.o | awk '$2 ~ /^[TDSBR]$/ {print $3}' | sort -u >build/game.txt
[ -s build/needs.txt ] && [ -s build/game.txt ] || fail "nm shows nothing"
both=$(comm -12 build/needs.txt build/game.txt)
[ -z "$both" ] || fail "it needs the game: $both"

# A module that asks for a header of the game must not compile.
mkdir -p build/smuggle
printf '#include "sim.h"\nint smuggled(void) { return SIM_DT > 0.0f; }\n' \
  >build/smuggle/bad.c
if ${CC:-cc} -std=c11 $1 -Ibuild/include -c build/smuggle/bad.c \
  -o build/smuggle/bad.o 2>build/smuggle/said.txt; then
  fail "a module with sim.h was compiled"
fi
grep -q "sim.h" build/smuggle/said.txt || fail "it failed for another reason"

modules=$(ar t build/libkengine.a | grep -c '\.o$')
headers=$(ls build/include | wc -l | tr -d ' ')
echo "library: $modules modules, $headers headers, nothing from the game"
```

```sh
#!/bin/sh
# tests/loaders_test.sh
# Every picture and sound must be loaded through mods_file, or a mod could not
# replace it. The library does not know mods: world_load gets the file from the
# game. The checks in selfcheck.c and modcheck.c look at files directly.
set -eu
files=$(ls src/*.c | grep -v 'src/world.c')
bad=$(grep -nE '(Load(Texture|Sound)|world_load)\(' $files | grep -v 'mods_file(' || true)
[ -z "$bad" ] || { echo "loaded without mods_file: $bad"; exit 1; }
echo "loaders: every picture and sound asks the mods first"
```

```c
// tests/paths_test.c
#include "paths.h"
#include "raylib.h"
#include "savegame.h"
#include "selfcheck.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Folder of the lesson, with a slash at the end.
static char lesson[1024];
// Values of the three variables in the pretended environment.
static const char *home, *xdg, *appdata;
// Number of renames that still work, for a disk that fails.
static int luck;
// Level for the save files.
static flow_t flow;
static sim_t sim;

/**
 * @brief Look up a variable in the pretended environment
 *
 * @param name name
 * @return value, NULL when it is not set
 */
static const char *fake_env(const char *name) {
  if (strcmp(name, "HOME") == 0)
    return home;
  return strcmp(name, "APPDATA") == 0 ? appdata : xdg;
}

/**
 * @brief Ask for the user folder of a system
 *
 * @param os system
 * @return folder, empty when there is none
 */
static const char *folder(os_t os) {
  static char out[PATHS_MAX];
  return paths_user_folder(os, fake_env, out, sizeof(out)) ? out : "";
}

/**
 * @brief Whether a system uses a folder
 *
 * @param os system
 * @param want expected folder
 * @return true when it does
 */
static bool uses(os_t os, const char *want) {
  return strcmp(folder(os), want) == 0;
}

/**
 * @brief Every system has its own place
 *
 * @param none
 * @return none
 */
static void test_systems(void) {
  home = "/home/ana", xdg = "/data/ana", appdata = "C:\\Users\\Ana";
  assert(uses(OS_LINUX, "/data/ana/kENGINE"));
  assert(uses(OS_WINDOWS, "C:\\Users\\Ana\\kENGINE"));
  assert(uses(OS_MACOS, "/home/ana/Library/Application Support/kENGINE"));
  xdg = NULL;
  assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
}

/**
 * @brief Empty and incomplete values are not used
 *
 * @param none
 * @return none
 */
static void test_bad_values(void) {
  home = "/home/ana", xdg = "", appdata = "Roaming";
  assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
  xdg = "data", assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
  assert(uses(OS_WINDOWS, ""));
  appdata = "\\\\server\\ana";
  assert(uses(OS_WINDOWS, "\\\\server\\ana\\kENGINE"));
}

/**
 * @brief Without any variable there is no folder
 *
 * @param none
 * @return none
 */
static void test_no_values(void) {
  home = xdg = appdata = NULL;
  assert(uses(OS_MACOS, "") && uses(OS_LINUX, "") && uses(OS_WINDOWS, ""));
}

/**
 * @brief A name that does not fit is refused instead of cut
 *
 * @param none
 * @return none
 */
static void test_long(void) {
  char out[18];
  xdg = "/data/ana";
  assert(paths_user_folder(OS_LINUX, fake_env, out, 18));
  assert(!paths_user_folder(OS_LINUX, fake_env, out, 17));
}

/**
 * @brief Start with the user folder inside build/
 *
 * @param program folder of the program
 * @return true when the assets were found
 */
static bool begin(const char *program) {
  static char data[1100];
  snprintf(data, sizeof(data), "%sbuild/data dir", lesson), xdg = data;
  return paths_begin(OS_LINUX, fake_env, program);
}

/**
 * @brief Without a place for files the game still starts, but cannot save
 *
 * @param none
 * @return none
 */
static void test_no_folder(void) {
  home = xdg = NULL;
  assert(paths_begin(OS_LINUX, fake_env, lesson));
  assert(paths_user("slot1.sav")[0] == '\0' && !selfcheck_saves());
  assert(!FileExists(".tmp"));
}

/**
 * @brief From the folder "/" the assets next to the program are found
 *
 * @param none
 * @return none
 */
static void test_beside(void) {
  assert(ChangeDirectory("/") == 0 && !begin("/nowhere/"));
  assert(begin(lesson) && FileExists("assets/tiles.png"));
  assert(strstr(paths_user("slot1.sav"), "/data dir/kENGINE/slot1.sav"));
  assert(DirectoryExists(TextFormat("%sbuild/data dir/kENGINE", lesson)));
  assert(selfcheck_saves() && !FileExists(paths_user("check.sav")));
}

/**
 * @brief Make a small app with one picture in build/
 *
 * @param none
 * @return none
 */
static void make_app(void) {
  assert(MakeDirectory("build/t.app/Contents/MacOS") == 0);
  assert(MakeDirectory("build/t.app/Contents/Resources/assets") == 0);
  FileCopy("assets/tiles.png",
           "build/t.app/Contents/Resources/assets/tiles.png");
}

/**
 * @brief Starting alone creates no folder
 *
 * @param none
 * @return none
 */
static void test_late(void) {
  char data[1100];
  snprintf(data, sizeof(data), "%sbuild/never", lesson), xdg = data;
  assert(paths_begin(OS_LINUX, fake_env, lesson));
  assert(!DirectoryExists("build/never"));
}

/**
 * @brief Inside an app the assets in Resources are found first
 *
 * @param none
 * @return none
 */
static void test_bundle(void) {
  make_app();
  assert(begin(TextFormat("%sbuild/t.app/Contents/MacOS/", lesson)));
  assert(strstr(GetWorkingDirectory(), "/t.app/Contents/Resources") != NULL);
  assert(ChangeDirectory(lesson) == 0);
}

/**
 * @brief Rename as Windows does it: an existing file is never replaced
 *
 * @param from old name
 * @param to new name
 * @return 0 on success
 */
static int windows_rename(const char *from, const char *to) {
  return FileExists(to) || luck-- <= 0 ? -1 : rename(from, to);
}

/**
 * @brief Write a word into two files and replace the second by the first
 *
 * @param renames number of renames that work
 * @return true when the replacement says it worked
 */
static bool replace(int renames) {
  luck = renames;
  SaveFileText("build/r.tmp", "new"), SaveFileText("build/r.sav", "old");
  return paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav");
}

/**
 * @brief Whether the saved file has a text, and no old file lies around
 *
 * @param text expected text
 * @return true when both are right
 */
static bool holds(const char *text) {
  char *have = LoadFileText("build/r.sav");
  bool ok = have != NULL && strcmp(have, text) == 0;
  UnloadFileText(have);
  return ok && !FileExists("build/r.sav.old");
}

/**
 * @brief The old file is replaced, or kept when something goes wrong
 *
 * @param none
 * @return none
 */
static void test_replace(void) {
  assert(replace(9) && holds("new") && !FileExists("build/r.tmp"));
  assert(!replace(0) && holds("old"));
  assert(!FileExists("build/r.sav.old") && FileExists("build/r.tmp"));
}

/**
 * @brief A missing new file changes nothing, a missing old one is no problem
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  replace(0), remove("build/r.tmp"), luck = 9;
  assert(!paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav"));
  assert(holds("old"));
  SaveFileText("build/r.tmp", "new"), remove("build/r.sav");
  assert(paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav"));
  assert(holds("new"));
}

/**
 * @brief Saving twice into the same slot works and leaves one file
 *
 * @param none
 * @return none
 */
static void test_save(void) {
  assert(begin(lesson) && flow_enter(&flow, &sim));
  const char *path = paths_user(save_path(0));
  assert(save_write(path, &flow, &sim) && save_write(path, &flow, &sim));
  assert(save_read(path, &flow, &sim));
  assert(!FileExists(TextFormat("%s.tmp", path)));
  assert(!FileExists(TextFormat("%s.old", path)));
}

/**
 * @brief Everything about the name of the user folder
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  test_systems(), test_bad_values(), test_no_values(), test_long();
}

int main(void) {
  SetTraceLogLevel(LOG_NONE), paths_app("kENGINE", "assets/tiles.png");
  snprintf(lesson, sizeof(lesson), "%s/", GetWorkingDirectory());
  test_names(), test_no_folder(), test_beside(), test_late();
  test_bundle(), test_replace(), test_missing(), test_save();
  puts("paths: three systems, assets from anywhere, files replaced safely");
  return 0;
}
```

```c
// tools/compare.c
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "oldwalls.h"
#include "replay.h"
#include "rlgl.h"
#include "stopwatch.h"
#include "view.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

// Every how many frames the pictures are compared.
#define EVERY 20
// View angle of the game in degrees.
#define ANGLE 75.0f
// Ways to draw.
#define WAYS 2

// Milliseconds per way and frame.
static float ms[WAYS][REPLAY_MAX];
// Pictures compared, and pixels that differ.
static int compared, wrong;

// The old way and the new way.
static void (*const DRAW[WAYS])(const level_t *, Vector3) = {old_draw,
                                                             world_draw};

/**
 * @brief Draw the walls in one way
 *
 * @param way number of the way
 * @return milliseconds of the processor, without the graphics card
 */
static float draw(int way) {
  const sim_t *s = replay_sim();
  Camera3D c = view_camera(s, sim_eye(s), 1.0f, ANGLE);
  double start = (canvas_begin(c), watch_ms());
  DRAW[way](&s->level, c.position), rlDrawRenderBatchActive();
  start = watch_ms() - start;
  return canvas_end(), canvas_wait(), (float)start;
}

/**
 * @brief Count the pixels that differ
 *
 * @param a first picture
 * @param b second picture of the same size
 * @return number of pixels
 */
static int differ(Image a, Image b) {
  const Color *x = a.data, *y = b.data;
  int n = 0;
  for (int i = 0; i < a.width * a.height; ++i)
    n += memcmp(&x[i], &y[i], sizeof(Color)) != 0;
  return n;
}

/**
 * @brief Draw the old and the new way and compare the pictures
 *
 * @param none
 * @return none
 */
static void check(void) {
  draw(0);
  Image a = canvas_copy();
  draw(WAYS - 1);
  Image b = canvas_copy();
  wrong += differ(a, b), ++compared;
  UnloadImage(a), UnloadImage(b);
}

/**
 * @brief Play one step and draw it in all ways
 *
 * @param n frame number
 * @param c command of the bot
 * @return none
 */
static void frame(int n, const cmd_t *c) {
  sim_tick(replay_sim(), c);
  for (int i = 0; i < WAYS; ++i)
    ms[i][n] = draw(i);
  if (n % EVERY == 0)
    check();
}

/**
 * @brief Let the bot play a level
 *
 * @param level number in the campaign
 * @return number of frames
 */
static int play(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    frame(n, &c);
  return n;
}

/**
 * @brief Compare one level and print average and slow time of every way
 *
 * @param level number in the campaign
 * @return none
 */
static void measure(int level) {
  int n = play(level);
  printf("%-14s %6d ", CAMPAIGN[level].name, world_corners() / 3);
  for (int i = 0; i < WAYS; ++i) {
    pace_t p = pace_of(ms[i], n);
    printf("  %8.4f %6.4f%s", p.average, p.slow, i < WAYS - 1 ? " " : "\n");
  }
}

/**
 * @brief Compare all levels
 *
 * @param none
 * @return 0 when every picture is the same
 */
int main(void) {
  bool ok = canvas_open() && world_load("assets/tiles.png") && old_load();
  puts("level        triangles   old way   slow     new way   slow");
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    measure(i);
  printf("%d pictures compared, %d pixels differ\n", compared, wrong);
  return !ok || wrong > 0;
}
```

```c
// tools/frames.c
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <stdio.h>

// Frame whose picture gets a checksum.
#define SAMPLE 600

// Work of every frame in milliseconds.
static float work[REPLAY_MAX];

/**
 * @brief Draw a picture and wait until it is complete
 *
 * @param none
 * @return none
 */
static void picture(void) { replay_draw(), canvas_wait(); }

/**
 * @brief Play one step and draw it
 *
 * @param c command of the bot
 * @return milliseconds of work
 */
static float frame(const cmd_t *c) {
  double start = watch_ms();
  sim_tick(replay_sim(), c), picture();
  return (float)(watch_ms() - start);
}

/**
 * @brief Let the bot play a level
 *
 * The thinking of the bot is not counted, because a person needs none of it.
 *
 * @param level number in the campaign
 * @param crc receives the checksum of the picture at frame SAMPLE
 * @return number of frames
 */
static int play(int level, uint32_t *crc) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    work[n] = frame(&c), *crc = n == SAMPLE ? canvas_crc() : *crc;
  return n;
}

/**
 * @brief Measure one level and print a row
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool measure(int level) {
  uint32_t crc = 0;
  int n = play(level, &crc);
  pace_t p = pace_of(work, n);
  printf("%-14s %6d %8.2f %8.2f %8.2f   %08x\n", CAMPAIGN[level].name, n,
         p.average, p.slow, p.worst, (unsigned)crc);
  return replay_sim()->status == SIM_DONE;
}

/**
 * @brief Draw the first picture, which is slower than all others
 *
 * @param none
 * @return true when the level could be drawn
 */
static bool warm_up(void) {
  if (!canvas_open() || !world_load("assets/tiles.png") || !sprites_load() ||
      !replay_load(0))
    return false;
  double start = watch_ms();
  picture();
  return printf("first picture: %.1f ms\n", watch_ms() - start) > 0;
}

/**
 * @brief Measure all levels
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  bool ok = warm_up();
  puts("level          frames  average     slow    worst   picture");
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = measure(i);
  return puts(ok ? "all times in milliseconds" : "cannot measure"), !ok;
}
```

```c
// tools/goals.c
#include "goals.h"
#include "audio.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "hud.h"
#include "memuse.h"
#include "polish_draw.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <math.h>
#include <stdio.h>

// Work of every frame of a level in milliseconds.
static float work[REPLAY_MAX];
// Largest value of every goal so far.
static float worst[GOAL_COUNT];

/**
 * @brief Remember a value when it is the largest one
 *
 * @param id goal
 * @param value measured value
 * @return none
 */
static void note(goal_id_t id, float value) {
  worst[id] = fmaxf(worst[id], value);
}

/**
 * @brief Load pictures and sounds as the game does
 *
 * @param none
 * @return true on success
 */
static bool start(void) {
  double begin = watch_ms();
  bool ok = audio_load() && polish_load();
  ok = world_load("assets/tiles.png") && sprites_load() && hud_load() && ok;
  note(GOAL_START, (float)(watch_ms() - begin));
  return ok && replay_load(0) && (replay_draw(), canvas_wait(), true);
}

/**
 * @brief Play one step and draw it
 *
 * @param c command of the bot
 * @return milliseconds of work
 */
static float frame(const cmd_t *c) {
  double begin = watch_ms();
  sim_tick(replay_sim(), c), replay_draw(), canvas_wait();
  return (float)(watch_ms() - begin);
}

/**
 * @brief Load a level and note how long it took
 *
 * @param level number in the campaign
 * @return true on success
 */
static bool load(int level) {
  double begin = watch_ms();
  bool ok = replay_load(level);
  return note(GOAL_LEVEL, (float)(watch_ms() - begin)), ok;
}

/**
 * @brief Note the frames of one level
 *
 * @param p what the frame times say
 * @return none
 */
static void judge(pace_t p) {
  note(GOAL_WORK, p.slow), note(GOAL_JERK, p.worst);
}

/**
 * @brief Load a level and let the bot play it
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool play(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = load(level); ok && replay_think(&c); ++n)
    work[n] = frame(&c);
  return judge(pace_of(work, n)), replay_sim()->status == SIM_DONE;
}

/**
 * @brief Print one goal
 *
 * @param id goal
 * @param value largest measured value
 * @return true when it is met
 */
static bool print(goal_id_t id, float value) {
  const goal_t *g = &GOALS[id];
  printf("%-20s %8.2f of %6.1f %s, %5.1f%%", g->name, value, g->limit, g->unit,
         goal_used(id, value));
  return puts(goal_met(id, value) ? "  met" : "  MISSED"), goal_met(id, value);
}

/**
 * @brief Print all goals
 *
 * @param none
 * @return true when all are met
 */
static bool report(void) {
  bool ok = true;
  for (int i = 0; i < GOAL_COUNT; ++i)
    ok = print((goal_id_t)i, worst[i]) && ok;
  return ok;
}

/**
 * @brief Play the campaign and judge it
 *
 * @param none
 * @return 0 when every goal is met
 */
int main(void) {
  bool ok = canvas_open() && start();
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = play(i);
  note(GOAL_MEMORY, memuse_mb(memuse_peak()));
  ok = report() && ok, audio_unload();
  return puts(ok ? "every goal is met" : "not good enough"), !ok;
}
```

```c
// tools/loadtime.c
#include "audio.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "hud.h"
#include "laps.h"
#include "polish_draw.h"
#include "sprites.h"
#include "stopwatch.h"
#include "textfile.h"
#include "world.h"
#include <stdio.h>

// How often every level is loaded.
#define TIMES 101

// Level in play.
static sim_t sim;
// Text of a map.
static char text[512 * 1024];
// A map.
static tiled_map_t map;

/**
 * @brief Read the text of a map
 *
 * @param path file
 * @return none
 */
static void read_text(const char *path) { file_read(path, text, sizeof(text)); }

/**
 * @brief Turn the text that was read last into a map
 *
 * @param path not used
 * @return none
 */
static void parse(const char *path) { (void)path, tiled_load(&map, text); }

/**
 * @brief Load a level completely, as the game does
 *
 * @param path file
 * @return none
 */
static void load(const char *path) { sim_load(&sim, path, 1); }

/**
 * @brief Repeat some work and return the time in the middle
 *
 * @param work work
 * @param path file
 * @return median in milliseconds
 */
static float middle(void (*work)(const char *), const char *path) {
  float ms[TIMES];
  for (int i = 0; i < TIMES; ++i) {
    double start = watch_ms();
    work(path), ms[i] = (float)(watch_ms() - start);
  }
  return pace_of(ms, TIMES), ms[TIMES / 2];
}

/**
 * @brief Measure one level
 *
 * @param s level of the campaign
 * @return none
 */
static void level(const stage_t *s) {
  double start = watch_ms();
  load(s->file);
  float first = (float)(watch_ms() - start), all = middle(load, s->file);
  float read = middle(read_text, s->file), turn = middle(parse, s->file);
  printf("%-14s %8.2f %8.2f %8.2f %8.2f\n", s->name, first, read, turn, all);
}

/**
 * @brief Load every sound once more while the sound device is already open
 *
 * @param none
 * @return none
 */
static void decode(void) {
  FilePathList l = LoadDirectoryFilesEx("assets/sfx", ".ogg", false);
  for (unsigned i = 0; i < l.count; ++i)
    UnloadSound(LoadSound(l.paths[i]));
  UnloadDirectoryFiles(l);
}

/**
 * @brief Load the sounds with the sound device, and then without it
 *
 * @param l laps
 * @return true on success
 */
static bool sounds(laps_t *l) {
  bool ok = audio_load();
  ok = polish_load() && ok;
  laps_mark(l, "sound device and sounds", watch_ms());
  return decode(), laps_mark(l, "only the sounds, again", watch_ms()), ok;
}

/**
 * @brief Load sounds and pictures as the game does, lap by lap
 *
 * @param l laps
 * @return true on success
 */
static bool start_up(laps_t *l) {
  laps_start(l, watch_ms());
  bool ok = canvas_open();
  laps_mark(l, "graphics card, no window", watch_ms());
  ok = sounds(l) && ok && world_load("assets/tiles.png");
  ok = ok && sprites_load() && hud_load(), canvas_wait();
  return laps_mark(l, "pictures", watch_ms()), ok;
}

/**
 * @brief Print laps
 *
 * @param l laps
 * @return none
 */
static void print(const laps_t *l) {
  for (int i = 0; i < l->count; ++i)
    printf("%-26s %8.1f\n", l->name[i], l->ms[i]);
  printf("%-26s %8.1f\n", "together", laps_total(l));
}

/**
 * @brief Print the start and then all levels
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  laps_t l;
  bool ok = start_up(&l);
  print(&l), puts("\nlevel             first     read    parse    whole");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    level(&CAMPAIGN[i]);
  return audio_unload(), !ok;
}
```

```c
// tools/memory.c
#include "canvas.h"
#include "memuse.h"
#include "sim.h"
#include "sprites.h"
#include "world.h"
#include <stdio.h>

// The largest level file.
#define LEVEL "assets/maps/level5.json"

// Level in play.
static sim_t sim;

/**
 * @brief Print one row in kilobytes
 *
 * @param name name
 * @param disk bytes on the disk
 * @param memory bytes in memory
 * @return none
 */
static void row(const char *name, size_t disk, size_t memory) {
  printf("%-28s %9.1f %9.1f\n", name, (double)disk / 1024.0,
         (double)memory / 1024.0);
}

/**
 * @brief Bytes of a picture after it was unpacked
 *
 * @param path file
 * @return bytes
 */
static size_t picture_size(const char *path) {
  Image i = LoadImage(path);
  size_t n = (size_t)GetPixelDataSize(i.width, i.height, i.format);
  return UnloadImage(i), n;
}

/**
 * @brief Bytes of a sound after it was unpacked for the sound device
 *
 * @param path file
 * @return bytes
 */
static size_t sound_size(const char *path) {
  Sound s = LoadSound(path);
  size_t frame = s.stream.channels * s.stream.sampleSize / 8;
  size_t n = s.frameCount * frame;
  return UnloadSound(s), n;
}

/**
 * @brief Print one file and add it to the sums
 *
 * @param path file
 * @param size function that unpacks one file
 * @param disk sum on the disk
 * @param memory sum in memory
 * @return none
 */
static void one(const char *path, size_t (*size)(const char *), size_t *disk,
                size_t *memory) {
  size_t d = (size_t)GetFileLength(path), m = size(path);
  row(path, d, m), *disk += d, *memory += m;
}

/**
 * @brief Print every file of one kind and their sum
 *
 * @param ending file name ending
 * @param size function that unpacks one file
 * @return none
 */
static void files(const char *ending, size_t (*size)(const char *)) {
  FilePathList l = LoadDirectoryFilesEx("assets", ending, true);
  size_t disk = 0, memory = 0;
  for (unsigned i = 0; i < l.count; ++i)
    one(l.paths[i], size, &disk, &memory);
  row("sum", disk, memory), UnloadDirectoryFiles(l);
}

/**
 * @brief Print the parts of a level in play
 *
 * @param none
 * @return none
 */
static void state(void) {
  row("whole level in play", 0, sizeof(sim));
  row("  map", 0, sizeof(sim.level.map));
  row("  moving sectors", 0, sizeof(sim.level) - sizeof(sim.level.map));
  row("  enemies and items", 0, sizeof(sim.ents));
  row("  steps to the player", 0, sizeof(sim.nav));
}

/**
 * @brief Print the most memory used so far
 *
 * @param when what has happened
 * @return none
 */
static void peak(const char *when) {
  printf("%-28s %19.1f\n", when, memuse_mb(memuse_peak()));
}

/**
 * @brief Load the pictures of the level and the largest map
 *
 * @param none
 * @return true on success
 */
static bool load(void) {
  return world_load("assets/tiles.png") && sprites_load() &&
         sim_load(&sim, LEVEL, 1);
}

/**
 * @brief Load what the game loads and look at the peak after each part
 *
 * @param none
 * @return true on success
 */
static bool grow(void) {
  peak("program started");
  bool ok = canvas_open();
  peak("graphics card connected");
  ok = ok && load();
  peak("pictures and level 5 loaded"), InitAudioDevice();
  return peak("sound device opened"), ok;
}

/**
 * @brief Show the growth, then every file and the level
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  puts("most memory so far                            MB");
  bool ok = grow();
  puts("\nin kilobytes                 on disk in memory");
  files(".png", picture_size), files(".ogg", sound_size), state();
  return CloseAudioDevice(), !ok;
}
```

```c
// tools/profile.c
#include "campaign.h"
#include "canvas.h"
#include "prof.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <stdio.h>

// Level with the longest frames, counted from 0.
#define LEVEL 3
// Visits of an empty zone, to measure the profiler itself.
#define EMPTY 1000000

/**
 * @brief Play one step
 *
 * @param c command of the bot
 * @return milliseconds
 */
static double step(const cmd_t *c) {
  double start = watch_ms();
  sim_tick(replay_sim(), c);
  return watch_ms() - start;
}

/**
 * @brief Let the bot play a level and draw every step
 *
 * @param level number in the campaign
 * @param draw false plays without pictures
 * @return milliseconds for all steps, without the thinking of the bot
 */
static double play(int level, bool draw) {
  double total = 0.0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c);)
    total += step(&c), draw ? replay_draw(), canvas_wait() : (void)0;
  return total;
}

/**
 * @brief Own time of all zones together
 *
 * @param none
 * @return milliseconds
 */
static double all_own(void) {
  double all = 0.0;
  for (int i = 0; i < prof_count(); ++i)
    all += prof_zone(i).total - prof_zone(i).inner;
  return all;
}

/**
 * @brief Print one zone
 *
 * @param z zone
 * @param all own time of all zones
 * @return none
 */
static void print(zone_t z, double all) {
  double own = prof_own(&z), frames = replay_sim()->tick;
  printf("%-10s %6d %10.4f %10.4f %6.1f%%\n", z.name, z.calls, z.total / frames,
         own / frames, 100.0 * own / all);
}

/**
 * @brief Print all zones
 *
 * @param none
 * @return none
 */
static void report(void) {
  double all = all_own();
  puts("zone        calls      total        own   share");
  for (int i = 0; i < prof_count(); ++i)
    print(prof_zone(i), all);
}

/**
 * @brief Measure what one visit of a zone costs
 *
 * @param on true with the profiler switched on
 * @return nanoseconds
 */
static double cost(bool on) {
  prof_enable(on);
  double start = watch_ms();
  for (int i = 0; i < EMPTY; ++i)
    prof_begin("empty"), prof_end();
  return (watch_ms() - start) * 1000000.0 / EMPTY;
}

/**
 * @brief Compare the simulation with and without the profiler
 *
 * @param level number in the campaign
 * @return none
 */
static void compare(int level) {
  prof_enable(false);
  double off = play(level, false) / replay_sim()->tick;
  prof_enable(true);
  double on = play(level, false) / replay_sim()->tick;
  printf("one step: %.4f ms without, %.4f ms with the profiler\n", off, on);
  printf("one visit: %.1f ns off, %.1f ns on\n", cost(false), cost(true));
}

/**
 * @brief Profile the level with the longest frames
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  bool ok = canvas_open() && world_load("assets/tiles.png") && sprites_load();
  ok = ok && replay_load(LEVEL), replay_draw(), canvas_wait();
  prof_enable(true), play(LEVEL, true);
  printf("%s, %d frames, milliseconds per frame\n", CAMPAIGN[LEVEL].name,
         replay_sim()->tick);
  return report(), compare(LEVEL), !ok;
}
```

```c
// tools/review.c
#include "review.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "memuse.h"
#include "oldwalls.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

// Results that were kept. "make clean" deletes them.
#define BEFORE "build/before.txt"
// Difference that may be chance, in percent.
#define NOISE 15.0f

// Processor time of every frame in milliseconds.
static float work[REPLAY_MAX];
// Results of today.
static results_t today;

/**
 * @brief Whether a word stands on the command line
 *
 * @param argc number of words
 * @param argv words
 * @param word word to find
 * @return true when it is there
 */
static bool asked(int argc, char **argv, const char *word) {
  for (int i = 1; i < argc; ++i)
    if (strcmp(argv[i], word) == 0)
      return true;
  return false;
}

/**
 * @brief Play one step and draw it
 *
 * @param c command of the bot
 * @return milliseconds of the processor, without waiting for the card
 */
static float frame(const cmd_t *c) {
  double begin = watch_ms();
  sim_tick(replay_sim(), c), replay_draw();
  float ms = (float)(watch_ms() - begin);
  return canvas_wait(), ms;
}

/**
 * @brief Measure one level
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool measure(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    work[n] = frame(&c);
  results_add(&today, CAMPAIGN[level].name, pace_of(work, n).average);
  return replay_sim()->status == SIM_DONE;
}

/**
 * @brief Measure every level and the memory
 *
 * @param old true draws the walls as lesson 0xE4 did
 * @return true on success
 */
static bool measure_all(bool old) {
  bool ok = canvas_open() && world_load("assets/tiles.png") && sprites_load() &&
            old_load();
  replay_walls(old ? old_draw : world_draw);
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = measure(i);
  return results_add(&today, "memory in MB", memuse_mb(memuse_peak())) && ok;
}

/**
 * @brief Print one result beside the earlier one
 *
 * @param before earlier results
 * @param r result of today
 * @return verdict
 */
static verdict_t print(const results_t *before, const result_t *r) {
  const result_t *old = results_find(before, r->name);
  verdict_t v = review(before, r, NOISE);
  float was = old != NULL ? old->value : 0.0f;
  printf("%-14s %9.4f %9.4f  %s\n", r->name, was, r->value, verdict_name(v));
  return v;
}

/**
 * @brief Print the results of today beside the earlier ones
 *
 * @param before earlier results
 * @return number of results that became worse
 */
static int print_all(const results_t *before) {
  int worse = 0;
  for (int i = 0; i < today.count; ++i)
    worse += print(before, &today.list[i]) == VERDICT_WORSE;
  return worse;
}

/**
 * @brief Compare with the results that were kept
 *
 * @param none
 * @return 0 when nothing became worse
 */
static int compare(void) {
  static results_t before;
  if (!results_load(&before, BEFORE))
    return puts("nothing to compare with: run \"make before\" first"), 1;
  puts("level             before       now  verdict");
  int worse = print_all(&before);
  return printf("%d of %d became worse\n", worse, today.count), worse > 0;
}

/**
 * @brief Measure, then keep or compare the results
 *
 * @param argc number of words
 * @param argv "save" keeps the results, "old" draws the walls the old way
 * @return 0 on success and when nothing became worse
 */
int main(int argc, char **argv) {
  if (!measure_all(asked(argc, argv, "old")))
    return puts("cannot measure"), 1;
  if (!asked(argc, argv, "save"))
    return compare();
  bool ok = results_save(&today, BEFORE);
  return puts(ok ? "kept in " BEFORE : "cannot write " BEFORE), !ok;
}
```

```c
// tools/shares.c
#include "budget.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <math.h>
#include <stdio.h>

// Most steps the game takes in one frame.
#define STEPS 5

// Times per part in milliseconds, and their sum.
static float part[PART_COUNT][REPLAY_MAX], work[REPLAY_MAX];
// Slowest simulation step of all levels.
static float slowest;

/**
 * @brief Play and draw one step, and measure its parts
 *
 * @param c command of the bot
 * @return times of the parts, PART_WAIT is the waiting for the graphics card
 */
static budget_t frame(const cmd_t *c) {
  budget_t b;
  budget_start(&b, watch_ms()), sim_tick(replay_sim(), c);
  budget_end(&b, PART_UPDATE, watch_ms()), replay_draw();
  budget_end(&b, PART_DRAW, watch_ms()), canvas_wait();
  return budget_end(&b, PART_WAIT, watch_ms()), b;
}

/**
 * @brief Store the parts of one frame
 *
 * @param n frame number
 * @param b times of the parts
 * @return none
 */
static void store(int n, budget_t b) {
  for (int i = 0; i < PART_COUNT; ++i)
    part[i][n] = b.ms[i];
  work[n] = budget_work(&b) + b.ms[PART_WAIT];
  slowest = fmaxf(slowest, b.ms[PART_UPDATE]);
}

/**
 * @brief Let the bot play a level
 *
 * @param level number in the campaign
 * @return number of frames
 */
static int play(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    store(n, frame(&c));
  return n;
}

/**
 * @brief Print a time and the share of the budget it needs
 *
 * @param ms milliseconds
 * @return none
 */
static void shares(float ms) {
  float slow = budget_share(ms, 60), fast = budget_share(ms, 240);
  printf(" %7.4f %6.1f%% %6.1f%%\n", ms, slow, fast);
}

/**
 * @brief Measure one level, print every part and the shares
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool measure(int level) {
  int n = play(level);
  printf("%-14s", CAMPAIGN[level].name);
  for (int i = 0; i < PART_COUNT; ++i)
    printf(" %7.4f", pace_of(part[i], n).average);
  shares(pace_of(work, n).slow);
  return replay_sim()->status == SIM_DONE;
}

/**
 * @brief Print what the most expensive catching up costs
 *
 * @param none
 * @return none
 */
static void catch_up(void) {
  printf("slowest step %.4f ms, %d are %.1f%% of a frame\n", slowest, STEPS,
         budget_share(STEPS * slowest, 60));
}

/**
 * @brief Print the parts of all levels and the most expensive catching up
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  puts("level             step    draw    card    slow   of 60  of 240");
  bool ok = canvas_open() && world_load("assets/tiles.png") && sprites_load();
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = measure(i);
  return catch_up(), !ok;
}
```

`changes.txt`:

```text
# What changed for the player. The newest version comes first.
# Every change begins with new, changed or fixed.
version 1.1.0
new: A folder with mods can replace pictures, sounds and maps.
new: Map packs bring campaigns of their own, and The Annex is the first.
changed: The reusable part of the game is a library of its own.
version 1.0.0
new: The screen shakes and flashes red when you are hurt.
new: A short white flash shows that you picked something up.
new: Sparks fly where a shot lands.
new: You hear your own footsteps.
new: Credits roll after the ending and from the title menu.
changed: The window title shows the version.
fixed: A lift could rise under one shoulder and trap you.
version 0.9.0
new: Six levels, from The Gatehouse to The Warden.
new: Four weapons and seven kinds of enemies.
new: Three difficulties: easy, normal and hard.
new: Three save slots.
new: Options for volume, mouse speed, view angle and fullscreen.
new: Every key can be changed.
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

# Sources of the game, and an object file for each of them
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
GAME := $(filter-out $(ENGINE:%=src/%.c),$(SRC))
OBJ := $(GAME:src/%.c=build/game/%.o)

# The library, and the only headers its users see
KLIB := build/libkengine.a
PUBLIC := build/include/kengine.h $(ENGINE:%=build/include/%.h)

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
else
  BIN := kengine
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
.PHONY: all clean run test library report measure before review manifest release \
	check app doubleclick icon libs \
	sign gatekeeper zip

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(OBJ) $(KLIB)
	$(CC) $(CFLAGS) $(OBJ) $(KLIB) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools, and those for the parts of the library
build build/game build/engine build/include:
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
test: $(TESTS) $(BIN) build/manifest build/relnotes
	@for t in $(TESTS); do $(TRIAL) ./$$t || exit 1; done
	@$(TRIAL) sh tests/missing_test.sh
	@$(TRIAL) sh tests/build_test.sh
	@$(TRIAL) sh tests/loaders_test.sh
	@$(TRIAL) CC="$(CC)" sh tests/library_test.sh "$(INCLUDES)"
	@$(TRIAL) sh tests/modrun_test.sh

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

# Clean target
clean:
	rm -rf build $(BIN)
```

## Build and run

```sh
make library
ls build/include
```

The library appears as `build/libkengine.a`. On our Mac it has 66,824 bytes. The game is built from it with plain `make` and plays as before.

What does somebody else do with it? Write a file `hello.c` anywhere:

```c
#include "kengine.h"
#include <stdio.h>

int main(void) {
  static level_t level;
  bool ok = level_load(&level, "assets/packs/annex/store.json");
  printf("%s, %d cells wide\n", ok ? "fine" : "bad", level.map.width);
  return 0;
}
```

Compile it with the headers, the library and raylib, in this order. On Linux, take the words that `pkg-config --libs raylib` prints instead of the last two lines.

```sh
cc hello.c -Ibuild/include -I$(brew --prefix raylib)/include \
  build/libkengine.a $(brew --prefix raylib)/lib/libraylib.a -lobjc \
  -framework OpenGL -framework Cocoa -framework IOKit \
  -framework QuartzCore -framework CoreAudio -framework CoreVideo -o hello
./hello
```

```text
fine, 20 cells wide
```

It is no shooter, and nothing of ours came along.

## Line by line

### `kengine.h`

The umbrella header includes the 24 others, in four groups. `KENGINE_LIBRARY` is the version of the library. It rises when a program must be changed to work with the new one. That is another number than the version of the game: a new level changes the game, not the library.

### `special.h`

This is the old list from `level.h`, not one letter changed. `level.c` stores the number of a line and does not know what it means. The five files that do know the meaning include the new header.

### `paths_app`

It remembers two texts. The first is the name of the user folder. The table in `paths.c` now ends at `/Library/Application Support/`, and the name is added at the end. The second is a file that proves "the assets are here". It may be `NULL` for a program without assets. Until somebody calls it, the name is `kengine-program`. So a program that forgets the call gets a strange folder of its own and not ours.

### `world_load`

It loads the picture whose name it gets. The question about mods is asked one step higher, in the new function `load_pictures` of `game.c`: `world_load(mods_file("assets/tiles.png"))`.

### The rules in the `Makefile`

`ENGINE` is the list of the 24 modules. Everything else in `src/` is the game: `filter-out` removes the modules of the library from the list of all files.

`$(OBJ): build/game/%.o: src/%.c` is a rule for many files at once. The `%` stands for the same text on both sides, so `build/game/hud.o` is made from `src/hud.c`. Before, one command compiled the whole game each time. Now, after a change in `hud.c`, only `hud.o` is compiled again and everything is joined.

`ar rcs` writes the archive: `r` puts files in, `c` creates the archive, `s` adds a list of all names for the linker.

### `engine_test.c`

- `test_level` loads a map, looks up a floor and walks one cell to the east. It also asks for a body in the corner of the map, which is a wall, and the answer is no.
- `test_door` counts triangles, opens a door for 60 steps, one second, and counts again. `corners` does the counting.
- `test_path` walks around a small wall. The grid is 3 by 3, the way from the lower left to the lower right corner has 7 cells, up, over and down.
- `test_codec` writes the number `0xCAFE1234` and reads it back. The first byte is `0x34`, because the lowest byte goes first.
- `test_paths` calls itself "Other Game" and expects `/home/ana/.local/share/Other Game`. `fake_env` pretends that there is a home folder.
- `test_small` tries chance, clock, menu and names. A time of 0.051 seconds holds 3 whole steps of 1/60 second.

### `library_test.sh`

It checks three things. Every `#include "..."` in a public header must name another public header or raylib. The two lists of names must share nothing. And a small module that asks for `sim.h` must not compile. The script also reads *why* it did not compile, because a spelling mistake would look like a success.

## Under the hood

- **The order on the command line matters.** The linker reads from left to right. When it reaches a library, it takes only what somebody has asked for so far. So the library stands after the files that use it.
- **Static or dynamic?** A dynamic library stays a separate file and is loaded at the start. Lesson `0xED` showed how that fails on other computers. A static one becomes part of the program.
- **Faster tests, by the way.** There are almost 40 programs in `tests` and `tools`. Before, each one compiled every module again. Now they share the object files. On our Mac `make test` needs about 10 seconds instead of 40.
- **raylib is still there.** `level.h` uses `Vector2`, so whoever uses our library needs raylib as well. That is a dependency we want.

## Testing

```text
engine: library 1 works alone
library: 24 modules, 25 headers, nothing from the game
```

We built both kinds of cheating in on purpose. With `#include "defs.h"` in a module of the library the build stopped at once. With `extern` and a call of `sim_eye`, the library compiled, but `engine_test` could not be linked any more.

All older tests still pass, and the bot still needs 23,826 steps for the campaign. That number is the best sign that moving the code around changed nothing.

We tried the library on macOS only. The rules for the linker on Linux are written down in the `Makefile`, but not tested.

## Common mistakes

- **Putting everything into the library.** Bullets and enemies are our game. A library with them helps nobody else.
- **Turning an arrow with a global variable of the game.** `extern const char *game_name;` in the library is the same arrow, only harder to see.
- **Trusting the finished game as a test.** In the game everything is there, so nothing can be missing.
- **Forgetting `rm` before `ar`.** An old module would stay in the archive for ever.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make library` makes `build/libkengine.a`.
- Your `hello.c` runs.
- You can name the three arrows and say how each one was turned.
- You can explain why one list of names comes from `nm -u` and the other does not.
- `make test` passes.

## Exercises

1. `item.c` picks things up. Does it belong into the library? Look at its includes before you answer.
2. Add `#include "defs.h"` to `src/mover.c` and run `make`. What does the compiler say? Take it out again.
3. The time for one step is 1/60 second. How many whole steps does `ticker_update` report for 0.1 seconds when at most 5 are allowed?
4. Change `src/hud.c` and run `make -n`, which only prints the commands. How many files are compiled?

## Answers

1. No. It knows our weapons, keys and points. Only the idea could be reused: something lies on the floor and is touched.
2. `fatal error: 'defs.h' file not found`, because the copy in `build/engine` sees public headers only.
3. 0.1 * 60 = 6 steps, but at most 5 are allowed, so 5.
4. One file. Then the program is joined again.

## What you learned

- A library is possible when all arrows point the same way.
- A module that receives a value is more useful than one that knows it.
- Rules that the compiler enforces are kept. Rules in a comment are not.
- `nm` shows what a file needs, without guessing.

## Next

A library with one user proves little. In [Lesson 0xF3](chapter-0xF3-a-second-game.md) we build a second game on it, and it is no shooter.
