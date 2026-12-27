/**
 * @file match.c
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

#include "match.h"
#include "raymath.h"
#include "rules.h"

/**
 * @brief Put the ball in the middle, heading one way
 *
 * @param m match
 * @param dir 1 toward the right paddle, -1 toward the left
 * @return none
 */
static void serve(match_t *m, float dir) {
  m->ball = (Vector2){FIELD_W / 2.0f, FIELD_H / 2.0f};
  m->vel = (Vector2){180.0f * dir, 120.0f};
}

void match_reset(match_t *m) {
  float y = (FIELD_H - PADDLE_H) / 2.0f;
  *m = (match_t){.left = {20, y, PADDLE_W, PADDLE_H},
                 .right = {FIELD_W - 32, y, PADDLE_W, PADDLE_H}};
  eventq_init(&m->events);
  serve(m, 1.0f);
}

int match_winner(const match_t *m) {
  if (m->score_left >= WIN_SCORE)
    return 1;
  return m->score_right >= WIN_SCORE ? 2 : 0;
}

/**
 * @brief Move a paddle up or down inside the field
 *
 * @param p paddle
 * @param dy pixels to move
 * @return none
 */
static void move_paddle(Rectangle *p, float dy) {
  p->y = Clamp(p->y + dy, 0.0f, FIELD_H - p->height);
}

/**
 * @brief Move the AI paddle toward the ball, with a speed limit
 *
 * @param m match
 * @param dt seconds since the last frame
 * @return none
 */
static void move_ai(match_t *m, float dt) {
  float gap = m->ball.y - (m->right.y + m->right.height / 2.0f);
  move_paddle(&m->right, Clamp(gap, -AI_SPEED * dt, AI_SPEED * dt));
}

/**
 * @brief Report something that happened to the ball
 *
 * @param m match
 * @param type kind of event
 * @param a who scored, or 0
 * @return none
 */
static void report(match_t *m, event_type_t type, int a) {
  eventq_push(&m->events,
              (event_t){.type = type, .a = a, .x = m->ball.x, .y = m->ball.y});
}

/**
 * @brief Bounce the ball off a paddle it is moving into
 *
 * @param m match
 * @param p paddle
 * @param dir 1 for the left paddle, -1 for the right
 * @return none
 */
static void hit_paddle(match_t *m, const Rectangle *p, float dir) {
  if (!ball_hits(m->ball, *p) || m->vel.x * dir > 0.0f)
    return;
  m->vel.x = -m->vel.x * 1.05f;
  m->vel.y = paddle_bounce(m->ball, *p) * 260.0f + m->vel.y * 0.3f;
  m->ball.x = dir > 0 ? p->x + p->width + BALL_R : p->x - BALL_R;
  report(m, EV_BOUNCE, 0);
}

/**
 * @brief Award a point and serve again when the ball left the field
 *
 * @param m match
 * @return none
 */
static void score_point(match_t *m) {
  int who = point_scored(m->ball, (float)FIELD_W);
  if (who == 0)
    return;
  m->score_left += who == 1, m->score_right += who == 2;
  report(m, EV_POINT, who);
  serve(m, who == 1 ? 1.0f : -1.0f);
}

/**
 * @brief Move the ball, bounce it and score
 *
 * @param m match
 * @param dt seconds since the last frame
 * @return none
 */
static void move_ball(match_t *m, float dt) {
  m->ball = Vector2Add(m->ball, Vector2Scale(m->vel, dt));
  m->vel = wall_bounce(m->ball, m->vel, (float)FIELD_H);
  hit_paddle(m, &m->left, 1.0f);
  hit_paddle(m, &m->right, -1.0f);
  score_point(m);
}

void match_step(match_t *m, float dir, float dt) {
  if (match_winner(m) != 0)
    return;
  move_paddle(&m->left, dir * PADDLE_SPEED * dt);
  move_ai(m, dt);
  move_ball(m, dt);
}
