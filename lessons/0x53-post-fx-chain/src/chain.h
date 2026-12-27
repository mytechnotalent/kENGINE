/**
 * @file chain.h
 * @brief Header for the ping-pong effect chain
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

#ifndef CHAIN_H
#define CHAIN_H

#include <stdbool.h>

// Maximum passes in one chain.
#define CHAIN_MAX 8

/**
 * @brief One effect pass
 */
typedef struct {
  int effect; // Effect id, usually a shader index.
  bool on;    // Enabled.
} chain_step_t;

/**
 * @brief Ping-pong chain state
 */
typedef struct {
  chain_step_t steps[CHAIN_MAX]; // Passes in order.
  int count;                     // Steps added.
  int src;                       // Target holding the image.
  int dst;                       // Target to write.
} chain_t;

/**
 * @brief Callback run for each enabled pass
 */
typedef void (*chain_pass_fn)(int effect, int from, int to, void *user);

/**
 * @brief Start with the image in target 0
 *
 * @param c chain
 * @return none
 */
void chain_init(chain_t *c);

/**
 * @brief Append a pass
 *
 * @param c chain
 * @param s step
 * @return false when full
 */
bool chain_add(chain_t *c, chain_step_t s);

/**
 * @brief Enable or disable one pass
 *
 * @param c chain
 * @param i index
 * @return false when out of range
 */
bool chain_toggle(chain_t *c, int i);

/**
 * @brief Run the enabled passes, ping-ponging between targets
 *
 * @param c chain
 * @param fn callback per pass
 * @param user passed to the callback
 * @return number of passes run
 */
int chain_run(chain_t *c, chain_pass_fn fn, void *user);

#endif // CHAIN_H
