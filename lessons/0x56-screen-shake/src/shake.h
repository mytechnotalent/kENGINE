/**
 * @file shake.h
 * @brief Header for the screen shake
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

#ifndef SHAKE_H
#define SHAKE_H

#include "raylib.h"

/**
 * @brief Trauma-based screen shake state
 */
typedef struct {
  float trauma;    // 0..1, what events add.
  float decay;     // Trauma lost per second.
  float offset;    // Maximum translation in pixels.
  float angle;     // Maximum rotation in degrees.
  float frequency; // Noise speed.
  float time;      // Seconds since the shake started.
} shake_t;

/**
 * @brief Start with no trauma
 *
 * @param s shake
 * @param decay trauma lost per second
 * @param offset maximum translation in pixels
 * @param angle maximum rotation in degrees
 * @return none
 */
void shake_init(shake_t *s, float decay, float offset, float angle);

/**
 * @brief Add an event's trauma
 *
 * @param s shake
 * @param amount trauma to add, clamped to a total of 1
 * @return none
 */
void shake_add(shake_t *s, float amount);

/**
 * @brief Advance time and decay trauma
 *
 * @param s shake
 * @param dt seconds since the last frame
 * @return none
 */
void shake_update(shake_t *s, float dt);

/**
 * @brief Amount of shake, trauma squared
 *
 * @param s shake
 * @return 0..1
 */
float shake_amount(const shake_t *s);

/**
 * @brief Smooth signed noise for one seed
 *
 * @param seed selects the sequence
 * @param t time
 * @return -1..1
 */
float shake_noise(float seed, float t);

/**
 * @brief Current camera translation
 *
 * @param s shake
 * @return offset in pixels
 */
Vector2 shake_offset(const shake_t *s);

/**
 * @brief Current camera rotation
 *
 * @param s shake
 * @return degrees
 */
float shake_angle(const shake_t *s);

#endif // SHAKE_H
