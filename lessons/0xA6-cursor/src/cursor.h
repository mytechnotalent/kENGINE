/**
 * @file cursor.h
 * @brief Header for the mouse cursor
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

#ifndef CURSOR_H
#define CURSOR_H

/**
 * @brief Cursor state: where it points and how its image lies around that point
 */
typedef struct {
  int x;     // Pointed position x.
  int y;     // Pointed position y.
  int hot_x; // Pointing pixel inside the image, x.
  int hot_y; // Pointing pixel inside the image, y.
  int w;     // Image width.
  int h;     // Image height.
} cursor_t;

/**
 * @brief Set up a cursor pointing at (0, 0)
 *
 * @param c cursor
 * @param w image width
 * @param h image height
 * @param hot_x hotspot x, kept inside the image
 * @param hot_y hotspot y, kept inside the image
 * @return none
 */
void cursor_init(cursor_t *c, int w, int h, int hot_x, int hot_y);

/**
 * @brief Point somewhere
 *
 * @param c cursor
 * @param x screen x
 * @param y screen y
 * @return none
 */
void cursor_move(cursor_t *c, int x, int y);

/**
 * @brief Keep the pointed position on the screen
 *
 * @param c cursor
 * @param screen_w screen width
 * @param screen_h screen height
 * @return none
 */
void cursor_clamp(cursor_t *c, int screen_w, int screen_h);

/**
 * @brief Pointed position x
 *
 * @param c cursor
 * @return screen x
 */
int cursor_x(const cursor_t *c);

/**
 * @brief Pointed position y
 *
 * @param c cursor
 * @return screen y
 */
int cursor_y(const cursor_t *c);

/**
 * @brief Left edge of the image
 *
 * @param c cursor
 * @return screen x to draw at
 */
int cursor_left(const cursor_t *c);

/**
 * @brief Top edge of the image
 *
 * @param c cursor
 * @return screen y to draw at
 */
int cursor_top(const cursor_t *c);

#endif // CURSOR_H
