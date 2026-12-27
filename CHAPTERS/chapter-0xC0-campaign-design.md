# Lesson 0xC0 - Campaign Design

> **Before you start:** [Lesson 0xBF - Content Milestone Complete](chapter-0xBF-content-milestone-complete.md)
>
> **Goal:** plan a whole campaign before you build it. Six levels are written down as text plans, a script turns the plans into Tiled maps, and a small program shows every map from above with its doors, keys, enemies and exit. A test proves that each level can be finished.
>
> **Files:** [`lessons/0xC0-campaign-design/`](../lessons/0xC0-campaign-design/)

Controls: `Left` and `Right` change the level, `Esc` quits.

This is the first lesson of the integrated game. From here to `0xE9` one single program grows: `0xC1` lets you walk through level one, `0xC4` makes the enemies think, `0xC7` joins all levels to a campaign.

By the end you will be able to explain how a level starts as letters, how letters become sectors and lines, and how a program can check that a map has a solution.

## What you need

- Lesson `0xBF` (content milestone) finished
- Lesson `0x62` for the map loader and the sector functions
- Python 3, only if you want to change the maps
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| campaign | a row of levels that belong together |
| plan | a level drawn with one letter per cell |
| carve | start with solid rock and cut the rooms out |
| cell | one square of the map, one unit wide |
| sector | cells that share one floor height and one ceiling height |
| tag | a number that ties a line to the sector it moves |
| linedef | a line on the map that does something when you use it or cross it |
| par time | the time a good run takes, in seconds |
| solver | a program that finds out whether a puzzle has a solution |
| byte-identical | two files that do not differ in a single byte |

## Every level teaches one thing

Each level adds one idea to what the player already knows. This table comes first, before any map:

| Level | New idea | Size | Enemies | Items | Keys | Shortest walk | Par |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 The Gatehouse | walk, doors, a key | 28 x 20 | 8 | 9 | red | 58 cells | 60 s |
| 2 The Cisterns | pits and a lift | 32 x 24 | 13 | 14 | blue | 71 cells | 105 s |
| 3 The Foundry | two keys, crossfire | 36 x 28 | 16 | 18 | red, yellow | 114 cells | 135 s |
| 4 The Archive | shelves, a teleporter | 40 x 30 | 16 | 22 | blue, red | 104 cells | 175 s |
| 5 The Pit | three keys, big fights | 44 x 32 | 20 | 24 | red, blue, yellow | 177 cells | 210 s |
| 6 The Warden | the last guard | 32 x 32 | 4 | 18 | none | 29 cells | 90 s |

The shortest walk goes from the start past every key that is needed to the exit. The player walks 5 cells per second, so level one needs at least 58 / 5 = 11.6 seconds if you walk along the grid. The par time is 60 seconds, because you also fight, look around and take a wrong turn.

The walk grows from 58 to 177 cells, and the enemies from 8 to 20. Then level six is short: four enemies and no key. After the longest level the player gets one clear task, a single big fight.

## A level is a page of letters

Six levels change often while a game grows, so we write them as text. `#` is rock, and every other letter means something:

| Letters | Meaning |
| --- | --- |
| `.` | floor at height 0 |
| `,` `:` `;` | floor at 0.5, 1 and 1.5 |
| `_` | floor at -0.5, a pit |
| `D` `1` `2` `3` | door: free, red, blue, yellow |
| `Z` `?` | secret door that looks like the wall, and the line that counts the secret |
| `=` | lift |
| `T` `t` | teleporter and the place it leads to |
| `X` | exit |
| `P` | player start |
| `g h i G b w B` | grunt, hound, imp, gunner, brute, warlock, boss |
| `+ a n s r` | medkit, armor, bullets, shells, rockets |
| `S C L` | shotgun, chaingun, launcher |
| `R U Y` | red, blue, yellow key |

Nobody types the rock by hand. The script `tools/levels.py` carves. It starts with a block of `#` and cuts out rectangles:

```python
p = Plan("The Gatehouse", 28, 20, (1, 5, 9))
p.room(1, 13, 7, 6)  # Start room.
p.room(8, 15, 3, 2)  # Passage.
p.put("D15,9 g17,12")
```

`room(1, 13, 7, 6)` begins at column 1, row 13, and is 7 cells wide and 6 high: 42 cells of floor. `put` sets single letters: a door at column 15, row 9, and a grunt at column 17, row 12. The numbers `(1, 5, 9)` choose the pictures for walls, floors and ceilings.

These maps were carved by the script and not drawn by hand. The result is a normal Tiled 1.11 file, so you can open and change it there. The pictures in `tiles.png` are drawn by a Lua script in Aseprite.

## From letters to sectors and lines

The game knows no letters. It knows sectors and linedefs. The script walks over the plan once, row by row, and translates:

1. **Floor letters** share one sector per letter. All `.` cells of a map are sector 1, however many rooms they form.
2. **Each door** gets a sector of its own, because it moves alone. At rest its floor is 0 and its ceiling is also 0: a door is a room without height. The script also gives it the next free tag, and one line with that tag on every open side.
3. **A lift** works in the same way, with the floor at 1.5 and the ceiling at 4.5.
4. **Exit, secret and teleporter** put one line across the middle of the cell. The exit also gets a metal plate as its floor, so that you can see it.

Take the plain door of level one at column 15, row 9. Above and below it is floor, to the left and right is rock. It gets two lines: from (15, 9) to (16, 9) and from (15, 10) to (16, 10). Both carry action 1, "open the door with this tag". The whole of level one needs 6 sectors and 8 lines. The loader has room for 64 and 128.

## Can the level be finished?

A map can load without an error and still be impossible: the red key may lie behind the red door. A test finds such a mistake every time somebody changes a plan.

The solver in `tests/campaign_test.c` does what a careful player does:

1. Mark the start cell.
2. From every marked cell, mark the neighbors a player could step on. A ledge may be at most 0.55 higher. A locked door needs its key. A lift goes anywhere.
3. When the cell of a key is marked, take the key. When the cell of a teleporter is marked, mark the place it leads to.
4. Repeat until a round brings nothing new.

At the end every open cell must be marked. That one rule covers the exit, all keys, all items and all secret rooms. In level one the solver marks 188 cells before the red door opens. The other 55 cells are the exit room, the secret room and their doors, and they get marked too: 243 of 243.

## The code

```c
// src/main.c
#include "game.h"

/**
 * @brief Start the game
 *
 * @param none
 * @return exit code
 */
int main(void) { return game_run(); }
```

```c
// src/campaign.h
#ifndef CAMPAIGN_H
#define CAMPAIGN_H

// Number of levels.
#define CAMPAIGN_COUNT 6

/**
 * @brief One level of the campaign
 */
typedef struct {
  const char *name; // Name for the player.
  const char *file; // Tiled map.
  int par;          // Seconds a good run takes.
  const char *idea; // What the level teaches.
} stage_t;

/**
 * @brief The levels in playing order
 */
extern const stage_t CAMPAIGN[CAMPAIGN_COUNT];

#endif // CAMPAIGN_H
```

```c
// src/campaign.c
#include "campaign.h"

const stage_t CAMPAIGN[CAMPAIGN_COUNT] = {
    {"The Gatehouse", "assets/maps/level1.json", 60, "walk, doors, a key"},
    {"The Cisterns", "assets/maps/level2.json", 105, "pits and a lift"},
    {"The Foundry", "assets/maps/level3.json", 135, "two keys, crossfire"},
    {"The Archive", "assets/maps/level4.json", 175, "shelves, a teleporter"},
    {"The Pit", "assets/maps/level5.json", 210, "three keys, big fights"},
    {"The Warden", "assets/maps/level6.json", 90, "the last guard"},
};
```

```c
// src/defs.h
#ifndef DEFS_H
#define DEFS_H

/**
 * @brief Kinds of ammunition
 */
typedef enum {
  AMMO_BULLETS, // Pistol and chaingun.
  AMMO_SHELLS,  // Shotgun.
  AMMO_ROCKETS, // Launcher.
  AMMO_COUNT,   // Number of kinds.
} ammo_t;

/**
 * @brief Weapons in selection order
 */
typedef enum {
  WEAPON_PISTOL,   // Accurate and weak.
  WEAPON_SHOTGUN,  // Many pellets, short range.
  WEAPON_CHAINGUN, // Fast.
  WEAPON_LAUNCHER, // Slow rockets that explode.
  WEAPON_COUNT,    // Number of weapons.
} weapon_id_t;

/**
 * @brief Everything that can stand or fly in a level
 */
typedef enum {
  K_NONE,       // Free slot.
  K_GRUNT,      // Soldier with a pistol.
  K_HOUND,      // Fast biter.
  K_IMP,        // Throws fireballs.
  K_GUNNER,     // Soldier with a chaingun.
  K_BRUTE,      // Slow, strong, close range.
  K_WARLOCK,    // Fast fireballs from far away.
  K_BOSS,       // Guards the last exit.
  K_MEDKIT,     // Health.
  K_ARMOR,      // Armor.
  K_BULLETS,    // Bullets.
  K_SHELLS,     // Shells.
  K_ROCKETS,    // Rockets.
  K_SHOTGUN,    // Weapon with some shells.
  K_CHAINGUN,   // Weapon with some bullets.
  K_LAUNCHER,   // Weapon with some rockets.
  K_KEY_RED,    // Opens red doors.
  K_KEY_BLUE,   // Opens blue doors.
  K_KEY_YELLOW, // Opens yellow doors.
  K_FIREBALL,   // Enemy projectile.
  K_ROCKET,     // Player projectile.
  K_COUNT,      // Number of kinds.
} kind_t;

/**
 * @brief How one weapon behaves
 */
typedef struct {
  const char *name; // Name on the HUD.
  ammo_t ammo;      // Ammunition used, one per shot.
  int pellets;      // Rays or projectiles per shot.
  float damage;     // Damage per pellet.
  float spread;     // Largest sideways angle in radians.
  float cooldown;   // Seconds between shots.
  float speed;      // Projectile speed, 0 for an instant hit.
} weapon_def_t;

/**
 * @brief How one kind of thing behaves
 */
typedef struct {
  const char *type; // Object type in the Tiled map, NULL when never placed.
  float hp;         // Health at the start.
  float speed;      // Walking speed in units per second.
  float range;      // Attack distance in units.
  float damage;     // Damage per attack.
  float cooldown;   // Seconds between attacks.
  float shot;       // Projectile speed, 0 for an instant attack.
  float radius;     // Half width in units.
  float height;     // Height in units.
  int amount;       // What an item gives, or the score for a kill.
} kind_def_t;

/**
 * @brief Table of weapons, indexed by weapon_id_t
 */
extern const weapon_def_t WEAPONS[WEAPON_COUNT];

/**
 * @brief Table of kinds, indexed by kind_t
 */
extern const kind_def_t KINDS[K_COUNT];

/**
 * @brief Largest amount of each ammunition, indexed by ammo_t
 */
extern const int AMMO_MAX[AMMO_COUNT];

/**
 * @brief Find a kind by its Tiled object type
 *
 * @param type type name
 * @return kind, K_NONE when unknown
 */
kind_t kind_find(const char *type);

/**
 * @brief Whether a kind is an enemy
 *
 * @param k kind
 * @return true for K_GRUNT to K_BOSS
 */
int kind_is_enemy(kind_t k);

/**
 * @brief Whether a kind is an item
 *
 * @param k kind
 * @return true for K_MEDKIT to K_KEY_YELLOW
 */
int kind_is_item(kind_t k);

#endif // DEFS_H
```

```c
// src/defs.c
#include "defs.h"
#include <stddef.h>
#include <string.h>

const weapon_def_t WEAPONS[WEAPON_COUNT] = {
    {"pistol", AMMO_BULLETS, 1, 12.0f, 0.01f, 0.35f, 0.0f},
    {"shotgun", AMMO_SHELLS, 7, 9.0f, 0.09f, 0.90f, 0.0f},
    {"chaingun", AMMO_BULLETS, 1, 11.0f, 0.04f, 0.10f, 0.0f},
    {"launcher", AMMO_ROCKETS, 1, 90.0f, 0.0f, 0.80f, 14.0f},
};

const kind_def_t KINDS[K_COUNT] = {
    [K_NONE] = {NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    [K_GRUNT] = {"enemy_grunt", 30, 1.8f, 9, 6, 1.6f, 0, 0.35f, 1.7f, 100},
    [K_HOUND] = {"enemy_hound", 40, 3.6f, 1.1f, 9, 0.9f, 0, 0.4f, 1.1f, 150},
    [K_IMP] = {"enemy_imp", 55, 2.0f, 12, 10, 1.8f, 7, 0.35f, 1.7f, 200},
    [K_GUNNER] = {"enemy_gunner", 70, 1.8f, 11, 5, 0.6f, 0, 0.35f, 1.7f, 300},
    [K_BRUTE] = {"enemy_brute", 160, 2.4f, 1.3f, 22, 1.2f, 0, 0.45f, 1.9f, 400},
    [K_WARLOCK] = {"enemy_warlock", 110, 2.2f, 14, 14, 1.3f, 10, 0.4f, 1.8f,
                   500},
    [K_BOSS] = {"enemy_boss", 900, 2.0f, 16, 18, 1.4f, 9, 0.8f, 2.8f, 5000},
    [K_MEDKIT] = {"item_health", 0, 0, 0, 0, 0, 0, 0.4f, 0.5f, 25},
    [K_ARMOR] = {"item_armor", 0, 0, 0, 0, 0, 0, 0.4f, 0.5f, 50},
    [K_BULLETS] = {"item_bullets", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 20},
    [K_SHELLS] = {"item_shells", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 8},
    [K_ROCKETS] = {"item_rockets", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 4},
    [K_SHOTGUN] = {"item_shotgun", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 8},
    [K_CHAINGUN] = {"item_chaingun", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 40},
    [K_LAUNCHER] = {"item_launcher", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 6},
    [K_KEY_RED] = {"key_red", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 0},
    [K_KEY_BLUE] = {"key_blue", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 0},
    [K_KEY_YELLOW] = {"key_yellow", 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 0},
    [K_FIREBALL] = {NULL, 0, 0, 0, 0, 0, 0, 0.15f, 0.3f, 0},
    [K_ROCKET] = {NULL, 0, 0, 0, 0, 0, 0, 0.1f, 0.2f, 0},
};

const int AMMO_MAX[AMMO_COUNT] = {200, 50, 30};

kind_t kind_find(const char *type) {
  for (int k = K_NONE + 1; k < K_COUNT; ++k)
    if (KINDS[k].type != NULL && strcmp(KINDS[k].type, type) == 0)
      return (kind_t)k;
  return K_NONE;
}

int kind_is_enemy(kind_t k) { return k >= K_GRUNT && k <= K_BOSS; }

int kind_is_item(kind_t k) { return k >= K_MEDKIT && k <= K_KEY_YELLOW; }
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
// src/level.c
#include "level.h"
#include "raymath.h"
#include "textfile.h"
#include <math.h>
#include <string.h>

// Largest map file in bytes.
#define TEXT_MAX (512 * 1024)
// Distance between two samples of a ray.
#define TRACE_STEP 0.05f
// Longest view tested for the start direction.
#define VIEW_MAX 40.0f

// Corner signs of a square body.
static const float SIGNS[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
// File text while loading.
static char text[TEXT_MAX];

/**
 * @brief Put every sector at its height from the file
 *
 * @param l level
 * @return none
 */
static void rest(level_t *l) {
  for (int i = 0; i < l->map.def_count; ++i)
    l->live[i] = (sector_t){l->map.defs[i].floor, l->map.defs[i].ceil};
}

bool level_load(level_t *l, const char *path) {
  memset(l, 0, sizeof(*l));
  l->map.error = TILED_JSON;
  if (file_read(path, text, sizeof(text)) < 0 || !tiled_load(&l->map, text))
    return false;
  return rest(l), true;
}

sectormap_t level_view(const level_t *l) {
  return (sectormap_t){l->map.width, l->map.height, l->map.cells, l->live,
                       l->map.def_count};
}

/**
 * @brief Sector id under one corner of a body
 *
 * @param l level
 * @param p center
 * @param r half width
 * @param i corner, 0 to 3
 * @return sector id, 0 when solid
 */
static int corner_id(const level_t *l, Vector2 p, float r, int i) {
  sectormap_t v = level_view(l);
  return sector_at(&v, (Vector2){p.x + SIGNS[i][0] * r, p.y + SIGNS[i][1] * r});
}

float level_floor(const level_t *l, Vector2 p, float r) {
  float best = -1000.0f;
  for (int i = 0; i < 4; ++i)
    if (corner_id(l, p, r, i) != 0)
      best = fmaxf(best, l->live[corner_id(l, p, r, i)].floor);
  return best;
}

void level_mark(const level_t *l, Vector2 p, float r, bool marks[DEF_MAX]) {
  for (int i = 0; i < 4; ++i)
    marks[corner_id(l, p, r, i)] = true;
}

/**
 * @brief Lowest ceiling above a square body
 *
 * @param l level
 * @param p center
 * @param r half width
 * @return ceiling height
 */
static float low_ceiling(const level_t *l, Vector2 p, float r) {
  float best = 1000.0f;
  for (int i = 0; i < 4; ++i)
    best = fminf(best, l->live[corner_id(l, p, r, i)].ceil);
  return best;
}

/**
 * @brief Whether a corner of a body is inside a wall
 *
 * @param l level
 * @param p center
 * @param r half width
 * @return true when any corner is solid
 */
static bool in_wall(const level_t *l, Vector2 p, float r) {
  for (int i = 0; i < 4; ++i)
    if (corner_id(l, p, r, i) == 0)
      return true;
  return false;
}

bool level_fits(const level_t *l, Vector2 p, float z, float r, float h) {
  if (in_wall(l, p, r))
    return false;
  float floor = level_floor(l, p, r);
  return floor - z <= STEP_UP && low_ceiling(l, p, r) - fmaxf(floor, z) >= h;
}

Vector2 level_slide(const level_t *l, Vector2 p, Vector2 move, float z, float r,
                    float h) {
  Vector2 x = {p.x + move.x, p.y};
  p = level_fits(l, x, z, r, h) ? x : p;
  Vector2 y = {p.x, p.y + move.y};
  return level_fits(l, y, z, r, h) ? y : p;
}

/**
 * @brief Whether a point is in open air
 *
 * @param l level
 * @param p point, y is height
 * @return false inside walls, floors and ceilings
 */
static bool open_at(const level_t *l, Vector3 p) {
  sectormap_t v = level_view(l);
  int id = sector_at(&v, (Vector2){p.x, p.z});
  return id != 0 && p.y >= l->live[id].floor && p.y <= l->live[id].ceil;
}

float level_trace(const level_t *l, Vector3 from, Vector3 dir, float max) {
  for (float t = 0.0f; t < max; t += TRACE_STEP)
    if (!open_at(l, Vector3Add(from, Vector3Scale(dir, t))))
      return t;
  return max;
}

bool level_sees(const level_t *l, Vector3 a, Vector3 b) {
  float d = Vector3Distance(a, b);
  Vector3 dir = Vector3Normalize(Vector3Subtract(b, a));
  return level_trace(l, a, dir, d) >= d;
}

int level_crossed(const level_t *l, Vector2 a, Vector2 b, int from) {
  for (int i = from; i < l->map.line_count; ++i)
    if (CheckCollisionLines(a, b, l->map.lines[i].a, l->map.lines[i].b, NULL))
      return i;
  return -1;
}

bool level_tag_center(const level_t *l, int tag, Vector2 *out) {
  int w = l->map.width;
  for (int i = 0; i < w * l->map.height; ++i)
    if (tag != 0 && l->map.defs[l->map.cells[i]].tag == tag)
      return *out = (Vector2){(float)(i % w) + 0.5f, (float)(i / w) + 0.5f},
             true;
  return false;
}

/**
 * @brief Free distance from the spawn in one quarter turn
 *
 * @param l level
 * @param quarter direction, 0 to 3
 * @return distance
 */
static float view_length(const level_t *l, int quarter) {
  float yaw = (float)quarter * PI / 2.0f;
  Vector2 s = {l->map.spawn.x + 0.5f, l->map.spawn.y + 0.5f};
  Vector3 from = {s.x, level_floor(l, s, 0.1f) + 1.0f, s.y};
  return level_trace(l, from, (Vector3){sinf(yaw), 0, -cosf(yaw)}, VIEW_MAX);
}

float level_start_yaw(const level_t *l) {
  int best = 0;
  for (int q = 1; q < 4; ++q)
    if (view_length(l, q) > view_length(l, best))
      best = q;
  return (float)best * PI / 2.0f;
}
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

/**
 * @brief Run the game until the player quits
 *
 * @param none
 * @return 0 on success, 1 when a file is missing
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/game.c
#include "game.h"
#include "campaign.h"
#include "defs.h"
#include "level.h"
#include "raylib.h"
#include <math.h>

// Window size.
#define WIDTH 1280
#define HEIGHT 720
// Space for the text above and below the plan.
#define TOP 64
#define BOTTOM 56
// Letters that mark a thing, from K_NONE to K_KEY_YELLOW.
#define LETTERS " ghiGbwB+ansrSCLRUY"

// Texts above the plan.
#define HEADLINE "%d. %s: %s"
#define FACTS "%d x %d cells, %d enemies, %d items, par %d s"

// Texts below the plan.
static const char *const LEGEND[2] = {
    "orange: enemy   green letter: item   green line: exit   "
    "brown line: door   red, blue, yellow: key and its door",
    "sky blue: lift   violet: secret   pink: teleporter      "
    "Left / Right: other level   Esc: quit"};
// Level on the screen.
static level_t level;
// Its place in the campaign, from 0.
static int number;

/**
 * @brief Load the level a few places further on, around the ends
 *
 * @param step places to move, 0 loads the current level again
 * @return false when the map cannot be read
 */
static bool show(int step) {
  number = (number + step + CAMPAIGN_COUNT) % CAMPAIGN_COUNT;
  return level_load(&level, CAMPAIGN[number].file);
}

/**
 * @brief Pixels per cell that let the whole plan fit
 *
 * @param none
 * @return size of one cell
 */
static float cell_size(void) {
  float w = (float)WIDTH / (float)level.map.width;
  float h = (float)(HEIGHT - TOP - BOTTOM) / (float)level.map.height;
  return floorf(fminf(w, h));
}

/**
 * @brief Place of a map point on the screen, with the plan centered
 *
 * @param x map position to the right
 * @param y map position downward
 * @return pixel position
 */
static Vector2 to_screen(float x, float y) {
  float left = ((float)WIDTH - (float)level.map.width * cell_size()) / 2.0f;
  return (Vector2){left + x * cell_size(), (float)TOP + y * cell_size()};
}

/**
 * @brief Color of an open cell: the higher the floor, the brighter
 *
 * @param floor floor height, -0.5 to 1.5
 * @return color
 */
static Color floor_color(float floor) {
  return ColorBrightness((Color){70, 74, 90, 255}, (floor + 0.2f) * 0.3f);
}

/**
 * @brief Draw one cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  int id = level.map.cells[y * level.map.width + x];
  Color c =
      id == 0 ? (Color){18, 18, 22, 255} : floor_color(level.live[id].floor);
  float size = cell_size() - 1.0f;
  DrawRectangleV(to_screen((float)x, (float)y), (Vector2){size, size}, c);
}

/**
 * @brief Draw every cell
 *
 * @param none
 * @return none
 */
static void draw_cells(void) {
  for (int i = 0; i < level.map.width * level.map.height; ++i)
    draw_cell(i % level.map.width, i / level.map.width);
}

/**
 * @brief Draw one line in the color of its action
 *
 * @param l line
 * @return none
 */
static void draw_line(const linedef_t *l) {
  static const Color COLORS[] = {GRAY, BROWN,  SKYBLUE, GREEN,  RED,
                                 BLUE, YELLOW, VIOLET,  MAGENTA};
  Vector2 a = to_screen(l->a.x, l->a.y), b = to_screen(l->b.x, l->b.y);
  DrawLineEx(a, b, 4.0f, COLORS[l->special]);
}

/**
 * @brief Draw every line that does something
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < level.map.line_count; ++i)
    draw_line(&level.map.lines[i]);
}

/**
 * @brief Color of a thing by its kind
 *
 * @param k kind
 * @return key color, orange for enemies, light green for other items
 */
static Color thing_color(kind_t k) {
  static const Color KEYS[3] = {RED, BLUE, YELLOW};
  if (k >= K_KEY_RED && k <= K_KEY_YELLOW)
    return KEYS[k - K_KEY_RED];
  return kind_is_enemy(k) ? ORANGE : LIME;
}

/**
 * @brief Draw one letter in the middle of a cell
 *
 * @param x column
 * @param y row
 * @param letter letter
 * @param c color
 * @return none
 */
static void draw_letter(int x, int y, char letter, Color c) {
  int size = (int)cell_size();
  const char *text = TextFormat("%c", letter);
  Vector2 at = to_screen((float)x + 0.5f, (float)y);
  DrawText(text, (int)at.x - MeasureText(text, size) / 2, (int)at.y, size, c);
}

/**
 * @brief Draw the letter of every thing, and a P where the player starts
 *
 * @param none
 * @return none
 */
static void draw_things(void) {
  for (int i = 0; i < level.map.thing_count; ++i) {
    const thing_t *t = &level.map.things[i];
    kind_t k = kind_find(t->type);
    draw_letter(t->x, t->y, LETTERS[k], thing_color(k));
  }
  draw_letter((int)level.map.spawn.x, (int)level.map.spawn.y, 'P', RAYWHITE);
}

/**
 * @brief Count the things that pass a test
 *
 * @param test kind_is_enemy or kind_is_item
 * @return number of things
 */
static int count(int (*test)(kind_t)) {
  int n = 0;
  for (int i = 0; i < level.map.thing_count; ++i)
    n += test(kind_find(level.map.things[i].type));
  return n;
}

/**
 * @brief Draw the name, the idea and the counts
 *
 * @param none
 * @return none
 */
static void draw_head(void) {
  const stage_t *s = &CAMPAIGN[number];
  int enemies = count(kind_is_enemy), items = count(kind_is_item);
  int w = level.map.width, h = level.map.height;
  DrawText(TextFormat(HEADLINE, number + 1, s->name, s->idea), 20, 8, 26, GOLD);
  DrawText(TextFormat(FACTS, w, h, enemies, items, s->par), 20, 38, 18,
           LIGHTGRAY);
}

/**
 * @brief Draw what the colors and keys mean
 *
 * @param none
 * @return none
 */
static void draw_legend(void) {
  DrawText(LEGEND[0], 20, HEIGHT - 48, 18, LIGHTGRAY);
  DrawText(LEGEND[1], 20, HEIGHT - 26, 18, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_cells(), draw_lines(), draw_things();
  draw_head(), draw_legend();
  EndDrawing();
}

/**
 * @brief Change the level when an arrow key goes down
 *
 * @param none
 * @return false when a map cannot be read
 */
static bool update(void) {
  int step = IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT);
  return step == 0 || show(step);
}

int game_run(void) {
  InitWindow(WIDTH, HEIGHT, "kENGINE - plans"), SetTargetFPS(60);
  bool ok = show(0);
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  CloseWindow();
  return ok ? 0 : 1;
}
```

The script that carves the maps:

```python
# tools/levels.py
#!/usr/bin/env python3
"""Carve the six level plans and save them as Tiled maps.

A plan starts as solid rock. room() cuts a rectangle out of it, and put()
places doors, lines and things on single cells, one letter each. save() turns
the finished plan into the JSON file that Tiled and the game read.

Usage: python3 tools/levels.py [folder]     default folder: assets/maps
"""

import json
import pathlib
import re
import sys

# Pixels per cell in the Tiled file.
TILE = 128
# Letter in a plan, and the object type it becomes.
THINGS = {
    "P": "player_start",
    "g": "enemy_grunt",
    "h": "enemy_hound",
    "i": "enemy_imp",
    "G": "enemy_gunner",
    "b": "enemy_brute",
    "w": "enemy_warlock",
    "B": "enemy_boss",
    "+": "item_health",
    "a": "item_armor",
    "n": "item_bullets",
    "s": "item_shells",
    "r": "item_rockets",
    "S": "item_shotgun",
    "C": "item_chaingun",
    "L": "item_launcher",
    "R": "key_red",
    "U": "key_blue",
    "Y": "key_yellow",
}
# Letter of an open cell, and its floor and ceiling heights.
HEIGHT = {
    ".": (0, 3),
    ",": (0.5, 3.5),
    ":": (1, 4),
    ";": (1.5, 4.5),
    "_": (-0.5, 3),
}
# Letter of a door, and the number of its line action (special_t in level.h).
DOORS = {"D": 1, "Z": 1, "1": 4, "2": 5, "3": 6}
# Wall picture of a door. Z has none: a secret door looks like the wall.
DOOR_TILE = {"D": 13, "1": 14, "2": 15, "3": 16}
# Floor picture of an exit: the same metal plate as on a plain door.
EXIT_PLATE = 13
# Letter of a line across an open cell: its action and its name in Tiled.
CROSS = {"X": (3, "exit"), "?": (7, "secret"), "T": (8, "teleporter")}
# Action of a lift line, and the heights of a lift at rest.
LIFT = 2
LIFT_HEIGHT = (1.5, 4.5)


class Plan:
    """One level as a grid of letters."""

    def __init__(self, name, width, height, tiles):
        """Start with solid rock; tiles are the wall, floor and ceiling."""
        self.name, self.width, self.height = name, width, height
        self.tiles = tiles
        self.grid = [["#"] * width for _ in range(height)]
        self.things = []

    def room(self, x, y, width, height, letter="."):
        """Fill a rectangle with one letter."""
        for row in self.grid[y : y + height]:
            row[x : x + width] = [letter] * width

    def put(self, text):
        """Place letters on cells: "D15,9 g17,12" is a door and a grunt."""
        for item in text.split():
            letter, (x, y) = item[0], map(int, item[1:].split(","))
            if not (0 < x < self.width - 1 and 0 < y < self.height - 1):
                sys.exit(f"{self.name}: {item} is on or outside the border")
            if letter not in THINGS:
                self.grid[y][x] = letter
            elif self.grid[y][x] in HEIGHT:
                self.things.append((letter, x, y))
            else:
                sys.exit(f"{self.name}: {item} does not stand on open floor")

    def text(self):
        """Return the plan as text, with the things on top."""
        rows = [row[:] for row in self.grid]
        for letter, x, y in self.things:
            rows[y][x] = letter
        return "\n".join("".join(row) for row in rows)


class Carver:
    """Turns the letters of a plan into sectors, wall tiles and lines."""

    def __init__(self, plan):
        """Walk over every cell once, row by row."""
        self.plan, self.grid = plan, plan.grid
        self.cells = [[0] * plan.width for _ in range(plan.height)]
        self.walls = [[plan.tiles[0]] * plan.width for _ in range(plan.height)]
        self.ids = {}  # Sector id by letter, or by letter and cell.
        self.sectors = []  # Tuples of id, floor, ceiling, tag.
        self.lines = []  # Tuples of action, tag, ends, name.
        self.last_tag = 0
        self.arrival = 0  # Tag of the cell a teleporter leads to.
        for y in range(plan.height):
            for x in range(plan.width):
                self.carve(x, y, self.grid[y][x])

    def carve(self, x, y, letter):
        """Turn one letter into a sector, and into lines if it needs them."""
        if letter in HEIGHT:
            self.cells[y][x] = self.sector(letter, HEIGHT[letter])
        elif letter in CROSS:
            self.cells[y][x] = self.sector(".", HEIGHT["."])
            self.cross(x, y, letter)
        elif letter == "t":
            self.arrival = self.new_tag()
            self.cells[y][x] = self.sector("t", HEIGHT["."], self.arrival)
        elif letter != "#":
            self.mover(x, y, letter)

    def new_tag(self):
        """Return the next free tag."""
        self.last_tag += 1
        return self.last_tag

    def sector(self, key, heights, tag=0):
        """Return the id of a sector, and define it the first time."""
        if key not in self.ids:
            self.ids[key] = len(self.ids) + 1
            self.sectors.append((self.ids[key], *heights, tag))
        return self.ids[key]

    def cross(self, x, y, letter):
        """Lay a line across the middle of a cell, from wall to wall."""
        action, name = CROSS[letter]
        if self.grid[y][x - 1] == "#" and self.grid[y][x + 1] == "#":
            ends = (x, y + 0.5, x + 1, y + 0.5)
        else:
            ends = (x + 0.5, y, x + 0.5, y + 1)
        self.lines.append((action, letter, ends, name))

    def mover(self, x, y, letter):
        """Make a cell part of a door or a lift, with lines around it."""
        lift = letter == "="
        number, tag = self.mover_sector(x, y, letter)
        self.cells[y][x] = number
        self.walls[y][x] = DOOR_TILE.get(letter, self.walls[y][x])
        action = LIFT if lift else DOORS[letter]
        sides = (
            (-1, 0, (x, y, x, y + 1)),
            (1, 0, (x + 1, y, x + 1, y + 1)),
            (0, -1, (x, y, x + 1, y)),
            (0, 1, (x, y + 1, x + 1, y + 1)),
        )
        for dx, dy, ends in sides:
            if self.grid[y + dy][x + dx] not in ("#", letter):
                self.lines.append((action, tag, ends, "lift" if lift else "door"))

    def mover_sector(self, x, y, letter):
        """Return id and tag: those of a neighbor cell of the same door."""
        for nx, ny in ((x - 1, y), (x, y - 1)):
            if self.grid[ny][nx] == letter:
                number = self.cells[ny][nx]
                return number, self.sectors[number - 1][3]
        tag = self.new_tag()
        heights = LIFT_HEIGHT if letter == "=" else (0, 0)
        return self.sector((letter, x, y), heights, tag), tag


class Objects:
    """Builds Tiled objects and numbers them from 1."""

    def __init__(self):
        """Start without objects."""
        self.count = 0

    def make(self, name, kind, x, y, properties=None, polyline=None):
        """Return a point, or a line when a polyline is given."""
        self.count += 1
        result = {"height": 0, "id": self.count, "name": name, "rotation": 0}
        result |= {"type": kind, "visible": True, "width": 0}
        result |= {"x": x * TILE, "y": y * TILE}
        result |= {"polyline": polyline} if polyline else {"point": True}
        if properties:
            result["properties"] = [
                {
                    "name": key,
                    "type": "float" if isinstance(value, float) else "int",
                    "value": value,
                }
                for key, value in properties.items()
            ]
        return result

    def sector(self, number, floor, ceiling, tag):
        """Return the object that defines one sector."""
        heights = {"floor": float(floor), "ceil": float(ceiling)}
        properties = {"id": number, **heights, "tag": tag}
        return self.make("", "sector", number + 0.5, -0.5, properties)

    def thing(self, letter, x, y):
        """Return the object of one thing, in the middle of its cell."""
        return self.make(THINGS[letter], THINGS[letter], x + 0.5, y + 0.5)

    def line(self, action, tag, ends, name):
        """Return the object of one line."""
        x0, y0, x1, y1 = ends
        end = {"x": (x1 - x0) * TILE, "y": (y1 - y0) * TILE}
        properties = {"special": action, "tag": tag}
        return self.make(name, "", x0, y0, properties, [{"x": 0, "y": 0}, end])


def tile_layer(number, name, width, data):
    """Return a Tiled tile layer; data is one flat list."""
    layer = {"data": data, "height": len(data) // width, "id": number}
    layer |= {"name": name, "opacity": 1, "type": "tilelayer"}
    return layer | {"visible": True, "width": width, "x": 0, "y": 0}


def object_layer(number, name, objects):
    """Return a Tiled object layer."""
    layer = {"draworder": "topdown", "id": number, "name": name}
    layer |= {"objects": objects, "opacity": 1, "type": "objectgroup"}
    return layer | {"visible": True, "x": 0, "y": 0}


def floors(plan):
    """Return the floor picture of every cell, a metal plate at an exit."""
    letters = [letter for row in plan.grid for letter in row]
    return [EXIT_PLATE if a == "X" else plan.tiles[1] for a in letters]


def layers(plan, objects):
    """Return the four tile layers and three object layers of a plan."""
    carver, size = Carver(plan), plan.width * plan.height
    tags = {"T": carver.arrival, "X": 0, "?": 0}
    lines = [(a, tags.get(tag, tag), *rest) for a, tag, *rest in carver.lines]
    return [
        tile_layer(1, "sectors", plan.width, sum(carver.cells, [])),
        tile_layer(2, "walls", plan.width, sum(carver.walls, [])),
        tile_layer(3, "floors", plan.width, floors(plan)),
        tile_layer(4, "ceilings", plan.width, [plan.tiles[2]] * size),
        object_layer(5, "sector_defs", [objects.sector(*s) for s in carver.sectors]),
        object_layer(6, "things", [objects.thing(*t) for t in plan.things]),
        object_layer(7, "linedefs", [objects.line(*n) for n in lines]),
    ]


def tileset():
    """Return the description of the tile picture."""
    result = {"columns": 4, "firstgid": 1, "image": "../tiles.png"}
    result |= {"imageheight": 512, "imagewidth": 512, "margin": 0}
    result |= {"name": "tiles", "spacing": 0, "tilecount": 16}
    return result | {"tileheight": TILE, "tilewidth": TILE}


def document(plan):
    """Return a whole map in the format of Tiled."""
    objects = Objects()
    version = {"name": "schema_version", "type": "int", "value": 1}
    result = {"compressionlevel": -1, "height": plan.height, "infinite": False}
    result |= {"layers": layers(plan, objects), "nextlayerid": 8}
    result |= {"nextobjectid": objects.count + 1, "orientation": "orthogonal"}
    result |= {"properties": [version], "renderorder": "right-down"}
    result |= {"tiledversion": "1.11.0", "tileheight": TILE}
    result |= {"tilesets": [tileset()], "tilewidth": TILE}
    return result | {"type": "map", "version": "1.10", "width": plan.width}


def tidy(text, width):
    """Write the numbers of each tile layer in rows as long as the map."""

    def rows(match):
        numbers = re.findall(r"\d+", match.group(1))
        starts = range(0, len(numbers), width)
        lines = ["    " + ",".join(numbers[i : i + width]) for i in starts]
        return '"data": [\n' + ",\n".join(lines) + "\n   ]"

    return re.sub(r'"data": \[([\d,\s]+)\]', rows, text)


def save(plan, path):
    """Write one plan as a Tiled map."""
    text = json.dumps(document(plan), indent=1)
    path.write_text(tidy(text, plan.width) + "\n")


def gatehouse():
    """Level 1: walk, use a door, find a key."""
    p = Plan("The Gatehouse", 28, 20, (1, 5, 9))
    p.room(1, 13, 7, 6)  # Start room.
    p.room(8, 15, 3, 2)  # Passage.
    p.room(11, 10, 9, 9)  # Hall with four pillars.
    p.room(15, 7, 1, 3)  # Way north, closed by a door.
    p.room(10, 1, 10, 6)  # Key room with two steps.
    p.room(17, 1, 1, 6, ",")
    p.room(18, 1, 2, 6, ":")
    p.room(21, 11, 6, 7)  # Exit room.
    p.room(5, 2, 3, 3)  # Secret room.
    p.put("#14,13 #16,13 #14,16 #16,16 D15,9 120,14 X24,18 Z9,3 ?8,3")
    p.put("P2,16 n6,14 g17,12 g18,16 g12,11 S15,14 +12,17 R19,3 g12,3 g16,5")
    p.put("h11,5 s11,2 i24,12 g23,16 +22,12 a5,3 n6,2 s6,4")
    return p


def cisterns():
    """Level 2: a sunken pool and a lift."""
    p = Plan("The Cisterns", 32, 24, (2, 6, 10))
    p.room(1, 1, 6, 5)  # Start room.
    p.room(7, 3, 3, 1)  # Way in.
    p.room(10, 1, 12, 10)  # Pool hall.
    p.room(12, 3, 8, 6, "_")  # Pool.
    p.room(15, 11, 2, 3)  # Way south.
    p.room(9, 14, 14, 8)  # Lower hall.
    p.room(24, 16, 6, 5, ";")  # Ledge with the blue key.
    p.room(1, 14, 7, 8)  # Exit room.
    p.room(22, 5, 3, 1)  # Way east.
    p.room(25, 1, 6, 9)  # Store.
    p.room(27, 12, 3, 2)  # Secret room.
    p.put("D8,3 =23,18 28,17 X4,22 Z28,10 ?28,11")
    p.put("P2,3 S4,4 n5,2 i15,5 h13,7 h18,4 i20,9 s11,9 +21,1 g11,16 g20,16")
    p.put("i15,20 s10,21 U28,18 i27,17 n29,20 h3,16 h6,20 i4,19 +2,15 g28,3")
    p.put("g29,8 a30,1 s26,8 +26,1 s27,13 +28,13 a29,13")
    return p


def foundry():
    """Level 3: two keys and crossfire."""
    p = Plan("The Foundry", 36, 28, (3, 7, 11))
    p.room(15, 22, 6, 5)  # Start room.
    p.room(17, 18, 1, 3)  # Way north.
    p.room(10, 8, 16, 10)  # Furnace hall with a stage of two steps.
    p.room(14, 10, 8, 6, ",")
    p.room(16, 11, 4, 4, ":")
    p.room(7, 12, 3, 1)  # Way west.
    p.room(1, 8, 6, 10)  # Red key room.
    p.room(27, 8, 8, 10)  # East hall.
    p.room(27, 2, 8, 5, ";")  # Ledge with the yellow key.
    p.room(12, 1, 13, 6)  # Last room.
    p.room(2, 20, 5, 3)  # Secret room.
    p.put("D17,21 126,12 =30,7 318,7 X11,3 Z4,18 ?4,19")
    p.put("P17,25 S16,23 s19,23 n15,26 C17,12 G12,9 G23,9 g11,16 g24,16 i18,9")
    p.put("+25,17 h2,15 h5,10 g3,12 R2,9 +5,16 n6,8 i29,10 i33,15 G32,9 s28,16")
    p.put("+34,17 Y33,3 i29,3 s34,6 a34,2 G14,2 G22,2 i16,5 b20,3 +24,6 n12,6")
    p.put("r2,22 a4,22 +6,20")
    return p


def archive():
    """Level 4: shelves that hide enemies, and a teleporter."""
    p = Plan("The Archive", 40, 30, (4, 8, 12))
    p.room(1, 1, 6, 6)  # Start room.
    p.room(8, 1, 20, 14)  # Library.
    for x in (11, 14, 17, 20, 23):
        p.room(x, 3, 1, 10, "#")  # Shelf.
    p.room(17, 15, 2, 3)  # Way south.
    p.room(10, 18, 16, 10)  # Reading hall.
    p.room(1, 18, 8, 10)  # Blue vault with the teleporter.
    p.room(30, 1, 9, 9)  # Arrival room.
    p.room(30, 11, 9, 10)  # Red key room.
    p.room(30, 22, 9, 7)  # Last room.
    p.room(2, 9, 5, 4)  # Secret room.
    p.put("D7,4 29,22 T4,28 t33,4 D34,10 134,21 X29,25 Z4,7 ?4,8")
    p.put("P2,2 S3,5 n5,1 s5,5 i12,8 i18,8 w25,7 g15,4 g21,12 h9,13 s9,1 n27,1")
    p.put("+27,14 s8,14 w12,25 G23,20 G23,26 i17,24 U24,23 +11,19 n25,27 b4,24")
    p.put("s1,18 +8,27 L36,2 w37,8 r38,1 +31,1 b33,18 w37,15 R31,19 s38,20")
    p.put("+30,11 G32,27 w37,24 n38,28 r5,12 a3,11 +6,9")
    return p


def pit():
    """Level 5: three keys around one big arena."""
    p = Plan("The Pit", 44, 32, (3, 5, 10))
    p.room(19, 27, 6, 4)  # Start room.
    p.room(21, 25, 1, 1)  # Way north.
    p.room(10, 8, 24, 17)  # Arena.
    p.room(14, 11, 16, 11, "_")  # Pit.
    p.room(9, 16, 1, 1)  # Way west.
    p.room(1, 11, 8, 10)  # Red key room.
    p.room(35, 11, 8, 10)  # Blue key room.
    p.room(14, 1, 16, 6)  # Yellow key room.
    p.room(1, 22, 8, 7)  # Last room.
    p.room(36, 23, 5, 4)  # Secret room.
    p.put("D21,26 134,16 221,7 39,22 X4,29 Z38,21 ?38,22")
    p.put("P21,29 S20,28 C23,28 s19,30 n24,30 b21,14 b26,18 h15,12 h28,12 h16,20")
    p.put("G11,9 G32,9 i31,23 +12,23 +33,8 r22,16 s10,8 n33,24 w3,12 i6,14 i5,19")
    p.put("R2,19 +1,11 s8,20 G37,13 w41,18 b39,16 U41,12 a42,20 n35,11 +35,20")
    p.put("w16,2 w27,5 G21,3 Y28,2 +14,6 s29,6 b3,25 w6,27 G7,23 +1,28 n8,28")
    p.put("L37,25 r39,25 a38,26")
    return p


def warden():
    """Level 6: one guard and the last exit."""
    p = Plan("The Warden", 32, 32, (4, 6, 9))
    p.room(12, 26, 8, 5)  # Armory, the start room.
    p.room(4, 6, 24, 19)  # Arena.
    p.room(13, 12, 6, 6, ",")  # Low stage.
    p.room(13, 2, 7, 3)  # Gate room.
    for x, y in ((9, 10), (21, 10), (9, 19), (21, 19)):
        p.room(x, y, 2, 2, "#")  # Pillar to hide behind.
    p.put("D15,25 D16,25 D16,5 X16,1")
    p.put("P15,29 S13,27 C15,27 L17,27 s12,30 n14,30 r17,30 r19,30 +12,26 a19,26")
    p.put("B16,9 i6,8 i25,8 w5,14 +4,24 +27,24 +4,6 r27,6 r4,15 n27,15 s7,24")
    p.put("s24,24 a16,15")
    return p


def main():
    """Save all six maps and print their plans."""
    default = pathlib.Path(__file__).resolve().parent.parent / "assets" / "maps"
    folder = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else default
    folder.mkdir(parents=True, exist_ok=True)
    plans = (gatehouse(), cisterns(), foundry(), archive(), pit(), warden())
    for number, plan in enumerate(plans, 1):
        save(plan, folder / f"level{number}.json")
        print(plan.name)
        print(plan.text())


if __name__ == "__main__":
    main()
```

These files are not new. They are copied without a change:

| File | What it does | Lesson |
| --- | --- | --- |
| `src/json.c`, `src/json.h` | reads JSON text | `0x62` |
| `src/textfile.c`, `src/textfile.h` | reads a file into a buffer | `0x62` |
| `src/tiledmap.c`, `src/tiledmap.h` | turns a Tiled file into cells, things and lines | `0x62` |
| `src/sectors.c`, `src/sectors.h` | heights and wall pieces of a sector map | `0x62` |

## Build and run

```sh
cd lessons/0xC0-campaign-design
make run
```

You see level one from above. Brighter cells are higher. Orange letters are enemies, green letters are items, and the lines have the color of what they do. Press `Right` to page through all six plans.

To carve the maps again into another folder and compare them with the ones in the lesson:

```sh
python3 tools/levels.py build/maps > /dev/null
diff -r build/maps assets/maps && echo identical
```

```
identical
```

Without a folder name the script writes to `assets/maps`, and it prints every plan as text.

## Line by line

### The tables

`main` only calls `game_run`. `CAMPAIGN` holds a name, a file, a par time and one line about the idea for each level. `WEAPONS`, `KINDS` and `AMMO_MAX` hold every number of the game that may need balance later. A grunt has 30 health and walks 1.8 units per second. A shotgun fires 7 pellets of 9 damage. Nothing in the code repeats these numbers.

- `kind_find` compares a type name from the map with the table: `"enemy_imp"` gives `K_IMP`, a name nobody knows gives `K_NONE`.
- `kind_is_enemy` and `kind_is_item` are two range checks. They work because the kinds stand in groups in `kind_t`.

### `level.c`: loading

- `rest` copies the heights from the file into `live`. The map itself never changes, so a door can always look up where it belongs.
- `level_load` clears the level, reads the file and lets `tiled_load` check it.
- `level_view` wraps the current heights so that the sector functions of `0x62` can use them.

### `level.c`: standing and walking

A body is a square with four corners.

- `corner_id` finds the sector under one corner. With the center at (16.8, 3.5) and a half width of 0.3, the right corners are at x = 17.1, in the next column.
- `level_floor` takes the highest floor under the corners. At (16.8, 3.5) that is 0.5, because the first step of the key room begins at x = 17.
- `level_mark` sets a flag for each sector under a corner. Lesson `0xC1` shows why it has to be all four.
- `low_ceiling` is the lowest ceiling above the corners, and `in_wall` asks whether a corner is in rock.
- `level_fits` puts it together. The step may be 0.55 at most, and there must be room for the whole body. From height 0 a ledge of 0.5 fits and a ledge of 1 does not.
- `level_slide` tries the x part of a movement and then the y part. When a wall stops one of them, the other still counts, so you slide along walls.

### `level.c`: looking

- `open_at` says whether a point is between floor and ceiling.
- `level_trace` walks along a ray in steps of 0.05 until a point is not open. From 1.5 units in front of the closed door it answers a number between 1.5 and 1.6.
- `level_sees` traces from one point to another. If the ray gets all the way, nothing is in between.
- `level_crossed` returns the first line from a given index on that a movement crosses. Call it again with the next index to find more.
- `level_tag_center` finds the middle of the cell with a tag, for the teleporter.
- `view_length` and `level_start_yaw` look from the start in four directions and choose the longest view. In level one that is east, with 11.5 units up to a pillar. Nobody should start a game with the nose against a wall.

### `game.c`: the viewer

- `show` moves through the campaign. Adding `CAMPAIGN_COUNT` before the remainder makes `Left` work on level one: (0 - 1 + 6) % 6 = 5, the last level.
- `cell_size` picks the largest whole number of pixels that fits. Level one: 1280 / 28 = 45.7 and 600 / 20 = 30, so 30.
- `to_screen` centers the plan. 28 cells of 30 pixels are 840, which leaves (1280 - 840) / 2 = 220 on the left.
- `floor_color`, `draw_cell` and `draw_cells` paint one square per cell.
- `draw_line` uses the action of a line as an index into a list of colors, and `draw_lines` calls it for each line.
- `thing_color`, `draw_letter` and `draw_things` write one letter per thing. The letters are the same as in the plans.
- `count` receives a function: `count(kind_is_enemy)` counts enemies, `count(kind_is_item)` counts items.
- `draw_head`, `draw_legend`, `draw`, `update` and `game_run` are the frame around it.

### `tools/levels.py`

- `Plan.room` and `Plan.put` change the grid of letters. `put` stops with a message when something lies on the border or a thing stands in a wall.
- `Carver.carve` decides for one letter. `cross` lays a line from wall to wall, and `mover` makes a door or lift cell. `mover_sector` looks to the left and above first: if the same letter is already there, both cells become one wide door. Level six uses this for its double door.
- `Objects` numbers the Tiled objects, as Tiled does.
- `floors` gives an exit cell the plate, picture 13, and every other cell the floor of the level.
- `document` collects everything Tiled wants to find in a map file, and `tidy` writes the tile numbers in rows, so that the file looks like the map.
- `gatehouse` to `warden` are the six plans.
## Under the hood

- **Why a script and not Tiled?** Moving a room means changing two numbers. A plan also fits on one page.
- **Trace by small steps.** A ray checks a point every 0.05 units. A gap thinner than that could be missed, but the thinnest thing on our maps is one whole cell.
- **The solver is generous.** It ignores enemies, and it does not check falls. It proves that there is a way. `0xC5` adds a bot that has to fight for it.

## Testing

`make test` runs `tests/campaign_test.c` without a window:

- every kind with a type name is found, and groups do not overlap
- all six maps load, drop nothing and contain only known things
- every map has a start and one exit, with the plate under it
- every locked door has exactly one key, and there is no key without a door
- only level six has a boss
- the solver reaches every open cell of every map
- floors, steps, walls, rays and lines behave as described above

```
campaign: all tests passed
```

We also broke the plans on purpose. Without the red key, `test_key_for_every_lock` stops the test run. With the red key moved behind its own door, the count is right, but `test_solvable` fails. Two different mistakes need two different tests.

## Common mistakes

- **Drawing first and thinking later.** Write down what a level teaches before you carve it.
- **A key behind its own door.**- **Editing a map in Tiled and then running the script.** The script writes all six files again.

## Checkpoint

- You can point at the exit, the keys and the doors of all six levels.
- You can say what `D15,9` in a plan becomes in the map file.
- `make test` ends with `all tests passed`.

## Exercises

1. How many cells does `p.room(10, 1, 10, 6)` carve?
2. Add a medkit to the exit room of level one. Which number in the viewer changes?
3. Put a second red door somewhere in level one. Does a test complain?
4. Move the red key of level one to column 25, row 12. Which test fails, and why?

## Answers

1. 10 * 6 = 60 cells.
2. Add `+25,12` to the `put` text and run the script. The items go from 9 to 10.
3. No. The rule is one key per color, and one key opens every door of its color. The solver still has to reach all cells.
4. That cell is in the exit room, behind the red door. The key still exists, so the counting test passes. `test_solvable` fails, because the solver can never pick it up.

## What you learned

- A campaign plan says what each level teaches, before there is a map.
- Doors are sectors without height, tied to lines by a tag.
- Loading without an error does not mean that a level can be finished; a solver checks that.

## Next

[Lesson 0xC1 - Level One](chapter-0xC1-level-one.md): step into the first map, walk through its doors and find the exit.
