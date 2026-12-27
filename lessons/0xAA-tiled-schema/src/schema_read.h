/**
 * @file schema_read.h
 * @brief Fill a schema description from a Tiled JSON file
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

#ifndef SCHEMA_READ_H
#define SCHEMA_READ_H

#include "schema.h"
#include <stdbool.h>

/**
 * @brief Describe a map from its JSON text
 *
 * @param m map, started again
 * @param text Tiled JSON
 * @return true when the text is JSON; the rules are checked separately
 */
bool schema_read(schema_map_t *m, const char *text);

/**
 * @brief Describe a map from a file
 *
 * @param m map, started again
 * @param path file path
 * @return true when the file was read and is JSON
 */
bool schema_read_file(schema_map_t *m, const char *path);

#endif // SCHEMA_READ_H
