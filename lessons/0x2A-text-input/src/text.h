/**
 * @file text.h
 * @brief Header for the editable text buffer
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

#ifndef TEXT_H
#define TEXT_H

#include <stdbool.h>

// Maximum characters, not counting the terminator.
#define TEXT_MAX 64

/**
 * @brief A bounded string with a cursor
 */
typedef struct {
  char chars[TEXT_MAX + 1]; // Text, always terminated.
  int len;                  // Characters used.
  int cursor;               // Position 0..len.
} text_t;

/**
 * @brief Empty the text
 *
 * @param t text
 * @return none
 */
void text_init(text_t *t);

/**
 * @brief Insert one character at the cursor
 *
 * @param t text
 * @param c character
 * @return false when full
 */
bool text_insert(text_t *t, char c);

/**
 * @brief Remove the character before the cursor
 *
 * @param t text
 * @return false when the cursor is at the start
 */
bool text_backspace(text_t *t);

/**
 * @brief Remove the character at the cursor
 *
 * @param t text
 * @return false when the cursor is at the end
 */
bool text_delete(text_t *t);

/**
 * @brief Move the cursor one left
 *
 * @param t text
 * @return none
 */
void text_left(text_t *t);

/**
 * @brief Move the cursor one right
 *
 * @param t text
 * @return none
 */
void text_right(text_t *t);

/**
 * @brief Move the cursor to the start
 *
 * @param t text
 * @return none
 */
void text_home(text_t *t);

/**
 * @brief Move the cursor to the end
 *
 * @param t text
 * @return none
 */
void text_end(text_t *t);

/**
 * @brief Replace the text, truncating to TEXT_MAX
 *
 * @param t text
 * @param s source string
 * @return none
 */
void text_set(text_t *t, const char *s);

#endif // TEXT_H
