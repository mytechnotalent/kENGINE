/**
 * @file soak.h
 * @brief Header for the soak test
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

#ifndef SOAK_H
#define SOAK_H

#include "sim.h"

/**
 * @brief Hands that press random keys
 */
typedef struct {
  rng_t rng;     // Chance of the hands, not of the game.
  cmd_t command; // Keys held now.
  int left;      // Steps until other keys are pressed.
} hands_t;

/**
 * @brief Start with the same hands for the same seed
 *
 * @param h hands
 * @param seed start of the random numbers
 * @return none
 */
void soak_hands(hands_t *h, unsigned seed);

/**
 * @brief Command of the next step
 *
 * @param h hands
 * @return command, held for up to a second before it changes
 */
cmd_t soak_command(hands_t *h);

/**
 * @brief Look for something that must never happen
 *
 * @param s simulation after a step
 * @return text that names the broken rule, NULL when all is well
 */
const char *soak_broken(const sim_t *s);

#endif // SOAK_H
