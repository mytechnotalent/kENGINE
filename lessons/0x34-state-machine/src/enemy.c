/**
 * @file enemy.c
 * @brief An enemy that idles, chases, attacks and dies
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "enemy.h"
#include "raymath.h"
#include <stddef.h>

// Chase speed in pixels per second.
#define CHASE_SPEED 140.0f

/**
 * @brief Whether the player is within sight
 *
 * @param user ai context
 * @return true when close enough to see
 */
static bool see_guard(void *user) {
  ai_ctx_t *c = user;
  return Vector2Distance(c->player, c->enemy) < c->sight;
}

/**
 * @brief Whether the player is within attack range
 *
 * @param user ai context
 * @return true when in range
 */
static bool range_guard(void *user) {
  ai_ctx_t *c = user;
  return Vector2Distance(c->player, c->enemy) < c->range;
}

/**
 * @brief Whether the enemy is dead
 *
 * @param user ai context
 * @return true at zero health
 */
static bool dead_guard(void *user) { return ((ai_ctx_t *)user)->hp <= 0; }

void enemy_build(fsm_t *f, ai_ctx_t *ctx) {
  fsm_init(f, AI_IDLE, ctx);
  fsm_add(f, AI_IDLE, EV_SEE, AI_CHASE, see_guard);
  fsm_add(f, AI_CHASE, EV_LOST, AI_IDLE, NULL);
  fsm_add(f, AI_CHASE, EV_NEAR, AI_ATTACK, range_guard);
  fsm_add(f, AI_ATTACK, EV_FAR, AI_CHASE, NULL);
  fsm_add(f, -1, EV_DIE, AI_DEAD, dead_guard);
}

void enemy_sense(fsm_t *f, const ai_ctx_t *ctx) {
  float d = Vector2Distance(ctx->player, ctx->enemy);
  fsm_fire(f, d < ctx->sight ? EV_SEE : EV_LOST);
  fsm_fire(f, d < ctx->range ? EV_NEAR : EV_FAR);
  fsm_fire(f, EV_DIE);
}

void enemy_act(const fsm_t *f, ai_ctx_t *ctx, float dt) {
  int state = fsm_state(f);
  if (state == AI_CHASE)
    ctx->enemy = Vector2MoveTowards(ctx->enemy, ctx->player, CHASE_SPEED * dt);
  ctx->flash = state == AI_ATTACK ? ctx->flash + dt : 0.0f;
}
