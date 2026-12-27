/**
 * @file log_test.c
 * @brief Tests for the ring-buffer logger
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

#include "log.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Store n numbered messages
 *
 * @param n number of messages
 * @return none
 */
static void fill(int n) {
  char buf[LOG_MAX];
  for (int i = 0; i < n; ++i) {
    snprintf(buf, sizeof(buf), "m%d", i);
    log_add(SEV_INFO, buf);
  }
}

/**
 * @brief A new logger is empty at the info level
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  log_init();
  assert(log_count() == 0);
  assert(log_min() == SEV_INFO);
}

/**
 * @brief Stored text and level read back
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  log_init();
  assert(log_add(SEV_INFO, "hi"));
  assert(log_at(0)->level == SEV_INFO);
  assert(strcmp(log_at(0)->text, "hi") == 0);
}

/**
 * @brief Messages below the minimum are refused
 *
 * @param none
 * @return none
 */
static void test_filter(void) {
  log_init();
  log_set_min(SEV_WARN);
  assert(!log_add(SEV_INFO, "a"));
  assert(log_add(SEV_WARN, "b"));
  assert(log_count() == 1);
}

/**
 * @brief The ring keeps the newest LOG_LINES messages
 *
 * @param none
 * @return none
 */
static void test_ring(void) {
  log_init();
  fill(LOG_LINES + 36);
  assert(log_count() == LOG_LINES);
  assert(strcmp(log_at(0)->text, "m36") == 0);
  assert(strcmp(log_at(LOG_LINES - 1)->text, "m99") == 0);
}

/**
 * @brief Out-of-range indices return NULL
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  log_init();
  assert(log_at(-1) == NULL);
  assert(log_at(0) == NULL);
  log_add(SEV_INFO, "x");
  assert(log_at(1) == NULL);
}

/**
 * @brief Long messages are truncated and terminated
 *
 * @param none
 * @return none
 */
static void test_truncate(void) {
  log_init();
  char big[LOG_MAX * 2];
  memset(big, 'x', sizeof(big) - 1);
  big[sizeof(big) - 1] = '\0';
  log_add(SEV_INFO, big);
  assert(strlen(log_at(0)->text) == LOG_MAX - 1);
}

/**
 * @brief Clear empties the logger
 *
 * @param none
 * @return none
 */
static void test_clear(void) {
  log_init();
  log_add(SEV_INFO, "x");
  log_clear();
  assert(log_count() == 0);
}

int main(void) {
  test_init(), test_add(), test_filter();
  test_ring(), test_bounds(), test_truncate(), test_clear();
  return 0;
}
