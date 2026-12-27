/**
 * @file diff.h
 * @brief Header for difficulty settings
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

#ifndef DIFF_H
#define DIFF_H

#include <stdbool.h>

/**
 * @brief Difficulty levels
 */
typedef enum {
  DIFF_EASY,   // Forgiving.
  DIFF_NORMAL, // Default.
  DIFF_HARD,   // Punishing.
  DIFF_COUNT,  // Number of levels.
} diff_t;

/**
 * @brief Multipliers for one level
 */
typedef struct {
  float enemy_hp;     // Enemy health scale.
  float enemy_speed;  // Enemy speed scale.
  float enemy_damage; // Enemy damage scale.
  float player_hp;    // Player health scale.
  float ammo;         // Ammo pickup scale.
  int lives;          // Starting lives.
} diff_stats_t;

/**
 * @brief The current difficulty
 */
typedef struct {
  diff_t level; // Selected level.
} difficulty_t;

/**
 * @brief The stats table for all levels
 */
extern const diff_stats_t DIFF_STATS[DIFF_COUNT];

/**
 * @brief Start at normal
 *
 * @param d difficulty
 * @return none
 */
void diff_init(difficulty_t *d);

/**
 * @brief Set the level, clamped to the valid range
 *
 * @param d difficulty
 * @param level level
 * @return none
 */
void diff_set(difficulty_t *d, diff_t level);

/**
 * @brief Selected level
 *
 * @param d difficulty
 * @return level
 */
diff_t diff_level(const difficulty_t *d);

/**
 * @brief Stats for the selected level
 *
 * @param d difficulty
 * @return stats
 */
const diff_stats_t *diff_stats(const difficulty_t *d);

/**
 * @brief Name of a level
 *
 * @param level level, clamped to the valid range
 * @return name for menus
 */
const char *diff_name(diff_t level);

/**
 * @brief Cycle to the next level
 *
 * @param d difficulty
 * @return none
 */
void diff_next(difficulty_t *d);

#endif // DIFF_H
