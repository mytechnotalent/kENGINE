/**
 * @file tooling.h
 * @brief The whole content pipeline behind one owner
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

#ifndef TOOLING_H
#define TOOLING_H

#include "content.h"
#include "pack.h"
#include "reload.h"
#include "validate.h"
#include <stdbool.h>

/**
 * @brief Content tooling state
 */
typedef struct {
  pack_t bundle;            // Package that holds the content text.
  content_table_t table;    // Loaded table.
  validate_result_t result; // Validation result of the table in use.
  reload_state_t reload;    // Which version is in use.
} tooling_t;

/**
 * @brief Start with nothing loaded, which is not ready
 *
 * @param t state
 * @return none
 */
void tooling_init(tooling_t *t);

/**
 * @brief Build everything from text, forgetting what was loaded before
 *
 * @param t state
 * @param text content text
 * @return true on success
 */
bool tooling_build(tooling_t *t, const char *text);

/**
 * @brief Send a changed text through the pipeline, keeping the old content on
 * any error
 *
 * @param t state
 * @param text content text
 * @param version version of the text, not 0
 * @return true when the content was replaced
 */
bool tooling_update(tooling_t *t, const char *text, unsigned version);

/**
 * @brief Whether checked content is loaded
 *
 * @param t state
 * @return true when ready
 */
bool tooling_ready(const tooling_t *t);

/**
 * @brief Why the last text was accepted or refused
 *
 * @param t state
 * @return message, "ok" when it was accepted
 */
const char *tooling_error(const tooling_t *t);

#endif // TOOLING_H
