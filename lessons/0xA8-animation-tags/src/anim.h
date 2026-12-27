/**
 * @file anim.h
 * @brief An animation player for sheet tags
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

#ifndef ANIM_H
#define ANIM_H

#include "sheet.h"
#include <stdbool.h>

/**
 * @brief An animation player
 */
typedef struct {
  const sheet_t *sheet; // Source sheet.
  int tag;              // Tag index.
  float time;           // Elapsed time.
  bool playing;         // Playing flag.
} anim_t;

/**
 * @brief Start an animation
 *
 * @param a anim
 * @param s sheet
 * @param tag tag index
 * @return none
 */
void anim_init(anim_t *a, const sheet_t *s, int tag);

/**
 * @brief Play the animation
 *
 * @param a anim
 * @return none
 */
void anim_play(anim_t *a);

/**
 * @brief Stop the animation
 *
 * @param a anim
 * @return none
 */
void anim_stop(anim_t *a);

/**
 * @brief Advance time, stopping a one-shot tag on its last frame
 *
 * @param a anim
 * @param dt seconds
 * @return none
 */
void anim_update(anim_t *a, float dt);

/**
 * @brief How long a tag lasts
 *
 * @param s sheet, may be NULL
 * @param tag tag index
 * @return seconds for one pass, or 0 when the tag cannot play
 */
float anim_length(const sheet_t *s, int tag);

/**
 * @brief Current frame
 *
 * @param a anim
 * @return frame index
 */
int anim_frame(const anim_t *a);

/**
 * @brief Whether it is playing
 *
 * @param a anim
 * @return true when playing
 */
bool anim_playing(const anim_t *a);

#endif // ANIM_H
