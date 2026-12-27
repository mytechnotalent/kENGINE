/**
 * @file dyn.h
 * @brief Header for the dynamic resolution controller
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

#ifndef DYN_H
#define DYN_H

// Smallest default scale.
#define DYN_MIN 0.5f
// Largest default scale.
#define DYN_MAX 1.0f

/**
 * @brief Dynamic resolution state
 */
typedef struct {
  float scale;     // Current scale, min..max.
  float target_ms; // Frame budget in milliseconds.
  float min, max;  // Scale limits.
} dyn_t;

/**
 * @brief Start at full scale
 *
 * @param d state
 * @param target_ms frame budget
 * @param min smallest scale
 * @param max largest scale
 * @return none
 */
void dyn_init(dyn_t *d, float target_ms, float min, float max);

/**
 * @brief Adjust the scale from a measured frame time
 *
 * Shrinks when over budget, grows when well under it, and holds in between.
 *
 * @param d state
 * @param frame_ms measured frame time
 * @return the new scale
 */
float dyn_update(dyn_t *d, float frame_ms);

/**
 * @brief Scale a dimension, rounding and keeping it usable
 *
 * @param full full-resolution size
 * @param scale 0..1
 * @return scaled size, at least 16
 */
int dyn_size(int full, float scale);

#endif // DYN_H
