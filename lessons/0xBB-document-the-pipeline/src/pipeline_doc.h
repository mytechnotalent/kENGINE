/**
 * @file pipeline_doc.h
 * @brief A content pipeline that reports every step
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

#ifndef PIPELINE_DOC_H
#define PIPELINE_DOC_H

#include "content.h"
#include "validate.h"
#include <stdbool.h>
#include <stddef.h>

// Number of pipeline steps.
#define PIPELINE_STEPS 4

/**
 * @brief Pipeline report
 */
typedef struct {
  bool done[PIPELINE_STEPS]; // Whether each step ran and passed.
  int loaded;                // Rows loaded.
  int valid;                 // 1 when valid.
  int items;                 // Item count.
  int enemies;               // Enemy count.
  int weapons;               // Weapon count.
  int levels;                // Level count.
  int converted;             // Rows turned into typed definitions.
  size_t bytes;              // Size of the bundle in bytes.
} pipeline_report_t;

/**
 * @brief Count what a table holds
 *
 * @param t table
 * @param r validation result
 * @return report with the counts, no step marked done
 */
pipeline_report_t pipeline_report(const content_table_t *t,
                                  const validate_result_t *r);

/**
 * @brief Run every step in order, stopping at the first failure
 *
 * @param t receives the table
 * @param text content text
 * @return report
 */
pipeline_report_t pipeline_run(content_table_t *t, const char *text);

/**
 * @brief Step name by index
 *
 * @param index index
 * @return name, or "unknown" when out of range
 */
const char *pipeline_step_name(int index);

/**
 * @brief Number of steps
 *
 * @param none
 * @return count
 */
int pipeline_step_count(void);

#endif // PIPELINE_DOC_H
