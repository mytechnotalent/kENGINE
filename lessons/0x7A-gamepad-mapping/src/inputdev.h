/**
 * @file inputdev.h
 * @brief Header for the device-independent input helpers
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

#ifndef INPUTDEV_H
#define INPUTDEV_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Last state of one logical button
 */
typedef struct {
  bool down; // Current state.
  bool prev; // State before the last update.
} button_t;

/**
 * @brief Apply a radial deadzone and rescale the stick
 *
 * @param x horizontal axis, -1..1
 * @param y vertical axis, -1..1
 * @param dead deadzone radius, clamped to 0..0.99
 * @return corrected stick vector
 */
Vector2 stick_deadzone(float x, float y, float dead);

/**
 * @brief One axis from two booleans
 *
 * @param pos positive key held
 * @param neg negative key held
 * @return 1, 0 or -1
 */
float axis_from(bool pos, bool neg);

/**
 * @brief Whether any button in an array is down
 *
 * @param buttons button states
 * @param count number of buttons
 * @return true when one is down
 */
bool any_down(const bool *buttons, int count);

/**
 * @brief Update a button and report the press edge
 *
 * @param b button
 * @param down current state
 * @return true on the frame it goes down
 */
bool button_pressed(button_t *b, bool down);

/**
 * @brief Whether a button was released on the last update
 *
 * @param b button
 * @return true on the frame it goes up
 */
bool button_released(const button_t *b);

#endif // INPUTDEV_H
