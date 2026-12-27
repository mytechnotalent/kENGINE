/**
 * @file testkit.h
 * @brief Header for the tiny test framework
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

#ifndef TESTKIT_H
#define TESTKIT_H

#include <stdbool.h>

// Maximum cases per suite.
#define TK_TESTS 32

/**
 * @brief One test case body
 */
typedef void (*tk_fn)(void);

/**
 * @brief One named case
 */
typedef struct {
  const char *name; // Case name.
  tk_fn fn;         // Case body.
} tk_case_t;

/**
 * @brief A suite of cases and its counters
 */
typedef struct {
  tk_case_t cases[TK_TESTS]; // Registered cases.
  int count;                 // Cases registered.
  int checks;                // Checks made.
  int failures;              // Failed checks.
} tk_t;

/**
 * @brief Reset a suite
 *
 * @param t suite
 * @return none
 */
void tk_init(tk_t *t);

/**
 * @brief Register a case
 *
 * @param t suite
 * @param name case name
 * @param fn case body
 * @return false when full or an argument is NULL
 */
bool tk_add(tk_t *t, const char *name, tk_fn fn);

/**
 * @brief Record one check inside a running case
 *
 * Outside tk_run it does nothing.
 *
 * @param cond condition that must hold
 * @param what description printed on failure
 * @return none
 */
void tk_check(bool cond, const char *what);

/**
 * @brief Run every case, printing one line each
 *
 * @param t suite
 * @return number of failed checks
 */
int tk_run(tk_t *t);

#endif // TESTKIT_H
