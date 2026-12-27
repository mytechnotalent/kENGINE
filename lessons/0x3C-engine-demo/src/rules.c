/**
 * @file rules.c
 * @brief The Pong rules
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

#include "rules.h"
#include "raymath.h"

bool ball_hits(Vector2 ball, Rectangle paddle) {
  float cx = Clamp(ball.x, paddle.x, paddle.x + paddle.width);
  float cy = Clamp(ball.y, paddle.y, paddle.y + paddle.height);
  float dx = ball.x - cx, dy = ball.y - cy;
  return dx * dx + dy * dy <= BALL_R * BALL_R;
}

float paddle_bounce(Vector2 ball, Rectangle paddle) {
  float mid = paddle.y + paddle.height / 2.0f;
  float t = (ball.y - mid) / (paddle.height / 2.0f);
  return t < -1.0f ? -1.0f : (t > 1.0f ? 1.0f : t);
}

Vector2 wall_bounce(Vector2 pos, Vector2 vel, float height) {
  if ((pos.y <= BALL_R && vel.y < 0.0f) ||
      (pos.y >= height - BALL_R && vel.y > 0.0f))
    vel.y = -vel.y;
  return vel;
}

int point_scored(Vector2 ball, float width) {
  if (ball.x < -BALL_R)
    return 2;
  if (ball.x > width + BALL_R)
    return 1;
  return 0;
}
