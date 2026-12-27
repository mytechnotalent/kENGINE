/**
 * @file enemy.c
 * @brief The enemy state machine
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

#include "enemy.h"
#include "raymath.h"
#include <math.h>

// Speeds for chasing and attacking.
#define CHASE_SPEED 60.0f
#define ATTACK_TIME 0.5f

void enemy_init(enemy_t *e, Vector2 pos, float hp, float sight, float range) {
  *e = (enemy_t){pos, {0}, hp, sight, range, ES_IDLE, 0.0f};
}

float enemy_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Walk toward a point without passing it
 *
 * @param e enemy
 * @param goal point to walk toward
 * @param dt seconds
 * @return none
 */
static void chase(enemy_t *e, Vector2 goal, float dt) {
  Vector2 d = Vector2Subtract(goal, e->pos);
  float len = Vector2Length(d);
  if (len < 0.001f)
    return;
  e->vel = Vector2Scale(d, CHASE_SPEED / len);
  e->pos = Vector2MoveTowards(e->pos, goal, CHASE_SPEED * dt);
}

/**
 * @brief Whether the enemy can see the player
 *
 * @param e enemy
 * @param player player position
 * @return true within sight
 */
static bool sees(const enemy_t *e, Vector2 player) {
  return enemy_dist(e->pos, player) <= e->sight;
}

/**
 * @brief Whether the enemy can hit the player
 *
 * @param e enemy
 * @param player player position
 * @return true within range
 */
static bool close(const enemy_t *e, Vector2 player) {
  return enemy_dist(e->pos, player) <= e->range;
}

/**
 * @brief Advance the state timer
 *
 * @param e enemy
 * @param dt seconds
 * @return none
 */
static void tick(enemy_t *e, float dt) { e->timer -= dt; }

/**
 * @brief Transition based on sight and range
 *
 * @param e enemy
 * @param player player position
 * @return none
 */
/**
 * @brief Enter idle when the player is out of sight
 *
 * @param e enemy
 * @param player player position
 * @return true when handled
 */
static bool try_idle(enemy_t *e, Vector2 player) {
  if (sees(e, player))
    return false;
  e->state = ES_IDLE, e->vel = (Vector2){0};
  return true;
}

/**
 * @brief Start a swing, unless one is already running
 *
 * @param e enemy
 * @return none
 */
static void start_swing(enemy_t *e) {
  if (e->state == ES_ATTACK)
    return;
  e->state = ES_ATTACK, e->timer = ATTACK_TIME;
}

/**
 * @brief Transition based on sight and range
 *
 * @param e enemy
 * @param player player position
 * @return none
 */
static void transition(enemy_t *e, Vector2 player) {
  if (try_idle(e, player))
    return;
  if (close(e, player))
    start_swing(e);
  else
    e->state = ES_CHASE;
}

/**
 * @brief Act for the current state
 *
 * @param e enemy
 * @param goal point to walk toward
 * @param dt seconds
 * @return none
 */
static void act(enemy_t *e, Vector2 goal, float dt) {
  if (e->state == ES_CHASE)
    chase(e, goal, dt);
  else if (e->state == ES_ATTACK)
    tick(e, dt);
}

/**
 * @brief Die when health has run out
 *
 * @param e enemy
 * @return none
 */
static void apply_damage(enemy_t *e) {
  if (e->hp <= 0.0f)
    e->hp = 0.0f, e->state = ES_DEAD;
}

/**
 * @brief End a finished swing
 *
 * @param e enemy
 * @return true when the swing landed
 */
static bool finish_swing(enemy_t *e) {
  if (e->state != ES_ATTACK || e->timer > 0.0f)
    return false;
  e->state = ES_CHASE;
  return true;
}

bool enemy_update_to(enemy_t *e, Vector2 player, Vector2 goal, float dt) {
  apply_damage(e);
  if (e->state == ES_DEAD)
    return false;
  transition(e, player);
  act(e, goal, dt);
  return finish_swing(e);
}

bool enemy_update(enemy_t *e, Vector2 player, float dt) {
  return enemy_update_to(e, player, player, dt);
}

bool enemy_in_range(const enemy_t *e, Vector2 player) {
  return close(e, player) && sees(e, player);
}

bool enemy_dead(const enemy_t *e) { return e->state == ES_DEAD; }
