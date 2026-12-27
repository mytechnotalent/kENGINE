/**
 * @file options.c
 * @brief Game options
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

#include "options.h"

// Limits for the options.
#define VOL_MIN 0.0f
#define VOL_MAX 1.0f
#define SEN_MIN 0.0f
#define SEN_MAX 2.0f
#define DIFF_MIN 0
#define DIFF_MAX 2

/**
 * @brief Clamp a float to a range
 *
 * @param v value
 * @param lo low
 * @param hi high
 * @return clamped value
 */
static float clampf(float v, float lo, float hi) {
  if (v < lo)
    return lo;
  if (v > hi)
    return hi;
  return v;
}

/**
 * @brief Clamp an int to a range
 *
 * @param v value
 * @param lo low
 * @param hi high
 * @return clamped value
 */
static int clampi(int v, int lo, int hi) {
  if (v < lo)
    return lo;
  if (v > hi)
    return hi;
  return v;
}

void options_init(options_t *o) {
  o->volume = 1.0f;
  o->sensitivity = 1.0f;
  o->difficulty = 1;
  o->fullscreen = false;
}

void options_set_volume(options_t *o, float v) {
  o->volume = clampf(v, VOL_MIN, VOL_MAX);
}

void options_set_sensitivity(options_t *o, float v) {
  o->sensitivity = clampf(v, SEN_MIN, SEN_MAX);
}

void options_set_difficulty(options_t *o, int v) {
  o->difficulty = clampi(v, DIFF_MIN, DIFF_MAX);
}

void options_next_difficulty(options_t *o) {
  o->difficulty = o->difficulty >= DIFF_MAX ? DIFF_MIN : o->difficulty + 1;
}

void options_toggle_fullscreen(options_t *o) { o->fullscreen = !o->fullscreen; }

float options_volume(const options_t *o) { return o->volume; }

float options_sensitivity(const options_t *o) { return o->sensitivity; }

int options_difficulty(const options_t *o) { return o->difficulty; }

bool options_fullscreen(const options_t *o) { return o->fullscreen; }
