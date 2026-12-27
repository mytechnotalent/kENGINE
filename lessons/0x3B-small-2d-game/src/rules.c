/**
 * @file rules.c
 * @brief The game rules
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
#include <math.h>

bool rules_circle_rect(Vector2 c, float r, Rectangle box) {
  float cx = Clamp(c.x, box.x, box.x + box.width);
  float cy = Clamp(c.y, box.y, box.y + box.height);
  float dx = c.x - cx, dy = c.y - cy;
  return dx * dx + dy * dy <= r * r;
}

bool rules_circle_circle(Vector2 a, float ra, Vector2 b, float rb) {
  float dx = a.x - b.x, dy = a.y - b.y, rr = ra + rb;
  return dx * dx + dy * dy <= rr * rr;
}

float rules_enemy_speed(int coins) {
  return fminf(80.0f + (float)coins * 2.0f, RULES_MAX_SPEED);
}

float rules_spawn_every(int coins) {
  return fmaxf(1.2f - (float)coins * 0.02f, RULES_MIN_SPAWN);
}

int rules_score(int coins, float time) { return coins * 10 + (int)time; }
