/**
 * @file soundfx.h
 * @brief A manifest of named sound files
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

#ifndef SOUNDFX_H
#define SOUNDFX_H

#include <stdbool.h>

// Maximum sound slots.
#define SFX_MAX 16
// Maximum text length.
#define SFX_TEXT 64

/**
 * @brief A sound slot
 */
typedef struct {
  char name[SFX_TEXT]; // Slot name.
  char path[SFX_TEXT]; // File path.
} sfx_slot_t;

/**
 * @brief A sound manifest
 */
typedef struct {
  sfx_slot_t slots[SFX_MAX]; // Slots.
  int count;                 // Number used.
} sfx_manifest_t;

/**
 * @brief Start an empty manifest
 *
 * @param m manifest
 * @return none
 */
void sfx_init(sfx_manifest_t *m);

/**
 * @brief Add a sound slot
 *
 * @param m manifest
 * @param name slot name
 * @param path file path
 * @return true when added
 */
bool sfx_add(sfx_manifest_t *m, const char *name, const char *path);

/**
 * @brief Find a slot by name
 *
 * @param m manifest
 * @param name slot name
 * @return index, or -1 when missing
 */
int sfx_find(const sfx_manifest_t *m, const char *name);

/**
 * @brief Path for a slot
 *
 * @param m manifest
 * @param name slot name
 * @return path, or empty string when missing
 */
const char *sfx_path(const sfx_manifest_t *m, const char *name);

/**
 * @brief Whether a path looks like an OGG file
 *
 * @param path file path
 * @return true when it ends with .ogg
 */
bool sfx_is_ogg(const char *path);

/**
 * @brief Whether the manifest is valid
 *
 * @param m manifest
 * @return true when valid
 */
bool sfx_valid(const sfx_manifest_t *m);

/**
 * @brief Whether a file really starts like an OGG file
 *
 * @param path file path
 * @return true when the first four bytes are OggS
 */
bool sfx_file_ok(const char *path);

#endif // SOUNDFX_H
