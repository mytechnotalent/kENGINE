/**
 * @file fixed.h
 * @brief Header for fixed-point numbers
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#ifndef FIXED_H
#define FIXED_H

#include <stdint.h>

// Bits behind the binary point.
#define FRAC_BITS 16
// The number 1 in fixed point.
#define FRAC_UNIT 65536

/**
 * @brief A number with 16 bits before and 16 bits behind the point
 */
typedef int32_t fixed_t;

/**
 * @brief Turn a fraction into fixed point
 *
 * @param f value from -32768 up to, but not including, 32768
 * @return fixed-point number, cut toward zero
 */
fixed_t fixed_from(double f);

/**
 * @brief Turn fixed point into a fraction
 *
 * @param x fixed-point number
 * @return the same value
 */
double fixed_to(fixed_t x);

/**
 * @brief Multiply two fixed-point numbers
 *
 * @param a first number
 * @param b second number
 * @return product; the caller keeps it below 32768
 */
fixed_t fixed_mul(fixed_t a, fixed_t b);

#endif // FIXED_H
