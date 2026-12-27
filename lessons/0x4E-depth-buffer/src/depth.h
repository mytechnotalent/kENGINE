/**
 * @file depth.h
 * @brief Header for depth-test and depth-precision helpers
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef DEPTH_H
#define DEPTH_H

#include <stdbool.h>

/**
 * @brief Depth comparison functions, as in OpenGL
 */
typedef enum {
  DEPTH_NEVER,   // Never passes.
  DEPTH_LESS,    // Incoming closer than stored.
  DEPTH_EQUAL,   // Incoming equal to stored.
  DEPTH_LEQUAL,  // Incoming closer or equal.
  DEPTH_GREATER, // Incoming farther than stored.
  DEPTH_GEQUAL,  // Incoming farther or equal.
  DEPTH_ALWAYS,  // Always passes.
  DEPTH_FUNCS,   // Number of functions.
} depth_func_t;

/**
 * @brief Whether a fragment passes the depth test
 *
 * Smaller depth means closer in the default window depth.
 *
 * @param fn comparison
 * @param incoming fragment depth
 * @param stored depth already in the buffer
 * @return true when the fragment passes
 */
bool depth_test(depth_func_t fn, float incoming, float stored);

/**
 * @brief View distance from a window depth value
 *
 * The perspective depth buffer is nonlinear: most of 0..1 covers distances
 * near the camera.
 *
 * @param d window depth, 0..1
 * @param near near plane distance
 * @param far far plane distance
 * @return view-space distance
 */
float depth_linearize(float d, float near, float far);

/**
 * @brief Window depth for a view distance, the inverse of linearize
 *
 * @param z view distance
 * @param near near plane distance
 * @param far far plane distance
 * @return window depth, 0..1
 */
float depth_from_view(float z, float near, float far);

#endif // DEPTH_H
