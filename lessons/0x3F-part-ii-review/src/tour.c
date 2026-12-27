/**
 * @file tour.c
 * @brief The mode switcher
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

#include "tour.h"

// Panel names by mode.
static const char *NAMES[TOUR_MODES] = {"shapes", "matrices", "particles",
                                        "text"};

void tour_init(tour_t *t) { t->mode = 0; }

void tour_next(tour_t *t) { t->mode = (t->mode + 1) % TOUR_MODES; }

void tour_prev(tour_t *t) { t->mode = (t->mode + TOUR_MODES - 1) % TOUR_MODES; }

const char *tour_name(const tour_t *t) {
  if (t->mode < 0 || t->mode >= TOUR_MODES)
    return "?";
  return NAMES[t->mode];
}
