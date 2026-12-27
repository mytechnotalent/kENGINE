/**
 * @file aseprite.h
 * @brief Header for reading Aseprite's JSON export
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

#ifndef ASEPRITE_H
#define ASEPRITE_H

#include "raylib.h"
#include <stdbool.h>

// Maximum frames and tags.
#define ASE_MAX 64
#define ASE_TAGS 8
// Maximum tag name including the terminator.
#define ASE_NAME 16

/**
 * @brief Directions Aseprite tags can play.
 */
typedef enum {
  ASE_FORWARD,  // 0 to n.
  ASE_REVERSE,  // n to 0.
  ASE_PINGPONG, // 0 to n and back, the end frames play once.
} ase_dir_t;

/**
 * @brief One exported frame.
 */
typedef struct {
  Rectangle rect; // Source rectangle in the sheet.
  float duration; // Seconds.
} ase_frame_t;

/**
 * @brief One exported tag.
 */
typedef struct {
  char name[ASE_NAME]; // Tag name.
  int from, to;        // Frame range.
  ase_dir_t dir;       // Playback direction.
} ase_tag_t;

/**
 * @brief Everything read from one export.
 */
typedef struct {
  ase_frame_t frames[ASE_MAX]; // Frames.
  int count;                   // Frames read.
  ase_tag_t tags[ASE_TAGS];    // Tags.
  int tag_count;               // Tags read.
  int width, height;           // Sheet size.
} ase_sheet_t;

/**
 * @brief Parse an Aseprite JSON export.
 *
 * Reads "frames" as an array or as an object keyed by file name, with
 * per-frame durations, and meta.frameTags. Tags outside the frames are skipped.
 *
 * @param s sheet.
 * @param json text.
 * @return true when at least one frame was read.
 */
bool ase_load(ase_sheet_t *s, const char *json);

/**
 * @brief Frame shown by a tag at a time, honoring per-frame durations.
 *
 * @param s sheet.
 * @param tag tag index.
 * @param time seconds since the tag started.
 * @return absolute frame index.
 */
int ase_frame_at(const ase_sheet_t *s, int tag, float time);

#endif // ASEPRITE_H
