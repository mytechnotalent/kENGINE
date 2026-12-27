/**
 * @file edit.h
 * @brief Header for a bounded text line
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

#ifndef EDIT_H
#define EDIT_H

#include <stdbool.h>

// Maximum number of characters, not counting the terminator.
#define EDIT_MAX 64

/**
 * @brief Clear the line
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @return none
 */
void edit_clear(char *line);

/**
 * @brief Append a character when there is room
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @param c character
 * @return true when it was appended
 */
bool edit_append(char *line, char c);

/**
 * @brief Remove the last character
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @return none
 */
void edit_backspace(char *line);

/**
 * @brief Current length
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @return number of characters
 */
int edit_len(const char *line);

#endif // EDIT_H
