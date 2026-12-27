/**
 * @file camera3d.c
 * @brief The yaw/pitch eye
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

#include "camera3d.h"
#include "raymath.h"
#include <math.h>

// Largest pitch in radians (89 degrees).
#define PITCH_MAX (89.0f * DEG2RAD)

Vector3 cam_forward(const cam_t *c) {
  float cp = cosf(c->pitch);
  return (Vector3){sinf(c->yaw) * cp, sinf(c->pitch), -cosf(c->yaw) * cp};
}

Vector3 cam_right(const cam_t *c) {
  return (Vector3){cosf(c->yaw), 0.0f, sinf(c->yaw)};
}

void cam_turn(cam_t *c, float dyaw, float dpitch) {
  c->yaw += dyaw;
  c->pitch = Clamp(c->pitch + dpitch, -PITCH_MAX, PITCH_MAX);
}

void cam_move(cam_t *c, float forward, float strafe, float dt, float speed) {
  Vector3 f = cam_forward(c);
  Vector3 r = cam_right(c);
  float step = speed * dt;
  c->pos = Vector3Add(c->pos, Vector3Scale(f, forward * step));
  c->pos = Vector3Add(c->pos, Vector3Scale(r, strafe * step));
}

Camera3D cam_view(const cam_t *c, float fovy) {
  Vector3 target = Vector3Add(c->pos, cam_forward(c));
  return (Camera3D){c->pos, target, (Vector3){0, 1, 0}, fovy,
                    CAMERA_PERSPECTIVE};
}
