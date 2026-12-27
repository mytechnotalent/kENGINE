/**
 * @file error.h
 * @brief Header for error codes and settings parsing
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

#ifndef ERROR_H
#define ERROR_H

#include <stdbool.h>

/**
 * @brief Result codes for fallible operations
 */
typedef enum {
  ERR_NONE,   // Success.
  ERR_IO,     // File could not be read.
  ERR_PARSE,  // Text was not a number or a key was missing.
  ERR_RANGE,  // Number outside 1..9999.
  ERR_MEMORY, // Allocation failed.
  ERR_COUNT,  // Number of codes.
} err_t;

/**
 * @brief Two validated dimensions
 */
typedef struct {
  int width;  // Width in pixels.
  int height; // Height in pixels.
} settings_t;

/**
 * @brief Whether a result is success
 *
 * @param e result
 * @return true for ERR_NONE
 */
bool err_ok(err_t e);

/**
 * @brief Short machine name of a result
 *
 * @param e result
 * @return name, or "?" for an invalid value
 */
const char *err_name(err_t e);

/**
 * @brief Human-readable description of a result
 *
 * @param e result
 * @return description
 */
const char *err_text(err_t e);

/**
 * @brief Parse one dimension
 *
 * @param text digits only
 * @param out receives the value on success
 * @return ERR_NONE, ERR_PARSE or ERR_RANGE
 */
err_t parse_dim(const char *text, int *out);

/**
 * @brief Load width and height from "key = value" text
 *
 * @param out receives the values; unchanged unless ERR_NONE is returned
 * @param path file path
 * @return ERR_NONE or the first error found
 */
err_t settings_load(settings_t *out, const char *path);

#endif // ERROR_H
