/**
 * @file options.h
 * @brief Header for game options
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

#ifndef OPTIONS_H
#define OPTIONS_H

#include <stdbool.h>

/**
 * @brief Game options
 */
typedef struct {
  float volume;      // Master volume.
  float sensitivity; // Mouse sensitivity.
  int difficulty;    // Difficulty level.
  bool fullscreen;   // Fullscreen flag.
} options_t;

/**
 * @brief Start with default options
 *
 * @param o options
 * @return none
 */
void options_init(options_t *o);

/**
 * @brief Set the master volume, clamped to 0..1
 *
 * @param o options
 * @param v volume
 * @return none
 */
void options_set_volume(options_t *o, float v);

/**
 * @brief Set the sensitivity, clamped to 0..2
 *
 * @param o options
 * @param v sensitivity
 * @return none
 */
void options_set_sensitivity(options_t *o, float v);

/**
 * @brief Set the difficulty, clamped to the valid range
 *
 * @param o options
 * @param v difficulty
 * @return none
 */
void options_set_difficulty(options_t *o, int v);

/**
 * @brief Pick the next difficulty, going from the last back to the first
 *
 * @param o options
 * @return none
 */
void options_next_difficulty(options_t *o);

/**
 * @brief Toggle fullscreen
 *
 * @param o options
 * @return none
 */
void options_toggle_fullscreen(options_t *o);

/**
 * @brief Master volume
 *
 * @param o options
 * @return volume
 */
float options_volume(const options_t *o);

/**
 * @brief Mouse sensitivity
 *
 * @param o options
 * @return sensitivity
 */
float options_sensitivity(const options_t *o);

/**
 * @brief Difficulty level
 *
 * @param o options
 * @return difficulty
 */
int options_difficulty(const options_t *o);

/**
 * @brief Fullscreen flag
 *
 * @param o options
 * @return true when fullscreen
 */
bool options_fullscreen(const options_t *o);

#endif // OPTIONS_H
