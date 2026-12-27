/**
 * @file secrets_test.c
 * @brief Tests for the secrets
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

#include "secrets.h"
#include <assert.h>

/**
 * @brief Number of items behind the hidden door
 *
 * @param s secret
 * @return sum over all kinds
 */
static int items(const secret_t *s) {
  int n = 0;
  for (int k = 0; k < K_COUNT; ++k)
    n += s->gives[k];
  return n;
}

/**
 * @brief Levels one to five hide a closed room with something in it
 *
 * A room of 40 cells or more would mean that the search got out of the door.
 *
 * @param none
 * @return none
 */
static void test_rooms(void) {
  for (int i = 0; i < CAMPAIGN_COUNT - 1; ++i) {
    secret_t s;
    assert(secret_survey(i, &s) && s.line >= 0);
    assert(s.cells > 5 && s.cells < 40 && items(&s) >= 2);
  }
}

/**
 * @brief The last level has no secret, and the reader says so
 *
 * @param none
 * @return none
 */
static void test_none(void) {
  secret_t s;
  assert(secret_survey(CAMPAIGN_COUNT - 1, &s));
  assert(s.line == -1 && s.cells == 0 && items(&s) == 0);
}

/**
 * @brief The gatehouse, checked against its plan
 *
 * @param none
 * @return none
 */
static void test_gatehouse(void) {
  secret_t s;
  assert(secret_survey(0, &s));
  assert(s.door.x == 9.5f && s.door.y == 3.5f && s.cells == 10);
  assert(s.at.x == 8.5f && s.at.y == 3.5f && items(&s) == 3);
  assert(s.gives[K_ARMOR] == 1 && s.gives[K_BULLETS] == 1);
  assert(s.gives[K_SHELLS] == 1);
}

/**
 * @brief Every secret can be reached on every difficulty
 *
 * @param none
 * @return none
 */
static void test_reached(void) {
  for (int i = 0; i < 3 * (CAMPAIGN_COUNT - 1); ++i) {
    secret_run_t r = secret_play(i / 3, i % 3, false);
    assert(r.done && r.found_at > 0.0f);
  }
}

/**
 * @brief No level needs its secret, and the way leads past the hidden door
 *
 * @param none
 * @return none
 */
static void test_sealed(void) {
  for (int i = 0; i < CAMPAIGN_COUNT - 1; ++i) {
    secret_run_t r = secret_play(i, 1, true);
    assert(r.done && r.found_at < 0.0f);
    assert(r.closest < 4.0f && r.in_view > 1.0f);
  }
}

/**
 * @brief The finding of the chapter: no picture gives a secret away
 *
 * When this fails, somebody drew a hint. Update the chapter then.
 *
 * @param none
 * @return none
 */
static void test_no_hint(void) {
  for (int i = 0; i < CAMPAIGN_COUNT - 1; ++i) {
    secret_t s;
    assert(secret_survey(i, &s) && s.door_tile == s.wall_tile);
  }
}

int main(void) {
  test_rooms(), test_none(), test_gatehouse();
  test_reached(), test_sealed(), test_no_hint();
  return 0;
}
