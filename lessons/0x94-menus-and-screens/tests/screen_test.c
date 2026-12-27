/**
 * @file screen_test.c
 * @brief Tests for the screen stack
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

#include "screen.h"
#include <assert.h>

/**
 * @brief Init starts on the title screen
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  screens_t s;
  screen_init(&s);
  assert(screen_top(&s) == SCREEN_TITLE && s.depth == 1);
}

/**
 * @brief Pushing adds a screen on top
 *
 * @param none
 * @return none
 */
static void test_push(void) {
  screens_t s;
  screen_init(&s);
  assert(screen_push(&s, SCREEN_PLAY));
  assert(screen_top(&s) == SCREEN_PLAY && s.depth == 2);
}

/**
 * @brief Popping removes the top screen
 *
 * @param none
 * @return none
 */
static void test_pop(void) {
  screens_t s;
  screen_init(&s);
  screen_push(&s, SCREEN_PLAY);
  assert(screen_pop(&s));
  assert(screen_top(&s) == SCREEN_TITLE && s.depth == 1);
}

/**
 * @brief The title screen cannot be popped
 *
 * @param none
 * @return none
 */
static void test_pop_floor(void) {
  screens_t s;
  screen_init(&s);
  assert(!screen_pop(&s));
  assert(screen_top(&s) == SCREEN_TITLE);
}

/**
 * @brief Replacing changes the top without changing depth
 *
 * @param none
 * @return none
 */
static void test_replace(void) {
  screens_t s;
  screen_init(&s);
  screen_push(&s, SCREEN_PLAY);
  assert(screen_replace(&s, SCREEN_PAUSE));
  assert(screen_top(&s) == SCREEN_PAUSE && s.depth == 2);
}

/**
 * @brief Replacing an empty stack fails
 *
 * @param none
 * @return none
 */
static void test_replace_empty(void) {
  screens_t s = {0};
  assert(!screen_replace(&s, SCREEN_PLAY));
}

/**
 * @brief A full stack refuses more screens
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  screens_t s;
  screen_init(&s);
  for (int i = 1; i < SCREEN_MAX; ++i)
    assert(screen_push(&s, SCREEN_PLAY));
  assert(!screen_push(&s, SCREEN_PLAY));
}

/**
 * @brief Invalid kinds are refused
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  screens_t s;
  screen_init(&s);
  assert(!screen_push(&s, SCREEN_COUNT));
  assert(!screen_replace(&s, -1));
}

/**
 * @brief A pushed screen is found on the stack
 *
 * @param none
 * @return none
 */
static void test_has(void) {
  screens_t s;
  screen_init(&s);
  screen_push(&s, SCREEN_PLAY);
  assert(screen_has(&s, SCREEN_PLAY));
  assert(screen_has(&s, SCREEN_TITLE));
  assert(!screen_has(&s, SCREEN_PAUSE));
}

/**
 * @brief Enter, pause and quit to the title once
 *
 * @param s screens
 * @return none
 */
static void quit_cycle(screens_t *s) {
  assert(screen_replace(s, SCREEN_PLAY) && screen_push(s, SCREEN_PAUSE));
  screen_home(s);
  assert(s->depth == 1 && !screen_has(s, SCREEN_PLAY));
}

/**
 * @brief Quitting from pause empties the stack, however often it happens
 *
 * @param none
 * @return none
 */
static void test_quit_cycles(void) {
  screens_t s;
  screen_init(&s);
  for (int i = 0; i < 20; ++i)
    quit_cycle(&s);
}

/**
 * @brief The screen under a pause is the one that was paused
 *
 * @param none
 * @return none
 */
static void test_below(void) {
  screens_t s;
  screen_init(&s);
  assert(screen_below(&s) == SCREEN_COUNT);
  screen_replace(&s, SCREEN_PLAY), screen_push(&s, SCREEN_PAUSE);
  assert(screen_below(&s) == SCREEN_PLAY);
}

int main(void) {
  test_quit_cycles(), test_below();
  test_init(), test_push();
  test_pop(), test_pop_floor();
  test_replace(), test_replace_empty();
  test_full(), test_invalid(), test_has();
  return 0;
}
