/**
 * @file harness.c
 * @brief The map test harness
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

#include "harness.h"
#include "tiledmap.h"
#include "validate.h"
#include <stdio.h>

outcome_t map_outcome(const char *json) {
  static tiled_map_t m;
  report_t r;
  if (!tiled_load(&m, json))
    return OUTCOME_INVALID;
  validate_map(&m, &r);
  return report_ok(&r) ? OUTCOME_OK : OUTCOME_INVALID;
}

/**
 * @brief Run and report one case
 *
 * @param c case
 * @return true when it matched
 */
static bool run_one(const map_case_t *c) {
  bool ok = map_outcome(c->json) == c->expect;
  printf("%s %s\n", ok ? "ok  " : "FAIL", c->name);
  return ok;
}

results_t run_cases(const map_case_t *cases, int n) {
  results_t r = {0, 0};
  for (int i = 0; i < n; ++i) {
    bool ok = run_one(&cases[i]);
    r.passed += ok, r.failed += !ok;
  }
  return r;
}
