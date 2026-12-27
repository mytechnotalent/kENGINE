# Lesson 0xC2 - Level Two

> **Before you start:** [Lesson 0xC1 - Level One](chapter-0xC1-level-one.md)
>
> **Goal:** fill the levels with things. Items lie on the floor and give health, armor, rounds, weapons and keys. A lift carries you up to the blue key. The first enemies stand in the rooms, but they do not move and do not attack yet.
>
> **Files:** [`lessons/0xC2-level-two/`](../lessons/0xC2-level-two/)

Controls: `WASD` walk, mouse or `Left` / `Right` turns, `E` uses doors and lifts, `N` changes the map, `R` starts again, `Esc` quits.

By the end you will be able to explain how a thing on the map becomes an item in the game, why a full player leaves a medkit on the floor, and how flat pictures can stand in a 3D room.

## What you need

- Lesson `0xC1` (level one) finished
- Lesson `0x8A` for health and armor, `0x45` for billboards
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| entity | one enemy, item or projectile in the level |
| slot | one place in the array of entities, free or used |
| cap | the largest amount you can carry |
| lift | a sector whose floor moves |
| ledge | a floor that is too high to step on |
| billboard | a flat picture that always turns toward the viewer |
| sheet | one file with several pictures side by side |
| tally | the counters at the end of a level |

## The Cisterns, room by room

```
################################
#......###...........+###.+...a#
#....n.###............###......#
#.P.....D...________..###...g..#
#...S..###..______h_..###......#
#......###..___i____...........#
##########..________..###......#
##########.._h______..###......#
##########..________..###.s..g.#
##########.s........i.###......#
##########............######Z###
###############..###########?###
###############..##########...##
###############..##########s+a##
#.......#..............#########
#.+.....#..............#########
#..h....#..g........g..#;;;;;;##
#.......2..............#;;;i;;##
#.......#..............=;;;;U;##
#...i...#..............#;;;;;;##
#.....h.#......i.......#;;;;;n##
#.......#.s............#########
####X###########################
################################
```

32 x 24 cells, 425 of them open, 13 enemies and 14 items. The level teaches height:

- **Start room** (6 x 5). The shotgun lies a few steps away. A new weapon at the start says: this level will ask for more than the last one.
- **Pool hall** (12 x 10). The first room in the campaign with a pit. The pool is 8 x 6 cells and half a unit deep. An imp and two hounds wait in it, and from its edge you look down on them. Its rim is low enough to climb out everywhere, so nobody gets stuck.
- **Way south** (2 x 3) and **lower hall** (14 x 8). Two ways lead on from here, and both are closed: a blue door to the west, a lift to the east.
- **Ledge** (6 x 5), 1.5 units above the hall, too high to climb. The blue key is there, guarded by one imp.
- **Exit room** (7 x 8) behind the blue door, with two hounds and an imp. The metal plate on the floor marks the exit.
- **Store** (6 x 9) in the east. You do not have to go there. It has armor, shells and a medkit, and two grunts watch them.
- **Secret room** (3 x 2) below the store. It rewards players who already went out of their way.

From the start to the blue key are 41 cells, from the key to the exit 30. Together 71 cells, or 14.2 seconds of walking. The key lies on the far side of the level from its door, so you cross the lower hall twice.

## From a thing to an entity

The map file says: at cell (4, 4) there is an `item_shotgun`. When the level loads, `place` turns that into an entity:

1. `kind_find("item_shotgun")` gives `K_SHOTGUN`.
2. The position is the middle of the cell: (4.5, 4.5).
3. The height is the floor there. The blue key stands at 1.5, the imp in the pool at -0.5.
4. The health comes from the table: 55 for an imp, 0 for an item.

All entities live in one array of 320 slots. A taken item becomes `K_NONE`, and its slot is free again. Fireballs and rockets will use the same slots in the next lessons.

## An item is only taken when it helps

A medkit gives 25 health. With 60 health you take it and have 85. With 85 you take the next one and have 100, not 110. With 100 you walk over it, and it stays for later. That is kind to the player, and it needs one rule: every `give` function answers whether the item was useful. `take` removes the item only after a yes.

| Item | Gives | Cap |
| --- | --- | --- |
| medkit | 25 health | 100 |
| armor | 50 armor | 100 |
| bullets, shells, rockets | 20, 8, 4 | 200, 50, 30 |
| shotgun, chaingun, launcher | the weapon and 8 shells, 40 bullets, 6 rockets | the same |
| key | the key | one of each color |

A weapon is taken if it is new or if its rounds are useful. A new one goes straight into your hands.

You touch an item when the distance is at most 0.3 + 0.4 = 0.7 units and the heights differ by less than 1. Without the second rule you could pick the blue key from below the ledge.

## A lift is a door for the floor

The lift in column 23, row 18 rests at height 1.5. Use it, and `goal_of` finds the lowest floor beside it, which is the hall at 0. With 2 units per second it is down after 0.75 seconds. It waits 3 seconds and goes up again. Step on it in that time and you ride.

A lift line also works when you walk over it. If you stand on the ledge and the lift is up, a step onto it sends it down with you.

## The lift that was a trap

This is a true story. We found the bug long after this level was finished, with the long test run of lesson `0xDC`. A player stood half on the lift and half in the hall when the lift went up. After that he could not move any more.

A body stands on the highest floor it touches, so the lift carried him. But his other shoulder was still in the hall, and the ceiling there is at 3. A player is 1.7 units high, so his feet can rise to 3 - 1.7 = 1.3 before his head meets that ceiling. The lift goes up to 1.5. At that height his body did not fit anywhere near, and `level_fits` refused every step. We tried 32 directions, and 0 led out. It happened with the middle of the body anywhere from x = 22.7 to 23.2.

The cure is the one we know from the door: whoever is in the way turns the machine round. Before the sectors move, `pinched` asks whether the body would still fit if it were 0.05 units taller. If not, `turn_lifts` sends the lift down again. It waits its 3 seconds and tries once more. Now at least 30 of the 32 directions lead out at any time. The other two point straight at the rock north and south of the lift.

## The code

```c
// src/item.h
#ifndef ITEM_H
#define ITEM_H

#include "sim.h"

/**
 * @brief Pick up every useful item the player touches
 *
 * @param s simulation
 * @return none
 */
void item_tick(sim_t *s);

#endif // ITEM_H
```

```c
// src/item.c
#include "item.h"
#include "raymath.h"

// Points for every item.
#define ITEM_SCORE 25

// Name shown when an item is taken, starting at K_MEDKIT.
static const char *const NAMES[] = {
    "Picked up a medkit",      "Picked up armor",
    "Picked up bullets",       "Picked up shells",
    "Picked up rockets",       "You got the shotgun!",
    "You got the chaingun!",   "You got the rocket launcher!",
    "Picked up the red key",   "Picked up the blue key",
    "Picked up the yellow key"};

/**
 * @brief Add ammunition up to the cap
 *
 * @param p player
 * @param a kind of ammunition
 * @param n rounds
 * @return false when the player is full
 */
static bool give_ammo(player_t *p, ammo_t a, int n) {
  if (p->ammo[a] >= AMMO_MAX[a])
    return false;
  p->ammo[a] = p->ammo[a] + n > AMMO_MAX[a] ? AMMO_MAX[a] : p->ammo[a] + n;
  return true;
}

/**
 * @brief Give a weapon with its ammunition
 *
 * A new weapon goes straight into the player's hands.
 *
 * @param p player
 * @param w weapon
 * @param n rounds
 * @return false when the player has it and is full
 */
static bool give_weapon(player_t *p, int w, int n) {
  bool fresh = !p->owned[w];
  p->owned[w] = true;
  if (fresh)
    p->weapon = w;
  return give_ammo(p, WEAPONS[w].ammo, n) || fresh;
}

/**
 * @brief Give health or armor
 *
 * @param h health
 * @param k K_MEDKIT or K_ARMOR
 * @return false when the player is full
 */
static bool give_body(health_t *h, kind_t k) {
  bool full = k == K_MEDKIT ? h->hp >= HEALTH_MAX : h->armor >= ARMOR_MAX;
  if (!full && k == K_MEDKIT)
    health_heal(h, (float)KINDS[k].amount);
  if (!full && k == K_ARMOR)
    health_add_armor(h, (float)KINDS[k].amount);
  return !full;
}

/**
 * @brief Give any item
 *
 * @param p player
 * @param k item kind
 * @return false when it would be wasted
 */
static bool give(player_t *p, kind_t k) {
  if (k >= K_KEY_RED)
    return p->keys[k - K_KEY_RED] = true;
  if (k >= K_SHOTGUN)
    return give_weapon(p, WEAPON_SHOTGUN + k - K_SHOTGUN, KINDS[k].amount);
  return k <= K_ARMOR ? give_body(&p->health, k)
                      : give_ammo(p, (ammo_t)(k - K_BULLETS), KINDS[k].amount);
}

/**
 * @brief Whether the player stands on an item, at about its height
 *
 * @param s simulation
 * @param e item
 * @return true on contact
 */
static bool touching(const sim_t *s, const ent_t *e) {
  float reach = PLAYER_RADIUS + KINDS[e->kind].radius;
  float dz = e->z - s->player.z;
  return Vector2Distance(e->pos, s->player.pos) <= reach && dz < 1.0f &&
         dz > -1.0f;
}

/**
 * @brief Take one item when the player touches it
 *
 * @param s simulation
 * @param e item
 * @return none
 */
static void take(sim_t *s, ent_t *e) {
  if (!touching(s, e) || !give(&s->player, e->kind))
    return;
  sim_say(s, NAMES[e->kind - K_MEDKIT]);
  e->kind = K_NONE, s->events |= EV_PICKUP;
  ++s->tally.items, s->tally.score += ITEM_SCORE;
}

void item_tick(sim_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (kind_is_item(s->ents[i].kind))
      take(s, &s->ents[i]);
}
```

```c
// src/sprites.h
#ifndef SPRITES_H
#define SPRITES_H

#include "sim.h"

/**
 * @brief Load the pictures of all enemies and items
 *
 * @param none
 * @return true when every file was found
 */
bool sprites_load(void);

/**
 * @brief Free the pictures
 *
 * @param none
 * @return none
 */
void sprites_unload(void);

/**
 * @brief Picture number of an enemy, 0 to 7
 *
 * @param e enemy
 * @param tick steps played, moves the legs
 * @return frame: 0-3 walk, 4 warning, 5 attack, 6 hurt, 7 dead
 */
int sprites_frame(const ent_t *e, int tick);

/**
 * @brief Draw everything that stands, lies or flies, far things first
 *
 * Call it between BeginMode3D and EndMode3D, after the level.
 *
 * @param s simulation
 * @param eye viewer
 * @return none
 */
void sprites_draw(const sim_t *s, Vector3 eye);

#endif // SPRITES_H
```

```c
// src/sprites.c
#include "sprites.h"
#include "raymath.h"
#include "rlgl.h"
#include "world.h"
#include <math.h>
#include <stdlib.h>

// Enemy pictures, one per kind from K_GRUNT to K_BOSS.
#define ENEMIES (K_BOSS - K_GRUNT + 1)
// Item pictures in one row.
#define ITEMS (K_ROCKET - K_MEDKIT + 1)
// Steps per walking picture.
#define WALK_TICKS 9
// How long the attack picture stays, in seconds.
#define FLASH_TIME 0.55f
// Part of an enemy picture that the body fills, and the space below it.
#define BODY_PART 0.8f
#define FOOT_PART 0.0625f

/**
 * @brief One thing to draw and how far away it is
 */
typedef struct {
  const ent_t *e; // Thing.
  float d;        // Distance.
} entry_t;

// Enemy files in the order of kind_t, then the items.
static const char *const FILES[ENEMIES + 1] = {
    "assets/grunt.png",  "assets/hound.png", "assets/imp.png",
    "assets/gunner.png", "assets/brute.png", "assets/warlock.png",
    "assets/boss.png",   "assets/items.png"};
// Corners of a picture: left or right, top or bottom.
static const float AT[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
// Enemy sheets, then the item sheet.
static Texture2D sheets[ENEMIES + 1];
// Things of the current frame, sorted from far to near.
static entry_t order[ENT_MAX];

bool sprites_load(void) {
  bool ok = true;
  for (int i = 0; i <= ENEMIES; ++i)
    sheets[i] = LoadTexture(FILES[i]), ok = ok && sheets[i].id != 0;
  return ok;
}

void sprites_unload(void) {
  for (int i = 0; i <= ENEMIES; ++i)
    UnloadTexture(sheets[i]);
}

int sprites_frame(const ent_t *e, int tick) {
  float since = KINDS[e->kind].cooldown - e->timer;
  if (e->dead || e->hurt > 0.0f)
    return e->dead ? 7 : 6;
  if (e->timer > 0.0f && since < FLASH_TIME)
    return e->wind > 0.0f ? 4 : 5;
  return e->awake ? tick / WALK_TICKS % 4 : 0;
}

/**
 * @brief Direction to the right of the line from the viewer to a thing
 *
 * @param base thing
 * @param eye viewer
 * @return unit direction, flat on the map
 */
static Vector3 right_of(Vector3 base, Vector3 eye) {
  Vector2 to = Vector2Normalize((Vector2){base.x - eye.x, base.z - eye.z});
  return (Vector3){-to.y, 0.0f, to.x};
}

/**
 * @brief Send one corner of an upright picture to the graphics card
 *
 * @param uv part of the sheet
 * @param base middle of the lower edge
 * @param right unit direction to the right
 * @param size width and height
 * @param at corner in the picture: 0 left or 1 right, 0 top or 1 bottom
 * @return none
 */
static void corner(Rectangle uv, Vector3 base, Vector3 right, float size,
                   const float at[2]) {
  Vector3 p = Vector3Add(base, Vector3Scale(right, (at[0] - 0.5f) * size));
  rlTexCoord2f(uv.x + at[0] * uv.width, uv.y + at[1] * uv.height);
  rlVertex3f(p.x, p.y + (1.0f - at[1]) * size, p.z);
}

/**
 * @brief Draw an upright picture that always faces the viewer
 *
 * @param t sheet
 * @param uv part of the sheet, 0 to 1
 * @param base middle of the lower edge
 * @param size width and height in units
 * @param eye viewer
 * @return none
 */
static void billboard(Texture2D t, Rectangle uv, Vector3 base, float size,
                      Vector3 eye) {
  float c = world_light(Vector3Distance(base, eye));
  rlSetTexture(t.id), rlBegin(RL_QUADS), rlColor4f(c, c, c, 1.0f);
  for (int i = 0; i < 4; ++i)
    corner(uv, base, right_of(base, eye), size, AT[i]);
  rlEnd(), rlSetTexture(0);
}

/**
 * @brief Draw one enemy
 *
 * @param s simulation
 * @param e enemy
 * @param eye viewer
 * @return none
 */
static void draw_enemy(const sim_t *s, const ent_t *e, Vector3 eye) {
  int f = sprites_frame(e, s->tick);
  float size = KINDS[e->kind].height / BODY_PART;
  Rectangle uv = {(float)(f % 4) / 4.0f, (float)(f / 4) / 2.0f, 0.25f, 0.5f};
  Vector3 base = {e->pos.x, e->z - size * FOOT_PART, e->pos.y};
  billboard(sheets[e->kind - K_GRUNT], uv, base, size, eye);
}

/**
 * @brief Draw one item or projectile
 *
 * @param e thing
 * @param eye viewer
 * @return none
 */
static void draw_item(const ent_t *e, Vector3 eye) {
  bool flies = e->kind >= K_FIREBALL;
  float size = flies ? 0.5f : 0.7f;
  Rectangle uv = {(float)(e->kind - K_MEDKIT) / ITEMS, 0, 1.0f / ITEMS, 1};
  Vector3 base = {e->pos.x, flies ? e->z - size / 2.0f : e->z, e->pos.y};
  billboard(sheets[ENEMIES], uv, base, size, eye);
}

/**
 * @brief Order for qsort: far things first
 *
 * @param a first entry
 * @param b second entry
 * @return negative when a is farther
 */
static int farther(const void *a, const void *b) {
  float x = ((const entry_t *)a)->d, y = ((const entry_t *)b)->d;
  return (x < y) - (x > y);
}

/**
 * @brief Collect everything to draw
 *
 * @param s simulation
 * @param eye viewer
 * @return number of entries
 */
static int collect(const sim_t *s, Vector3 eye) {
  int n = 0;
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (e->kind != K_NONE)
      order[n++] = (entry_t){e, hypotf(e->pos.x - eye.x, e->pos.y - eye.z)};
  return n;
}

void sprites_draw(const sim_t *s, Vector3 eye) {
  int n = collect(s, eye);
  qsort(order, (size_t)n, sizeof(order[0]), farther);
  for (int i = 0; i < n; ++i)
    kind_is_enemy(order[i].e->kind) ? draw_enemy(s, order[i].e, eye)
                                    : draw_item(order[i].e, eye);
}
```

```c
// src/sim.c
#include "sim.h"
#include "item.h"
#include "lines.h"
#include "mover.h"
#include "player.h"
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
  return true;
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

void sim_tick(sim_t *s, const cmd_t *c) {
  s->events = 0;
  if (s->status != SIM_PLAYING)
    return;
  Vector2 before = s->player.pos;
  tick_world(s), player_tick(s, c), lines_walk(s, before);
  item_tick(s);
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
// src/game.c
#include "game.h"
#include "campaign.h"
#include "sim.h"
#include "raymath.h"
#include "sprites.h"
#include "ticker.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Levels so far. The game starts with the last one.
#define LEVELS 2
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Text at the exit.
#define DONE_TEXT                                                              \
  "%s: %.1f s, items %d of %d, secrets %d of %d. R: again  N: next map"

// Level in play.
static sim_t sim;
// Its place in the campaign, from 0.
static int level = LEVELS - 1;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;

/**
 * @brief Load the level and start the clock
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool enter_level(void) {
  bool ok = sim_load(&sim, CAMPAIGN[level].file, 1);
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim);
  return ok;
}

/**
 * @brief Two keys as one number
 *
 * @param plus key for 1
 * @param minus key for -1
 * @return -1, 0 or 1
 */
static float axis(int plus, int minus) {
  return (float)(IsKeyDown(plus) - IsKeyDown(minus));
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  Vector2 mouse = Vector2Scale(GetMouseDelta(), MOUSE_TURN);
  float keys = axis(KEY_RIGHT, KEY_LEFT) * KEY_TURN * GetFrameTime();
  pending.forward = axis(KEY_W, KEY_S), pending.strafe = axis(KEY_D, KEY_A);
  pending.turn += keys + mouse.x, pending.tilt -= mouse.y;
  pending.use = pending.use || IsKeyPressed(KEY_E);
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false;
}

/**
 * @brief Start again on R, and go to the next map on N
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool read_keys(void) {
  bool next = IsKeyPressed(KEY_N);
  if (next)
    level = (level + 1) % LEVELS;
  return (!next && !IsKeyPressed(KEY_R)) || enter_level();
}

/**
 * @brief Run the steps this frame owes
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool update(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  return read_keys();
}

/**
 * @brief Camera at the player's eyes, between the last two steps
 *
 * @param none
 * @return camera
 */
static Camera3D camera(void) {
  Vector3 eye = Vector3Lerp(last_eye, sim_eye(&sim), ticker_alpha(&ticker));
  return (Camera3D){.position = eye,
                    .target = Vector3Add(eye, sim_look(&sim)),
                    .up = {0.0f, 1.0f, 0.0f},
                    .fovy = VIEW_ANGLE,
                    .projection = CAMERA_PERSPECTIVE};
}

/**
 * @brief Draw one line of text in the middle
 *
 * @param y distance from the top in pixels
 * @param text text
 * @param c color
 * @return none
 */
static void draw_center(int y, const char *text, Color c) {
  DrawText(text, (WIDTH - MeasureText(text, 26)) / 2, y, 26, c);
}

/**
 * @brief Draw what the player carries in one line at the bottom
 *
 * @param p player
 * @return none
 */
static void draw_status(const player_t *p) {
  const char *text = TextFormat(
      "health %d  armor %d  bullets %d  shells %d  rockets %d  keys %s%s%s",
      (int)p->health.hp, (int)p->health.armor, p->ammo[AMMO_BULLETS],
      p->ammo[AMMO_SHELLS], p->ammo[AMMO_ROCKETS], p->keys[0] ? "red " : "",
      p->keys[1] ? "blue " : "", p->keys[2] ? "yellow" : "");
  DrawText(text, 20, HEIGHT - 36, 22, RAYWHITE);
}

/**
 * @brief Draw the result at the exit
 *
 * @param none
 * @return none
 */
static void draw_done(void) {
  const tally_t *t = &sim.tally;
  const char *text =
      TextFormat(DONE_TEXT, CAMPAIGN[level].name, (float)sim.tick * SIM_DT,
                 t->items, t->item_total, t->secrets, t->secret_total);
  draw_center(HEIGHT / 2, text, RAYWHITE);
}

/**
 * @brief Draw the message, and the result at the exit
 *
 * @param none
 * @return none
 */
static void draw_text(void) {
  if (sim.message_time > 0.0f)
    draw_center(26, sim.message, GOLD);
  if (sim.status == SIM_DONE)
    draw_done();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  Camera3D c = camera();
  BeginDrawing(), ClearBackground(BLACK);
  BeginMode3D(c), world_draw(&sim.level, c.position);
  sprites_draw(&sim, c.position), EndMode3D();
  draw_text(), draw_status(&sim.player);
  EndDrawing();
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, "kENGINE");
  DisableCursor();
  return world_load() && sprites_load() && enter_level();
}

int game_run(void) {
  bool ok = start();
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  sprites_unload(), world_unload(), CloseWindow();
  return ok ? 0 : 1;
}
```

Unchanged files:

| File | What it does | Lesson |
| --- | --- | --- |
| `src/game.h`, `src/main.c` | start of the program | `0xC0` |
| `src/campaign.c`, `src/campaign.h` | names, files and par times of the levels | `0xC0` |
| `src/defs.c`, `src/defs.h` | all numbers of weapons, enemies and items | `0xC0` |
| `src/level.c`, `src/level.h` | walking, rays and lines on a map | `0xC0` |
| `src/json.c`, `src/json.h`, `src/textfile.c`, `src/textfile.h`, `src/tiledmap.c`, `src/tiledmap.h`, `src/sectors.c`, `src/sectors.h` | load a Tiled map into sectors | `0x62` |
| `src/path.c`, `src/path.h` | steps from one cell to all others | `0x36` |
| `src/rng.c`, `src/rng.h` | random numbers that repeat | `0x0E` |
| `src/health.c`, `src/health.h` | health and armor | `0x8A` |
| `src/ticker.c`, `src/ticker.h` | fixed steps | `0x0B` |
| `src/sim.h` | the state of a level in play | `0xC1` |
| `src/player.c`, `src/player.h` | walking, climbing, falling, being hurt | `0xC1` |
| `src/mover.c`, `src/mover.h` | doors and lifts | `0xC1` |
| `src/lines.c`, `src/lines.h` | what lines on the map do | `0xC1` |
| `src/world.c`, `src/world.h` | draws floors, ceilings and walls | `0xC1` |

## Build and run

```sh
cd lessons/0xC2-level-two
make run
```

The line at the bottom shows what you carry. Open the door in the east, look into the pool, and find the lift in the lower hall. `N` goes back to level one, where the red key now lies on its steps. The enemies watch you without moving. You can even walk through them.

## Line by line

### `item.c`

- `give_ammo` adds rounds up to the cap. 190 bullets and 20 more make 200. At 200 it answers no.
- `give_weapon` marks the weapon as owned. `fresh` remembers whether it was new. The call of `give_ammo` comes first in the last line, because it must run in both cases.
- `give_body` handles health and armor.
- `give` chooses by kind. The kinds stand in order, so `k - K_KEY_RED` is 0, 1 or 2, the number of the key.
- `touching` is the distance test from above.
- `take` gives, shows the name, frees the slot and adds 25 points. `item_tick` offers every item to it.

### `sprites.c`

- `sprites_load` and `sprites_unload` handle eight files: seven enemies and one row of items. All of them are drawn by Lua scripts in Aseprite. You get the scripts in `0xC3`, when the weapons are there too.
- `sprites_frame` picks one of eight pictures: 0 to 3 walk, 4 warning, 5 attack, 6 hurt, 7 dead. A sleeping enemy shows picture 0. Awake, it changes every 9 steps: step 36 gives 36 / 9 % 4 = 0 again.
- `right_of` finds the direction to the right, seen from the viewer. If the way to the thing is (1, 0), right is (0, 1).
- `corner` and `billboard` draw a square along that direction. It always stands upright and faces you.
- `draw_enemy` cuts picture 6 out of the sheet: column 6 % 4 = 2, row 6 / 4 = 1. The body fills 80 percent of the picture, so a grunt of 1.7 units needs a picture of 1.7 / 0.8 = 2.1.
- `draw_item` does the same for the row of items.
- `farther` and `collect` sort all things from far to near. The pictures have clear edges, and near ones must be drawn over far ones.
- `sprites_draw` puts it together.

### `sim.c`

- `count_thing` raises the totals, `place` creates one entity, `populate` places all of them. `lend_keys` is gone: you have to find the keys now.
- `count_secrets` and `sim_load` work as before, and the load ends with `populate`.
- `mark_bodies` now also marks the sectors under living enemies. A door does not close on them either.
- `pinched` adds `HEAD_ROOM`, 0.05, to the height of the player and asks `level_fits`. A lift rises 2 / 60 = 0.033 units per step, so 0.05 warns one step before the head touches.
- `turn_lifts` marks the sectors under the player. Every lift among them that is on its way up goes down again. A lift that waits or sinks is left alone.
- `tick_world` asks `pinched` before it moves the sectors.
- `sim_carry`, `sim_say`, `sim_eye` and `sim_look` have not changed.
- `sim_tick` calls `item_tick` after the player has moved.

### `game.c`

- `enter_level` loads the level with the number `level`.
- `read_keys` changes it with `N`: (1 + 1) % 2 = 0, back to level one.
- `draw_status` writes one line of text. A real status bar comes in `0xC3`.
- `draw_done` shows the tally at the exit, and `draw_text` the messages.
- `axis`, `collect_input`, `step`, `update`, `camera` and `draw_center` are those of `0xC1`. `draw` adds the sprites, `start` and `game_run` load and free them.

## Under the hood

- **Enemies that stand still are a stage, not a joke.** We see the pictures, the sizes and the places before any behavior hides a mistake in them.
- **One array for everything.** Searching 320 slots 60 times a second is nothing for a computer, and there is no list to repair when a thing disappears.
- **Order of drawing.** The level is drawn first. The depth buffer hides things behind walls, and the sorting takes care of the clear edges.
- **Items do not block.** You walk through them, and in this game also through enemies.

## Testing

`make test` runs `tests/level_two_test.c`:

- 13 enemies, 14 items and one secret are placed at the right heights
- in ten seconds no enemy moves and nobody is hurt
- medkits, armor and rounds stop at their caps and stay when they are useless
- a new weapon goes into the hands, a second one gives only shells
- an item 1.5 units higher is out of reach
- the lift goes down and up, and carries the player to the blue key
- a player who stands half on the lift can always leave, checked every second for ten seconds in 32 directions
- the blue door asks for its key, and a door does not close on an enemy
- the pool can be left on foot
- the picture fits the state of an enemy

```
level two: all tests passed
```

For a check we took the cap out of `give_ammo`. `test_ammo` fails at once: a player with 200 bullets still takes the next box, and it is wasted. We also took the call of `turn_lifts` out of `tick_world`. Then `test_half_on_lift` fails, and the trap is back.

## Common mistakes

- **Removing the item before asking whether it helped.** The player with full health destroys the medkit.
- **Testing a lift only from its middle.** Our first test rode it up and saw nothing wrong. The trap was at the edge.
- **Forgetting the height.** The player collects the key through the ledge.
- **Drawing billboards in map order.** A far enemy then cuts a hole into a near one.
- **Using `||` without thinking about the order.** `fresh || give_ammo(...)` would skip the rounds of a new weapon.

## Checkpoint

- You can ride the lift and come back with the blue key.
- With full health a medkit stays on the floor.
- `make test` ends with `all tests passed`.

## Exercises

1. You have 45 shells and take a box of 8. How many do you have?
2. How long does the lift need for 3 units?
3. A hound is 1.1 units high. How large is its picture in the room?
4. Make armor give 25. Which file changes, and which test fails?

## Answers

1. 50, the cap. 45 + 8 would be 53.
2. 3 / 2 = 1.5 seconds.
3. 1.1 / 0.8 = 1.375 units.
4. Only `defs.c`, the last number of `K_ARMOR`. `test_armor` fails, because it expects 50 after one item.

## What you learned

- A thing on the map becomes an entity with a kind, a place and a height.
- Items answer whether they helped, and only then disappear.
- A lift is the same machine as a door, with the floor in place of the ceiling. Both must turn round for a body in the way.
- Billboards are flat pictures that turn to the viewer, drawn from far to near.

## Next

[Lesson 0xC3 - Level Three](chapter-0xC3-level-three.md): four weapons, rockets that explode, and a status bar.
