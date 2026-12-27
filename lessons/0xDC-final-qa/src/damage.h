/**
 * @file damage.h
 * @brief Header for damaging save files on purpose
 * @author Kevin Thomas
 * @date December 26, 2026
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

#ifndef DAMAGE_H
#define DAMAGE_H

#include "savegame.h"

/**
 * @brief How the loader treated damaged files
 */
typedef struct {
  int refused;    // Files that were not loaded.
  int accepted;   // Files that were loaded.
  int impossible; // Loaded games that break a rule of the soak test.
} damage_t;

/**
 * @brief Damage a game many times and try to load it
 *
 * Every round changes one random bit. With repair the checksum is calculated
 * again, as somebody would do who edits a file by hand.
 *
 * @param f run
 * @param s simulation to save
 * @param rounds number of damaged files
 * @param repair true writes a matching checksum
 * @return counters
 */
damage_t damage_try(const flow_t *f, const sim_t *s, int rounds, bool repair);

#endif // DAMAGE_H
