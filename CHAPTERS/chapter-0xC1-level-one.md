# Lesson 0xC1 - Level One

> **Before you start:** [Lesson 0xC0 - Campaign Design](chapter-0xC0-campaign-design.md)
>
> **Goal:** step into the first map. You see the Gatehouse through the eyes of the player, walk through its rooms, open doors, climb two steps, find a secret and leave through the exit. The enemies come later: in this lesson the level is empty.
>
> **Files:** [`lessons/0xC1-level-one/`](../lessons/0xC1-level-one/)

Controls: `WASD` walk, mouse or `Left` / `Right` turns, `E` opens doors, `R` starts again, `Esc` quits.

By the end you will be able to explain how a level runs in fixed steps, how a door moves, and why a door that asks one wrong question can lock up the player.

## What you need

- Lesson `0xC0` (campaign design) finished
- Lesson `0x0B` for the fixed step and `0x62` for sectors
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| simulation | the part of a game that computes what happens, without drawing |
| step | one tick of the simulation, 1/60 second |
| command | what the player wants in one step, without naming a key |
| yaw, pitch | angle to the side, angle up or down |
| body | the square the player fills on the map, 0.6 units wide |
| mover | a sector whose floor or ceiling moves |
| busy | said of a sector that a body touches |
| event | a flag that says what happened in a step, for sound later |
| regression test | a test that keeps a repaired bug from coming back |

## The Gatehouse, room by room

This is the plan of level one, printed by `tools/levels.py` in `0xC0`:

```
############################
##########.......,::########
#####.n.##.s.....,::########
#####a..?Z..g....,:R########
#####.s.##.......,::########
##########.h....g,::########
##########.......,::########
###############.############
###############.############
###############D############
###########.........########
###########.g.......#......#
###########......g..#.+.i..#
#.......###...#.#...#......#
#.....n.###....S....1......#
#...................#......#
#.P...........#.#.g.#..g...#
#.......###.+.......#......#
#.......###.........####X###
############################
```

28 x 20 cells, 243 of them open. Every room has a job:

- **Start room** (left, 7 x 6). Nothing happens here. You can try the keys in peace. The only way out is to the east, and the game turns you that way.
- **Passage** (3 x 2). It is narrow, so that you see a part of the hall before you are in it.
- **Hall** (9 x 9) with four pillars. The center of the level. It shows both goals at once: a plain door to the north and a red one to the east. You try the red one, and it says what is missing.
- **Way north** (1 cell wide) with the first door. A door you can open teaches the `E` key.
- **Key room** (10 x 6). The red key lies at the far end, on top of two steps of half a unit. You see it from the entrance and learn to climb.
- **Secret room** (left of it, 3 x 3). Its door looks like the wall. Who follows the wall is rewarded.
- **Exit room** (6 x 7). The last fight before the exit, when enemies move in. The exit is the gap in its south wall, with a metal plate on the floor.

From the start to the key are 30 cells, and from the key to the exit 28. At 5 cells per second that is 58 / 5 = 11.6 seconds along the grid. A test walks the way with commands and cuts the corners. It needs 11.3 seconds.

The map file holds 8 enemies and 9 items. The program of this lesson does not place them yet. Because nobody can pick up the red key, `sim.c` puts all three keys into your pocket. The next lesson removes that crutch.

## One struct, one function

Everything that changes in a level lives in `sim_t`: the heights of the sectors, the player, the counters, the message. One function moves it forward by 1/60 second:

```c
void sim_tick(sim_t *s, const cmd_t *c);
```

The simulation never asks for a key and never draws. `game.c` turns keys into a `cmd_t` and paints the result. That is why a test can play the level without a window, and why the same commands always give the same game.

One step has a fixed order: move the doors, move the player, then look which lines he crossed.

## A door is a small lift

A closed door is a sector with floor 0 and ceiling 0. Opening it raises the ceiling to the ceiling next door, here 3. With a speed of 3 units per second that takes one second. Then the door waits 3 seconds and comes down again:

| Time | State | Ceiling |
| --- | --- | --- |
| 0.0 s | `MOVE_AWAY` begins | 0 |
| 0.5 s | `MOVE_AWAY` | 1.5 |
| 1.0 s | `MOVE_WAIT` | 3 |
| 4.0 s | `MOVE_BACK` begins | 3 |
| 5.0 s | `MOVE_NONE` | 0 |

No special code stops you at a closed door. `level_fits` finds a ceiling at height 0, and the body of 1.7 units has no room.

## The door that trapped the player

This is a true story from the making of this game.

A door must not close on somebody. The first version checked that with one question: in which sector is the **center** of the player? If it was the door, the door stayed open. That sounds right, and nearly every game went well. For this chapter we put the first version back and let the bot from `0xC5` play the six levels, six times each. It finished 34 of 36. In one of the other two it stood at (16.2, 24.8), at the first door of level six, until its ten minutes were over. In the other one it died at the same door.

Here is what happens, with the numbers of the plain door in level one, whose south edge is at y = 10:

1. The player stands at y = 10.2. His center is in front of the door, so the door thinks nobody is there.
2. His body reaches 0.3 units further, to y = 9.9. One shoulder is inside the door.
3. The door closes. Its ceiling is now 0, and the shoulder touches it.
4. The player wants to step back. One step is 5 / 60 = 0.083 units, which brings him to 10.283. The shoulder is then at 9.983, still inside. `level_fits` says no.
5. He needs 0.1 units to be free, and one step gives 0.083. Every step in every direction is refused.

He could walk against the air for good. There was one way out: face the same door and press `E` again. A person may find that by luck. The bot wanted to walk away and never did.

The repair is one word: not the center, but the **body**. `level_mark` sets a flag for the sector under each of the four corners, and a closing door that is busy opens again:

```c
level_mark(&s->level, s->player.pos, PLAYER_RADIUS, busy);
```

The walking code always used the four corners. The door used a different idea of where the player is, and the bug lived in the gap between the two. The regression test `test_door_spares_shoulder` puts the player at y = 10.2 and watches the door for ten seconds.

## The code

```c
// src/sim.h
#ifndef SIM_H
#define SIM_H

#include "defs.h"
#include "health.h"
#include "level.h"
#include "path.h"
#include "rng.h"
#include <stdbool.h>

// Seconds of one simulation step: 60 steps per second.
#define SIM_DT (1.0f / 60.0f)
// Most things in one level, projectiles included.
#define ENT_MAX 320
// Longest message on the HUD.
#define MESSAGE_MAX 48
// Player size in units.
#define PLAYER_RADIUS 0.3f
#define PLAYER_HEIGHT 1.7f
// Height of the eyes above the feet.
#define PLAYER_EYE 1.5f

/**
 * @brief Things that happened in a step, for sound and effects
 */
typedef enum {
  EV_SHOT = 1,       // The player fired.
  EV_EMPTY = 2,      // The trigger was pulled without ammunition.
  EV_HIT = 4,        // An enemy was hurt.
  EV_KILL = 8,       // An enemy died.
  EV_HURT = 16,      // The player was hurt.
  EV_PICKUP = 32,    // An item was taken.
  EV_DOOR = 64,      // A door or a lift started.
  EV_DENIED = 128,   // A door needs a key, or the exit is locked.
  EV_BOOM = 256,     // A rocket exploded.
  EV_SECRET = 512,   // A secret was found.
  EV_TELEPORT = 1024 // The player was teleported.
} event_t;

/**
 * @brief Whether the level goes on
 */
typedef enum {
  SIM_PLAYING, // The level goes on.
  SIM_DONE,    // The exit was reached.
  SIM_DEAD,    // The player has no health left.
} sim_status_t;

/**
 * @brief One step of player intent
 */
typedef struct {
  float forward; // Forward is 1, backward is -1.
  float strafe;  // Right is 1, left is -1.
  float turn;    // Yaw change in radians.
  float tilt;    // Pitch change in radians.
  bool fire;     // Trigger held.
  bool use;      // Use pressed in this step.
  int weapon;    // Weapon number from 1, 0 keeps the current one.
} cmd_t;

/**
 * @brief The player
 */
typedef struct {
  Vector2 pos;              // Center on the map.
  float z;                  // Height of the feet.
  float vz;                 // Vertical speed.
  float yaw;                // Radians, 0 looks toward smaller y.
  float pitch;              // Radians up or down.
  health_t health;          // Health and armor.
  int ammo[AMMO_COUNT];     // Ammunition by kind.
  bool owned[WEAPON_COUNT]; // Weapons carried.
  int weapon;               // Weapon in hand.
  bool keys[3];             // Red, blue, yellow.
  float cooldown;           // Seconds until the next shot.
} player_t;

/**
 * @brief One enemy, item or projectile
 */
typedef struct {
  kind_t kind;  // What it is, K_NONE when the slot is free.
  Vector2 pos;  // Center on the map.
  float z;      // Height of the feet.
  Vector3 vel;  // Velocity of a projectile, y is height.
  float hp;     // Health left.
  float timer;  // Seconds until the next attack.
  float wind;   // Seconds left before a prepared attack lands.
  float hurt;   // Seconds left of the pain flash.
  float damage; // Damage carried by a projectile.
  bool awake;   // Has noticed the player.
  bool dead;    // A body on the floor.
} ent_t;

/**
 * @brief Counters for the end of the level
 */
typedef struct {
  int kills, enemies;        // Killed and total.
  int items, item_total;     // Taken and total.
  int secrets, secret_total; // Found and total.
  int score;                 // Points.
} tally_t;

/**
 * @brief Everything that changes while a level is played
 */
typedef struct {
  level_t level;             // Map and moving sectors.
  player_t player;           // The player.
  ent_t ents[ENT_MAX];       // Enemies, items and projectiles.
  tally_t tally;             // Counters.
  rng_t rng;                 // The only source of chance.
  field_t nav;               // Steps to the player for every cell.
  bool found[LINEDEF_MAX];   // Secret lines already counted.
  int skill;                 // 0 easy, 1 normal, 2 hard.
  int tick;                  // Steps played.
  sim_status_t status;       // Whether the level goes on.
  unsigned events;           // event_t bits of the last step.
  char message[MESSAGE_MAX]; // Text for the HUD.
  float message_time;        // Seconds left to show it.
} sim_t;

/**
 * @brief Load a level and place everything in it
 *
 * The player keeps nothing. Copy a carried player with sim_carry after this.
 *
 * @param s simulation, about 115 kilobytes, so never a local variable
 * @param path Tiled map file
 * @param skill 0 easy, 1 normal, 2 hard
 * @return true on success
 */
bool sim_load(sim_t *s, const char *path, int skill);

/**
 * @brief Take health, weapons and ammunition from the previous level
 *
 * Keys stay behind, because every level has its own doors.
 *
 * @param s simulation just loaded
 * @param from player at the end of the previous level
 * @return none
 */
void sim_carry(sim_t *s, const player_t *from);

/**
 * @brief Advance everything by SIM_DT
 *
 * Does nothing once the level is done or the player is dead.
 *
 * @param s simulation
 * @param c player intent
 * @return none
 */
void sim_tick(sim_t *s, const cmd_t *c);

/**
 * @brief Show a message on the HUD for a few seconds
 *
 * @param s simulation
 * @param text message
 * @return none
 */
void sim_say(sim_t *s, const char *text);

/**
 * @brief Position of the player's eyes
 *
 * @param s simulation
 * @return point, y is height
 */
Vector3 sim_eye(const sim_t *s);

/**
 * @brief Unit direction the player looks in
 *
 * @param s simulation
 * @return direction, y is height
 */
Vector3 sim_look(const sim_t *s);

#endif // SIM_H
```

```c
// src/sim.c
#include "sim.h"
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
 * @brief Put all three keys into the player's pocket
 *
 * Only in this lesson: the keys on the map can be picked up from 0xC2 on.
 *
 * @param s simulation
 * @return none
 */
static void lend_keys(sim_t *s) {
  for (int i = 0; i < 3; ++i)
    s->player.keys[i] = true;
}

bool sim_load(sim_t *s, const char *path, int skill) {
  memset(s, 0, sizeof(*s));
  if (!level_load(&s->level, path))
    return false;
  s->skill = skill < 0 ? 0 : (skill > 2 ? 2 : skill);
  rng_seed(&s->rng, SEED), player_spawn(s), count_secrets(s);
  return lend_keys(s), true;
}

void sim_carry(sim_t *s, const player_t *from) {
  s->player.health = from->health;
  s->player.weapon = from->weapon;
  memcpy(s->player.ammo, from->ammo, sizeof(from->ammo));
  memcpy(s->player.owned, from->owned, sizeof(from->owned));
}

/**
 * @brief Mark the sectors touched by the player
 *
 * @param s simulation
 * @param busy flags per sector id
 * @return none
 */
static void mark_bodies(const sim_t *s, bool busy[DEF_MAX]) {
  level_mark(&s->level, s->player.pos, PLAYER_RADIUS, busy);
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
// src/player.h
#ifndef PLAYER_H
#define PLAYER_H

#include "sim.h"

// Walking speed in units per second.
#define PLAYER_SPEED 5.0f

/**
 * @brief Put a new player on the spawn point
 *
 * @param s simulation with a loaded level
 * @return none
 */
void player_spawn(sim_t *s);

/**
 * @brief Turn, walk, climb, fall and use what is in front
 *
 * @param s simulation
 * @param c intent
 * @return none
 */
void player_tick(sim_t *s, const cmd_t *c);

/**
 * @brief Hurt the player and end the level at zero health
 *
 * The difficulty scales the damage: half on easy, one and a half on hard.
 *
 * @param s simulation
 * @param damage damage before difficulty
 * @return none
 */
void player_hurt(sim_t *s, float damage);

#endif // PLAYER_H
```

```c
// src/player.c
#include "player.h"
#include "lines.h"
#include "raymath.h"
#include <math.h>

// Downward acceleration in units per second squared.
#define GRAVITY 20.0f
// Largest pitch in radians.
#define PITCH_MAX 1.2f
// Speed of climbing a step, so stairs feel smooth.
#define CLIMB_SPEED 6.0f
// Bullets at the start of a new game.
#define START_BULLETS 50

// Damage factor for easy, normal and hard.
static const float SKILL_DAMAGE[3] = {0.5f, 1.0f, 1.5f};

void player_spawn(sim_t *s) {
  player_t *p = &s->player;
  p->pos = Vector2AddValue(s->level.map.spawn, 0.5f);
  p->z = level_floor(&s->level, p->pos, PLAYER_RADIUS);
  p->yaw = level_start_yaw(&s->level), p->owned[WEAPON_PISTOL] = true;
  p->ammo[AMMO_BULLETS] = START_BULLETS;
  health_init(&p->health, HEALTH_MAX, 0.0f, 0.5f);
}

/**
 * @brief Turn the player
 *
 * @param p player
 * @param c intent
 * @return none
 */
static void look(player_t *p, const cmd_t *c) {
  p->yaw = fmodf(p->yaw + c->turn, 2.0f * PI);
  p->pitch = Clamp(p->pitch + c->tilt, -PITCH_MAX, PITCH_MAX);
}

/**
 * @brief Walk along the view direction
 *
 * Walking diagonally is not faster: the input is shortened to length one.
 *
 * @param s simulation
 * @param c intent
 * @return none
 */
static void walk(sim_t *s, const cmd_t *c) {
  player_t *p = &s->player;
  Vector2 in = {c->strafe, -c->forward};
  in = Vector2Rotate(Vector2ClampValue(in, 0.0f, 1.0f), p->yaw);
  Vector2 move = Vector2Scale(in, PLAYER_SPEED * SIM_DT);
  p->pos =
      level_slide(&s->level, p->pos, move, p->z, PLAYER_RADIUS, PLAYER_HEIGHT);
}

/**
 * @brief Climb up to the floor or fall down to it
 *
 * @param s simulation
 * @return none
 */
static void settle(sim_t *s) {
  player_t *p = &s->player;
  float floor = level_floor(&s->level, p->pos, PLAYER_RADIUS);
  p->vz = p->z > floor ? p->vz - GRAVITY * SIM_DT : 0.0f;
  p->z = p->z > floor ? fmaxf(floor, p->z + p->vz * SIM_DT)
                      : fminf(floor, p->z + CLIMB_SPEED * SIM_DT);
}

void player_tick(sim_t *s, const cmd_t *c) {
  look(&s->player, c), walk(s, c), settle(s);
  if (c->use)
    lines_use(s);
}

void player_hurt(sim_t *s, float damage) {
  health_damage(&s->player.health, damage * SKILL_DAMAGE[s->skill]);
  s->events |= EV_HURT;
  if (health_dead(&s->player.health))
    s->status = SIM_DEAD;
}
```

```c
// src/mover.h
#ifndef MOVER_H
#define MOVER_H

#include "level.h"

// Speeds in units per second.
#define DOOR_SPEED 3.0f
#define LIFT_SPEED 2.0f
// Seconds a door stays open and a lift stays down.
#define MOVER_WAIT 3.0f

/**
 * @brief Start every resting sector with a tag
 *
 * A door raises its ceiling to the ceiling next to it. A lift lowers its
 * floor to the lowest floor next to it. Both come back after a pause.
 *
 * @param l level
 * @param tag sector tag, 0 does nothing
 * @param lift true for lifts, false for doors
 * @return true when something started to move
 */
bool mover_start(level_t *l, int tag, bool lift);

/**
 * @brief Advance every moving sector
 *
 * @param l level
 * @param busy sectors with a body in them, whose doors must not close
 * @param dt seconds
 * @return none
 */
void mover_tick(level_t *l, const bool busy[DEF_MAX], float dt);

#endif // MOVER_H
```

```c
// src/mover.c
#include "mover.h"
#include <math.h>

// Neighbor steps.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

/**
 * @brief Better of a height and the rest height of one sector
 *
 * @param l level
 * @param id sector id, 0 for a wall
 * @param lift true prefers the lower floor, false the higher ceiling
 * @param best best height so far
 * @return updated height
 */
static float better(const level_t *l, int id, bool lift, float best) {
  if (id == 0)
    return best;
  return lift ? fminf(best, l->map.defs[id].floor)
              : fmaxf(best, l->map.defs[id].ceil);
}

/**
 * @brief Best height next to one cell
 *
 * @param l level
 * @param cell cell index
 * @param lift true finds the lowest floor, false the highest ceiling
 * @param best best height so far
 * @return updated height
 */
static float beside(const level_t *l, int cell, bool lift, float best) {
  sectormap_t v = level_view(l);
  int x = cell % v.width, y = cell / v.width;
  for (int d = 0; d < 4; ++d)
    best = better(l, sector_id(&v, x + DIRS[d][0], y + DIRS[d][1]), lift, best);
  return best;
}

/**
 * @brief Height a sector moves to
 *
 * @param l level
 * @param id sector id
 * @param lift true for a lift
 * @return goal height, the rest height when it has no neighbors
 */
static float goal_of(const level_t *l, int id, bool lift) {
  float best = lift ? l->map.defs[id].floor : l->map.defs[id].ceil;
  for (int i = 0; i < l->map.width * l->map.height; ++i)
    if (l->map.cells[i] == id)
      best = beside(l, i, lift, best);
  return best;
}

/**
 * @brief Start one sector
 *
 * @param l level
 * @param id sector id
 * @param lift true for a lift
 * @return true when it was at rest and now moves
 */
static bool start_one(level_t *l, int id, bool lift) {
  if (l->movers[id].state == MOVE_BACK && !lift)
    return l->movers[id].state = MOVE_AWAY, true;
  if (l->movers[id].state != MOVE_NONE)
    return false;
  l->movers[id] = (mover_t){MOVE_AWAY, lift, goal_of(l, id, lift), 0.0f};
  return true;
}

bool mover_start(level_t *l, int tag, bool lift) {
  bool any = false;
  for (int id = 1; tag != 0 && id < l->map.def_count; ++id)
    if (l->map.defs[id].tag == tag)
      any |= start_one(l, id, lift);
  return any;
}

/**
 * @brief Move a height toward a goal
 *
 * @param h height, updated
 * @param goal wanted height
 * @param step largest change
 * @return true on arrival
 */
static bool approach(float *h, float goal, float step) {
  float d = goal - *h;
  *h = fabsf(d) <= step ? goal : *h + copysignf(step, d);
  return *h == goal;
}

/**
 * @brief Height a moving sector returns to
 *
 * @param l level
 * @param id sector id
 * @return floor of a lift, ceiling of a door
 */
static float rest_of(const level_t *l, int id) {
  return l->movers[id].lift ? l->map.defs[id].floor : l->map.defs[id].ceil;
}

/**
 * @brief Move one sector by one step
 *
 * @param l level
 * @param id sector id
 * @param dt seconds
 * @return none
 */
static void travel(level_t *l, int id, float dt) {
  mover_t *m = &l->movers[id];
  bool away = m->state == MOVE_AWAY;
  float *h = m->lift ? &l->live[id].floor : &l->live[id].ceil;
  float step = (m->lift ? LIFT_SPEED : DOOR_SPEED) * dt;
  if (approach(h, away ? m->goal : rest_of(l, id), step))
    m->state = away ? MOVE_WAIT : MOVE_NONE, m->wait = MOVER_WAIT;
}

/**
 * @brief Count down the pause of one sector
 *
 * @param m mover
 * @param dt seconds
 * @return none
 */
static void hold(mover_t *m, float dt) {
  m->wait -= dt;
  if (m->wait <= 0.0f)
    m->state = MOVE_BACK;
}

/**
 * @brief Open a closing door again when a body is in the way
 *
 * @param m mover
 * @param busy true when a body touches the sector
 * @return none
 */
static void reopen(mover_t *m, bool busy) {
  if (busy && !m->lift && m->state == MOVE_BACK)
    m->state = MOVE_AWAY;
}

/**
 * @brief Wait or move, depending on the state of one sector
 *
 * @param l level
 * @param id sector id
 * @param dt seconds
 * @return none
 */
static void advance(level_t *l, int id, float dt) {
  if (l->movers[id].state == MOVE_WAIT)
    hold(&l->movers[id], dt);
  else if (l->movers[id].state != MOVE_NONE)
    travel(l, id, dt);
}

void mover_tick(level_t *l, const bool busy[DEF_MAX], float dt) {
  for (int id = 1; id < l->map.def_count; ++id) {
    reopen(&l->movers[id], busy[id]);
    advance(l, id, dt);
  }
}
```

```c
// src/lines.h
#ifndef LINES_H
#define LINES_H

#include "sim.h"

/**
 * @brief Use the first line in front of the player
 *
 * @param s simulation
 * @return none
 */
void lines_use(sim_t *s);

/**
 * @brief Trigger the lines crossed since the last step
 *
 * @param s simulation
 * @param before player position before the step
 * @return none
 */
void lines_walk(sim_t *s, Vector2 before);

#endif // LINES_H
```

```c
// src/lines.c
#include "lines.h"
#include "mover.h"
#include "raymath.h"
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
// src/world.h
#ifndef WORLD_H
#define WORLD_H

#include "level.h"

/**
 * @brief Load the tile picture
 *
 * @param none
 * @return true on success
 */
bool world_load(void);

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
 * Call it between BeginMode3D and EndMode3D.
 *
 * @param l level
 * @param eye viewer, far surfaces are drawn darker
 * @return none
 */
void world_draw(const level_t *l, Vector3 eye);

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
#include "rlgl.h"
#include <math.h>

// Tiles per row and column of the picture.
#define TILES 4
// Half a texel of the 512 pixel picture, keeps neighbors from bleeding in.
#define INSET (0.5f / 512.0f)
// Distance at which light has faded.
#define FADE 20.0f
// Smallest brightness.
#define DARKEST 0.12f

// Neighbor steps, and the two corners of the cell side they cross.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
static const int SIDES[4][4] = {
    {1, 0, 1, 1}, {0, 1, 0, 0}, {1, 1, 0, 1}, {0, 0, 1, 0}};
// Brightness of the four wall directions, so that corners stand out.
static const float FACING[4] = {0.8f, 0.8f, 1.0f, 1.0f};
// Corners of a wall piece: left or right end, bottom or top.
static const int AT[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
// Tile picture.
static Texture2D tiles;
// Viewer of the current frame.
static Vector3 viewer;

bool world_load(void) {
  tiles = LoadTexture("assets/tiles.png");
  SetTextureFilter(tiles, TEXTURE_FILTER_POINT);
  return tiles.id != 0;
}

void world_unload(void) { UnloadTexture(tiles); }

float world_light(float d) { return Clamp(1.0f - d / FADE, DARKEST, 1.0f); }

/**
 * @brief Send one corner to the graphics card
 *
 * @param p position
 * @param tile tile number from 1
 * @param uv place inside the tile, 0 to 1
 * @param light brightness before distance
 * @return none
 */
static void corner(Vector3 p, int tile, Vector2 uv, float light) {
  float c = 255.0f * light * world_light(Vector3Distance(p, viewer));
  float size = 1.0f / TILES - 2.0f * INSET;
  float u = (float)((tile - 1) % TILES) / TILES + INSET + uv.x * size;
  float v = (float)((tile - 1) / TILES) / TILES + INSET + uv.y * size;
  rlColor4ub((unsigned char)c, (unsigned char)c, (unsigned char)c, 255);
  rlTexCoord2f(u, v), rlVertex3f(p.x, p.y, p.z);
}

/**
 * @brief Draw the floor or ceiling of one cell
 *
 * @param x column
 * @param y row
 * @param h height
 * @param tile tile number
 * @param up true for floors, false for ceilings
 * @return none
 */
static void flat(int x, int y, float h, int tile, bool up) {
  static const int ORDER[2][4] = {{0, 1, 2, 3}, {0, 3, 2, 1}};
  for (int i = 0; i < 4; ++i) {
    const int *at = AT[ORDER[up][i]];
    Vector2 a = {(float)at[0], (float)at[1]};
    corner((Vector3){(float)x + a.x, h, (float)y + a.y}, tile, a, 0.9f);
  }
}

/**
 * @brief Draw one wall piece, at most one unit tall
 *
 * @param x column
 * @param y row
 * @param d direction the piece blocks
 * @param span bottom and top
 * @param tile tile number
 * @return none
 */
static void piece(int x, int y, int d, Vector2 span, int tile) {
  for (int i = 0; i < 4; ++i) {
    const int *side = &SIDES[d][AT[i][0] * 2];
    float h = AT[i][1] ? span.y : span.x;
    Vector3 p = {(float)(x + side[0]), h, (float)(y + side[1])};
    corner(p, tile, (Vector2){(float)AT[i][0], 1.0f - h + span.x}, FACING[d]);
  }
}

/**
 * @brief Draw a wall span as a stack of pieces
 *
 * @param x column
 * @param y row
 * @param d direction
 * @param s bottom and top, nothing is drawn when they are the wrong way round
 * @param tile tile number
 * @return none
 */
static void stack(int x, int y, int d, Vector2 s, int tile) {
  for (float h = s.x; h < s.y; h += 1.0f)
    piece(x, y, d, (Vector2){h, fminf(h + 1.0f, s.y)}, tile);
}

/**
 * @brief Wall tile of a cell, from the walls layer
 *
 * @param l level
 * @param x column
 * @param y row
 * @return tile number, 1 outside the map
 */
static int wall_tile(const level_t *l, int x, int y) {
  if (x < 0 || y < 0 || x >= l->map.width || y >= l->map.height)
    return 1;
  return l->map.walls[y * l->map.width + x];
}

/**
 * @brief Part of a span that can be seen from a sector
 *
 * @param s span
 * @param here sector of the viewer's side
 * @return bottom and top, the wrong way round when nothing is visible
 */
static Vector2 clip(span_t s, sector_t here) {
  return (Vector2){fmaxf(s.bottom, here.floor), fminf(s.top, here.ceil)};
}

/**
 * @brief Draw one side of a cell
 *
 * A floor that is higher here than next door belongs to the lower cell, so
 * each step is drawn once, by the cell that sees it.
 *
 * @param l level
 * @param x column
 * @param y row
 * @param d direction
 * @return none
 */
static void side(const level_t *l, int x, int y, int d) {
  sectormap_t v = level_view(l);
  sector_t here = l->live[sector_id(&v, x, y)];
  int dx = DIRS[d][0], dy = DIRS[d][1], tile = wall_tile(l, x + dx, y + dy);
  span_t low = sector_lower(&v, x, y, dx, dy);
  span_t high = sector_upper(&v, x, y, dx, dy);
  stack(x, y, d, clip(low, here), tile), stack(x, y, d, clip(high, here), tile);
}

/**
 * @brief Draw the floor and the ceiling of one open cell
 *
 * @param l level
 * @param i cell index
 * @return none
 */
static void flats(const level_t *l, int i) {
  int x = i % l->map.width, y = i / l->map.width;
  sector_t s = l->live[l->map.cells[i]];
  if (l->map.cells[i] == 0 || s.ceil <= s.floor)
    return;
  flat(x, y, s.floor, l->map.floors[i], true);
  flat(x, y, s.ceil, l->map.ceilings[i], false);
}

/**
 * @brief Draw one cell with its four sides
 *
 * @param l level
 * @param i cell index
 * @return none
 */
static void cell(const level_t *l, int i) {
  if (l->map.cells[i] == 0)
    return;
  flats(l, i);
  for (int d = 0; d < 4; ++d)
    side(l, i % l->map.width, i / l->map.width, d);
}

void world_draw(const level_t *l, Vector3 eye) {
  viewer = eye;
  rlSetTexture(tiles.id), rlBegin(RL_QUADS);
  for (int i = 0; i < l->map.width * l->map.height; ++i)
    cell(l, i);
  rlEnd(), rlSetTexture(0);
}
```

```c
// src/game.c
#include "game.h"
#include "campaign.h"
#include "sim.h"
#include "raymath.h"
#include "ticker.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Level of this lesson, counted from 0.
#define LEVEL 0
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Text at the exit.
#define DONE_TEXT "%s done in %.1f s. R plays it again"

// Level in play.
static sim_t sim;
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
  bool ok = sim_load(&sim, CAMPAIGN[LEVEL].file, 1);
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
 * @brief Run the steps this frame owes, and start again on R
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool update(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  return !IsKeyPressed(KEY_R) || enter_level();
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
 * @brief Draw the result at the exit
 *
 * @param none
 * @return none
 */
static void draw_done(void) {
  float seconds = (float)sim.tick * SIM_DT;
  draw_center(HEIGHT / 2, TextFormat(DONE_TEXT, CAMPAIGN[LEVEL].name, seconds),
              RAYWHITE);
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
  BeginDrawing();
  ClearBackground(BLACK);
  BeginMode3D(c), world_draw(&sim.level, c.position), EndMode3D();
  draw_text();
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
  return world_load() && enter_level();
}

int game_run(void) {
  bool ok = start();
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  world_unload(), CloseWindow();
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

`path`, `rng` and parts of `sim.h` wait for later lessons. `sim.h` is already the final one, so that no other file has to change.

## Build and run

```sh
cd lessons/0xC1-level-one
make run
```

Walk east into the hall, turn north and open the door with `E`. Go up the two steps where the key will lie. On the way back, look at the west wall of the key room and press `E` in the middle of it. Then open the red door in the hall and leave over the metal plate in the gap of the south wall.

## Line by line

### `sim.c`

- `sim_load` clears the state, loads the map and puts the player on the start. The random numbers always start from the same seed.
- `count_secrets` counts the lines with `SP_SECRET`. Here there is one.
- `lend_keys` exists only in this lesson.
- `sim_carry` copies health, weapons and rounds from another player. `0xC7` needs it.
- `mark_bodies` flags the busy sectors, and `tick_world` moves the doors and counts the message time down.
- `sim_tick` is the step. After the exit or a death it does nothing.
- `sim_say` stores a message for 3 seconds. `sim_eye` is 1.5 above the feet. `sim_look` turns yaw and pitch into a direction: yaw 0 gives (0, 0, -1), north on the map.

### `player.c`

- `player_spawn` puts the player into the middle of his cell, so cell (2, 16) becomes (2.5, 16.5), with 100 health and 50 bullets.
- `look` turns him and stops the pitch at 1.2, about 69 degrees.
- `walk` turns the command by the yaw. Forward and right together would be a vector of length 1.41, so it is cut to 1 first. Diagonal walking is not faster.
- `settle` makes him climb or fall. He climbs 6 units per second, so half a unit takes about 0.08 seconds. Falling speeds up by 20 units per second squared. From a height of 1 he lands after 19 steps, 0.32 seconds.
- `player_tick` calls the three, then uses what is in front. `player_hurt` is ready for `0xC4`.

### `mover.c`

- `better`, `beside` and `goal_of` look at all neighbors of a sector. A door wants the highest ceiling, a lift the lowest floor.
- `start_one` starts one sector. A door on its way down turns round. `mover_start` does that for every sector with a tag.
- `approach` moves a height by at most one step and stops exactly on the goal. For a door one step is 3 / 60 = 0.05.
- `rest_of` is the way home, and `travel` moves and changes the state on arrival.
- `hold` counts the 3 seconds. `reopen` is the repair of the story above. `advance` and `mover_tick` run it all for each sector.

### `lines.c`

- `hand` is a point 1.4 units in front of the player. `lines_use` takes the first line between him and that point. From y = 10.5, looking north, the hand is at 9.1 and the line at y = 10 lies between.
- `is_door`, `open_door` and `deny` ask for the key and open the door or explain why not.
- `boss_alive` and `leave` end the level. The boss matters in `0xC6`.
- `act_both` holds what works by using and by walking: lift and exit.
- `lines_walk` finds every line crossed in this step and calls `walk_line`. `secret` counts once per line, and `teleport` waits for `0xC4`.

### `world.c`

- `world_load` and `world_unload` handle the picture with 4 x 4 tiles.
- `world_light` fades with distance: 1 - 10 / 20 = 0.5 at ten units, and never below 0.12.
- `corner` sends one corner to the graphics card. Tile 13, the door, is in column (13 - 1) % 4 = 0 and row (13 - 1) / 4 = 3.
- `flat` draws a floor or ceiling. `piece` draws a wall piece of at most one unit, and `stack` piles them up: 3 units make 3 pieces.
- `wall_tile` finds the picture. `clip` cuts a wall to the part you can see, so a door that is half open shows its upper half.
- `side`, `flats` and `cell` draw one cell, `world_draw` all of them.

### `game.c`

- `enter_level` loads the map and starts the clock.
- `axis` and `collect_input` gather the input of a frame. Turning adds up until the next step, holding `W` does not.
- `step` runs the simulation once. `update` runs as many steps as the frame owes.
- `camera` places the eye between the last two steps, so motion looks smooth on fast screens.
- `draw_center`, `draw_done`, `draw_text` and `draw` paint the frame. `start` and `game_run` open the window and keep the loop going.

## Under the hood

- **`sim_t` is big.** We measured 114,584 bytes. It is a global and never a local variable, so the stack stays small.
- **Sharing one question.** Walking and doors now both ask `corner_id` where a body is. Two answers to one question are a bug waiting to happen.
- **The whole level is drawn every frame.** For 560 cells that is fine. `0xE5` measures it and does better.
- **Reach is a line, not a cone.** You use the first line in front of you, however you got there.

## Testing

`make test` runs `tests/level_one_test.c`:

- the start is right, and the level is empty
- one second of walking is 5 units, also diagonally; looking stops at the limit
- walls stop, steps can be climbed, a fall of one unit takes 19 steps
- a door needs 1 + 3 + 1 seconds, spares a shoulder, and closes when the body is out
- the red door refuses without its key
- the secret counts once
- commands alone walk from the start past the key to the exit
- nothing moves after the exit, and light fades as described

```
start to key room to exit: 11.3 s
level one: all tests passed
```

To be sure that the regression test works, we put the old bug back and checked only the center. The run stops at once:

```
Assertion failed: (ceiling(PLAIN_X, PLAIN_Y) >= PLAYER_HEIGHT), function test_door_spares_shoulder
```

## Common mistakes

- **Testing one point where a body has four corners.** It works in the middle of a room and fails at every edge.
- **Reading keys inside the simulation.** Then no test and no bot can play.
- **Moving by frame time.** A slow computer would then get longer steps and another game.
- **Triggering lines by position.** A fast player could jump over a thin line. Compare the position before and after the step.

## Checkpoint

- You can open both doors, climb to the key place and leave through the exit.
- Stand with one shoulder in the plain door and wait. It stays open.
- `make test` ends with `all tests passed`.

## Exercises

1. How long does a door need to open if `DOOR_SPEED` is 6?
2. The player stands at y = 10.31 in front of the plain door. Is the door busy?
3. Would the first version have trapped a player at y = 10.25?
4. Take `lend_keys` out of `sim_load`. What happens at the red door, and which test fails?

## Answers

1. 3 / 6 = 0.5 seconds.
2. No. The body ends at 10.31 - 0.3 = 10.01, and the door begins at 10. It closes.
3. The shoulder is at 9.95, so he needs 0.05 to be free. One step of 0.083 is enough. He gets out, which is why the bug was so hard to see.
4. The door says `You need the red key`. `test_walk_through` fails: the walker does not get past the red door and runs out of time.

## What you learned

- A level in play is one struct, moved by one function in fixed steps.
- A door is a sector whose ceiling moves.
- Two parts of a program must agree on what "here" means.
- A bug is only finished when a test remembers it.

## Next

[Lesson 0xC2 - Level Two](chapter-0xC2-level-two.md): items to collect, a lift to ride, and the first enemies, who stand still for now.
