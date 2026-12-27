/**
 * @file assets.h
 * @brief Header for asset classification and naming rules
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

#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>

/**
 * @brief Kinds of files in the project
 */
typedef enum {
  ASSET_TEXT,   // Source, docs, maps, config.
  ASSET_IMAGE,  // PNG and JPG.
  ASSET_AUDIO,  // WAV, OGG and MP3.
  ASSET_BINARY, // Aseprite, icons and everything unknown.
  ASSET_KINDS,  // Number of kinds.
} asset_kind_t;

/**
 * @brief Extension of a path, without the dot
 *
 * @param path file path
 * @return extension, or an empty string when there is none
 */
const char *asset_ext(const char *path);

/**
 * @brief Classify a path by its extension
 *
 * @param path file path
 * @return kind, ASSET_BINARY when unknown
 */
asset_kind_t asset_kind(const char *path);

/**
 * @brief Display name of a kind
 *
 * @param kind kind
 * @return short name, or "?" when out of range
 */
const char *asset_kind_name(asset_kind_t kind);

/**
 * @brief Whether the path follows the naming rules
 *
 * Lowercase letters, digits, and the separators `_ - . /` are accepted.
 * The file names README.md, Makefile and LICENSE are accepted as they are.
 *
 * @param path file path
 * @return true when the name is clean
 */
bool asset_name_ok(const char *path);

#endif // ASSETS_H
