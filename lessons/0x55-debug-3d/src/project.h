/**
 * @file project.h
 * @brief Header for world-to-screen projection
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

#ifndef PROJECT_H
#define PROJECT_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A projected world point
 */
typedef struct {
  Vector2 screen; // Pixel position, valid when front.
  bool front;     // False when behind the eye.
} projected_t;

/**
 * @brief Project a world point into screen pixels
 *
 * The inverse of the ray built in 0x49: perspective divide by depth,
 * then y flipped for screen coordinates.
 *
 * @param world world point
 * @param eye camera position
 * @param forward unit view direction
 * @param fovy vertical field of view in degrees
 * @param size screen size in pixels
 * @return screen point and whether it is in front
 */
projected_t project_point(Vector3 world, Vector3 eye, Vector3 forward,
                          float fovy, Vector2 size);

#endif // PROJECT_H
