/**
 * @file volley.h
 * @brief Header for the boss shots in flight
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

#ifndef VOLLEY_H
#define VOLLEY_H

#include "projectile.h"
#include "raylib.h"

// Shots that can fly at once.
#define VOLLEY_MAX 8
// Shot speed in pixels per second.
#define VOLLEY_SPEED 260.0f
// Angle between neighboring shots in radians.
#define VOLLEY_GAP 0.25f
// Half the side of the player's hit box in pixels.
#define VOLLEY_BODY 8.0f

/**
 * @brief Every boss shot in flight
 */
typedef struct {
  proj_t shots[VOLLEY_MAX]; // Pool of projectiles.
} volley_t;

/**
 * @brief Remove every shot
 *
 * @param v volley
 * @return none
 */
void volley_init(volley_t *v);

/**
 * @brief Fire a fan of shots centered on a target
 *
 * @param v volley
 * @param from start point
 * @param at target point
 * @param count shots in the fan, extra ones are dropped when the pool is full
 * @return none
 */
void volley_fire(volley_t *v, Vector2 from, Vector2 at, int count);

/**
 * @brief Fly every shot against the player's box
 *
 * @param v volley
 * @param player player position
 * @param dt seconds
 * @return shots that hit in this update
 */
int volley_update(volley_t *v, Vector2 player, float dt);

#endif // VOLLEY_H
