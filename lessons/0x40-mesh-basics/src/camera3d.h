/**
 * @file camera3d.h
 * @brief Header for the yaw/pitch eye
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

#ifndef CAMERA3D_H
#define CAMERA3D_H

#include "raylib.h"

/**
 * @brief An eye with yaw and pitch
 */
typedef struct {
  Vector3 pos; // Eye position in world units.
  float yaw;   // Radians around y, 0 looks toward -z.
  float pitch; // Radians up or down.
} cam_t;

/**
 * @brief Unit forward direction
 *
 * @param c camera
 * @return direction
 */
Vector3 cam_forward(const cam_t *c);

/**
 * @brief Unit right direction, flat on the xz plane
 *
 * @param c camera
 * @return direction
 */
Vector3 cam_right(const cam_t *c);

/**
 * @brief Turn the camera, clamping pitch to 89 degrees
 *
 * @param c camera
 * @param dyaw radians to turn
 * @param dpitch radians to tilt
 * @return none
 */
void cam_turn(cam_t *c, float dyaw, float dpitch);

/**
 * @brief Move along forward and right
 *
 * @param c camera
 * @param forward amount along the view direction
 * @param strafe amount along the right direction
 * @param dt seconds since the last frame
 * @param speed units per second
 * @return none
 */
void cam_move(cam_t *c, float forward, float strafe, float dt, float speed);

/**
 * @brief Build a raylib camera looking forward
 *
 * @param c camera
 * @param fovy vertical field of view in degrees
 * @return Camera3D for BeginMode3D
 */
Camera3D cam_view(const cam_t *c, float fovy);

#endif // CAMERA3D_H
