/**
 * @file camctrl.c
 * @brief The camera modes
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

#include "camctrl.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Orbiting eye position
 *
 * @param c camera
 * @return position
 */
static Vector3 orbit_pos(const camctrl_t *c) {
  float cp = cosf(c->pitch);
  return (Vector3){c->target.x + sinf(c->yaw) * cp * c->dist,
                   c->target.y + sinf(c->pitch) * c->dist,
                   c->target.z + cosf(c->yaw) * cp * c->dist};
}

/**
 * @brief Following eye position
 *
 * @param c camera
 * @return position
 */
static Vector3 follow_pos(const camctrl_t *c) {
  float x = sinf(c->yaw) * c->dist;
  float z = cosf(c->yaw) * c->dist;
  return (Vector3){c->target.x + x, c->target.y + CAMCTRL_HEIGHT,
                   c->target.z + z};
}

void camctrl_init(camctrl_t *c) {
  c->target = (Vector3){0, 0, 0};
  c->yaw = 0.0f;
  c->pitch = 0.4f;
  c->dist = 8.0f;
  c->mode = CAM_ORBIT;
}

void camctrl_next(camctrl_t *c) {
  c->mode = (cam_mode_t)((c->mode + 1) % CAM_MODES);
}

void camctrl_zoom(camctrl_t *c, float delta) {
  c->dist = Clamp(c->dist + delta, CAMCTRL_MIN, CAMCTRL_MAX);
}

Vector3 camctrl_position(const camctrl_t *c) {
  if (c->mode == CAM_FOLLOW)
    return follow_pos(c);
  return orbit_pos(c);
}

Vector3 camctrl_smooth(Vector3 current, Vector3 goal, float rate, float dt) {
  float k = rate > 0.0f ? rate : 0.0f;
  float t = 1.0f - expf(-k * (dt > 0.0f ? dt : 0.0f));
  Vector3 d = Vector3Subtract(goal, current);
  return (Vector3){current.x + d.x * t, current.y + d.y * t,
                   current.z + d.z * t};
}
