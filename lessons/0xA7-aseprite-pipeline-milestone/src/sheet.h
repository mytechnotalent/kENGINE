/**
 * @file sheet.h
 * @brief Header for sprite sheet metadata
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

#ifndef SHEET_H
#define SHEET_H

#include "raylib.h"
#include <stdbool.h>

// Maximum tags and name length.
#define TAG_MAX 4
#define TAG_NAME 16

/**
 * @brief A named range of frames
 */
typedef struct {
  char name[TAG_NAME]; // Tag name.
  int first;           // First frame.
  int count;           // Frames.
  float fps;           // Frames per second.
  bool loop;           // Repeat or stop at the end.
} tag_t;

/**
 * @brief A sprite sheet and its tags
 */
typedef struct {
  int frame_w, frame_h; // Cell size.
  int columns;          // Cells per row.
  int count;            // Cells.
  tag_t tags[TAG_MAX];  // Tags.
  int tag_count;        // Tags defined.
} sheet_t;

/**
 * @brief Describe a sheet
 *
 * @param s sheet
 * @param frame_w cell width
 * @param frame_h cell height
 * @param columns cells per row, at least 1
 * @param count cells
 * @return none
 */
void sheet_init(sheet_t *s, int frame_w, int frame_h, int columns, int count);

/**
 * @brief Add a named tag
 *
 * @param s sheet
 * @param name tag name
 * @param first first frame
 * @param count frames
 * @param fps playback rate
 * @param loop repeat or stop
 * @return tag index, or -1 when full or invalid
 */
int sheet_add_tag(sheet_t *s, const char *name, int first, int count, float fps,
                  bool loop);

/**
 * @brief Source rectangle of one frame
 *
 * @param s sheet
 * @param frame frame index
 * @return rectangle, empty when out of range
 */
Rectangle sheet_rect(const sheet_t *s, int frame);

/**
 * @brief Find a tag by name
 *
 * @param s sheet
 * @param name tag name
 * @return index, or -1
 */
int sheet_find(const sheet_t *s, const char *name);

/**
 * @brief Frame shown by a tag at a time
 *
 * @param s sheet
 * @param tag tag index
 * @param time seconds since the tag started
 * @return absolute frame index
 */
int sheet_frame(const sheet_t *s, int tag, float time);

#endif // SHEET_H
