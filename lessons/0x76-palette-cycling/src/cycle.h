/**
 * @file cycle.h
 * @brief Header for palette cycling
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef CYCLE_H
#define CYCLE_H

#include <stdbool.h>

// Maximum animated ranges.
#define CYCLE_MAX 4
// Longest range, a whole 256-color palette.
#define CYCLE_LONG 256

/**
 * @brief One animated palette range
 */
typedef struct {
  int start;   // First entry.
  int len;     // Entries in the cycle, 2 to CYCLE_LONG.
  float speed; // Entries per second.
} cycle_t;

/**
 * @brief A set of animated ranges
 */
typedef struct {
  cycle_t ranges[CYCLE_MAX]; // Ranges.
  int count;                 // Ranges defined.
} cycles_t;

/**
 * @brief Empty the set
 *
 * @param c cycles
 * @return none
 */
void cycles_init(cycles_t *c);

/**
 * @brief Add one animated range
 *
 * @param c cycles
 * @param start first entry
 * @param len entries, at least 2
 * @param speed entries per second, may be negative
 * @return false when full or invalid
 */
bool cycles_add(cycles_t *c, int start, int len, float speed);

/**
 * @brief Rotate every range by the time elapsed
 *
 * Apply to a copy of the base palette, not repeatedly to the same one.
 *
 * @param pal RGBA palette, modified
 * @param n entries
 * @param c cycles
 * @param time seconds since the animation started
 * @return none
 */
void cycles_apply(unsigned char *pal, int n, const cycles_t *c, float time);

#endif // CYCLE_H
