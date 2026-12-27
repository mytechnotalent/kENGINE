/**
 * @file types.c
 * @brief Three enemy types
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

#include "types.h"
#include "raymath.h"
#include <math.h>

// Stats table: hp, speed, sight, range, damage, cooldown, color.
const type_stats_t TYPE_STATS[TYPE_COUNT] = {
    {80.0f, 50.0f, 160.0f, 24.0f, 8.0f, 1.0f, DARKGREEN},
    {30.0f, 110.0f, 220.0f, 180.0f, 4.0f, 0.4f, PURPLE},
    {150.0f, 70.0f, 120.0f, 30.0f, 15.0f, 1.2f, DARKBROWN},
};

/**
 * @brief Give an enemy its own copy of a table row
 *
 * @param t enemy
 * @param kind which row
 * @return none
 */
static void copy_stats(typed_t *t, type_kind_t kind) {
  t->kind = kind;
  t->stats = TYPE_STATS[kind];
  t->hp = t->stats.hp;
}

void typed_init(typed_t *t, type_kind_t kind, Vector2 pos) {
  t->pos = pos;
  t->vel = (Vector2){0};
  copy_stats(t, kind);
  t->timer = t->stats.cooldown;
  t->alive = true;
}

float typed_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Move toward the player without passing it
 *
 * @param t enemy
 * @param player player position
 * @param dt seconds
 * @return none
 */
static void chase(typed_t *t, Vector2 player, float dt) {
  Vector2 d = Vector2Subtract(player, t->pos);
  float len = Vector2Length(d);
  if (len < 0.001f)
    return;
  t->vel = Vector2Scale(d, t->stats.speed / len);
  t->pos = Vector2MoveTowards(t->pos, player, t->stats.speed * dt);
}

/**
 * @brief Whether the player is in sight
 *
 * @param t enemy
 * @param player player position
 * @return true within sight
 */
static bool sees(const typed_t *t, Vector2 player) {
  return typed_dist(t->pos, player) <= t->stats.sight;
}

/**
 * @brief Whether the player is in attack range
 *
 * @param t enemy
 * @param player player position
 * @return true in range
 */
static bool in_range(const typed_t *t, Vector2 player) {
  return typed_dist(t->pos, player) <= t->stats.range;
}

/**
 * @brief Whether the enemy can fire this frame
 *
 * @param t enemy
 * @return true when the timer is up
 */
static bool ready(const typed_t *t) { return t->timer <= 0.0f; }

/**
 * @brief Count the cooldown down to zero
 *
 * @param t enemy
 * @param dt seconds
 * @return none
 */
static void tick(typed_t *t, float dt) {
  t->timer = fmaxf(0.0f, t->timer - dt);
}

/**
 * @brief Attack when the cooldown is over
 *
 * @param t enemy
 * @return damage dealt, 0 while cooling down
 */
static float strike(typed_t *t) {
  if (!ready(t))
    return 0.0f;
  t->timer = t->stats.cooldown;
  return t->stats.damage;
}

/**
 * @brief Strike in range, chase in sight, otherwise stand
 *
 * @param t enemy
 * @param player player position
 * @param dt seconds
 * @return damage dealt
 */
static float decide(typed_t *t, Vector2 player, float dt) {
  if (!sees(t, player))
    return 0.0f;
  if (in_range(t, player))
    return strike(t);
  chase(t, player, dt);
  return 0.0f;
}

float typed_update(typed_t *t, Vector2 player, float dt) {
  if (!t->alive)
    return 0.0f;
  tick(t, dt);
  return decide(t, player, dt);
}

void typed_hurt(typed_t *t, float amount) {
  t->hp -= amount;
  if (t->hp <= 0.0f) {
    t->hp = 0.0f;
    t->alive = false;
  }
}

bool typed_dead(const typed_t *t) { return !t->alive; }
