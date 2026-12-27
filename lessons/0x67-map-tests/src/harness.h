/**
 * @file harness.h
 * @brief Header for the map test harness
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

#ifndef HARNESS_H
#define HARNESS_H

// Maximum cases in one table.
#define CASE_MAX 8

/**
 * @brief What a map is expected to do
 */
typedef enum {
  OUTCOME_OK,      // Loads and validates clean.
  OUTCOME_INVALID, // Fails to load or has issues.
  OUTCOME_COUNT,   // Number of outcomes.
} outcome_t;

/**
 * @brief One map fixture
 */
typedef struct {
  const char *name; // Display name.
  const char *json; // Map text.
  outcome_t expect; // Expected outcome.
} map_case_t;

/**
 * @brief Counts from one run
 */
typedef struct {
  int passed; // Cases matching their expectation.
  int failed; // Cases that did not.
} results_t;

/**
 * @brief Classify a map text through the loader and validator
 *
 * @param json map text
 * @return OK when it loads and validates clean, otherwise INVALID
 */
outcome_t map_outcome(const char *json);

/**
 * @brief Run a table of cases, printing one line each
 *
 * @param cases fixtures
 * @param n count
 * @return pass and fail counts
 */
results_t run_cases(const map_case_t *cases, int n);

#endif // HARNESS_H
