/**
 * @file load.h
 * @brief Header for loading a run safely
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

#ifndef LOAD_H
#define LOAD_H

#include "save.h"

// Highest level number: ten levels and the boss level.
#define LOAD_LEVEL_MAX 11
// Most lives a run can have, the same cap as LIVES_MAX in 0x95.
#define LOAD_LIVES_MAX 9

/**
 * @brief Result of a load attempt
 */
typedef enum {
  LOAD_OK,      // Loaded successfully.
  LOAD_MISSING, // There is no file.
  LOAD_BAD,     // The file is damaged or its values make no sense.
} load_status_t;

/**
 * @brief Load and validate a save
 *
 * @param out receives the data, unchanged unless LOAD_OK
 * @param path file path
 * @return status
 */
load_status_t load_game(save_t *out, const char *path);

/**
 * @brief Message for a status
 *
 * @param s status
 * @return text for the player
 */
const char *load_status_name(load_status_t s);

/**
 * @brief Values of a fresh run
 *
 * @param out receives the data
 * @return none
 */
void load_defaults(save_t *out);

#endif // LOAD_H
