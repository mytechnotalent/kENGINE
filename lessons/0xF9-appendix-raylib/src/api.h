/**
 * @file api.h
 * @brief Header for the list of raylib functions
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

#ifndef API_H
#define API_H

#include <stdbool.h>

// Most functions in the three headers.
#define API_MAX 1200
// Most groups of functions.
#define GROUP_MAX 128
// Longest group name in bytes.
#define GROUP_LEN 96

/**
 * @brief One function, as written in its header
 */
typedef struct {
  char name[48];       // Name alone.
  char signature[256]; // Result, name and parameters.
  char about[200];     // The comment of its author.
  int group;           // Index into groups.
} api_row_t;

/**
 * @brief Every function of raylib.h, raymath.h and rlgl.h
 */
typedef struct {
  api_row_t rows[API_MAX];           // Functions in header order.
  int count;                         // Number of functions.
  char groups[GROUP_MAX][GROUP_LEN]; // Titles of the groups.
  int group_count;                   // Number of groups.
} api_t;

/**
 * @brief Add the functions of one header
 *
 * @param a list
 * @param file name of the header, shown in the group titles
 * @param text content of the header, changed
 * @return none
 */
void api_parse(api_t *a, const char *file, char *text);

/**
 * @brief Read the three headers
 *
 * @param a list, all zeros at the start
 * @param folder folder with the headers
 * @return false when one of them is missing
 */
bool api_read(api_t *a, const char *folder);

/**
 * @brief Find a function by its name
 *
 * @param a list
 * @param name name
 * @return index into rows, or -1
 */
int api_find(const api_t *a, const char *name);

#endif // API_H
