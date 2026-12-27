# Lesson 0xC4 - Level Four

> **Before you start:** [Lesson 0xC3 - Level Three](chapter-0xC3-level-three.md)
>
> **Goal:** the enemies wake up. They see you, hear your shots, find their way around shelves and attack with a warning you can react to. You can die now, and you can choose how hard it is. The fourth level, the Archive, hides them between rows of shelves and sends you through a teleporter.
>
> **Files:** [`lessons/0xC4-level-four/`](../lessons/0xC4-level-four/)

Controls: `WASD` walk, mouse or `Left` / `Right` turns, left click or `Left Ctrl` fires, `1` to `4` choose a weapon, `E` uses doors and lifts, `F1` `F2` `F3` start again on easy, normal or hard, `N` changes the map, `R` starts again, `Esc` quits.

By the end you will be able to explain what an enemy does in each step, how it finds you without seeing you, and why a good attack has a warning.

## What you need

- Lesson `0xC3` (level three) finished
- Lesson `0x36` for the search over a grid, `0x8D` for enemy states
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| awake | an enemy that has noticed you; it never forgets |
| line of sight | a straight line with nothing solid on it |
| walking field | for every cell, the number of steps to the player |
| warning | the time between the start of an attack and its effect |
| telegraph | to show an attack before it lands |
| difficulty | numbers that make the same level easier or harder |
| teleporter | a line that puts you into another room |
| one-way | you can go there, but not back |

## The Archive, room by room

```
########################################
#....n.#.s.................n##.+......r#
#.P....#....................##......L..#
#......#...#..#..#..#..#....##.........#
#......D...#..#g.#..#..#....##...t.....#
#..S.s.#...#..#..#..#..#....##.........#
#......#...#..#..#..#..#....##.........#
####Z###...#..#..#..#..#.w..##.........#
####?###...#i.#..#i.#..#....##.......w.#
##....+#...#..#..#..#..#....##.........#
##.....#...#..#..#..#..#....######D#####
##.a...#...#..#..#..#..#....##+........#
##...r.#...#..#..#..#g.#....##.........#
########.h..................##.........#
########s..................+##.........#
#################..###########.......w.#
#################..###########.........#
#################..###########.........#
#s.......#................####...b.....#
#........#.+..............####.R.......#
#........#.............G..####........s#
#........#................########1#####
#........2................####.........#
#........#..............U.####.........#
#...b....#.......i........####.......w.#
#........#..w.............###X.........#
#........#.............G..####.........#
#.......+#...............n####..G......#
####T#########################........n#
########################################
```

40 x 30 cells, 774 open, 16 enemies and 22 items. The level teaches you to look around corners:

- **Start room** (6 x 6) with a shotgun. The door keeps you safe until you open it.
- **Library** (20 x 14) with five shelves, each ten cells long. The aisles between them are two cells wide. An enemy can stand two units away behind a shelf, and you do not see it. It does not see you either. Shotgun country.
- **Reading hall** (16 x 10). The opposite: wide and empty. Two gunners, an imp and a warlock shoot from far away, and the blue key lies at the other end.
- **Blue vault** (8 x 10) with a brute and the teleporter in the south wall.
- **Arrival room** (9 x 9). You appear in the west of it, and the launcher lies in plain sight. After the teleporter you need a present.
- **Red key room** (9 x 10) and **last room** (9 x 7) follow like beads on a string, down to the exit with its metal plate.
- **Secret room** (5 x 4) right below the start. Rockets wait there for the launcher you do not have yet.

From the start to the blue key are 43 cells, through the teleporter to the red key 47, and to the exit 14: 104 cells, 20.8 seconds. The teleporter is one-way. What you leave in the western half stays there.

## What an enemy does

An enemy is asleep or awake. Asleep, it looks for you in every step. It wakes up when you are within 18 units and nothing is in between, when it is hit, or when it hears a shot.

Awake, it repeats this:

1. Do I see the player, is he in range, and is my cooldown over? Then start an attack.
2. If not, walk toward him.

An attack is not a hit. It begins with a **warning** of 0.35 seconds, 21 steps. In that time the enemy stands still and shows picture 4. Then the attack lands: a bite, a bullet or a fireball. This short time makes the game fair. Whoever sees the arm go up can step behind a shelf.

| Enemy | Health | Speed | Range | Damage | Cooldown | Attack |
| --- | --- | --- | --- | --- | --- | --- |
| grunt | 30 | 1.8 | 9 | 6 | 1.6 s | bullet |
| hound | 40 | 3.6 | 1.1 | 9 | 0.9 s | bite |
| imp | 55 | 2.0 | 12 | 10 | 1.8 s | fireball, 7 units/s |
| gunner | 70 | 1.8 | 11 | 5 | 0.6 s | bullet |
| brute | 160 | 2.4 | 1.3 | 22 | 1.2 s | blow |
| warlock | 110 | 2.2 | 14 | 14 | 1.3 s | fireball, 10 units/s |

You walk 5 units per second. Every enemy is slower, so you can always leave.

Bullets do not always hit. The chance is 1 - distance / 18. At 9 units that is a half, at 3 units 1 - 3 / 18 = 0.83. A fireball has no dice: it flies to the place where you were. From 8 units an imp's fireball needs 8 / 7 = 1.1 seconds, and a step to the side is enough.

## Finding the way without seeing

When an enemy sees you, it walks straight. When it does not, it uses the walking field. Four times a second, `enemy_navigate` runs the search of `0x36` once, starting at the player. The result is a number for every cell: the steps to the player. All enemies share it. Each one looks at its four neighbors and goes to the smallest number, like water that runs downhill.

A closed door is a wall in this field. Behind it the steps are -1, "no way".

The same field carries sound. A shot is heard up to 14 steps away. That is much better than a circle: noise goes through open doors and around corners, and a wall between two rooms really keeps it out. In the library a grunt 14 steps away wakes up, one at 15 sleeps on.

In the test a hound stands behind two shelves, 6 cells away in a straight line and 16 steps on foot. It reaches the player in 4.2 seconds.

## Three difficulties, two numbers

| | easy | normal | hard |
| --- | --- | --- | --- |
| damage to you | x 0.5 | x 1 | x 1.5 |
| cooldown of enemies | x 1.4 | x 1 | x 0.75 |

An imp hits for 5, 10 or 15 and waits 2.52, 1.8 or 1.35 seconds. The enemies do not get more health, and there are not more of them. The level stays the same level, only your mistakes cost more.

## The code

```c
// src/enemy.h
#ifndef ENEMY_H
#define ENEMY_H

#include "sim.h"

/**
 * @brief Refresh the steps from every cell to the player
 *
 * @param s simulation
 * @return none
 */
void enemy_navigate(sim_t *s);

/**
 * @brief Walking steps from a point to the player
 *
 * @param s simulation
 * @param p point on the map
 * @return steps, -1 when there is no way
 */
int enemy_steps(const sim_t *s, Vector2 p);

/**
 * @brief Let every enemy think for one step
 *
 * @param s simulation
 * @return none
 */
void enemy_tick(sim_t *s);

#endif // ENEMY_H
```

```c
// src/enemy.c
#include "enemy.h"
#include "player.h"
#include "raymath.h"
#include "shot.h"
#include <math.h>

// Steps between two updates of the walking field.
#define NAV_TICKS 15
// Longest side of a map.
#define SIDE_MAX 64
// Farthest an enemy can see.
#define SIGHT 18.0f
// Warning time before an attack lands.
#define WIND_TIME 0.35f
// Walking steps a shot can be heard.
#define NOISE_STEPS 14
// Distance at which an instant attack always misses.
#define MISS_RANGE 18.0f
// Angle between the three fireballs of an angry boss.
#define FAN_ANGLE 0.25f
// Closer than this an enemy stops walking.
#define NEAR 0.9f
// Half width used for walking, the same for every enemy.
#define BODY 0.3f

// Cooldown factor for easy, normal and hard.
static const float SKILL_WAIT[3] = {1.4f, 1.0f, 0.75f};
// Neighbor steps.
static const Vector2 DIRS[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Letters of the walking grid and a pointer to each row.
static char text[SIDE_MAX][SIDE_MAX + 1];
static const char *rows[SIDE_MAX];

/**
 * @brief Letter for a cell on the walking grid
 *
 * @param s simulation
 * @param i cell index
 * @return '#' when an enemy cannot stand there, '.' otherwise
 */
static char nav_cell(const sim_t *s, int i) {
  sector_t c = s->level.live[s->level.map.cells[i]];
  bool open = s->level.map.cells[i] != 0 && c.ceil - c.floor >= 1.0f;
  return open ? '.' : '#';
}

/**
 * @brief Build the walking grid from the current heights
 *
 * A map with a side above SIDE_MAX gives an empty grid.
 *
 * @param s simulation
 * @return grid, valid until the next call
 */
static grid_t nav_grid(const sim_t *s) {
  int w = s->level.map.width, h = s->level.map.height;
  if (w > SIDE_MAX || h > SIDE_MAX)
    return (grid_t){0, 0, rows};
  for (int i = 0; i < w * h; ++i)
    text[i / w][i % w] = nav_cell(s, i), rows[i / w] = text[i / w];
  return (grid_t){w, h, rows};
}

void enemy_navigate(sim_t *s) {
  grid_t g = nav_grid(s);
  cell_t at = {(int)s->player.pos.x, (int)s->player.pos.y};
  path_field(&s->nav, &g, at);
}

int enemy_steps(const sim_t *s, Vector2 p) {
  int x = (int)p.x, y = (int)p.y;
  if (x < 0 || y < 0 || x >= s->nav.width || y >= s->nav.height)
    return -1;
  return s->nav.dist[y * s->nav.width + x];
}

/**
 * @brief Point an enemy aims at and is seen from
 *
 * @param e enemy
 * @return point at three quarters of its height
 */
static Vector3 head(const ent_t *e) {
  return (Vector3){e->pos.x, e->z + KINDS[e->kind].height * 0.75f, e->pos.y};
}

/**
 * @brief Whether an enemy has a free view of the player
 *
 * @param s simulation
 * @param e enemy
 * @return true when nothing is in between
 */
static bool sees(const sim_t *s, const ent_t *e) {
  if (Vector2Distance(e->pos, s->player.pos) > SIGHT)
    return false;
  return level_sees(&s->level, head(e), sim_eye(s));
}

/**
 * @brief Whether one point has fewer steps to the player than another
 *
 * @param s simulation
 * @param a first point
 * @param b second point
 * @return true when a leads to the player and b is farther or cut off
 */
static bool nearer(const sim_t *s, Vector2 a, Vector2 b) {
  int m = enemy_steps(s, a), n = enemy_steps(s, b);
  return m >= 0 && (n < 0 || m < n);
}

/**
 * @brief Center of the neighbor cell that is closest to the player
 *
 * @param s simulation
 * @param p enemy position
 * @return point to walk to, the enemy's own cell when there is none
 */
static Vector2 next_cell(const sim_t *s, Vector2 p) {
  Vector2 c = {floorf(p.x) + 0.5f, floorf(p.y) + 0.5f}, best = c;
  for (int d = 0; d < 4; ++d)
    if (nearer(s, Vector2Add(c, DIRS[d]), best))
      best = Vector2Add(c, DIRS[d]);
  return best;
}

/**
 * @brief Whether a step brings an enemy too close to one other
 *
 * Moving apart is always allowed, so two enemies never lock each other.
 *
 * @param e enemy
 * @param o other thing
 * @param to new position of e
 * @return true when o is a living enemy and the step ends in it
 */
static bool bumps(const ent_t *e, const ent_t *o, Vector2 to) {
  float d = Vector2Distance(to, o->pos);
  return kind_is_enemy(o->kind) && !o->dead &&
         d < KINDS[e->kind].radius + KINDS[o->kind].radius &&
         d < Vector2Distance(e->pos, o->pos);
}

/**
 * @brief Whether a step would push an enemy into another one
 *
 * @param s simulation
 * @param e enemy
 * @param to new position
 * @return true when another living enemy is in the way
 */
static bool crowded(const sim_t *s, const ent_t *e, Vector2 to) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (&s->ents[i] != e && bumps(e, &s->ents[i], to))
      return true;
  return false;
}

/**
 * @brief Walk toward the player
 *
 * @param s simulation
 * @param e enemy
 * @param seen true walks straight, false follows the walking field
 * @return none
 */
static void chase(sim_t *s, ent_t *e, bool seen) {
  float step = KINDS[e->kind].speed * SIM_DT;
  Vector2 goal = seen ? s->player.pos : next_cell(s, e->pos);
  Vector2 to = Vector2MoveTowards(e->pos, goal, step);
  to = crowded(s, e, to) ? e->pos : to, to = Vector2Subtract(to, e->pos);
  e->pos = level_slide(&s->level, e->pos, to, e->z, BODY, 1.0f);
  e->z = level_floor(&s->level, e->pos, BODY);
}

/**
 * @brief Throw one fireball toward the player
 *
 * @param s simulation
 * @param e enemy
 * @param angle sideways angle in radians
 * @return none
 */
static void throw_one(sim_t *s, const ent_t *e, float angle) {
  Vector3 from = head(e), to = sim_eye(s);
  to.y -= 0.4f;
  Vector3 d = Vector3Normalize(Vector3Subtract(to, from));
  d = Vector3RotateByAxisAngle(d, (Vector3){0, 1, 0}, angle);
  shot_launch(s, K_FIREBALL, from, Vector3Scale(d, KINDS[e->kind].shot),
              KINDS[e->kind].damage);
}

/**
 * @brief Throw one fireball, or three when a boss is badly hurt
 *
 * @param s simulation
 * @param e enemy
 * @return none
 */
static void throw_shots(sim_t *s, const ent_t *e) {
  throw_one(s, e, 0.0f);
  if (e->kind != K_BOSS || e->hp > KINDS[K_BOSS].hp / 2.0f)
    return;
  throw_one(s, e, FAN_ANGLE), throw_one(s, e, -FAN_ANGLE);
}

/**
 * @brief Whether an instant attack hits, less likely from far away
 *
 * @param s simulation
 * @param e enemy
 * @return true on a hit
 */
static bool reaches(sim_t *s, const ent_t *e) {
  float d = Vector2Distance(e->pos, s->player.pos);
  return d <= KINDS[e->kind].range + 0.4f && sees(s, e) &&
         rng_float(&s->rng) > d / MISS_RANGE;
}

/**
 * @brief Let a prepared attack land
 *
 * @param s simulation
 * @param e enemy
 * @return none
 */
static void strike(sim_t *s, ent_t *e) {
  if (KINDS[e->kind].shot > 0.0f)
    throw_shots(s, e);
  else if (reaches(s, e))
    player_hurt(s, KINDS[e->kind].damage);
}

/**
 * @brief Start the warning before an attack
 *
 * @param s simulation
 * @param e enemy
 * @return none
 */
static void prepare(const sim_t *s, ent_t *e) {
  e->wind = WIND_TIME;
  e->timer = KINDS[e->kind].cooldown * SKILL_WAIT[s->skill];
}

/**
 * @brief Prepare an attack, or walk when it is not possible
 *
 * @param s simulation
 * @param e enemy
 * @return none
 */
static void decide(sim_t *s, ent_t *e) {
  bool seen = sees(s, e);
  float d = Vector2Distance(e->pos, s->player.pos);
  if (seen && d <= KINDS[e->kind].range && e->timer <= 0.0f)
    prepare(s, e);
  else if (d > NEAR)
    chase(s, e, seen);
}

/**
 * @brief One step of an enemy that has noticed the player
 *
 * @param s simulation
 * @param e enemy
 * @return none
 */
static void hunt(sim_t *s, ent_t *e) {
  bool ready = e->wind <= 0.0f;
  e->timer = fmaxf(0.0f, e->timer - SIM_DT), e->wind -= SIM_DT;
  if (ready)
    decide(s, e);
  else if (e->wind <= 0.0f)
    strike(s, e);
}

/**
 * @brief One step of one enemy
 *
 * @param s simulation
 * @param e enemy
 * @return none
 */
static void think(sim_t *s, ent_t *e) {
  e->hurt = fmaxf(0.0f, e->hurt - SIM_DT);
  if (!e->awake)
    e->awake = sees(s, e);
  else
    hunt(s, e);
}

/**
 * @brief Wake the enemies who hear a shot
 *
 * Noise walks through open doors and around corners, like a person would.
 *
 * @param s simulation
 * @return none
 */
static void hear(sim_t *s) {
  for (int i = 0; i < ENT_MAX; ++i) {
    int steps = enemy_steps(s, s->ents[i].pos);
    if (kind_is_enemy(s->ents[i].kind) && steps >= 0 && steps <= NOISE_STEPS)
      s->ents[i].awake = true;
  }
}

void enemy_tick(sim_t *s) {
  s->events &EV_SHOT ? hear(s) : (void)0;
  s->tick % NAV_TICKS == 0 ? enemy_navigate(s) : (void)0;
  for (int i = 0; i < ENT_MAX; ++i)
    if (kind_is_enemy(s->ents[i].kind) && !s->ents[i].dead)
      think(s, &s->ents[i]);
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
#include "shot.h"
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

void sim_tick(sim_t *s, const cmd_t *c) {
  s->events = 0;
  if (s->status != SIM_PLAYING)
    return;
  Vector2 before = s->player.pos;
  tick_world(s), player_tick(s, c), lines_walk(s, before);
  item_tick(s), arms_tick(s, c), enemy_tick(s), shot_tick(s);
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
#include "hud.h"
#include "sim.h"
#include "raymath.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Levels so far. The game starts with the last one.
#define LEVELS 4
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Texts at the end of a level.
#define COUNTS "kills %d of %d   items %d of %d   secrets %d of %d"
#define KEYS "R: again   N: next map   F1 F2 F3: difficulty"

// Level in play.
static sim_t sim;
// Its place in the campaign, from 0.
static int level = LEVELS - 1;
// 0 easy, 1 normal, 2 hard.
static int skill = 1;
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
  bool ok = sim_load(&sim, CAMPAIGN[level].file, skill);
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
 * @brief Weapon asked for with the keys 1 to 4
 *
 * @param none
 * @return weapon number from 1, 0 for none
 */
static int read_weapon(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      return i + 1;
  return 0;
}

/**
 * @brief Read the trigger, the weapon keys and the use key
 *
 * @param none
 * @return none
 */
static void collect_hands(void) {
  int weapon = read_weapon();
  pending.fire = IsKeyDown(KEY_LEFT_CONTROL) || IsMouseButtonDown(0);
  pending.use = pending.use || IsKeyPressed(KEY_E);
  pending.weapon = weapon != 0 ? weapon : pending.weapon;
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
  collect_hands();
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
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Choose the difficulty with F1, F2 and F3
 *
 * @param none
 * @return true when one of the keys went down
 */
static bool read_skill(void) {
  for (int i = 0; i < 3; ++i)
    if (IsKeyPressed(KEY_F1 + i))
      return skill = i, true;
  return false;
}

/**
 * @brief Start again on R or with a new difficulty, next map on N
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool read_keys(void) {
  bool next = IsKeyPressed(KEY_N), again = IsKeyPressed(KEY_R);
  if (next)
    level = (level + 1) % LEVELS;
  return !(read_skill() || next || again) || enter_level();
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
 * @brief Draw the counters, and the keys that go on
 *
 * @param t counters
 * @return none
 */
static void draw_counts(const tally_t *t) {
  const char *text = TextFormat(COUNTS, t->kills, t->enemies, t->items,
                                t->item_total, t->secrets, t->secret_total);
  draw_center(HEIGHT / 2 - 20, text, RAYWHITE);
  draw_center(HEIGHT / 2 + 20, KEYS, RAYWHITE);
}

/**
 * @brief Draw how the level ended and after what time
 *
 * @param end words before the name of the level
 * @return none
 */
static void draw_head(const char *end) {
  float seconds = (float)sim.tick * SIM_DT;
  const char *name = CAMPAIGN[level].name;
  draw_center(HEIGHT / 2 - 60, TextFormat("%s %s: %.1f s", end, name, seconds),
              GOLD);
}

/**
 * @brief Draw the result at the exit, or after a death
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  if (sim.status == SIM_PLAYING)
    return;
  draw_head(sim.status == SIM_DEAD ? "You died in" : "Finished");
  draw_counts(&sim.tally);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  float alpha = ticker_alpha(&ticker);
  BeginDrawing();
  ClearBackground(BLACK);
  view_draw(&sim, view_camera(&sim, last_eye, alpha, VIEW_ANGLE));
  draw_result();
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
  return world_load() && sprites_load() && hud_load() && enter_level();
}

int game_run(void) {
  bool ok = start();
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  hud_unload(), sprites_unload(), world_unload(), CloseWindow();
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
| `src/item.c`, `src/item.h` | items and what they give | `0xC2` |
| `src/sprites.c`, `src/sprites.h` | enemies and items as pictures | `0xC2` |
| `src/arms.c`, `src/arms.h` | switching weapons and the trigger | `0xC3` |
| `src/shot.c`, `src/shot.h` | bullets, rockets and explosions | `0xC3` |
| `src/hud.c`, `src/hud.h` | weapon in hand and status bar | `0xC3` |
| `src/view.c`, `src/view.h` | camera, level, things and HUD in one call | `0xC3` |

## Build and run

```sh
cd lessons/0xC4-level-four
make run
```

Open the door and listen with your eyes: the first shot wakes the near half of the library. Fight with a shelf at your side. The way to the exit leads through the blue door and the bright line in the vault.

## Line by line

### `enemy.c`: the way

- `nav_cell` writes `#` for rock and for sectors lower than 1 unit, such as closed doors. `nav_grid` does it for the whole map.
- `enemy_navigate` fills the walking field. `enemy_steps` reads one number from it.
- `nearer` compares two cells, and `next_cell` picks the best neighbor.
- `bumps` and `crowded` keep enemies apart. A step that brings two of them closer than their radii is refused. A step that moves them apart is always allowed, or a pair could lock up for good.
- `chase` walks. A hound moves 3.6 / 60 = 0.06 units per step.

### `enemy.c`: the attack

- `head` is at three quarters of the height, 1.275 for a grunt. `sees` traces from there to your eyes.
- `prepare` starts the warning and the cooldown. `strike` lets the attack land.
- `reaches` rolls the dice for bullets and bites. It asks for sight again, so a shelf saves you during the warning.
- `throw_one` starts a fireball 0.4 below your eyes. `throw_shots` throws one, or three for an angry boss, see `0xC6`.

### `enemy.c`: the mind

- `decide` chooses between attack and walk. Closer than 0.9 an enemy stands still.
- `hunt` counts the clocks and calls `decide` or `strike`.
- `think` is one step of one enemy: asleep it only looks. It also counts the pain flash down.
- `hear` wakes everybody within 14 steps. `enemy_tick` calls it after a shot, renews the field every 15 steps and lets all living enemies think.

### `sim.c`

This is the final version of the file. No later lesson changes it.

- `sim_load` ends with the first walking field.
- `sim_tick` has its full order: doors, player, lines, items, weapons, enemies, projectiles. `fade_pain` is gone.
- `count_thing`, `place`, `count_secrets`, `populate`, `sim_carry`, `mark_bodies`, `turn_lifts`, `pinched`, `tick_world`, `sim_say`, `sim_eye` and `sim_look` are unchanged.

### `game.c`

- `read_skill` starts the level again with another difficulty, and `read_keys` calls it.
- `draw_head` says whether you finished or died. `draw_counts` and `draw_result` show the tally in both cases.
- `enter_level` passes the difficulty on.
- `axis`, `read_weapon`, `collect_hands`, `collect_input`, `step`, `update`, `draw_center`, `draw`, `start` and `game_run` are those of `0xC3`.

## Under the hood

- **One search for all.** Sixteen enemies would need sixteen searches if each looked for you. Turned around, one search from you serves them all.
- **Old information is fine.** The field is up to a quarter of a second old. Nobody notices, and it saves 14 of 15 searches.
- **Sight is the expensive part.** Each check walks a ray in steps of 0.05. The distance test comes first because it is cheap.
- **One half width for walking.** Every enemy uses 0.3 to walk, so a brute fits through every door you fit through.

## Testing

`make test` runs `tests/level_four_test.c`:

- behind the closed door everybody sleeps
- a free view wakes an enemy, a wall hides you
- a shot is heard at 14 steps, not at 15, and not through a door
- an attack lands 0.35 seconds after its warning
- a fireball takes 10 health, and a step aside avoids it
- the difficulty changes damage and cooldown as in the table
- a hound finds the way around the shelves, and two hounds never overlap
- armor takes half, death stops the level, the teleporter leads to the arrival room

```
hound: 16 cells in 4.2 s
level four: all tests passed
```

We tried two broken versions. With a warning of 0.05 seconds, `test_warning` fails. With noise of 15 steps, `test_noise` fails.

## Common mistakes

- **No warning.** The player loses health and does not know why.
- **Enemies that forget at once.** They turn away as soon as you step behind a shelf, and look foolish.
- **Sound as a circle.** Enemies in closed rooms wake up and stand behind their doors.
- **A teleporter that returns you.** If the arrival cell had the same line, you would jump back and forth.

## Checkpoint

- Enemies come around the shelves, not through them.
- You can dodge a fireball from the far end of the reading hall.
- With `F3` the same hit costs three times as much as with `F1`.
- `make test` ends with `all tests passed`.

## Exercises

1. What is the chance that a gunner hits you from 6 units?
2. How much health does a brute's blow cost on hard, without armor?
3. How far can you walk to the side while a warlock's fireball flies 10 units?
4. Set `NAV_TICKS` to 240. What will you see?

## Answers

1. 1 - 6 / 18 = 0.67.
2. 22 * 1.5 = 33.
3. The flight takes 10 / 10 = 1 second, so 5 units.
4. The field is up to four seconds old. Enemies who do not see you walk to where you were and stop there for a while.

## What you learned

- An enemy needs few rules: notice, warn, strike, walk.
- One search from the player gives the way for all enemies, and the range of sound too.
- A warning turns damage into a mistake you can avoid.
- Difficulty can be two factors.

## Next

[Lesson 0xC5 - Level Five](chapter-0xC5-level-five.md): sounds, and a bot that proves that five levels can be won.
