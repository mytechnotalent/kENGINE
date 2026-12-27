/**
 * @file inputbuf_test.c
 * @brief Tests for the input buffer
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "inputbuf.h"
#include <assert.h>

// Action ids.
#define JUMP 1
#define FIRE 2
// Lifetimes.
#define SHORT 0.05f
#define LONG 0.2f

/**
 * @brief A new buffer is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  inputbuf_t b;
  buf_init(&b);
  assert(b.count == 0 && !buf_has(&b, JUMP));
}

/**
 * @brief Presses are recorded and validated
 *
 * @param none
 * @return none
 */
static void test_push(void) {
  inputbuf_t b;
  buf_init(&b);
  assert(buf_push(&b, JUMP, LONG));
  assert(buf_has(&b, JUMP) && !buf_has(&b, FIRE));
  assert(!buf_push(&b, -1, LONG));
  assert(!buf_push(&b, FIRE, 0.0f));
}

/**
 * @brief Items expire after their lifetime
 *
 * @param none
 * @return none
 */
static void test_age(void) {
  inputbuf_t b;
  buf_init(&b);
  buf_push(&b, JUMP, SHORT);
  buf_age(&b, 0.02f);
  assert(buf_has(&b, JUMP));
}

/**
 * @brief An item disappears once its lifetime is spent
 *
 * @param none
 * @return none
 */
static void test_age_expires(void) {
  inputbuf_t b;
  buf_init(&b);
  buf_push(&b, JUMP, SHORT);
  buf_age(&b, 0.07f);
  assert(!buf_has(&b, JUMP) && b.count == 0);
}

/**
 * @brief A newer short press expires before an older long one
 *
 * @param none
 * @return none
 */
static void test_mixed(void) {
  inputbuf_t b;
  buf_init(&b);
  buf_push(&b, JUMP, LONG);
  buf_push(&b, FIRE, SHORT);
  buf_age(&b, 0.1f);
  assert(buf_has(&b, JUMP) && !buf_has(&b, FIRE) && b.count == 1);
}

/**
 * @brief Consuming removes one and keeps the rest
 *
 * @param none
 * @return none
 */
static void test_consume(void) {
  inputbuf_t b;
  buf_init(&b);
  buf_push(&b, JUMP, LONG);
  buf_push(&b, FIRE, LONG);
  assert(buf_consume(&b, JUMP));
  assert(!buf_has(&b, JUMP) && buf_has(&b, FIRE));
}

/**
 * @brief Consuming is only possible once
 *
 * @param none
 * @return none
 */
static void test_consume_twice(void) {
  inputbuf_t b;
  buf_init(&b);
  buf_push(&b, JUMP, LONG);
  assert(buf_consume(&b, JUMP));
  assert(!buf_consume(&b, JUMP) && b.count == 0);
}

/**
 * @brief The buffer stops at capacity
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  inputbuf_t b;
  buf_init(&b);
  for (int i = 0; i < BUF_MAX; ++i)
    assert(buf_push(&b, JUMP, LONG));
  assert(!buf_push(&b, JUMP, LONG));
}

/**
 * @brief The newest remaining time is reported
 *
 * @param none
 * @return none
 */
static void test_time(void) {
  inputbuf_t b;
  buf_init(&b);
  assert(buf_time(&b, JUMP) == 0.0f);
  buf_push(&b, JUMP, SHORT), buf_push(&b, JUMP, LONG);
  assert(buf_time(&b, JUMP) == LONG);
}

int main(void) {
  test_init(), test_push();
  test_age(), test_age_expires(), test_mixed();
  test_consume(), test_consume_twice();
  test_full(), test_time();
  return 0;
}
