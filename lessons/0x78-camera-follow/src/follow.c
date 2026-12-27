/**
 * @file follow.c
 * @brief The follow camera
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

#include "follow.h"
#include "raymath.h"
#include <math.h>

void follow_init(follow_t *c, Vector2 start, Vector2 dead, float ahead,
                 float smooth) {
  c->pos = start;
  c->dead = dead;
  c->ahead = ahead;
  c->smooth = smooth;
  c->leading = false;
}

/**
 * @brief Look-ahead offset from a velocity
 *
 * @param velocity target velocity
 * @param ahead distance
 * @return offset, zero when velocity is zero
 */
static Vector2 look_ahead(Vector2 velocity, float ahead) {
  float len = Vector2Length(velocity);
  if (len < 0.0001f)
    return (Vector2){0};
  return Vector2Scale(velocity, ahead / len);
}

/**
 * @brief Clamp a point into a rectangle
 *
 * @param p point
 * @param box rectangle
 * @return closest point inside
 */
static Vector2 clamp_point(Vector2 p, Rectangle box) {
  return (Vector2){Clamp(p.x, box.x, box.x + box.width),
                   Clamp(p.y, box.y, box.y + box.height)};
}

/**
 * @brief How far a target is outside the dead zone
 *
 * @param c camera
 * @param target target position
 * @return offset, zero inside the box
 */
static Vector2 excess(const follow_t *c, Vector2 target) {
  Rectangle box = {c->pos.x - c->dead.x / 2, c->pos.y - c->dead.y / 2,
                   c->dead.x, c->dead.y};
  return Vector2Subtract(target, clamp_point(target, box));
}

/**
 * @brief Whether the camera runs ahead: from leaving the box until the target
 * stops
 *
 * @param c camera
 * @param target target position
 * @param velocity target velocity
 * @return true while leading
 */
static bool leads(const follow_t *c, Vector2 target, Vector2 velocity) {
  bool moving = Vector2Length(velocity) > 0.0001f;
  return moving && (c->leading || Vector2Length(excess(c, target)) > 0.0f);
}

Vector2 follow_goal(const follow_t *c, Vector2 target, Vector2 velocity) {
  if (leads(c, target, velocity))
    return Vector2Add(target, look_ahead(velocity, c->ahead));
  return Vector2Add(c->pos, excess(c, target));
}

void follow_update(follow_t *c, Vector2 target, Vector2 velocity, float dt) {
  Vector2 goal = follow_goal(c, target, velocity);
  c->leading = leads(c, target, velocity);
  float t = 1.0f - expf(-c->smooth * (dt > 0.0f ? dt : 0.0f));
  c->pos = Vector2Add(c->pos, Vector2Scale(Vector2Subtract(goal, c->pos), t));
}

Vector2 follow_clamp(Vector2 pos, Vector2 half, Rectangle world) {
  float minx = world.x + half.x, maxx = world.x + world.width - half.x;
  float miny = world.y + half.y, maxy = world.y + world.height - half.y;
  return (Vector2){
      minx > maxx ? world.x + world.width / 2 : Clamp(pos.x, minx, maxx),
      miny > maxy ? world.y + world.height / 2 : Clamp(pos.y, miny, maxy)};
}
