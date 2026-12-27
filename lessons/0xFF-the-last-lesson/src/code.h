/**
 * @file code.h
 * @brief Header for reading C text word by word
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

#ifndef CODE_H
#define CODE_H

#include <stdbool.h>

// Longest word kept in bytes, with its terminator.
#define WORD_LEN 64

/**
 * @brief Overwrite comments, strings and preprocessor lines with spaces
 *
 * Line ends stay, so line numbers do not change.
 *
 * @param text C source, changed
 * @return none
 */
void code_blank(char *text);

/**
 * @brief Overwrite the fenced listings of a chapter with spaces
 *
 * @param text Markdown, changed
 * @return none
 */
void prose_blank(char *text);

/**
 * @brief Copy the next name out of a text
 *
 * @param at place in the text, moved behind the name
 * @param word receives the name, cut when it is too long
 * @param call receives whether an opening parenthesis follows
 * @return false at the end of the text
 */
bool next_word(const char **at, char word[WORD_LEN], bool *call);

#endif // CODE_H
