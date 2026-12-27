/**
 * @file collide.h
 * @brief Header for the two neighbour counters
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

#ifndef COLLIDE_H
#define COLLIDE_H

#include "raylib.h"

// Maximum points the demo compares.
#define COLLIDE_MAX 3000

/**
 * @brief Count neighbours with all pairs
 *
 * Each point counts every other point within the radius, so a pair is
 * counted twice. The hash version counts the same way.
 *
 * @param pts points
 * @param n count
 * @param radius neighbour radius
 * @return ordered neighbour count
 */
int count_brute(const Vector2 *pts, int n, float radius);

/**
 * @brief Count neighbours with a spatial hash
 *
 * @param pts points
 * @param n count
 * @param radius neighbour radius
 * @return ordered neighbour count, equal to count_brute, or -1 when there are
 *         more than SPATIAL_MAX points
 */
int count_hash(const Vector2 *pts, int n, float radius);

#endif // COLLIDE_H
