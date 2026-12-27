/**
 * @file engine.h
 * @brief Header for the engine loop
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

#ifndef ENGINE_H
#define ENGINE_H

#include "systems.h"

/**
 * @brief Window settings and the registered systems
 */
typedef struct {
  const char *title; // Window title.
  int width;         // Window width in pixels.
  int height;        // Window height in pixels.
  systems_t systems; // Systems in run order.
} engine_t;

/**
 * @brief Fill the settings and empty the systems
 *
 * @param e engine
 * @param title window title
 * @param width window width in pixels
 * @param height window height in pixels
 * @return none
 */
void engine_init(engine_t *e, const char *title, int width, int height);

/**
 * @brief Open the window and run until it closes
 *
 * @param e engine
 * @return none
 */
void engine_run(engine_t *e);

#endif // ENGINE_H
