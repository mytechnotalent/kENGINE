/**
 * @file match_test.c
 * @brief Headless tests for a match of Pong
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

#include "match.h"
#include "rules.h"
#include <assert.h>

// Frame time used by every case: 60 frames per second.
#define DT (1.0f / 60.0f)

// Match under test.
static match_t m;

/**
 * @brief Play some seconds with the player's paddle standing still
 *
 * @param seconds time to simulate
 * @return none
 */
static void idle(int seconds) {
  for (int i = 0; i < seconds * 60; ++i)
    match_step(&m, 0.0f, DT);
}

/**
 * @brief The match stops at the winning score and names the AI
 *
 * @param none
 * @return none
 */
static void test_ends(void) {
  match_reset(&m);
  assert(match_winner(&m) == 0);
  idle(300);
  assert(m.score_right == WIN_SCORE && m.score_left < WIN_SCORE);
  assert(match_winner(&m) == 2);
}

/**
 * @brief The player can win too, and a new match has no winner
 *
 * @param none
 * @return none
 */
static void test_player_wins(void) {
  match_reset(&m);
  m.score_left = WIN_SCORE - 1;
  m.ball = (Vector2){FIELD_W + BALL_R + 1.0f, 200.0f};
  match_step(&m, 0.0f, 0.0f);
  assert(match_winner(&m) == 1);
  match_reset(&m), assert(match_winner(&m) == 0);
}

/**
 * @brief A paddle hit turns the ball around and is reported
 *
 * @param none
 * @return none
 */
static void test_bounce(void) {
  match_reset(&m);
  m.ball = (Vector2){m.left.x + PADDLE_W + 4.0f, 225.0f};
  m.vel = (Vector2){-200.0f, 0.0f};
  match_step(&m, 0.0f, 0.0f);
  assert(m.vel.x > 209.0f && m.vel.x < 211.0f);
  assert(eventq_peek(&m.events)->type == EV_BOUNCE);
}

/**
 * @brief Paddles stay inside the field
 *
 * @param none
 * @return none
 */
static void test_paddles(void) {
  match_reset(&m);
  match_step(&m, -1.0f, 10.0f);
  assert(m.left.y == 0.0f);
  match_reset(&m);
  match_step(&m, 1.0f, 10.0f);
  assert(m.left.y == FIELD_H - PADDLE_H);
}

int main(void) {
  test_ends(), test_player_wins();
  test_bounce(), test_paddles();
  return 0;
}
