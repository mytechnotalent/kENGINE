/**
 * @file match.h
 * @brief One match of Pong: paddles, ball and scores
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

#ifndef MATCH_H
#define MATCH_H

#include "eventq.h"
#include "raylib.h"

// Field size in pixels.
#define FIELD_W 800
#define FIELD_H 450
// Paddle size in pixels.
#define PADDLE_W 12.0f
#define PADDLE_H 80.0f
// Speeds in pixels per second.
#define PADDLE_SPEED 380.0f
#define AI_SPEED 260.0f
// Points needed to win.
#define WIN_SCORE 5

/**
 * @brief Everything that exists during one match
 */
typedef struct {
  Rectangle left;  // The player's paddle.
  Rectangle right; // The AI's paddle.
  Vector2 ball;    // Ball center.
  Vector2 vel;     // Ball velocity in pixels per second.
  int score_left;  // Points of the player.
  int score_right; // Points of the AI.
  eventq_t events; // What happened, for the rest of the game.
} match_t;

/**
 * @brief Start a new match
 *
 * @param m match
 * @return none
 */
void match_reset(match_t *m);

/**
 * @brief Advance the match by one frame; a finished match stands still
 *
 * Pushes EV_BOUNCE for a paddle hit and EV_POINT for a point.
 *
 * @param m match
 * @param dir player paddle direction: -1 up, 0 still, 1 down
 * @param dt seconds since the last frame
 * @return none
 */
void match_step(match_t *m, float dir, float dt);

/**
 * @brief Who won
 *
 * @param m match
 * @return 0 nobody yet, 1 the player on the left, 2 the AI on the right
 */
int match_winner(const match_t *m);

#endif // MATCH_H
