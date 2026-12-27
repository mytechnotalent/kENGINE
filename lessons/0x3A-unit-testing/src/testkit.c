/**
 * @file testkit.c
 * @brief The tiny test framework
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

#include "testkit.h"
#include <stdio.h>

// Suite currently running, NULL outside tk_run.
static tk_t *running;

void tk_init(tk_t *t) {
  t->count = 0;
  t->checks = 0;
  t->failures = 0;
}

bool tk_add(tk_t *t, const char *name, tk_fn fn) {
  if (t->count >= TK_TESTS || name == NULL || fn == NULL)
    return false;
  t->cases[t->count++] = (tk_case_t){name, fn};
  return true;
}

void tk_check(bool cond, const char *what) {
  if (running == NULL)
    return;
  ++running->checks;
  running->failures += !cond;
  if (!cond)
    printf("  check failed: %s\n", what);
}

/**
 * @brief Run and report one case
 *
 * @param t suite
 * @param c case
 * @return none
 */
static void run_case(tk_t *t, const tk_case_t *c) {
  int before = t->failures;
  c->fn();
  printf("%s %s\n", t->failures == before ? "ok  " : "FAIL", c->name);
}

int tk_run(tk_t *t) {
  running = t;
  for (int i = 0; i < t->count; ++i)
    run_case(t, &t->cases[i]);
  running = NULL;
  return t->failures;
}
