/**
 * @file reload.c
 * @brief The reload animation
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

#include "reload.h"
#include <math.h>

// Pi for the dip curve.
#define PI 3.14159265358979323846f

/**
 * @brief Clamp a value to 0..1
 *
 * @param v value
 * @return clamped value
 */
static float clamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

/**
 * @brief Stage for a progress
 *
 * @param p progress 0..1
 * @return stage
 */
static reload_stage_t stage_of(float p) {
  if (p < RELOAD_INSERT)
    return RELOAD_DOWN;
  return p < RELOAD_UP ? RELOAD_SWAP : RELOAD_RISE;
}

void reload_pose(float progress, reload_pose_t *out) {
  float p = clamp01(progress);
  out->stage = stage_of(p);
  out->frame = (int)(p * (float)RELOAD_FRAMES);
  if (out->frame >= RELOAD_FRAMES)
    out->frame = RELOAD_FRAMES - 1;
  out->dip = sinf(p * PI) * RELOAD_DIP;
}
