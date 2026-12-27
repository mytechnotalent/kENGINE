/**
 * @file shape.h
 * @brief Header for the shape showcase, player and mouse drawing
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

#ifndef SHAPE_H
#define SHAPE_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Draw the static shape showcase
 *
 * @param none
 * @return none
 */
void shape_scene(void);

/**
 * @brief Draw the player square
 *
 * @param pos center in screen pixels
 * @param size side in pixels
 * @return none
 */
void shape_player(Vector2 pos, float size);

/**
 * @brief Draw the mouse marker
 *
 * @param pos mouse position in screen pixels
 * @param down true while the left button is held
 * @return none
 */
void shape_mouse(Vector2 pos, bool down);

#endif // SHAPE_H
