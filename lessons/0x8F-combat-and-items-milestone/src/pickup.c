/**
 * @file pickup.c
 * @brief World pickups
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

#include "pickup.h"
#include "raymath.h"

void player_init(player_t *pl, int ammo_max) {
  health_init(&pl->health, HEALTH_MAX, 0.0f, 0.5f);
  pl->ammo = 0;
  pl->ammo_max = ammo_max;
}

pickup_t pickup_make(Vector2 pos, pick_kind_t kind, float amount,
                     float respawn) {
  return (pickup_t){pos, kind, amount, PICK_RADIUS, respawn, 0.0f, false};
}

/**
 * @brief Heal when there is room
 *
 * @param h health
 * @param amount health
 * @return true when something was gained
 */
static bool gain_health(health_t *h, float amount) {
  if (h->hp >= HEALTH_MAX)
    return false;
  health_heal(h, amount);
  return true;
}

/**
 * @brief Add armor when there is room
 *
 * @param h health
 * @param amount armor
 * @return true when something was gained
 */
static bool gain_armor(health_t *h, float amount) {
  if (h->armor >= ARMOR_MAX)
    return false;
  health_add_armor(h, amount);
  return true;
}

/**
 * @brief Add shells when there is room
 *
 * @param pl player
 * @param amount shells
 * @return true when something was gained
 */
static bool gain_ammo(player_t *pl, int amount) {
  if (pl->ammo >= pl->ammo_max)
    return false;
  pl->ammo += amount;
  if (pl->ammo > pl->ammo_max)
    pl->ammo = pl->ammo_max;
  return true;
}

/**
 * @brief Apply one pickup to the player
 *
 * @param p pickup
 * @param pl player
 * @return true when something was gained
 */
static bool apply(pickup_t *p, player_t *pl) {
  if (p->kind == PICK_HEALTH)
    return gain_health(&pl->health, p->amount);
  if (p->kind == PICK_ARMOR)
    return gain_armor(&pl->health, p->amount);
  return gain_ammo(pl, (int)p->amount);
}

/**
 * @brief Count down a collected pickup's respawn
 *
 * @param p pickup
 * @param dt seconds
 * @return none
 */
static void tick_respawn(pickup_t *p, float dt) {
  if (p->respawn <= 0.0f)
    return;
  p->timer -= dt;
  if (p->timer <= 0.0f)
    p->taken = false;
}

/**
 * @brief Whether a point touches the pickup
 *
 * @param p pickup
 * @param at point
 * @return true within the radius
 */
static bool touching(const pickup_t *p, Vector2 at) {
  return Vector2Distance(p->pos, at) <= p->radius;
}

bool pickup_update(pickup_t *p, player_t *pl, Vector2 at, float dt) {
  if (p->taken)
    return tick_respawn(p, dt), false;
  if (!touching(p, at) || !apply(p, pl))
    return false;
  p->taken = true, p->timer = p->respawn;
  return true;
}

bool pickup_visible(const pickup_t *p) { return !p->taken; }
