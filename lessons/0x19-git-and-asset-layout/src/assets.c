/**
 * @file assets.c
 * @brief Asset classification and naming rules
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

#include "assets.h"
#include <string.h>

/**
 * @brief One known extension and its kind
 */
typedef struct {
  const char *ext;   // Extension without the dot.
  asset_kind_t kind; // Kind it maps to.
} ext_kind_t;

// Known extensions. Everything else is ASSET_BINARY.
static const ext_kind_t EXTENSIONS[] = {
    {"png", ASSET_IMAGE}, {"jpg", ASSET_IMAGE}, {"wav", ASSET_AUDIO},
    {"ogg", ASSET_AUDIO}, {"mp3", ASSET_AUDIO}, {"c", ASSET_TEXT},
    {"h", ASSET_TEXT},    {"md", ASSET_TEXT},   {"json", ASSET_TEXT},
    {"cfg", ASSET_TEXT},  {"tmx", ASSET_TEXT},
};
// Number of known extensions.
#define EXT_COUNT (int)(sizeof(EXTENSIONS) / sizeof(EXTENSIONS[0]))

const char *asset_ext(const char *path) {
  const char *dot = strrchr(path, '.');
  const char *slash = strrchr(path, '/');
  if (dot == NULL || (slash != NULL && dot < slash))
    return "";
  return dot + 1;
}

asset_kind_t asset_kind(const char *path) {
  const char *ext = asset_ext(path);
  for (int i = 0; i < EXT_COUNT; ++i)
    if (strcmp(ext, EXTENSIONS[i].ext) == 0)
      return EXTENSIONS[i].kind;
  return ASSET_BINARY;
}

const char *asset_kind_name(asset_kind_t kind) {
  static const char *names[ASSET_KINDS] = {"text", "image", "audio", "binary"};
  if (kind < 0 || kind >= ASSET_KINDS)
    return "?";
  return names[kind];
}

// Well-known names that keep their capitals.
static const char *const STANDARD[] = {"README.md", "Makefile", "LICENSE"};
// Number of well-known names.
#define STANDARD_COUNT (int)(sizeof(STANDARD) / sizeof(STANDARD[0]))

/**
 * @brief Where the part of a path that must follow the rules ends
 *
 * @param path file path
 * @return start of a well-known file name, or the end of the path
 */
static const char *rules_end(const char *path) {
  const char *slash = strrchr(path, '/');
  const char *name = slash ? slash + 1 : path;
  for (int i = 0; i < STANDARD_COUNT; ++i)
    if (strcmp(name, STANDARD[i]) == 0)
      return name;
  return path + strlen(path);
}

/**
 * @brief Whether a character is allowed in a name
 *
 * @param c character
 * @return true for a-z, 0-9 and _ - . /
 */
static bool char_ok(char c) {
  bool letter = c >= 'a' && c <= 'z', digit = c >= '0' && c <= '9';
  return letter || digit || c == '_' || c == '-' || c == '.' || c == '/';
}

bool asset_name_ok(const char *path) {
  const char *end = rules_end(path);
  for (const char *p = path; p < end; ++p)
    if (!char_ok(*p))
      return false;
  return true;
}
