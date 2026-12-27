/**
 * @file pipeline_doc_test.c
 * @brief Tests for content pipeline documentation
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

#include "content.h"
#include "content_load.h"
#include "pipeline_doc.h"
#include "validate.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Report counts rows and kinds
 *
 * @param none
 * @return none
 */
static void test_report(void) {
  content_table_t t;
  content_init(&t);
  content_load_text(&t, "weapon sword 5\nenemy slime 10\nlevel dungeon 8\n");
  validate_result_t r = content_validate(&t);
  pipeline_report_t rep = pipeline_report(&t, &r);
  assert(rep.loaded == 3 && rep.valid == 1 && rep.weapons == 1);
}

/**
 * @brief Step names are stable
 *
 * @param none
 * @return none
 */
static void test_steps(void) {
  assert(pipeline_step_count() == 4);
  assert(strcmp(pipeline_step_name(0), "load") == 0);
  assert(strcmp(pipeline_step_name(3), "bundle") == 0);
}

/**
 * @brief A good text goes through all four steps
 *
 * @param none
 * @return none
 */
static void test_run(void) {
  content_table_t t;
  const char *text = "item medkit 25\nweapon pistol 12\nenemy imp 30\n";
  pipeline_report_t r = pipeline_run(&t, text);
  assert(r.done[0] && r.done[1] && r.done[2] && r.done[3]);
  assert(r.converted == 2 && r.bytes == 6 + 5 + 11 + strlen(text));
}

/**
 * @brief A bad line stops the pipeline at the first step
 *
 * @param none
 * @return none
 */
static void test_bad_line(void) {
  content_table_t t;
  pipeline_report_t r = pipeline_run(&t, "item medkit 25\noops\n");
  assert(!r.done[0] && !r.done[1] && !r.done[2] && !r.done[3]);
  assert(r.loaded == 1 && r.bytes == 0);
}

/**
 * @brief A duplicate name stops it at the second step
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  content_table_t t;
  pipeline_report_t r = pipeline_run(&t, "item aa 1\nitem aa 1\n");
  assert(r.done[0] && !r.done[1] && !r.done[3]);
}

/**
 * @brief A weapon without damage stops it at the third step
 *
 * @param none
 * @return none
 */
static void test_unconverted(void) {
  content_table_t t;
  pipeline_report_t r = pipeline_run(&t, "weapon stick 0\n");
  assert(r.done[1] && !r.done[2] && !r.done[3] && r.bytes == 0);
}

int main(void) {
  test_report(), test_steps();
  test_run(), test_bad_line();
  test_invalid(), test_unconverted();
  return 0;
}
