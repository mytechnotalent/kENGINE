/**
 * @file world.c
 * @brief The survival game: player, coins and enemies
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

#include "world.h"
#include "raymath.h"
#include "rules.h"

// Half the player square.
#define HALF (PLAYER_SIZE / 2.0f)

/**
 * @brief A random point at least margin away from the arena edge
 *
 * @param margin pixels
 * @return point
 */
static Vector2 random_spot(int margin) {
  return (Vector2){(float)GetRandomValue(margin, ARENA_W - margin),
                   (float)GetRandomValue(margin, ARENA_H - margin)};
}

void world_reset(world_t *w) {
  *w = (world_t){.player = {ARENA_W / 2.0f, ARENA_H / 2.0f}};
  for (int i = 0; i < COINS; ++i)
    w->coins[i] = random_spot(30);
  eventq_init(&w->events);
}

Rectangle world_player_box(const world_t *w) {
  return (Rectangle){w->player.x - HALF, w->player.y - HALF, PLAYER_SIZE,
                     PLAYER_SIZE};
}

Vector2 world_spawn_spot(const world_t *w) {
  Vector2 spot = random_spot(20);
  while (Vector2Distance(spot, w->player) < SAFE_DISTANCE)
    spot = random_spot(20);
  return spot;
}

/**
 * @brief Move the player inside the arena, equally fast in every direction
 *
 * @param w world
 * @param dir direction keys
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(world_t *w, Vector2 dir, float dt) {
  Vector2 step = Vector2Scale(Vector2Normalize(dir), PLAYER_SPEED * dt);
  w->player.x = Clamp(w->player.x + step.x, HALF, ARENA_W - HALF);
  w->player.y = Clamp(w->player.y + step.y, HALF, ARENA_H - HALF);
}

/**
 * @brief Report something that happened at a point
 *
 * @param w world
 * @param type kind of event
 * @param at where it happened
 * @return none
 */
static void report(world_t *w, event_type_t type, Vector2 at) {
  eventq_push(&w->events, (event_t){.type = type, .x = at.x, .y = at.y});
}

/**
 * @brief Collect the coins the player touches
 *
 * @param w world
 * @return none
 */
static void collect(world_t *w) {
  for (int i = 0; i < COINS; ++i)
    if (rules_circle_rect(w->coins[i], COIN_R, world_player_box(w))) {
      report(w, EV_COIN, w->coins[i]);
      w->coins[i] = random_spot(30), ++w->coin_count;
    }
}

/**
 * @brief Move one enemy toward the player
 *
 * @param w world
 * @param enemy enemy center to move
 * @param step pixels it may move
 * @return true when it touches the player
 */
static bool chase_one(const world_t *w, Vector2 *enemy, float step) {
  *enemy = Vector2MoveTowards(*enemy, w->player, step);
  return rules_circle_rect(*enemy, ENEMY_R, world_player_box(w));
}

/**
 * @brief Move every enemy toward the player
 *
 * @param w world
 * @param dt seconds since the last frame
 * @return true when at least one touches the player
 */
static bool chase(world_t *w, float dt) {
  float step = rules_enemy_speed(w->coin_count) * dt;
  bool hit = false;
  for (int i = 0; i < w->enemy_count; ++i)
    hit |= chase_one(w, &w->enemies[i], step);
  return hit;
}

/**
 * @brief Add enemies on a shrinking interval
 *
 * @param w world
 * @param dt seconds since the last frame
 * @return none
 */
static void spawn(world_t *w, float dt) {
  w->spawn_timer += dt;
  if (w->spawn_timer < rules_spawn_every(w->coin_count))
    return;
  w->spawn_timer = 0.0f;
  if (w->enemy_count < ENEMIES)
    w->enemies[w->enemy_count++] = world_spawn_spot(w);
}

void world_step(world_t *w, Vector2 dir, float dt) {
  w->elapsed += dt;
  move_player(w, dir, dt);
  collect(w);
  if (chase(w, dt))
    report(w, EV_HIT, w->player);
  spawn(w, dt);
}
