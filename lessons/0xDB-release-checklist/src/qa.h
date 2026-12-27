/**
 * @file qa.h
 * @brief Header for the quality checklist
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

#ifndef QA_H
#define QA_H

#include "sim.h"

// Longest explanation of a result, with its ending zero.
#define QA_NOTE 96

/**
 * @brief A rule that is tried on every map of the campaign
 */
typedef bool (*qa_rule_fn)(const sim_t *s);

/**
 * @brief A check that runs once and explains its result
 */
typedef bool (*qa_run_fn)(char *note);

/**
 * @brief One line of the checklist, with either a rule or a run
 */
typedef struct {
  const char *name; // What must be true.
  qa_rule_fn rule;  // Tried on every map, or NULL.
  qa_run_fn run;    // Run once, or NULL.
} qa_item_t;

/**
 * @brief Number of lines on the checklist
 *
 * @param none
 * @return count
 */
int qa_count(void);

/**
 * @brief One line of the checklist
 *
 * @param i line, 0 to qa_count() - 1
 * @return line
 */
const qa_item_t *qa_item(int i);

/**
 * @brief Check one line on the real game
 *
 * @param item line
 * @param note receives QA_NOTE bytes at most: numbers, or the reason
 * @return true when it passes
 */
bool qa_check(const qa_item_t *item, char *note);

/**
 * @brief Whether every file in a list exists and is not empty
 *
 * @param files paths
 * @param count number of paths
 * @param note receives the number of files, or the first missing one
 * @return true when all are there
 */
bool qa_files(const char *const *files, int count, char *note);

#endif // QA_H
