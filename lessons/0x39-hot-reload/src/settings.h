/**
 * @file settings.h
 * @brief Settings read from a small text file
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

#ifndef SETTINGS_H
#define SETTINGS_H

#include "raylib.h"
#include <stdbool.h>

// Allowed speeds in pixels per second.
#define SPEED_MIN 0.0f
#define SPEED_MAX 2000.0f
// Allowed sizes: half the square side in pixels.
#define SIZE_MIN 4.0f
#define SIZE_MAX 200.0f

/**
 * @brief Live settings read from the file
 */
typedef struct {
  float speed; // Pixels per second.
  float size;  // Half the square side.
  Color color; // Fill.
} settings_t;

/**
 * @brief Parse the settings text
 *
 * All five numbers must be there. Speed and size are pulled into their
 * allowed ranges. The settings are unchanged unless the result is true.
 *
 * @param s settings to replace
 * @param text file contents
 * @return true when the text was complete and applied
 */
bool settings_parse(settings_t *s, const char *text);

#endif // SETTINGS_H
