/**
 * @file anim.h
 * @brief Header for a looping frame animation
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

#ifndef ANIM_H
#define ANIM_H

/**
 * @brief One looping frame animation
 */
typedef struct {
  int frame;        // Current frame.
  int frame_count;  // Frames in the cycle.
  float frame_time; // Seconds per frame.
  float timer;      // Seconds spent in the current frame.
} anim_t;

/**
 * @brief Start a looping animation at frame 0
 *
 * @param a animation
 * @param frames number of frames, clamped to at least 1
 * @param frame_time seconds per frame, clamped above zero
 * @return none
 */
void anim_start(anim_t *a, int frames, float frame_time);

/**
 * @brief Advance an animation
 *
 * @param a animation
 * @param dt seconds since the last update, ignored when not positive
 * @return none
 */
void anim_update(anim_t *a, float dt);

#endif // ANIM_H
