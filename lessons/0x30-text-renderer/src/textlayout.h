/**
 * @file textlayout.h
 * @brief Header for word wrapping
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

#ifndef TEXTLAYOUT_H
#define TEXTLAYOUT_H

// Maximum lines in one layout.
#define LAYOUT_MAX 64

/**
 * @brief Measures a byte range of text
 */
typedef int (*measure_fn)(const char *text, int len, void *user);

/**
 * @brief One wrapped line
 */
typedef struct {
  int start; // Byte offset of the first character.
  int len;   // Length in bytes.
} line_t;

/**
 * @brief Wrapped lines of a text
 */
typedef struct {
  line_t lines[LAYOUT_MAX]; // Lines in order.
  int count;                // Lines used.
} layout_t;

/**
 * @brief Greedy word wrap by measured width
 *
 * Breaks at spaces when possible, at a newline always, and inside a word
 * only when one word does not fit. At least one character goes on each line,
 * so a width of zero is safe.
 *
 * @param out layout
 * @param text text to wrap, not modified
 * @param width maximum line width in measure units
 * @param measure measuring function
 * @param user passed to measure
 * @return none
 */
void layout_wrap(layout_t *out, const char *text, int width, measure_fn measure,
                 void *user);

#endif // TEXTLAYOUT_H
