/**
 * @file chain.c
 * @brief The ping-pong effect chain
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

#include "chain.h"

void chain_init(chain_t *c) {
  c->count = 0;
  c->src = 0;
  c->dst = 1;
}

bool chain_add(chain_t *c, chain_step_t s) {
  if (c->count >= CHAIN_MAX)
    return false;
  c->steps[c->count++] = s;
  return true;
}

bool chain_toggle(chain_t *c, int i) {
  if (i < 0 || i >= c->count)
    return false;
  c->steps[i].on = !c->steps[i].on;
  return true;
}

/**
 * @brief Exchange the source and destination targets
 *
 * @param c chain
 * @return none
 */
static void swap(chain_t *c) {
  int t = c->src;
  c->src = c->dst, c->dst = t;
}

/**
 * @brief Run one step when enabled
 *
 * @param c chain
 * @param s step
 * @param fn callback
 * @param user passed to the callback
 * @return 1 when it ran, 0 otherwise
 */
static int run_one(chain_t *c, const chain_step_t *s, chain_pass_fn fn,
                   void *user) {
  if (!s->on)
    return 0;
  fn(s->effect, c->src, c->dst, user);
  swap(c);
  return 1;
}

int chain_run(chain_t *c, chain_pass_fn fn, void *user) {
  int passes = 0;
  c->src = 0, c->dst = 1;
  for (int i = 0; i < c->count; ++i)
    passes += run_one(c, &c->steps[i], fn, user);
  return passes;
}
