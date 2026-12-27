/**
 * @file player.h
 * @brief Header for the demo player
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

#ifndef PLAYER_H
#define PLAYER_H

#include "hud.h"

// Side of the player square in pixels.
#define PLAYER_SIZE 12.0f

/**
 * @brief The player: a place in the world and the values the HUD shows
 */
typedef struct {
  Vector2 pos;     // Top-left corner.
  status_t status; // Health, armor and ammo.
} player_t;

/**
 * @brief Start a player
 *
 * @param p player
 * @param pos starting corner
 * @return none
 */
void player_init(player_t *p, Vector2 pos);

/**
 * @brief Walk, staying inside the window
 *
 * @param p player
 * @param dir keys held, -1 to 1 per axis
 * @param dt seconds
 * @return none
 */
void player_move(player_t *p, Vector2 dir, float dt);

/**
 * @brief Lose health, never below zero
 *
 * @param p player
 * @param amount health lost
 * @return none
 */
void player_hurt(player_t *p, float amount);

/**
 * @brief Gain health up to the cap
 *
 * @param p player
 * @param amount health gained
 * @return none
 */
void player_heal(player_t *p, float amount);

/**
 * @brief Gain armor up to the cap
 *
 * @param p player
 * @param amount armor gained
 * @return none
 */
void player_add_armor(player_t *p, float amount);

/**
 * @brief Gain shells up to the cap
 *
 * @param p player
 * @param shells shells gained
 * @return none
 */
void player_add_ammo(player_t *p, int shells);

#endif // PLAYER_H
