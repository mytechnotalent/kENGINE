/**
 * @file gamestate.c
 * @brief One run: player, enemies, boss, pickups, lives and difficulty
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

#include "gamestate.h"
#include "raymath.h"

// Player speed in pixels per second.
#define SPEED 200.0f
// Damage of one shell and how far it reaches in pixels.
#define HIT 25.0f
#define REACH 200.0f
// Pickup radius in pixels and what the pickups give.
#define TOUCH 14.0f
#define MED 20.0f
#define PLATES 25.0f
#define MED_SHELLS 4
#define CRATE_SHELLS 12
// Boss health, melee range in pixels and damage per second.
#define BOSS_HP 200.0f
#define BOSS_RANGE 40.0f
#define BOSS_DPS 20.0f
// Points for a kill.
#define KILL_POINTS 100
#define BOSS_POINTS 500

// Where everything starts.
static const Vector2 PLAYER_HOME = {100, 225};
static const Vector2 BOSS_HOME = {700, 225};
static const Vector2 ENEMY_HOME[ENEMIES] = {{600, 120}, {600, 330}, {400, 225}};
static const Vector2 ITEM_HOME[ITEMS] = {{200, 120}, {200, 330}, {400, 60}};

/**
 * @brief Multipliers for this run
 *
 * @param g state
 * @return stats row
 */
static const diff_stats_t *scale(const gamestate_t *g) {
  return diff_stats(&g->diff);
}

/**
 * @brief Place one enemy, scaled by the difficulty
 *
 * @param g state
 * @param i index, also the kind
 * @return none
 */
static void place_enemy(gamestate_t *g, int i) {
  typed_t *e = &g->enemies[i];
  typed_init(e, (type_kind_t)i, ENEMY_HOME[i]);
  e->hp *= scale(g)->enemy_hp;
  e->stats.speed *= scale(g)->enemy_speed;
  e->stats.damage *= scale(g)->enemy_damage;
}

/**
 * @brief Place the enemies, the boss and the pickups
 *
 * @param g state
 * @return none
 */
static void place_all(gamestate_t *g) {
  for (int i = 0; i < ENEMIES; ++i)
    place_enemy(g, i);
  for (int i = 0; i < ITEMS; ++i)
    g->items[i] = ITEM_HOME[i];
  boss_init(&g->boss, BOSS_HOME, BOSS_HP * scale(g)->enemy_hp);
}

/**
 * @brief Put the player back at the start with full health
 *
 * @param g state
 * @return none
 */
static void reset_player(gamestate_t *g) {
  g->player = PLAYER_HOME;
  health_init(&g->health, 100.0f, 50.0f, 0.5f);
}

void gamestate_init(gamestate_t *g, diff_t level) {
  *g = (gamestate_t){0};
  diff_set(&g->diff, level);
  life_init(&g->life, scale(g)->lives);
  g->ammo = AMMO_START;
  reset_player(g);
  place_all(g);
}

void gamestate_restart(gamestate_t *g) {
  gamestate_init(g, diff_level(&g->diff));
}

bool gamestate_over(const gamestate_t *g) {
  return g->won || life_over(&g->life);
}

/**
 * @brief Whether the run accepts moves, shots and time
 *
 * @param g state
 * @return true while it is being played
 */
static bool running(const gamestate_t *g) {
  return !gamestate_over(g) && !g->paused;
}

void gamestate_move(gamestate_t *g, Vector2 dir, float dt) {
  if (!running(g))
    return;
  Vector2 step = Vector2Scale(Vector2Normalize(dir), SPEED * dt);
  g->player.x = Clamp(g->player.x + step.x, 0.0f, WORLD_W);
  g->player.y = Clamp(g->player.y + step.y, 0.0f, WORLD_H);
}

/**
 * @brief Whether an enemy is alive and closer than the best so far
 *
 * @param g state
 * @param i index
 * @param best_d best distance so far
 * @return true when it is the better target
 */
static bool closer(const gamestate_t *g, int i, float best_d) {
  const typed_t *e = &g->enemies[i];
  return !typed_dead(e) && typed_dist(e->pos, g->player) <= best_d;
}

/**
 * @brief Index of the nearest living enemy in reach
 *
 * @param g state
 * @return index, or -1 when none is close enough
 */
static int nearest(const gamestate_t *g) {
  int best = -1;
  float best_d = REACH;
  for (int i = 0; i < ENEMIES; ++i)
    if (closer(g, i, best_d))
      best = i, best_d = typed_dist(g->enemies[i].pos, g->player);
  return best;
}

/**
 * @brief Wake the boss once every enemy is dead
 *
 * @param g state
 * @return none
 */
static void wake_boss(gamestate_t *g) {
  g->boss_awake = true;
  for (int i = 0; i < ENEMIES; ++i)
    if (!typed_dead(&g->enemies[i]))
      g->boss_awake = false;
}

/**
 * @brief Spend a shell on an enemy
 *
 * @param g state
 * @param i index
 * @return true
 */
static bool shoot_enemy(gamestate_t *g, int i) {
  g->ammo--;
  typed_hurt(&g->enemies[i], HIT);
  if (typed_dead(&g->enemies[i]))
    g->score += KILL_POINTS, wake_boss(g);
  return true;
}

/**
 * @brief Whether the boss can be hit
 *
 * @param g state
 * @return true when awake and in reach
 */
static bool boss_in_reach(const gamestate_t *g) {
  return g->boss_awake && boss_dist(g->boss.pos, g->player) <= REACH;
}

/**
 * @brief Spend a shell on the boss
 *
 * @param g state
 * @return true
 */
static bool shoot_boss(gamestate_t *g) {
  g->ammo--;
  boss_hurt(&g->boss, HIT);
  if (boss_dead(&g->boss))
    g->score += BOSS_POINTS, g->won = true;
  return true;
}

bool gamestate_fire(gamestate_t *g) {
  if (!running(g) || g->ammo <= 0)
    return false;
  int i = nearest(g);
  if (i >= 0)
    return shoot_enemy(g, i);
  return boss_in_reach(g) && shoot_boss(g);
}

/**
 * @brief Add shells, scaled by the difficulty and capped
 *
 * @param g state
 * @param shells amount on normal
 * @return none
 */
static void add_ammo(gamestate_t *g, int shells) {
  g->ammo += (int)((float)shells * scale(g)->ammo + 0.5f);
  if (g->ammo > AMMO_MAX)
    g->ammo = AMMO_MAX;
}

/**
 * @brief Apply one pickup
 *
 * @param g state
 * @param i 0 medkit, 1 armor, 2 crate
 * @return none
 */
static void apply_item(gamestate_t *g, int i) {
  if (i == 0)
    health_heal(&g->health, MED), add_ammo(g, MED_SHELLS);
  else if (i == 1)
    health_add_armor(&g->health, PLATES);
  else
    add_ammo(g, CRATE_SHELLS);
}

/**
 * @brief Collect every pickup the player touches, once each
 *
 * @param g state
 * @return none
 */
static void update_items(gamestate_t *g) {
  for (int i = 0; i < ITEMS; ++i)
    if (!g->item_taken[i] && Vector2Distance(g->player, g->items[i]) <= TOUCH) {
      apply_item(g, i);
      g->item_taken[i] = true;
    }
}

/**
 * @brief Hurt the player at a steady rate, armor first
 *
 * @param g state
 * @param dps damage per second
 * @param dt seconds
 * @return none
 */
static void hurt(gamestate_t *g, float dps, float dt) {
  health_damage(&g->health, dps * dt / scale(g)->player_hp);
}

/**
 * @brief Advance one enemy
 *
 * @param g state
 * @param e enemy
 * @param dt seconds
 * @return none
 */
static void enemy_step(gamestate_t *g, typed_t *e, float dt) {
  if (typed_dead(e))
    return;
  typed_update(e, g->player, dt);
  if (typed_dist(e->pos, g->player) <= e->stats.range)
    hurt(g, e->stats.damage / e->stats.cooldown, dt);
}

/**
 * @brief Advance every enemy
 *
 * @param g state
 * @param dt seconds
 * @return none
 */
static void update_enemies(gamestate_t *g, float dt) {
  for (int i = 0; i < ENEMIES; ++i)
    enemy_step(g, &g->enemies[i], dt);
}

/**
 * @brief Advance the boss once it is awake
 *
 * @param g state
 * @param dt seconds
 * @return none
 */
static void boss_step(gamestate_t *g, float dt) {
  if (!g->boss_awake)
    return;
  boss_update(&g->boss, g->player, dt * scale(g)->enemy_speed);
  if (boss_dist(g->boss.pos, g->player) <= BOSS_RANGE)
    hurt(g, BOSS_DPS * scale(g)->enemy_damage, dt);
}

/**
 * @brief Put the player and every survivor back at their starting places
 *
 * @param g state
 * @return none
 */
static void revive(gamestate_t *g) {
  reset_player(g);
  g->boss.pos = BOSS_HOME;
  for (int i = 0; i < ENEMIES; ++i)
    g->enemies[i].pos = ENEMY_HOME[i];
}

/**
 * @brief Spend a life when health runs out
 *
 * @param g state
 * @return none
 */
static void handle_death(gamestate_t *g) {
  if (!health_dead(&g->health))
    return;
  life_lose(&g->life);
  if (!life_over(&g->life))
    revive(g);
}

void gamestate_update(gamestate_t *g, float dt) {
  if (!running(g))
    return;
  update_items(g);
  update_enemies(g, dt);
  boss_step(g, dt);
  handle_death(g);
}

void gamestate_pause(gamestate_t *g) { g->paused = true; }

void gamestate_resume(gamestate_t *g) { g->paused = false; }

void gamestate_toggle(gamestate_t *g) { g->paused = !g->paused; }

bool gamestate_paused(const gamestate_t *g) { return g->paused; }
