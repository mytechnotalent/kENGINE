/**
 * @file soundfx.c
 * @brief Manifest of sound files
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

#include "soundfx.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Copy a text that is known to fit
 *
 * @param dst field of SFX_TEXT bytes
 * @param src text
 * @return none
 */
static void copy_text(char *dst, const char *src) {
  snprintf(dst, SFX_TEXT, "%s", src);
}

void sfx_init(sfx_manifest_t *m) { m->count = 0; }

/**
 * @brief Whether a text is missing, empty or too long for a slot
 *
 * @param text text, may be NULL
 * @return true when it cannot be stored
 */
static bool bad_text(const char *text) {
  return text == NULL || text[0] == '\0' || strlen(text) >= SFX_TEXT;
}

/**
 * @brief Whether a slot must be refused
 *
 * @param m manifest
 * @param name slot name
 * @param path file path
 * @return true when the manifest is full, a text is bad or the name is taken
 */
static bool bad_slot(const sfx_manifest_t *m, const char *name,
                     const char *path) {
  if (m->count >= SFX_MAX || bad_text(name) || bad_text(path))
    return true;
  return sfx_find(m, name) >= 0;
}

bool sfx_add(sfx_manifest_t *m, const char *name, const char *path) {
  if (bad_slot(m, name, path))
    return false;
  copy_text(m->slots[m->count].name, name);
  copy_text(m->slots[m->count].path, path);
  m->count++;
  return true;
}

int sfx_find(const sfx_manifest_t *m, const char *name) {
  if (name == NULL)
    return -1;
  for (int i = 0; i < m->count; ++i)
    if (strcmp(m->slots[i].name, name) == 0)
      return i;
  return -1;
}

const char *sfx_path(const sfx_manifest_t *m, const char *name) {
  int i = sfx_find(m, name);
  if (i < 0)
    return "";
  return m->slots[i].path;
}

/**
 * @brief Whether a string ends with a suffix
 *
 * @param text text
 * @param suffix suffix
 * @return true when it ends with suffix
 */
static bool ends_with(const char *text, const char *suffix) {
  size_t tl = strlen(text);
  size_t sl = strlen(suffix);
  if (sl > tl)
    return false;
  return strcmp(text + tl - sl, suffix) == 0;
}

bool sfx_is_ogg(const char *path) {
  if (path == NULL)
    return false;
  return ends_with(path, ".ogg");
}

bool sfx_valid(const sfx_manifest_t *m) {
  for (int i = 0; i < m->count; ++i)
    if (!sfx_is_ogg(m->slots[i].path))
      return false;
  return m->count > 0;
}

bool sfx_file_ok(const char *path) {
  char magic[4] = {0};
  FILE *f = path != NULL ? fopen(path, "rb") : NULL;
  if (f == NULL)
    return false;
  size_t n = fread(magic, 1, sizeof(magic), f);
  return fclose(f) == 0 && n == 4 && memcmp(magic, "OggS", 4) == 0;
}
