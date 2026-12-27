/**
 * @file sequence_test.c
 * @brief Tests for timed action sequences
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

#include "sequence.h"
#include <assert.h>

// Output buffer.
static int out[SEQ_MAX];

/**
 * @brief A running sequence with two delayed steps
 *
 * @param s sequence
 * @return none
 */
static void running(sequence_t *s) {
  seq_init(s);
  seq_add(s, 10, 0.2f), seq_add(s, 11, 0.3f);
  seq_start(s);
}

/**
 * @brief The first step waits for its delay
 *
 * @param none
 * @return none
 */
static void test_delays(void) {
  sequence_t s;
  running(&s);
  assert(seq_update(&s, 0.1f, out, SEQ_MAX) == 0);
}

/**
 * @brief The first step fires once its delay has passed
 *
 * @param none
 * @return none
 */
static void test_first_step(void) {
  sequence_t s;
  running(&s);
  seq_update(&s, 0.1f, out, SEQ_MAX);
  assert(seq_update(&s, 0.15f, out, SEQ_MAX) == 1);
  assert(out[0] == 10);
}

/**
 * @brief A running sequence of three quick steps
 *
 * @param s sequence
 * @return none
 */
static void three_steps(sequence_t *s) {
  seq_init(s);
  seq_add(s, 0, 0.1f), seq_add(s, 1, 0.1f), seq_add(s, 2, 0.1f);
  seq_start(s);
}

/**
 * @brief A large dt runs several steps at once
 *
 * @param none
 * @return none
 */
static void test_catch_up(void) {
  sequence_t s;
  three_steps(&s);
  assert(seq_update(&s, 0.35f, out, SEQ_MAX) == 3);
}

/**
 * @brief Caught-up steps come out in order and end the run
 *
 * @param none
 * @return none
 */
static void test_catch_up_order(void) {
  sequence_t s;
  three_steps(&s);
  seq_update(&s, 0.35f, out, SEQ_MAX);
  assert(out[0] == 0 && out[1] == 1 && out[2] == 2);
  assert(!seq_running(&s));
}

/**
 * @brief A running sequence of two instant steps
 *
 * @param s sequence
 * @return none
 */
static void two_instant(sequence_t *s) {
  seq_init(s);
  seq_add(s, 0, 0.0f), seq_add(s, 1, 0.0f);
  seq_start(s);
}

/**
 * @brief The output cap limits one call
 *
 * @param none
 * @return none
 */
static void test_cap(void) {
  sequence_t s;
  two_instant(&s);
  assert(seq_update(&s, 0.1f, out, 1) == 1);
}

/**
 * @brief The capped step comes next call
 *
 * @param none
 * @return none
 */
static void test_cap_resumes(void) {
  sequence_t s;
  two_instant(&s);
  seq_update(&s, 0.1f, out, 1);
  assert(seq_update(&s, 0.0f, out, SEQ_MAX) == 1);
  assert(out[0] == 1);
}

/**
 * @brief Restarting begins from the first step again
 *
 * @param none
 * @return none
 */
static void test_restart(void) {
  sequence_t s;
  seq_init(&s);
  seq_add(&s, 5, 0.0f);
  seq_start(&s);
  seq_update(&s, 0.1f, out, SEQ_MAX);
  assert(seq_start(&s) && seq_update(&s, 0.1f, out, SEQ_MAX) == 1);
}

/**
 * @brief Empty sequences cannot start and bad steps are refused
 *
 * @param none
 * @return none
 */
static void test_guards(void) {
  sequence_t s;
  seq_init(&s);
  assert(!seq_start(&s));
  assert(!seq_add(&s, -1, 0.0f));
}

/**
 * @brief A full sequence refuses more steps
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  sequence_t s;
  seq_init(&s);
  for (int i = 0; i < SEQ_MAX; ++i)
    assert(seq_add(&s, i, 0.0f));
  assert(!seq_add(&s, 9, 0.0f));
}

int main(void) {
  test_delays(), test_first_step();
  test_catch_up(), test_catch_up_order();
  test_cap(), test_cap_resumes();
  test_restart(), test_guards(), test_full();
  return 0;
}
