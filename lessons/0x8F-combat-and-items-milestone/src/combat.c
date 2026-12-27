/**
 * @file combat.c
 * @brief The full combat loop
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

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
