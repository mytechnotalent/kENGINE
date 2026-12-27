/**
 * @file settings.c
 * @brief Settings read from a small text file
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

#include "settings.h"
#include <math.h>
#include <stdio.h>

// The file's shape: two decimal numbers and three color parts.
#define FORMAT "speed = %f size = %f color = %hhu %hhu %hhu"

/**
 * @brief Pull a value into a range
 *
 * @param v value, may be NaN
 * @param lo smallest result
 * @param hi largest result
 * @return value inside the range, lo for NaN
 */
static float limit(float v, float lo, float hi) {
  return fminf(fmaxf(v, lo), hi);
}

/**
 * @brief Read the five numbers of a settings file
 *
 * @param s receives the numbers
 * @param text file contents
 * @return true when all five were there
 */
static bool scan(settings_t *s, const char *text) {
  return sscanf(text, FORMAT, &s->speed, &s->size, &s->color.r, &s->color.g,
                &s->color.b) == 5;
}

bool settings_parse(settings_t *s, const char *text) {
  settings_t n = {.color.a = 255};
  if (!scan(&n, text))
    return false;
  n.speed = limit(n.speed, SPEED_MIN, SPEED_MAX);
  n.size = limit(n.size, SIZE_MIN, SIZE_MAX), *s = n;
  return true;
}
