/**
 * @file diff.c
 * @brief Difficulty settings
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

#include "diff.h"

// Stats table: enemy_hp, enemy_speed, enemy_damage, player_hp, ammo, lives.
const diff_stats_t DIFF_STATS[DIFF_COUNT] = {
    {0.6f, 0.7f, 0.6f, 1.2f, 1.3f, 5},
    {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 3},
    {1.4f, 1.3f, 1.5f, 0.8f, 0.7f, 2},
};

void diff_init(difficulty_t *d) { d->level = DIFF_NORMAL; }

/**
 * @brief Clamp a level to the valid range
 *
 * @param level level
 * @return clamped level
 */
static diff_t clamp(diff_t level) {
  int v = (int)level;
  if (v < DIFF_EASY)
    return DIFF_EASY;
  if (v > DIFF_HARD)
    return DIFF_HARD;
  return level;
}

void diff_set(difficulty_t *d, diff_t level) { d->level = clamp(level); }

diff_t diff_level(const difficulty_t *d) { return d->level; }

const diff_stats_t *diff_stats(const difficulty_t *d) {
  return &DIFF_STATS[d->level];
}

const char *diff_name(diff_t level) {
  static const char *const NAMES[DIFF_COUNT] = {"Easy", "Normal", "Hard"};
  return NAMES[clamp(level)];
}

void diff_next(difficulty_t *d) {
  diff_t next = (diff_t)((d->level + 1) % DIFF_COUNT);
  diff_set(d, next);
}
