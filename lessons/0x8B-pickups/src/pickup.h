/**
 * @file pickup.h
 * @brief Header for world pickups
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

#ifndef PICKUP_H
#define PICKUP_H

#include "health.h"
#include "raylib.h"
#include <stdbool.h>

// Touch distance of every pickup.
#define PICK_RADIUS 12.0f

/**
 * @brief Kinds of pickup
 */
typedef enum {
  PICK_HEALTH, // Restores health.
  PICK_ARMOR,  // Adds armor.
  PICK_AMMO,   // Adds shells.
  PICK_KINDS,  // Number of kinds.
} pick_kind_t;

/**
 * @brief The things a pickup can touch
 */
typedef struct {
  health_t health; // Health and armor.
  int ammo;        // Shells.
  int ammo_max;    // Shell cap.
} player_t;

/**
 * @brief One item lying in the world
 */
typedef struct {
  Vector2 pos;      // Position.
  pick_kind_t kind; // What it gives.
  float amount;     // How much.
  float radius;     // Touch distance.
  float respawn;    // Seconds until it returns, 0 = one-shot.
  float timer;      // Seconds left while taken.
  bool taken;       // Collected right now.
} pickup_t;

/**
 * @brief Start a player at full health and no armor or ammo
 *
 * @param pl player
 * @param ammo_max shell cap
 * @return none
 */
void player_init(player_t *pl, int ammo_max);

/**
 * @brief Make a pickup
 *
 * @param pos position
 * @param kind what it gives
 * @param amount how much
 * @param respawn seconds until it returns, 0 for one-shot
 * @return pickup
 */
pickup_t pickup_make(Vector2 pos, pick_kind_t kind, float amount,
                     float respawn);

/**
 * @brief Touch test, collection and respawn countdown
 *
 * A pickup is only taken when it would actually give something, so a
 * full player leaves it lying there.
 *
 * @param p pickup
 * @param pl player
 * @param at player position
 * @param dt seconds since the last frame
 * @return true when it was collected this call
 */
bool pickup_update(pickup_t *p, player_t *pl, Vector2 at, float dt);

/**
 * @brief Whether the pickup should be drawn
 *
 * @param p pickup
 * @return true when not taken
 */
bool pickup_visible(const pickup_t *p);

#endif // PICKUP_H
