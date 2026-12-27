/**
 * @file stats.h
 * @brief Header for the module under test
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

#ifndef STATS_H
#define STATS_H

/**
 * @brief Mean of an array
 *
 * @param v values
 * @param n count
 * @return mean, 0 when empty
 */
float stats_avg(const float *v, int n);

/**
 * @brief Smallest value
 *
 * @param v values
 * @param n count
 * @return minimum, 0 when empty
 */
float stats_min(const float *v, int n);

/**
 * @brief Largest value
 *
 * @param v values
 * @param n count
 * @return maximum, 0 when empty
 */
float stats_max(const float *v, int n);

/**
 * @brief Clamp a value to a range
 *
 * @param v value
 * @param lo lowest
 * @param hi highest
 * @return clamped value
 */
float stats_clamp(float v, float lo, float hi);

#endif // STATS_H
