/**
 * @file player.h
 * @brief Header for sound playback requests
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

#include "loader.h"
#include "soundfx.h"
#include <stdbool.h>

/**
 * @brief Sound playback state
 */
typedef struct {
  int plays[SFX_MAX]; // Play count per slot.
  int count;          // Number of slots tracked.
} sfx_player_t;

/**
 * @brief Start a player for a manifest
 *
 * @param p player
 * @param m manifest
 * @return none
 */
void player_init(sfx_player_t *p, const sfx_manifest_t *m);

/**
 * @brief Request a sound by name
 *
 * @param p player
 * @param m manifest
 * @param l loader
 * @param name slot name
 * @return true when accepted
 */
bool player_play(sfx_player_t *p, const sfx_manifest_t *m,
                 const sfx_loader_t *l, const char *name);

/**
 * @brief Play count for a slot
 *
 * @param p player
 * @param index slot index
 * @return count
 */
int player_plays(const sfx_player_t *p, int index);

/**
 * @brief Total play requests accepted
 *
 * @param p player
 * @return count
 */
int player_total(const sfx_player_t *p);

#endif // PLAYER_H
