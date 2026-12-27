/**
 * @file version.h
 * @brief Header for reading and comparing version numbers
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

#ifndef VERSION_H
#define VERSION_H

#include <stdbool.h>

// Parts of a version that are compared.
#define VERSION_PARTS 4
// Room for a version as text.
#define VERSION_TEXT 32

/**
 * @brief Copy the first version number out of a text
 *
 * A version starts with a digit, holds digits and dots, and has a dot inside.
 *
 * @param text any text, such as "GNU Make 3.81"
 * @param out receives the version, or an empty string
 * @return true when a version was found
 */
bool version_find(const char *text, char out[VERSION_TEXT]);

/**
 * @brief Compare two versions part by part, as numbers
 *
 * @param a first version
 * @param b second version
 * @return negative when a is older, 0 when equal, positive when a is newer
 */
int version_compare(const char *a, const char *b);

#endif // VERSION_H
