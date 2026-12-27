# Lesson 0x8F - Combat and Items Milestone

> **Before you start:** [Lesson 0x8E - Enemy Pathfinding](chapter-0x8E-enemy-pathfinding.md)
>
> **Goal:** close the block with a small level you can win. Take the shells and the red key, open the door, and fight three enemies that wake up, walk around walls and bite. Nearly every rule comes from a module you have already built and tested; this lesson adds the level and the code that connects the parts. A test plays the whole level without a window and wins with the shells the level provides.
>
> **Files:** [`lessons/0x8F-combat-and-items-milestone/`](../lessons/0x8F-combat-and-items-milestone/)

Controls: `WASD` move, mouse aims, left click or `Space` fires, right click or `E` launches a rocket, `R` restarts, `Esc` exits.

By the end you will be able to explain how ten modules share one update, why the order of the systems is a rule of the game, how a command separates the player from the keyboard, and how a test can prove that a level can be won.

## What you need

- Lessons `0x81` (weapon base) and `0x88` to `0x8E` finished
- `clang-format` for the format check

## One state, many modules

```c
typedef struct {
  level_t level;            // Walls and door, 0x8C and 0x8E.
  field_t field;            // Distances to the player, 0x8E.
  Vector2 at;               // Player position.
  player_t pl;              // Health, armor and shells, 0x8A and 0x8B.
  keys_t keys;              // Carried keys, 0x8C.
  weapon_t gun;             // Fire timing, 0x81.
  proj_t rocket;            // The one rocket in flight, 0x89.
  hs_hit_t shot;            // Where the last shot ended, 0x88.
  enemy_t enemies[ENEMIES]; // State machines, 0x8D.
  bool awake[ENEMIES];      // Enemies that have noticed the player.
  pickup_t items[ITEMS];    // Medkit, shells and armor, 0x8B.
  Vector2 key_at;           // Where the red key lies.
} combat_t;
```

Look at the types. `weapon_t`, `proj_t`, `enemy_t`, `pickup_t`, `player_t`, `keys_t` and `field_t` are not new. Their files are copied from their lessons without a change:

| Part | Module | Lesson |
| --- | --- | --- |
| fire timing | `weapon` | `0x81` |
| shots and line of sight | `hitscan` | `0x88` |
| rocket | `projectile` | `0x89` |
| health and armor | `health` | `0x8A` |
| medkit, shells, armor | `pickup` | `0x8B` |
| key and door | `locks` | `0x8C` |
| enemy states | `enemy` | `0x8D` |
| way around walls | `path`, `chase` | `0x36`, `0x8E` |
| clock | `ticker` | `0x0B` |

That is the point of a milestone: no new technique, but the place where the old ones meet.

## The level is one grid, used four ways

```
####################
#......#...........#
#......#...........#
#......#....##.....#
#......#....##.....#
#......#....##.....#
#......#...........#
#......#....##.....#
#......#...........#
####################
```

A `#` is solid. The red door is the cell in column 7, row 5 (counting from 0). It starts as `#` and becomes a dot when it opens. Four systems ask this one grid:

- **Walking** asks `level_blocked`, which tests the four corners of the player's square.
- **Shots** ask `level_boxes`, which turns every solid cell into a box for the slab test of `0x88`.
- **Sight** asks `level_sees`, a shot from the enemy to the player that must hit nothing.
- **Enemies** ask `level_field`, which hands the rows to the search from `0x36`.

When the door opens, one character changes, and all four systems agree in the same moment.

## Can it be won?

Count before you build. Three enemies have 50 health each, 150 together. One shot takes 25, so 6 shots are needed. You start with 4 shells, which is 100 damage: not enough. The crate in the first room gives 8 more. 12 shells are 300 damage, twice what is needed, so half of your shots may miss.

A rocket costs 2 shells and takes 50. That is the same damage per shell, but it flies, can be dodged, and kills an enemy in one hit.

The test `test_ammo_budget` checks this sum, and `test_winnable` goes further: a small bot walks to the shells, the key and the door, and shoots at the first enemy in sight. It can only send commands, exactly like you. It wins after 351 steps, which is 5.9 seconds, with 6 shells left.

## Commands, not keys

```c
typedef struct {
  Vector2 move; // Direction, each axis -1..1.
  Vector2 aim;  // Point to shoot at, in pixels.
  bool fire;    // Trigger held.
  bool rocket;  // Rocket key held.
} combat_cmd_t;
```

`combat.c` never asks for a key. `game.c` reads the keyboard and the mouse and fills in a `combat_cmd_t`, like the `cmd_t` of `0x80`. The bot in the test fills in the same struct. This is why the whole level can be played in a test.

## The order of one step

```c
void combat_update(combat_t *c, const combat_cmd_t *cmd, float dt) {
  if (combat_won(c) || combat_lost(c))
    return;
  weapon_update(&c->gun, dt);
  act(c, cmd, dt);
  update_items(c, dt), update_rocket(c, dt);
  update_enemies(c, dt);
}
```

- **Nothing after the end.** When the fight is won or lost, the update returns at once. Otherwise a dead player could be carried back to life by a medkit.
- **The player first.** Move, then shoot from the new place.
- **Items before enemies.** With 5 health left, on a medkit, and a bite landing in the same step: first 5 + 50 = 55, then 55 - 10 = 45, and you live. In the other order you would be dead before the medkit counts. That is a rule of the game, and `test_item_order` pins it.

## Firing

```c
bool combat_fire(combat_t *c, Vector2 aim) {
  c->gun.ammo = c->pl.ammo;
  if (!weapon_fire(&c->gun))
    return false;
  c->pl.ammo = c->gun.ammo;
  cast_shot(c, aim);
  return true;
}

static void cast_shot(combat_t *c, Vector2 aim) {
  hs_box_t boxes[TARGETS];
  int n = targets(c, boxes);
  Vector2 d = Vector2Normalize(Vector2Subtract(aim, c->at));
  c->shot = hs_cast(boxes, n, (Vector3){c->at.x, c->at.y, 0},
                    (Vector3){d.x, d.y, 0}, SHOT_RANGE);
  hurt(c, &c->shot, SHOT_DAMAGE);
}
```

The shells are carried by the player, because crates fill them. The weapon from `0x81` keeps its own `ammo`. So the number is lent to the weapon before the shot and taken back after it. `weapon_fire` still decides whether the shot happens: no shell, or a cooldown that is not over, and nothing is spent.

`cast_shot` puts the walls and the living enemies into one array and lets `hs_cast` find the nearest hit. An enemy box has the id 0, 1 or 2, a wall has `WALL_ID`, 100. `hurt` ignores everything that is not an enemy. A shot at an enemy behind a wall hits the wall, without a special rule.

## Enemies

```c
static bool notices(const combat_t *c, int i) {
  const enemy_t *e = &c->enemies[i];
  return enemy_dist(e->pos, c->at) <= e->sight &&
         level_sees(&c->level, e->pos, c->at);
}

static Vector2 waypoint(const combat_t *c, int i) {
  cell_t from = level_cell(c->enemies[i].pos);
  cell_t to = chase_next(&c->field, from);
  return chase_dist(&c->field, from) == 0 ? c->at : level_center(to);
}

static void update_enemy(combat_t *c, int i, float dt) {
  c->awake[i] = c->awake[i] || notices(c, i);
  if (!c->awake[i])
    return;
  if (enemy_update_to(&c->enemies[i], c->at, waypoint(c, i), dt))
    health_damage(&c->pl.health, BITE_DAMAGE);
}
```

An enemy sleeps until the player is within its sight **and** no wall is between them, or until it is shot. Once awake it stays awake.

Then two lessons work together. `chase_next` names the next cell on the way to the player, and `enemy_update_to` walks to its center. The state machine still looks at the real player to decide between chase and attack. In the cell of the player there is no next cell, so the last steps go straight to him. When a swing lands, the update answers true and the bite costs 10 health, half of it paid by armor if you have some.

## The door

```c
static void try_axis(combat_t *c, Vector2 dir, float dt) {
  Vector2 to = Vector2Add(c->at, Vector2Scale(dir, SPEED * dt));
  if (level_blocked(&c->level, to, RADIUS))
    level_bump(&c->level, Vector2Add(to, Vector2Scale(dir, RADIUS)), &c->keys);
  else
    c->at = to;
}
```

Each axis moves on its own, as in `0x80`, so walls let you slide. When the way is blocked, the point in front of the body pushes on whatever is there. `level_bump` does something only when that point lies in the door cell, and `door_try` from `0x8C` decides whether the key fits.

## New words

| Word | Meaning |
| --- | --- |
| milestone | a lesson that combines several earlier ones |
| command | what the player wants in one step, without naming a key |
| line of sight | a straight line with nothing solid on it |
| waypoint | the next point to walk to on a longer way |
| ammo budget | the shells a level gives, compared with the shells it needs |
| bot | a piece of code that plays the game |
| awake | an enemy that has noticed the player |

## The code

```
src/
  main.c        <- entry point
  game.c        <- input and drawing
  game.h
  combat.c      <- the loop that connects the modules
  combat.h
  level.c       <- the grid: walls, door, boxes, sight, distances
  level.h
  weapon.c      <- reused from 0x81
  weapon.h
  hitscan.c     <- reused from 0x88
  hitscan.h
  projectile.c  <- reused from 0x89
  projectile.h
  health.c      <- reused from 0x8A
  health.h
  pickup.c      <- reused from 0x8B
  pickup.h
  locks.c       <- reused from 0x8C
  locks.h
  enemy.c       <- reused from 0x8D
  enemy.h
  path.c        <- reused from 0x36
  path.h
  chase.c       <- reused from 0x8E
  chase.h
  ticker.c      <- reused from 0x0B
  ticker.h
tests/
  combat_test.c <- budget, shots, rocket, sleep, items, door, bot, defeat
```

The reused modules are printed in their own lessons and are not repeated here.

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/level.h
#ifndef LEVEL_H
#define LEVEL_H

#include "chase.h"
#include "hitscan.h"
#include "locks.h"
#include "raylib.h"
#include <stdbool.h>

// Level size in cells and cell size in pixels.
#define COLS 20
#define ROWS 10
#define CELL 40.0f
// Most boxes level_boxes can write.
#define LEVEL_BOXES (COLS * ROWS)
// Box id of every wall.
#define WALL_ID 100
// The cell of the red door.
#define DOOR_CELL ((cell_t){7, 5})

/**
 * @brief The walls and the one locked door
 */
typedef struct {
  char cells[ROWS][COLS + 1]; // '#' solid, '.' floor.
  door_t door;                // Lock of the door cell.
} level_t;

/**
 * @brief Load the level with its door closed
 *
 * @param l level
 * @return none
 */
void level_init(level_t *l);

/**
 * @brief Cell under a point
 *
 * @param p position in pixels
 * @return cell, possibly outside the level
 */
cell_t level_cell(Vector2 p);

/**
 * @brief Center of a cell
 *
 * @param c cell
 * @return position in pixels
 */
Vector2 level_center(cell_t c);

/**
 * @brief Whether a square body overlaps a wall or the closed door
 *
 * @param l level
 * @param p center of the body
 * @param r half the side of the body
 * @return true when blocked
 */
bool level_blocked(const level_t *l, Vector2 p, float r);

/**
 * @brief Push on the door when a point is inside its cell
 *
 * @param l level
 * @param p point that touches the door
 * @param k carried keys
 * @return true when the door opened
 */
bool level_bump(level_t *l, Vector2 p, const keys_t *k);

/**
 * @brief Write one box per solid cell
 *
 * @param l level
 * @param out receives the boxes, room for LEVEL_BOXES
 * @return boxes written
 */
int level_boxes(const level_t *l, hs_box_t *out);

/**
 * @brief Whether nothing solid lies between two points
 *
 * @param l level
 * @param a first point
 * @param b second point
 * @return true when the line is clear
 */
bool level_sees(const level_t *l, Vector2 a, Vector2 b);

/**
 * @brief Flood the distances from a point
 *
 * @param l level
 * @param f field to fill
 * @param target position the distances count from
 * @return none
 */
void level_field(const level_t *l, field_t *f, Vector2 target);

#endif // LEVEL_H
```

```c
// src/level.c
#include "level.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// The level. The door cell starts as a wall.
static const char *const MAP[ROWS] = {
    "####################", "#......#...........#", "#......#...........#",
    "#......#....##.....#", "#......#....##.....#", "#......#....##.....#",
    "#......#...........#", "#......#....##.....#", "#......#...........#",
    "####################"};

void level_init(level_t *l) {
  for (int y = 0; y < ROWS; ++y)
    memcpy(l->cells[y], MAP[y], COLS + 1);
  l->door = (door_t){KEY_RED, false};
}

cell_t level_cell(Vector2 p) {
  return (cell_t){(int)floorf(p.x / CELL), (int)floorf(p.y / CELL)};
}

Vector2 level_center(cell_t c) {
  return (Vector2){((float)c.x + 0.5f) * CELL, ((float)c.y + 0.5f) * CELL};
}

/**
 * @brief Whether a point is in a solid cell or outside the level
 *
 * @param l level
 * @param x position
 * @param y position
 * @return true when solid
 */
static bool solid(const level_t *l, float x, float y) {
  cell_t c = level_cell((Vector2){x, y});
  if (c.x < 0 || c.y < 0 || c.x >= COLS || c.y >= ROWS)
    return true;
  return l->cells[c.y][c.x] == '#';
}

bool level_blocked(const level_t *l, Vector2 p, float r) {
  return solid(l, p.x - r, p.y - r) || solid(l, p.x + r, p.y - r) ||
         solid(l, p.x - r, p.y + r) || solid(l, p.x + r, p.y + r);
}

bool level_bump(level_t *l, Vector2 p, const keys_t *k) {
  cell_t c = level_cell(p), d = DOOR_CELL;
  if (c.x != d.x || c.y != d.y || !door_try(&l->door, k))
    return false;
  l->cells[d.y][d.x] = '.';
  return true;
}

/**
 * @brief The box of one cell
 *
 * @param x column
 * @param y row
 * @return box with the wall id
 */
static hs_box_t cell_box(int x, int y) {
  float left = (float)x * CELL, top = (float)y * CELL;
  return (hs_box_t){{left, top, -1}, {left + CELL, top + CELL, 1}, WALL_ID};
}

int level_boxes(const level_t *l, hs_box_t *out) {
  int n = 0;
  for (int i = 0; i < LEVEL_BOXES; ++i)
    if (l->cells[i / COLS][i % COLS] == '#')
      out[n++] = cell_box(i % COLS, i / COLS);
  return n;
}

bool level_sees(const level_t *l, Vector2 a, Vector2 b) {
  hs_box_t boxes[LEVEL_BOXES];
  int n = level_boxes(l, boxes);
  Vector3 from = {a.x, a.y, 0}, d = {b.x - a.x, b.y - a.y, 0};
  return !hs_cast(boxes, n, from, d, 1.0f).hit;
}

void level_field(const level_t *l, field_t *f, Vector2 target) {
  const char *rows[ROWS];
  for (int y = 0; y < ROWS; ++y)
    rows[y] = l->cells[y];
  grid_t g = {COLS, ROWS, rows};
  path_field(f, &g, level_cell(target));
}
```

```c
// src/combat.h
#ifndef COMBAT_H
#define COMBAT_H

#include "enemy.h"
#include "level.h"
#include "pickup.h"
#include "projectile.h"
#include "weapon.h"

// Number of enemies and items in the milestone.
#define ENEMIES 3
#define ITEMS 3
// Shells carried at the start and the most that fit.
#define SHELLS_START 4
#define SHELLS_MAX 12
// Damage of one shot, one rocket and one enemy bite.
#define SHOT_DAMAGE 25.0f
#define ROCKET_DAMAGE 50.0f
#define BITE_DAMAGE 10.0f
// Shells one rocket costs.
#define ROCKET_COST 2

/**
 * @brief What the player wants to do in one step
 */
typedef struct {
  Vector2 move; // Direction, each axis -1..1.
  Vector2 aim;  // Point to shoot at, in pixels.
  bool fire;    // Trigger held.
  bool rocket;  // Rocket key held.
} combat_cmd_t;

/**
 * @brief The whole combat loop in one value
 */
typedef struct {
  level_t level;            // Walls and door, 0x8C and 0x8E.
  field_t field;            // Distances to the player, 0x8E.
  Vector2 at;               // Player position.
  player_t pl;              // Health, armor and shells, 0x8A and 0x8B.
  keys_t keys;              // Carried keys, 0x8C.
  weapon_t gun;             // Fire timing, 0x81.
  proj_t rocket;            // The one rocket in flight, 0x89.
  hs_hit_t shot;            // Where the last shot ended, 0x88.
  enemy_t enemies[ENEMIES]; // State machines, 0x8D.
  bool awake[ENEMIES];      // Enemies that have noticed the player.
  pickup_t items[ITEMS];    // Medkit, shells and armor, 0x8B.
  Vector2 key_at;           // Where the red key lies.
} combat_t;

/**
 * @brief Start the combat loop
 *
 * @param c combat
 * @return none
 */
void combat_init(combat_t *c);

/**
 * @brief Fire one shell at a point
 *
 * @param c combat
 * @param aim point to shoot at
 * @return true when a shell was spent
 */
bool combat_fire(combat_t *c, Vector2 aim);

/**
 * @brief Launch the rocket at a point
 *
 * @param c combat
 * @param aim point to fly toward
 * @return true when it was launched
 */
bool combat_rocket(combat_t *c, Vector2 aim);

/**
 * @brief Advance everything by one fixed step, nothing once won or lost
 *
 * @param c combat
 * @param cmd what the player wants
 * @param dt seconds
 * @return none
 */
void combat_update(combat_t *c, const combat_cmd_t *cmd, float dt);

/**
 * @brief Whether every enemy is dead
 *
 * @param c combat
 * @return true when won
 */
bool combat_won(const combat_t *c);

/**
 * @brief Whether the player is dead
 *
 * @param c combat
 * @return true when lost
 */
bool combat_lost(const combat_t *c);

#endif // COMBAT_H
```

```c
// src/combat.c
#include "combat.h"
#include "raymath.h"

// Player speed in pixels per second and half its body.
#define SPEED 200.0f
#define RADIUS 10.0f
// Longest shot and rocket speed.
#define SHOT_RANGE 900.0f
#define ROCKET_SPEED 400.0f
// Half the side of an enemy's hit box.
#define ENEMY_BODY 14.0f
// Enemy health, sight and bite range.
#define ENEMY_HP 50.0f
#define ENEMY_SIGHT 420.0f
#define ENEMY_RANGE 30.0f
// Distance at which the key is picked up.
#define KEY_RADIUS 16.0f
// Boxes a shot can hit.
#define TARGETS (LEVEL_BOXES + ENEMIES)

/**
 * @brief Place the player with a few shells and no key
 *
 * @param c combat
 * @return none
 */
static void open_player(combat_t *c) {
  c->at = (Vector2){60, 180};
  player_init(&c->pl, SHELLS_MAX);
  c->pl.ammo = SHELLS_START;
  keys_init(&c->keys);
  weapon_init(&c->gun, SHELLS_MAX, 0.25f, 1.0f);
}

/**
 * @brief Place the sleeping enemies behind the door
 *
 * @param c combat
 * @return none
 */
static void place_enemies(combat_t *c) {
  static const Vector2 spots[ENEMIES] = {{620, 100}, {700, 220}, {620, 340}};
  for (int i = 0; i < ENEMIES; ++i)
    enemy_init(&c->enemies[i], spots[i], ENEMY_HP, ENEMY_SIGHT, ENEMY_RANGE);
}

/**
 * @brief Place the medkit, the shells, the armor and the key
 *
 * @param c combat
 * @return none
 */
static void place_items(combat_t *c) {
  c->items[0] = pickup_make((Vector2){60, 340}, PICK_HEALTH, 50.0f, 0.0f);
  c->items[1] = pickup_make((Vector2){220, 60}, PICK_AMMO, 8.0f, 0.0f);
  c->items[2] = pickup_make((Vector2){340, 60}, PICK_ARMOR, 50.0f, 0.0f);
  c->key_at = (Vector2){220, 340};
}

void combat_init(combat_t *c) {
  *c = (combat_t){0};
  level_init(&c->level);
  open_player(c);
  place_enemies(c);
  place_items(c);
  level_field(&c->level, &c->field, c->at);
}

/**
 * @brief The hit box of an enemy
 *
 * @param c combat
 * @param i enemy index, also the box id
 * @return box
 */
static hs_box_t enemy_box(const combat_t *c, int i) {
  Vector2 p = c->enemies[i].pos;
  float r = ENEMY_BODY;
  return (hs_box_t){{p.x - r, p.y - r, -1}, {p.x + r, p.y + r, 1}, i};
}

/**
 * @brief Collect everything a shot can hit
 *
 * @param c combat
 * @param out receives the boxes, room for TARGETS
 * @return boxes written
 */
static int targets(const combat_t *c, hs_box_t *out) {
  int n = level_boxes(&c->level, out);
  for (int i = 0; i < ENEMIES; ++i)
    if (c->enemies[i].hp > 0.0f)
      out[n++] = enemy_box(c, i);
  return n;
}

/**
 * @brief Damage the enemy a shot hit and wake it
 *
 * @param c combat
 * @param h what was hit
 * @param amount damage
 * @return none
 */
static void hurt(combat_t *c, const hs_hit_t *h, float amount) {
  if (!h->hit || h->id >= ENEMIES)
    return;
  c->enemies[h->id].hp -= amount;
  c->awake[h->id] = true;
}

/**
 * @brief Cast one shot from the player
 *
 * @param c combat
 * @param aim point to shoot at
 * @return none
 */
static void cast_shot(combat_t *c, Vector2 aim) {
  hs_box_t boxes[TARGETS];
  int n = targets(c, boxes);
  Vector2 d = Vector2Normalize(Vector2Subtract(aim, c->at));
  c->shot = hs_cast(boxes, n, (Vector3){c->at.x, c->at.y, 0},
                    (Vector3){d.x, d.y, 0}, SHOT_RANGE);
  hurt(c, &c->shot, SHOT_DAMAGE);
}

bool combat_fire(combat_t *c, Vector2 aim) {
  c->gun.ammo = c->pl.ammo;
  if (!weapon_fire(&c->gun))
    return false;
  c->pl.ammo = c->gun.ammo;
  cast_shot(c, aim);
  return true;
}

/**
 * @brief Put the rocket in the air at the player
 *
 * @param c combat
 * @param aim point to fly toward
 * @return none
 */
static void launch(combat_t *c, Vector2 aim) {
  Vector2 d = Vector2Normalize(Vector2Subtract(aim, c->at));
  Vector3 vel = {d.x * ROCKET_SPEED, d.y * ROCKET_SPEED, 0};
  proj_init(&c->rocket, (Vector3){c->at.x, c->at.y, 0}, vel);
}

bool combat_rocket(combat_t *c, Vector2 aim) {
  if (c->rocket.alive || c->pl.ammo < ROCKET_COST)
    return false;
  c->pl.ammo -= ROCKET_COST;
  launch(c, aim);
  return true;
}

/**
 * @brief Fly the rocket and damage what it hits
 *
 * @param c combat
 * @param dt seconds
 * @return none
 */
static void update_rocket(combat_t *c, float dt) {
  hs_box_t boxes[TARGETS];
  proj_world_t world = {boxes, targets(c, boxes), {0, 0, 0}};
  hs_hit_t hit = {0};
  if (proj_update(&c->rocket, dt, &world, &hit))
    hurt(c, &hit, ROCKET_DAMAGE);
}

/**
 * @brief Move along one axis, or push on the door in the way
 *
 * @param c combat
 * @param dir direction on one axis
 * @param dt seconds
 * @return none
 */
static void try_axis(combat_t *c, Vector2 dir, float dt) {
  Vector2 to = Vector2Add(c->at, Vector2Scale(dir, SPEED * dt));
  if (level_blocked(&c->level, to, RADIUS))
    level_bump(&c->level, Vector2Add(to, Vector2Scale(dir, RADIUS)), &c->keys);
  else
    c->at = to;
}

/**
 * @brief Pick up the red key when standing on it
 *
 * @param c combat
 * @return none
 */
static void collect_key(combat_t *c) {
  if (Vector2Distance(c->at, c->key_at) <= KEY_RADIUS)
    keys_add(&c->keys, KEY_RED);
}

/**
 * @brief Do what the player asked for
 *
 * @param c combat
 * @param cmd what the player wants
 * @param dt seconds
 * @return none
 */
static void act(combat_t *c, const combat_cmd_t *cmd, float dt) {
  try_axis(c, (Vector2){cmd->move.x, 0}, dt);
  try_axis(c, (Vector2){0, cmd->move.y}, dt);
  if (cmd->fire)
    combat_fire(c, cmd->aim);
  if (cmd->rocket)
    combat_rocket(c, cmd->aim);
}

/**
 * @brief Touch every item and the key
 *
 * @param c combat
 * @param dt seconds
 * @return none
 */
static void update_items(combat_t *c, float dt) {
  for (int i = 0; i < ITEMS; ++i)
    pickup_update(&c->items[i], &c->pl, c->at, dt);
  collect_key(c);
}

/**
 * @brief Whether an enemy notices the player
 *
 * @param c combat
 * @param i enemy index
 * @return true when near enough with a clear line
 */
static bool notices(const combat_t *c, int i) {
  const enemy_t *e = &c->enemies[i];
  return enemy_dist(e->pos, c->at) <= e->sight &&
         level_sees(&c->level, e->pos, c->at);
}

/**
 * @brief Point an enemy walks toward next
 *
 * @param c combat
 * @param i enemy index
 * @return center of the next cell, or the player when in the same cell
 */
static Vector2 waypoint(const combat_t *c, int i) {
  cell_t from = level_cell(c->enemies[i].pos);
  cell_t to = chase_next(&c->field, from);
  return chase_dist(&c->field, from) == 0 ? c->at : level_center(to);
}

/**
 * @brief Wake, move and bite with one enemy
 *
 * @param c combat
 * @param i enemy index
 * @param dt seconds
 * @return none
 */
static void update_enemy(combat_t *c, int i, float dt) {
  c->awake[i] = c->awake[i] || notices(c, i);
  if (!c->awake[i])
    return;
  if (enemy_update_to(&c->enemies[i], c->at, waypoint(c, i), dt))
    health_damage(&c->pl.health, BITE_DAMAGE);
}

/**
 * @brief Update every enemy against a fresh distance field
 *
 * @param c combat
 * @param dt seconds
 * @return none
 */
static void update_enemies(combat_t *c, float dt) {
  level_field(&c->level, &c->field, c->at);
  for (int i = 0; i < ENEMIES; ++i)
    update_enemy(c, i, dt);
}

void combat_update(combat_t *c, const combat_cmd_t *cmd, float dt) {
  if (combat_won(c) || combat_lost(c))
    return;
  weapon_update(&c->gun, dt);
  act(c, cmd, dt);
  update_items(c, dt), update_rocket(c, dt);
  update_enemies(c, dt);
}

bool combat_won(const combat_t *c) {
  for (int i = 0; i < ENEMIES; ++i)
    if (!enemy_dead(&c->enemies[i]))
      return false;
  return true;
}

bool combat_lost(const combat_t *c) { return health_dead(&c->pl.health); }
```

```c
// src/game.c
#include "game.h"
#include "combat.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Seconds the line of a shot stays visible.
#define TRACE 0.08f

// The combat state.
static combat_t combat;
// Seconds left to draw the last shot.
static float trace;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Build the command from the keyboard and the mouse
 *
 * @param none
 * @return command
 */
static combat_cmd_t read_cmd(void) {
  Vector2 move = {(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                  (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
  bool fire = IsKeyDown(KEY_SPACE) || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  bool rocket = IsKeyDown(KEY_E) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
  return (combat_cmd_t){move, GetMousePosition(), fire, rocket};
}

/**
 * @brief Restart on R
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    combat_init(&combat);
}

/**
 * @brief Advance the loop one step and notice a new shot
 *
 * @param none
 * @return none
 */
static void tick(void) {
  combat_cmd_t cmd = read_cmd();
  int before = combat.pl.ammo;
  combat_update(&combat, &cmd, TICK_DT);
  trace = Clamp(trace - TICK_DT, 0.0f, TRACE);
  if (combat.pl.ammo < before)
    trace = TRACE;
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw one cell sized square
 *
 * @param x left
 * @param y top
 * @param c color
 * @return none
 */
static void draw_cell(float x, float y, Color c) {
  DrawRectangleV((Vector2){x, y}, (Vector2){CELL, CELL}, c);
}

/**
 * @brief Draw every wall cell
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  hs_box_t boxes[LEVEL_BOXES];
  int n = level_boxes(&combat.level, boxes);
  for (int i = 0; i < n; ++i)
    draw_cell(boxes[i].min.x, boxes[i].min.y, DARKGRAY);
}

/**
 * @brief Draw the door, red until it is open
 *
 * @param none
 * @return none
 */
static void draw_door(void) {
  bool open = combat.level.door.open;
  cell_t d = DOOR_CELL;
  draw_cell((float)d.x * CELL, (float)d.y * CELL,
            open ? Fade(GREEN, 0.3f) : RED);
}

/**
 * @brief Draw one item while it lies there
 *
 * @param p item
 * @return none
 */
static void draw_item(const pickup_t *p) {
  static const Color colors[PICK_KINDS] = {MAROON, GOLD, PURPLE};
  if (pickup_visible(p))
    DrawRectangle((int)p->pos.x - 8, (int)p->pos.y - 8, 16, 16,
                  colors[p->kind]);
}

/**
 * @brief Draw the items and the key
 *
 * @param none
 * @return none
 */
static void draw_items(void) {
  for (int i = 0; i < ITEMS; ++i)
    draw_item(&combat.items[i]);
  if (!keys_has(&combat.keys, KEY_RED))
    DrawPoly(combat.key_at, 4, 9.0f, 0.0f, RED);
}

/**
 * @brief Draw the enemies, colored by their state
 *
 * @param none
 * @return none
 */
static void draw_enemies(void) {
  static const Color colors[ENEMY_STATES] = {GRAY, MAROON, RED, BLANK};
  for (int i = 0; i < ENEMIES; ++i)
    DrawCircleV(combat.enemies[i].pos, 14.0f, colors[combat.enemies[i].state]);
}

/**
 * @brief Draw the shot line and the rocket
 *
 * @param none
 * @return none
 */
static void draw_shots(void) {
  Vector2 end = {combat.shot.p.x, combat.shot.p.y};
  Vector2 rocket = {combat.rocket.pos.x, combat.rocket.pos.y};
  if (trace > 0.0f && combat.shot.hit)
    DrawLineEx(combat.at, end, 2.0f, ORANGE);
  if (combat.rocket.alive)
    DrawCircleV(rocket, 5.0f, BLACK);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)combat.at.x - 10, (int)combat.at.y - 10, 20, 20, DARKBLUE);
}

/**
 * @brief Word for the end of the fight
 *
 * @param none
 * @return WON, LOST or nothing
 */
static const char *verdict(void) {
  if (combat_won(&combat))
    return "WON";
  return combat_lost(&combat) ? "LOST" : "";
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const health_t *h = &combat.pl.health;
  DrawText(TextFormat("hp %.0f  armor %.0f  shells %d  %s", h->hp, h->armor,
                      combat.pl.ammo, verdict()),
           10, 405, 16, DARKGRAY);
  DrawText("WASD move  Click fire  E rocket  R reset  Esc quit", 10, 427, 16,
           GRAY);
}

/**
 * @brief Draw the level and everything in it
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_walls(), draw_door();
  draw_items();
  draw_enemies();
  draw_shots();
  draw_player();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_scene();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8F: Combat");
  combat_init(&combat);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x8F-combat-and-items-milestone
make run
```

You start in the left room. You are the blue square. Purple is the shell crate, dark red the medkit, and the bright red diamond is the key. Take the shells and the key and walk into the red door. Gold is armor. The enemies are gray while they sleep and dark red when they hunt you.

## Line by line

### `level_init`, `level_cell`, `level_center`

Copy the map so that the door can change, and convert between pixels and cells. The point (60, 180) lies in cell (1, 4), and the center of that cell is (60, 180) again: (1 + 0.5) * 40 = 60.

### `level_blocked` and `solid`

Four corner tests. Everything outside the level is solid.

### `level_bump`

The point must lie in the door cell, and the door must agree. Then the `#` becomes a dot.

### `level_boxes` and `level_sees`

One box per solid cell, and a cast with `max = 1` along the whole line, as in `0x89`.

### `level_field`

Collect the row pointers and run the search from `0x36`.

### `combat_init`

Clear everything, then level, player, enemies, items and the first distance field.

### `targets` and `hurt`

What a shot can hit, and what a hit does.

### `combat_rocket` and `update_rocket`

One rocket at a time. It flies with `proj_update` against the same targets as a shot.

### `update_items` and `collect_key`

`pickup_update` from `0x8B` leaves an item alone when it would give nothing. The key is a distance test and one bit.

### `combat_won` and `combat_lost`

Two questions that change nothing. The update, the HUD and the tests all ask them.

### The demo

`read_cmd` fills the command, `tick` runs one step and keeps the line of a shot visible for 0.08 seconds, and the draw functions only read `combat`.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Copies of modules.** Each lesson of the book builds alone, so the files are copied. In your game there is one copy, and every part includes it.
- **Changing one module for the whole.** `0x8D` got `enemy_update_to` because this lesson needs an enemy that walks to a waypoint. That is normal: the first real use of a module shows what it lacks.
- **The cost of a step.** One search over 200 cells, and one cast against 72 boxes for each sleeping enemy. That is small, and it happens 60 times a second, not once per frame.
- **A bot is not a player.** It proves that the level can be won, not that it is fun. Playing it yourself stays necessary.
- **Saving.** `combat_t` holds the whole fight without a single pointer to a heap block, so `0x17` could write it field by field.

## Testing

`make test` runs `tests/combat_test.c` against the real modules:

- the start shells are too few, and with the crate there are enough
- without shells nothing is fired, and a second shot waits for the weapon
- a wall stops a shot, and a shot with a clear line takes 25 health
- a rocket costs 2 shells, flies, and takes 50 health
- enemies behind the closed door stay asleep
- the armor item gives exactly 50, and a medkit counts before a bite
- a dead player picks up nothing
- the door stays shut without the key and opens with it
- the bot wins, and a player who stands still among the enemies loses

The bot is the core: when somebody moves a wall or changes a number so that the level cannot be won, this test fails.

## Common mistakes

- **Giving fewer shells than the enemies need.** Do the sum, then test it.
- **Filling up the ammo by hand in the test.** The test then wins a level that no player can win.
- **Going on after the end.** A dead player collects a medkit and stands up again.
- **Enemies before items.** The medkit under your feet comes too late.
- **Reading keys inside the loop.** No test can play it.
- **Copying a rule instead of using the module.** Two versions of the same rule soon differ.
- **Forgetting the walls in one system.** Enemies that see through walls feel like cheating.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Without the key the red door does not open.
- You can win with the shells that lie in the level.
- Enemies come around the wall blocks, not through them.
- After LOST, walking and shooting have no effect until `R`.
- `make test` ends without an assertion message.

## Exercises

1. Do the ammo sum for four enemies with 75 health. Is the crate still enough?
2. Add a shotgun with `0x83` and switch with `0x87`.
3. Add a second door that needs a blue key.
4. Show the health of each enemy as a small bar.
5. Give the rocket an explosion that hurts everybody within 60 pixels.
6. Let one waking enemy wake the others.
7. Add a difficulty that changes `BITE_DAMAGE` and the enemy health.
8. Let the bot miss every second shot. Does it still win?

## Answers

1. 4 * 75 = 300, and one shot takes 25, so 12 shots are needed. There are exactly 12 shells: possible, but not one may miss. Give more.
2. Keep an `arsenal_t` instead of the weapon. For the shotgun call `cast_shot` once per pellet direction and lower the damage per pellet.
3. Put the doors into an array with a cell and a `door_t` each. `level_bump` loops over them. The key becomes an array too.
4. Draw a rectangle of width `28 * hp / 50` above each living enemy.
5. When `update_rocket` reports a hit, loop over the enemies and call `hurt` for those within 60 pixels of `hit.p`. Leave out the one that was hit directly, or it pays twice.
6. When `notices` becomes true for one enemy, set all three `awake` flags.
7. Store both numbers in `combat_t` and pass a difficulty to `combat_init`. Run the bot once for each difficulty.
8. Aim 100 pixels beside the target on every second shot. 6 hits then need up to 12 shells, and that is what the level gives.

## What you learned

- A milestone connects tested modules and adds little of its own.
- One grid can serve walking, shooting, sight and pathfinding.
- The order of the systems inside a step is a rule of the game.
- A command struct lets a keyboard or a bot play the same game.
- Count what a level needs and what it gives, and let a test win it.

## Next

[Lesson 0x90 - Enemy AI States](chapter-0x90-enemy-ai-states.md): block 19 opens with richer enemies - patrol, alert, chase, search and attack, opening the AI chapter.
