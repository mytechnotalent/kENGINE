/**
 * @file metadata.h
 * @brief Header for map metadata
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

#ifndef METADATA_H
#define METADATA_H

#include <stdbool.h>

// Maximum text length.
#define META_TEXT 32

/**
 * @brief Map metadata
 */
typedef struct {
  char name[META_TEXT];   // Map name.
  char author[META_TEXT]; // Author name.
  int version;            // Map version.
  int par_time;           // Par time in seconds.
} map_meta_t;

/**
 * @brief Start with defaults
 *
 * @param m metadata
 * @return none
 */
void meta_init(map_meta_t *m);

/**
 * @brief Set the map name
 *
 * @param m metadata
 * @param name name
 * @return none
 */
void meta_set_name(map_meta_t *m, const char *name);

/**
 * @brief Set the author
 *
 * @param m metadata
 * @param author author
 * @return none
 */
void meta_set_author(map_meta_t *m, const char *author);

/**
 * @brief Set version and par time
 *
 * @param m metadata
 * @param version version
 * @param par_time par time
 * @return none
 */
void meta_set_info(map_meta_t *m, int version, int par_time);

/**
 * @brief Whether metadata is valid
 *
 * @param m metadata
 * @return true when valid
 */
bool meta_valid(const map_meta_t *m);

/**
 * @brief Name of the first problem
 *
 * @param m metadata
 * @return message
 */
const char *meta_error(const map_meta_t *m);

#endif // METADATA_H
