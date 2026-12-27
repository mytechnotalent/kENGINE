# Lesson 0xC3 - Level Three

> **Before you start:** [Lesson 0xC2 - Level Two](chapter-0xC2-level-two.md)
>
> **Goal:** give the player four weapons. Bullets hit at once, pellets spread, rockets fly and explode. A status bar shows health, armor, rounds and keys. The third level, the Foundry, has two keys and enemies on several sides. They still stand still, so you can practice.
>
> **Files:** [`lessons/0xC3-level-three/`](../lessons/0xC3-level-three/)

Controls: `WASD` walk, mouse or `Left` / `Right` turns, left click or `Left Ctrl` fires, `1` to `4` choose a weapon, `E` uses doors and lifts, `N` changes the map, `R` starts again, `Esc` quits.

By the end you will be able to explain how a shot finds its target, why a shotgun is weak from far away, and how an explosion hurts less with distance.

## What you need

- Lesson `0xC2` (level two) finished
- Lesson `0x88` for hitscan shots and `0x89` for projectiles
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| hitscan | a shot that arrives in the same step it is fired |
| pellet | one of the small balls of a shotgun shell |
| spread | the largest angle a shot may miss the crosshair by |
| cooldown | the time until the weapon can fire again |
| projectile | a shot that flies and needs time |
| blast radius | how far an explosion reaches |
| falloff | less damage with more distance |
| crossfire | shots from more than one side |
| HUD | head-up display, the numbers drawn over the picture |

## The Foundry, room by room

```
####################################
############.............###########
############..G.......G..##;;;;;;;a#
###########X........b....##;;i;;;Y;#
############.............##;;;;;;;;#
############....i........##;;;;;;;;#
############n...........+##;;;;;;;s#
##################3###########=#####
#.....n###................#........#
#.R....###..G.....i....G..#.....G..#
#....h.###....,,,,,,,,....#..i.....#
#......###....,,::::,,....#........#
#..g..........,,:C::,,....1........#
#......###....,,::::,,....#........#
#......###....,,::::,,....#........#
#.h....###....,,,,,,,,....#......i.#
#....+.###.g............g.#.s......#
#......###...............+#.......+#
####Z############.##################
####?############.##################
##....+##########.##################
##.....##########D##################
##r.a..########......###############
###############.S..s.###############
###############......###############
###############..P...###############
###############n.....###############
####################################
```

36 x 28 cells, 476 open, 16 enemies with 955 health together, 18 items. The start is at the bottom, and the level is a loop that comes back to the middle:

- **Start room** (6 x 5) with a shotgun, shells and bullets. You need them behind the first door.
- **Furnace hall** (16 x 10). The center, with a stage of two steps. The chaingun lies on top, in plain sight. To get it you stand on the highest point of the room, with gunners in both far corners and grunts on two sides. That is crossfire, and the choice is yours.
- **Red key room** (6 x 10) in the west. You can go there at once. Hounds and a grunt guard the key.
- **Secret room** (5 x 3) south of it, with rockets. The launcher comes only in level four, so the secret pays later.
- **East hall** (8 x 10) behind the red door, with a lift.
- **Ledge** (8 x 5) at the top of the lift. The yellow key lies at its far end.
- **Last room** (13 x 6). Its yellow door is in the wall of the furnace hall. You have seen it from the first minute. Two gunners, an imp and a brute wait inside, and the exit is in the west wall, behind a metal plate on the floor.

The walk is 31 cells to the red key, 43 to the yellow key and 40 to the exit. That makes 114 cells or 22.8 seconds. You cross the furnace hall three times, so the big fight there is worth winning early.

## Four weapons, one table

| Weapon | Pellets | Damage | Spread | Cooldown | Speed |
| --- | --- | --- | --- | --- | --- |
| pistol | 1 | 12 | 0.01 | 0.35 s | at once |
| shotgun | 7 | 9 | 0.09 | 0.90 s | at once |
| chaingun | 1 | 11 | 0.04 | 0.10 s | at once |
| launcher | 1 | 90 | 0 | 0.80 s | 14 units/s |

No weapon has code of its own. `arms.c` and `shot.c` read this table. All seven pellets of the shotgun together do 63 damage, enough for an imp with 55 health.

Far away it is another story. The spread is 0.09 radians, a little more than 5 degrees. At 10 units a pellet can be 10 * 0.09 = 0.9 units off. A grunt is only 0.35 units to each side of its middle, so many pellets pass. At 3 units the largest miss is 0.27, and all of them hit.

## How a shot finds its target

A hitscan shot is a ray from the eye along the view:

1. Turn the ray by a random angle inside the spread.
2. Ask `level_trace` how far it is to the wall.
3. For every living enemy, compute the distance at which the ray passes it.
4. The nearest enemy in front of the wall is hit. If there is none, the wall takes the shot.

An enemy is an upright cylinder. Say you stand at (0, 0) and look along x, and an imp stands at (5, 0.2). The nearest point of the ray is at distance 5. There it passes the middle of the imp by 0.2. The radius is 0.35, so that is a hit. At (5, 0.5) it would be a miss. The ray must also pass between feet and head.

## Rockets and falloff

A rocket is an entity like an enemy. Each step it moves 14 / 60 = 0.23 units. When it touches a wall or an enemy it explodes, and everybody within 2.5 units is hurt. In the center the damage is 90, at the edge it is 0, and in between it falls in a straight line:

```
damage = 90 * (1 - distance / 2.5)
```

At 1.25 units that is 90 * (1 - 0.5) = 45. One rocket into a group can do more than one into a single brute.

In this game a rocket never hurts the player who fired it. That is a choice, and it makes narrow rooms less frightening.

## The code

```c
// src/arms.h
#ifndef ARMS_H
#define ARMS_H

#include "sim.h"

/**
 * @brief Switch weapons and fire when the trigger is held
 *
 * @param s simulation
 * @param c intent
 * @return none
 */
void arms_tick(sim_t *s, const cmd_t *c);

#endif // ARMS_H
```

```c
// src/arms.c
#include "arms.h"
#include "shot.h"
#include <math.h>

/**
 * @brief Take another weapon in hand
 *
 * @param p player
 * @param c intent
 * @return none
 */
static void switch_weapon(player_t *p, const cmd_t *c) {
  int w = c->weapon - 1;
  if (w >= 0 && w < WEAPON_COUNT && p->owned[w])
    p->weapon = w;
}

/**
 * @brief Fire one shot, or click when there is no ammunition
 *
 * @param s simulation
 * @param w weapon in hand
 * @return none
 */
static void fire(sim_t *s, const weapon_def_t *w) {
  int *rounds = &s->player.ammo[w->ammo];
  s->player.cooldown = w->cooldown;
  s->events |= *rounds > 0 ? EV_SHOT : EV_EMPTY;
  if (*rounds > 0)
    --*rounds, shot_player(s, w);
}

/**
 * @brief Fire when the trigger is held and the weapon is ready
 *
 * @param s simulation
 * @param c intent
 * @return none
 */
static void trigger(sim_t *s, const cmd_t *c) {
  player_t *p = &s->player;
  p->cooldown = fmaxf(0.0f, p->cooldown - SIM_DT);
  if (c->fire && p->cooldown <= 0.0f)
    fire(s, &WEAPONS[p->weapon]);
}

void arms_tick(sim_t *s, const cmd_t *c) {
  switch_weapon(&s->player, c);
  trigger(s, c);
}
```

```c
// src/shot.h
#ifndef SHOT_H
#define SHOT_H

#include "sim.h"

/**
 * @brief Fire one shot of a weapon from the player's eyes
 *
 * @param s simulation
 * @param w weapon
 * @return none
 */
void shot_player(sim_t *s, const weapon_def_t *w);

/**
 * @brief Launch a projectile
 *
 * @param s simulation
 * @param kind K_FIREBALL or K_ROCKET
 * @param from start, y is height
 * @param vel velocity in units per second
 * @param damage damage on a direct hit
 * @return none
 */
void shot_launch(sim_t *s, kind_t kind, Vector3 from, Vector3 vel,
                 float damage);

/**
 * @brief Move every projectile and resolve its hits
 *
 * @param s simulation
 * @return none
 */
void shot_tick(sim_t *s);

/**
 * @brief Hurt one enemy, wake it, and lay it down at zero health
 *
 * @param s simulation
 * @param i entity index
 * @param damage damage
 * @return none
 */
void shot_hurt(sim_t *s, int i, float damage);

#endif // SHOT_H
```

```c
// src/shot.c
#include "shot.h"
#include "player.h"
#include "raymath.h"
#include <math.h>

// Longest reach of an instant shot.
#define SHOT_RANGE 40.0f
// Radius of a rocket explosion.
#define BLAST_RADIUS 2.5f
// Seconds of the pain flash.
#define HURT_TIME 0.15f
// Height of the muzzle below the eyes.
#define MUZZLE_DROP 0.2f
// Keeps a division safe when a ray points straight up.
#define TINY 0.000001f

/**
 * @brief Whether a thing is an enemy that still stands
 *
 * @param e thing
 * @return true for a living enemy
 */
static bool living(const ent_t *e) {
  return kind_is_enemy(e->kind) && !e->dead;
}

/**
 * @brief Distance along a ray to an enemy
 *
 * The enemy is an upright cylinder. The ray hits when it passes closer than
 * the radius on the map and between feet and head at that point.
 *
 * @param e enemy
 * @param o origin, y is height
 * @param d unit direction
 * @return distance, or -1 for a miss
 */
static float ray_ent(const ent_t *e, Vector3 o, Vector3 d) {
  Vector2 flat = {d.x, d.z}, to = {e->pos.x - o.x, e->pos.y - o.z};
  float t = Vector2DotProduct(to, flat) / fmaxf(Vector2LengthSqr(flat), TINY);
  float y = o.y + d.y * t - e->z;
  bool tall = y >= 0.0f && y <= KINDS[e->kind].height;
  float miss = Vector2Distance(to, Vector2Scale(flat, t));
  return tall && miss <= KINDS[e->kind].radius ? t : -1.0f;
}

/**
 * @brief Nearest living enemy on a ray
 *
 * @param s simulation
 * @param o origin
 * @param d unit direction
 * @param max longest distance
 * @return entity index, or -1
 */
static int ray_nearest(const sim_t *s, Vector3 o, Vector3 d, float max) {
  int best = -1;
  for (int i = 0; i < ENT_MAX; ++i)
    if (living(&s->ents[i]) && ray_ent(&s->ents[i], o, d) > 0.0f &&
        ray_ent(&s->ents[i], o, d) < max)
      best = i, max = ray_ent(&s->ents[i], o, d);
  return best;
}

/**
 * @brief Turn a direction sideways by a random angle
 *
 * @param s simulation
 * @param d direction
 * @param spread largest angle in radians
 * @return new direction
 */
static Vector3 scatter(sim_t *s, Vector3 d, float spread) {
  float a = (rng_float(&s->rng) * 2.0f - 1.0f) * spread;
  return Vector3RotateByAxisAngle(d, (Vector3){0, 1, 0}, a);
}

/**
 * @brief Lay an enemy down and count the kill
 *
 * @param s simulation
 * @param e enemy
 * @return none
 */
static void die(sim_t *s, ent_t *e) {
  e->dead = true, ++s->tally.kills, s->events |= EV_KILL;
  s->tally.score += KINDS[e->kind].amount;
}

void shot_hurt(sim_t *s, int i, float damage) {
  ent_t *e = &s->ents[i];
  if (e->dead)
    return;
  e->hp -= damage, e->awake = true, e->hurt = HURT_TIME, s->events |= EV_HIT;
  if (e->hp <= 0.0f)
    die(s, e);
}

/**
 * @brief Resolve one instant pellet
 *
 * @param s simulation
 * @param w weapon
 * @return none
 */
static void pellet(sim_t *s, const weapon_def_t *w) {
  Vector3 o = sim_eye(s), d = scatter(s, sim_look(s), w->spread);
  float wall = level_trace(&s->level, o, d, SHOT_RANGE);
  int i = ray_nearest(s, o, d, wall);
  if (i >= 0)
    shot_hurt(s, i, w->damage);
}

/**
 * @brief Launch one projectile of a weapon
 *
 * @param s simulation
 * @param w weapon
 * @return none
 */
static void launch(sim_t *s, const weapon_def_t *w) {
  Vector3 from = sim_eye(s);
  from.y -= MUZZLE_DROP;
  shot_launch(s, K_ROCKET, from, Vector3Scale(sim_look(s), w->speed),
              w->damage);
}

void shot_player(sim_t *s, const weapon_def_t *w) {
  for (int i = 0; i < w->pellets; ++i)
    (w->speed > 0.0f ? launch : pellet)(s, w);
}

/**
 * @brief Find a free entity slot
 *
 * @param s simulation
 * @return index, or -1 when all are used
 */
static int free_slot(const sim_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (s->ents[i].kind == K_NONE)
      return i;
  return -1;
}

void shot_launch(sim_t *s, kind_t kind, Vector3 from, Vector3 vel,
                 float damage) {
  ent_t e = {.kind = kind, .z = from.y, .vel = vel, .damage = damage};
  int i = free_slot(s);
  e.pos = (Vector2){from.x, from.z};
  if (i >= 0)
    s->ents[i] = e;
}

/**
 * @brief Hurt every enemy near an explosion, less with distance
 *
 * @param s simulation
 * @param at center on the map
 * @param damage damage at the center
 * @return none
 */
static void blast(sim_t *s, Vector2 at, float damage) {
  for (int i = 0; i < ENT_MAX; ++i) {
    float d = Vector2Distance(at, s->ents[i].pos);
    if (kind_is_enemy(s->ents[i].kind) && d < BLAST_RADIUS)
      shot_hurt(s, i, damage * (1.0f - d / BLAST_RADIUS));
  }
  s->events |= EV_BOOM;
}

/**
 * @brief Whether a projectile touches an upright body
 *
 * @param e projectile
 * @param at body center
 * @param z body feet
 * @param r body radius
 * @param h body height
 * @return true on contact
 */
static bool touches(const ent_t *e, Vector2 at, float z, float r, float h) {
  return Vector2Distance(e->pos, at) < r + KINDS[e->kind].radius && e->z >= z &&
         e->z <= z + h;
}

/**
 * @brief Whether a rocket touches a living enemy
 *
 * @param s simulation
 * @param e rocket
 * @return true on contact
 */
static bool meets_enemy(const sim_t *s, const ent_t *e) {
  for (const ent_t *o = s->ents; o < s->ents + ENT_MAX; ++o)
    if (living(o) &&
        touches(e, o->pos, o->z, KINDS[o->kind].radius, KINDS[o->kind].height))
      return true;
  return false;
}

/**
 * @brief Move a rocket and explode it on contact
 *
 * @param s simulation
 * @param e rocket
 * @param wall true when it reached a wall
 * @return none
 */
static void tick_rocket(sim_t *s, ent_t *e, bool wall) {
  if (!wall && !meets_enemy(s, e))
    return;
  e->kind = K_NONE;
  blast(s, e->pos, e->damage);
}

/**
 * @brief Hurt the player when a fireball arrives
 *
 * @param s simulation
 * @param e fireball
 * @param wall true when it reached a wall
 * @return none
 */
static void tick_fireball(sim_t *s, ent_t *e, bool wall) {
  bool hit =
      touches(e, s->player.pos, s->player.z, PLAYER_RADIUS, PLAYER_HEIGHT);
  if (hit)
    player_hurt(s, e->damage);
  if (hit || wall)
    e->kind = K_NONE;
}

/**
 * @brief Move one projectile by one step
 *
 * @param s simulation
 * @param e projectile
 * @return none
 */
static void fly(sim_t *s, ent_t *e) {
  Vector3 from = {e->pos.x, e->z, e->pos.y};
  float step = Vector3Length(e->vel) * SIM_DT;
  Vector3 d = Vector3Normalize(e->vel);
  bool wall = level_trace(&s->level, from, d, step) < step;
  e->pos.x += d.x * step, e->z += d.y * step, e->pos.y += d.z * step;
  (e->kind == K_ROCKET ? tick_rocket : tick_fireball)(s, e, wall);
}

void shot_tick(sim_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (s->ents[i].kind == K_FIREBALL || s->ents[i].kind == K_ROCKET)
      fly(s, &s->ents[i]);
}
```

```c
// src/hud.h
#ifndef HUD_H
#define HUD_H

#include "sim.h"

/**
 * @brief Load the weapon and item pictures
 *
 * @param none
 * @return true when every file was found
 */
bool hud_load(void);

/**
 * @brief Free the pictures
 *
 * @param none
 * @return none
 */
void hud_unload(void);

/**
 * @brief Weapon picture for the time since the last shot
 *
 * @param p player
 * @return frame 0 to 3
 */
int hud_frame(const player_t *p);

/**
 * @brief Draw the weapon, crosshair, status bar, keys and message
 *
 * @param s simulation
 * @return none
 */
void hud_draw(const sim_t *s);

#endif // HUD_H
```

```c
// src/hud.c
#include "hud.h"
#include <math.h>

// Seconds each kick picture stays.
#define KICK_TIME 0.07f
// Window height the sizes below are made for.
#define BASE_HEIGHT 720.0f
// Height of the status bar.
#define BAR 72.0f

// Files in the order of weapon_id_t.
static const char *const FILES[WEAPON_COUNT] = {
    "assets/pistol.png", "assets/shotgun.png", "assets/chaingun.png",
    "assets/launcher.png"};
// Colors of the red, blue and yellow key.
static const Color KEYS[3] = {
    {255, 0, 0, 255}, {0, 85, 255, 255}, {255, 255, 0, 255}};
// Weapon sheets.
static Texture2D sheets[WEAPON_COUNT];

bool hud_load(void) {
  bool ok = true;
  for (int i = 0; i < WEAPON_COUNT; ++i)
    sheets[i] = LoadTexture(FILES[i]), ok = ok && sheets[i].id != 0;
  return ok;
}

void hud_unload(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    UnloadTexture(sheets[i]);
}

int hud_frame(const player_t *p) {
  float since = WEAPONS[p->weapon].cooldown - p->cooldown;
  int f = 1 + (int)(since / KICK_TIME);
  return p->cooldown <= 0.0f || f > 3 ? 0 : f;
}

/**
 * @brief Window size compared to the size the HUD is made for
 *
 * @param none
 * @return factor, 1 for a window 720 pixels high
 */
static float scale(void) { return (float)GetScreenHeight() / BASE_HEIGHT; }

/**
 * @brief Height of the weapon above the status bar while walking
 *
 * @param walk distance walked, doubled
 * @return offset in picture pixels, negative is up
 */
static float dip_at(float walk) { return fabsf(cosf(walk)) * 8.0f - 232.0f; }

/**
 * @brief Draw the weapon above the status bar
 *
 * @param s simulation
 * @return none
 */
static void draw_weapon(const sim_t *s) {
  float k = scale() * 1.5f, walk = (s->player.pos.x + s->player.pos.y) * 2.0f;
  float x = (float)GetScreenWidth() / 2.0f + (sinf(walk) * 10.0f - 256.0f) * k;
  float y = (float)GetScreenHeight() - BAR * scale(), dip = dip_at(walk);
  Rectangle from = {512.0f * (float)hud_frame(&s->player), 0, 512, 256};
  Rectangle to = {x, y + dip * k, 512.0f * k, 256.0f * k};
  DrawTexturePro(sheets[s->player.weapon], from, to, (Vector2){0}, 0, WHITE);
}

/**
 * @brief Draw a number with a label under it
 *
 * @param at position from the left, 0 to 1
 * @param label label
 * @param value number
 * @param c color of the number
 * @return none
 */
static void draw_value(float at, const char *label, int value, Color c) {
  float k = scale(), y = (float)GetScreenHeight() - BAR * k;
  int x = (int)(at * (float)GetScreenWidth());
  DrawText(TextFormat("%d", value), x, (int)(y + 8 * k), (int)(40 * k), c);
  DrawText(label, x, (int)(y + 50 * k), (int)(16 * k), LIGHTGRAY);
}

/**
 * @brief Draw the keys the player carries
 *
 * @param p player
 * @return none
 */
static void draw_keys(const player_t *p) {
  float k = scale(), y = (float)GetScreenHeight() - (BAR - 14.0f) * k;
  Rectangle r = {(float)GetScreenWidth() * 0.86f, y, 28.0f * k, 40.0f * k};
  for (int i = 0; i < 3; ++i, r.x += 40.0f * k)
    p->keys[i] ? DrawRectangleRec(r, KEYS[i])
               : DrawRectangleLinesEx(r, 2.0f, GRAY);
}

/**
 * @brief Draw the dark strip behind the numbers
 *
 * @param none
 * @return none
 */
static void draw_strip(void) {
  int h = (int)(BAR * scale()), y = GetScreenHeight() - h;
  DrawRectangle(0, y, GetScreenWidth(), h, (Color){20, 20, 24, 255});
}

/**
 * @brief Draw the numbers on the status bar
 *
 * @param s simulation
 * @param w weapon in hand
 * @return none
 */
static void draw_bar(const sim_t *s, const weapon_def_t *w) {
  const player_t *p = &s->player;
  int hp = (int)ceilf(p->health.hp);
  draw_value(0.04f, w->name, p->ammo[w->ammo], GOLD);
  draw_value(0.24f, "health", hp, hp > 25 ? RAYWHITE : RED);
  draw_value(0.44f, "armor", (int)p->health.armor, SKYBLUE);
  draw_value(0.64f, "score", s->tally.score, RAYWHITE);
}

/**
 * @brief Draw the crosshair and the message
 *
 * @param s simulation
 * @return none
 */
static void draw_view(const sim_t *s) {
  int x = GetScreenWidth() / 2, y = GetScreenHeight() / 2;
  int size = (int)(26 * scale()), left = x - MeasureText(s->message, size) / 2;
  DrawRectangle(x - 7, y - 1, 14, 2, Fade(WHITE, 0.7f));
  DrawRectangle(x - 1, y - 7, 2, 14, Fade(WHITE, 0.7f));
  if (s->message_time > 0.0f)
    DrawText(s->message, left, size, size, GOLD);
}

void hud_draw(const sim_t *s) {
  draw_weapon(s);
  draw_strip();
  draw_bar(s, &WEAPONS[s->player.weapon]);
  draw_keys(&s->player);
  draw_view(s);
}
```

```c
// src/view.h
#ifndef VIEW_H
#define VIEW_H

#include "sim.h"

/**
 * @brief Camera at the player's eyes
 *
 * @param s simulation
 * @param from eyes one step earlier
 * @param alpha part of the next step that has passed, 0 to 1
 * @param angle vertical view angle in degrees
 * @return camera between the last two steps
 */
Camera3D view_camera(const sim_t *s, Vector3 from, float alpha, float angle);

/**
 * @brief Draw the level, its things and the HUD
 *
 * @param s simulation
 * @param c camera
 * @return none
 */
void view_draw(const sim_t *s, Camera3D c);

#endif // VIEW_H
```

```c
// src/view.c
#include "view.h"
#include "hud.h"
#include "raymath.h"
#include "sprites.h"
#include "world.h"

Camera3D view_camera(const sim_t *s, Vector3 from, float alpha, float angle) {
  Vector3 eye = Vector3Lerp(from, sim_eye(s), alpha);
  return (Camera3D){.position = eye,
                    .target = Vector3Add(eye, sim_look(s)),
                    .up = {0.0f, 1.0f, 0.0f},
                    .fovy = angle,
                    .projection = CAMERA_PERSPECTIVE};
}

void view_draw(const sim_t *s, Camera3D c) {
  BeginMode3D(c);
  world_draw(&s->level, c.position);
  sprites_draw(s, c.position);
  EndMode3D();
  hud_draw(s);
}
```

```c
// src/sim.c
#include "sim.h"
#include "arms.h"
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

/**
 * @brief Count down the pain flash of every enemy
 *
 * Only in this lesson: from 0xC4 on the enemies do it when they think.
 *
 * @param s simulation
 * @return none
 */
static void fade_pain(sim_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    s->ents[i].hurt = fmaxf(0.0f, s->ents[i].hurt - SIM_DT);
}

void sim_tick(sim_t *s, const cmd_t *c) {
  s->events = 0;
  if (s->status != SIM_PLAYING)
    return;
  Vector2 before = s->player.pos;
  tick_world(s), player_tick(s, c), lines_walk(s, before);
  item_tick(s), arms_tick(s, c), shot_tick(s), fade_pain(s);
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
#define LEVELS 3
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Texts at the end of a level.
#define COUNTS "kills %d of %d   items %d of %d   secrets %d of %d"
#define KEYS "R: again   N: next map"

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
 * @brief Draw the result at the exit
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  float seconds = (float)sim.tick * SIM_DT;
  if (sim.status != SIM_DONE)
    return;
  draw_center(HEIGHT / 2 - 60,
              TextFormat("%s: %.1f s", CAMPAIGN[level].name, seconds), GOLD);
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

## Drawing the pictures again

Every picture of the game comes from a script. The scripts are in `assets/art`:

| File | What it does |
| --- | --- |
| `kengine.gpl` | the 64 colors, index 0 is transparent |
| `pix.lua` | helpers: a new sprite, a dot, a rectangle, an oval |
| `tiles.lua` | walls, floors, doors and the exit plate |
| `enemies.lua` | the seven enemies, eight pictures each |
| `weapons.lua` | the four weapons, four pictures each |
| `items.lua` | the row of items |
| `build.sh` | runs all of them and exports the sheets |

You need Aseprite for this, but you do not need it to build or play the game. The finished sheets are already in `assets`. Run this in the lesson folder:

```sh
sh assets/art/build.sh
```

The script expects Aseprite in `/Applications`. If yours is somewhere else, name it: `ASEPRITE=/path/to/aseprite sh assets/art/build.sh`.

We removed the drawings, ran the scripts, and compared all 13 sheets with the ones in the game. They were the same byte for byte. So you can change a color in `weapons.lua`, run the script again, and see your weapon in the game. You can also open an `.aseprite` file and draw by hand. But the next run of `build.sh` replaces it, so save your drawing under another name.

The later lessons use the same sheets and do not repeat this folder.

## Build and run

```sh
cd lessons/0xC3-level-three
make run
```

Take the shotgun, open the door and look around the furnace hall. Fire at a gunner from the door and again from close by, and compare. Get the chaingun and hold the trigger. Rockets lie in the secret room, but the launcher is not on this map.

## Line by line

### `arms.c`

- `switch_weapon` takes a number from 1. It ignores 0 and every weapon you do not own.
- `fire` starts the cooldown and takes one round. Without rounds it only sets `EV_EMPTY`, the click.
- `trigger` counts the cooldown down and fires when it is 0. `arms_tick` calls both parts.

### `shot.c`

- `living` is an enemy that still stands.
- `ray_ent` is the cylinder test from above. It answers the distance or -1. `TINY` keeps the division safe if you look straight up.
- `ray_nearest` keeps the smallest distance so far as the new limit.
- `scatter` turns the ray: a random number from 0 to 1 becomes -1 to 1, times the spread.
- `die` lays an enemy down and adds its points. `shot_hurt` takes health, wakes the enemy and starts the pain flash. A dead enemy is left alone.
- `pellet` resolves one ray. `launch` starts a rocket 0.2 below the eyes, so that you see it leave.
- `shot_player` calls one of the two for each pellet.
- `free_slot` and `shot_launch` find a place in the array. When all 320 are used, the shot is dropped.
- `blast` is the falloff. `touches` and `meets_enemy` ask whether a projectile has arrived.
- `tick_rocket` explodes on contact. `tick_fireball` is for the enemies of `0xC4`.
- `fly` moves one projectile and `shot_tick` all of them.

### `hud.c`

- `hud_load` and `hud_unload` handle four sheets with four pictures each.
- `hud_frame` shows the kick. With the pistol 0.10 seconds after a shot: 1 + 0.10 / 0.07 = 2.4, so picture 2. After 0.21 seconds it is at rest again.
- `scale` compares the window with 720 pixels. All sizes grow with it.
- `dip_at` and `draw_weapon` swing the weapon while you walk, as in `0x84`.
- `draw_value`, `draw_strip`, `draw_bar` and `draw_keys` make the status bar. Below 26 health the number turns red.
- `draw_view` draws the crosshair and the message. `hud_draw` calls everything.

### `view.c`

- `view_camera` is the camera of the last two lessons, now in a file of its own.
- `view_draw` draws level, things and HUD in the right order.

### `sim.c`

- `sim_tick` now calls `arms_tick` and `shot_tick`.
- `fade_pain` is new and lives only in this lesson. A hit starts a flash of 0.15 seconds, and somebody has to count it down. From `0xC4` on the enemies do it when they think.
- `count_thing`, `place`, `count_secrets`, `populate`, `sim_load`, `sim_carry`, `mark_bodies`, `turn_lifts`, `pinched`, `tick_world`, `sim_say`, `sim_eye` and `sim_look` are the ones from `0xC2`.

### `game.c`

- `read_weapon` turns the keys 1 to 4 into a number, and `collect_hands` reads trigger, weapon and use.
- A weapon key counts for one step. `step` clears it, together with the turn.
- `draw_counts` and `draw_result` show the tally with the kills.
- `enter_level`, `axis`, `collect_input`, `read_keys`, `update`, `draw_center`, `draw`, `start` and `game_run` work as before.

## Under the hood

- **Rounding costs shots.** The chaingun should fire every 0.10 seconds, which is 6 steps, or 70 shots in 7 seconds. The test counts 60. The computer cannot store 1/60 exactly. After six steps a tiny rest of the cooldown is left, and the gun waits for a seventh step. The pistol gets its 20 shots, as planned. If a number matters, measure it.
- **The random numbers belong to the level.** The same commands give the same spread. Without that, a test could pass today and fail tomorrow.
- **Several pellets, one cost.** One shell is one round, however many pellets it holds.
- **The ray test is cheap.** It needs a few multiplications per enemy, and no enemy has to know about weapons.

## Testing

`make test` runs `tests/level_three_test.c`:

- a weapon you do not own stays out of your hands
- the rate of fire, counted over 7 and 9 seconds
- without rounds the weapon clicks and hits nothing
- three pistol shots of 12 lay a grunt with 30 health down
- 63 shotgun damage at close range, less from 12 units
- doors stop shots, a high aim misses, and the first enemy shields the second
- a rocket does half its damage at half the radius, nothing outside, and nothing to you
- a dead enemy counts once, and a full array drops the shot
- the map gives more than twice the damage that its 955 health needs

```
7 s of fire: pistol 20, chaingun 60; 9 s: shotgun 10
level three: all tests passed
```

For a check we removed the falloff, so that every victim got the full 90. `test_blast` fails, as it should.

## Common mistakes

- **Testing enemies before the wall.** You then shoot through closed doors.
- **Spreading each axis alone.** The pattern becomes a square. Turn the direction instead.
- **Taking a round for every pellet.** The shotgun is empty after one shot.
- **Forgetting dead enemies.** They would stop bullets and die again and again.

## Checkpoint

- All four weapon keys work once you own the weapon. `2` without a shotgun does nothing.
- The status bar changes with every shot and every item.
- `make test` ends with `all tests passed`.

## Exercises

1. How many pistol shots does a brute with 160 health need?
2. What does a rocket do to an enemy 2 units from the explosion?
3. How far can a chaingun shot be off at 15 units?
4. Give the shotgun 10 pellets. Which file changes, and what is the damage at close range?

## Answers

1. 160 / 12 = 13.3, so 14 shots.
2. 90 * (1 - 2 / 2.5) = 90 * 0.2 = 18 damage.
3. 15 * 0.04 = 0.6 units, more than the 0.35 of a grunt. Fire short bursts from close by.
4. Only the table in `defs.c`. 10 * 9 = 90, and `test_shotgun` tells you that it expected 63.

## What you learned

- Weapons are rows in a table, and one piece of code serves them all.
- A hitscan shot compares distances: the wall against each enemy.
- Spread makes a weapon weak from far away without any extra rule.
- Falloff is one multiplication.
- Measured numbers can differ from planned ones.

## Next

[Lesson 0xC4 - Level Four](chapter-0xC4-level-four.md): the enemies wake up, find their way to you and fight back.
