/**
 * @file ai.c
 * @brief The enemy AI state machine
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

#include "ai.h"
#include "raymath.h"
#include <math.h>

// Speeds and timers.
#define PATROL_SPEED 40.0f
#define CHASE_SPEED 90.0f
#define ALERT_TIME 0.6f
#define SEARCH_TIME 2.0f
#define ATTACK_RANGE 24.0f
#define ATTACK_TIME 0.4f

/**
 * @brief Copy the patrol points, standing still when there are none
 *
 * @param a AI
 * @param pts waypoints
 * @param npts number of waypoints, at most 4 are used
 * @return none
 */
static void copy_pts(ai_t *a, const Vector2 *pts, int npts) {
  a->npts = npts < 4 ? npts : 4;
  for (int i = 0; i < a->npts; ++i)
    a->pts[i] = pts[i];
  if (a->npts < 1)
    a->npts = 1, a->pts[0] = a->pos;
}

void ai_init(ai_t *a, Vector2 pos, const Vector2 *pts, int npts) {
  *a = (ai_t){pos, {0}, AI_PATROL, 0.0f, pos, 0, {{0}}, 0};
  copy_pts(a, pts, npts);
}

float ai_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Move toward a point without passing it
 *
 * @param a AI
 * @param target point
 * @param speed pixels per second
 * @param dt seconds
 * @return none
 */
static void move_to(ai_t *a, Vector2 target, float speed, float dt) {
  Vector2 d = Vector2Subtract(target, a->pos);
  float len = Vector2Length(d);
  if (len < 0.001f)
    return;
  a->vel = Vector2Scale(d, speed / len);
  a->pos = Vector2MoveTowards(a->pos, target, speed * dt);
}

/**
 * @brief Whether the player is within hearing range
 *
 * @param a ai
 * @param player player position
 * @return true when close enough to hear
 */
static bool hears(const ai_t *a, Vector2 player) {
  return ai_dist(a->pos, player) <= AI_HEAR;
}

/**
 * @brief Whether the player is close enough to attack
 *
 * @param a ai
 * @param player player position
 * @return true in range
 */
static bool in_range(const ai_t *a, Vector2 player) {
  return ai_dist(a->pos, player) <= ATTACK_RANGE;
}

/**
 * @brief Count the state timer down to zero
 *
 * @param a AI
 * @param dt seconds
 * @return none
 */
static void tick(ai_t *a, float dt) { a->timer = fmaxf(0.0f, a->timer - dt); }

/**
 * @brief Start a swing, unless one is already running
 *
 * @param a AI
 * @return none
 */
static void start_swing(ai_t *a) {
  if (a->state == AI_ATTACK)
    return;
  a->state = AI_ATTACK, a->timer = ATTACK_TIME;
}

/**
 * @brief React to a player in sight
 *
 * @param a AI
 * @param player player position
 * @return none
 */
static void on_seen(ai_t *a, Vector2 player) {
  a->last = player;
  if (in_range(a, player))
    start_swing(a);
  else
    a->state = AI_CHASE;
}

/**
 * @brief Walk to a place and look around there
 *
 * @param a AI
 * @param place where to look
 * @return none
 */
static void start_search(ai_t *a, Vector2 place) {
  a->last = place;
  a->state = AI_SEARCH, a->timer = SEARCH_TIME;
}

/**
 * @brief End an alert: investigate the noise or walk on
 *
 * @param a AI
 * @param player player position
 * @return none
 */
static void check_alert(ai_t *a, Vector2 player) {
  if (a->state != AI_ALERT || a->timer > 0.0f)
    return;
  if (hears(a, player))
    start_search(a, player);
  else
    a->state = AI_PATROL;
}

/**
 * @brief Give up a search when its time is over
 *
 * @param a AI
 * @return none
 */
static void check_search(ai_t *a) {
  if (a->state == AI_SEARCH && a->timer <= 0.0f)
    a->state = AI_PATROL;
}

/**
 * @brief Stop and listen when a patrolling enemy hears the player
 *
 * @param a AI
 * @param player player position
 * @return none
 */
static void check_patrol(ai_t *a, Vector2 player) {
  if (a->state == AI_PATROL && hears(a, player))
    a->state = AI_ALERT, a->timer = ALERT_TIME;
}

/**
 * @brief React to a player out of sight
 *
 * @param a AI
 * @param player player position, used for hearing only
 * @return none
 */
static void on_lost(ai_t *a, Vector2 player) {
  if (a->state == AI_CHASE)
    start_search(a, a->last);
  check_alert(a, player);
  check_search(a);
  check_patrol(a, player);
}

/**
 * @brief Pick the next state from the two senses
 *
 * @param a AI
 * @param player player position
 * @param seen true when the player is in sight
 * @return none
 */
static void transition(ai_t *a, Vector2 player, bool seen) {
  if (seen)
    on_seen(a, player);
  else
    on_lost(a, player);
}

/**
 * @brief Move for the current state, alert and attack stand still
 *
 * @param a AI
 * @param dt seconds
 * @return none
 */
static void act(ai_t *a, float dt) {
  if (a->state == AI_PATROL)
    move_to(a, a->pts[a->patrol], PATROL_SPEED, dt);
  else if (a->state == AI_CHASE)
    move_to(a, a->last, CHASE_SPEED, dt);
  else if (a->state == AI_SEARCH)
    move_to(a, a->last, PATROL_SPEED, dt);
}

/**
 * @brief Head for the next waypoint when this one is reached
 *
 * @param a AI
 * @return none
 */
static void advance_patrol(ai_t *a) {
  if (a->state != AI_PATROL)
    return;
  if (ai_dist(a->pos, a->pts[a->patrol]) < 4.0f)
    a->patrol = (a->patrol + 1) % a->npts;
}

void ai_update(ai_t *a, Vector2 player, bool seen, float dt) {
  transition(a, player, seen);
  act(a, dt);
  advance_patrol(a);
  tick(a, dt);
  if (a->state == AI_ATTACK && a->timer <= 0.0f)
    a->state = AI_CHASE;
}

bool ai_pursuing(const ai_t *a) {
  return a->state == AI_CHASE || a->state == AI_ATTACK;
}
