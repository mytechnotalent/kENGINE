/**
 * @file sheet.c
 * @brief Sprite sheet metadata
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

#include "sheet.h"
#include <stdio.h>
#include <string.h>

void sheet_init(sheet_t *s, int frame_w, int frame_h, int columns, int count) {
  s->frame_w = frame_w, s->frame_h = frame_h;
  s->columns = columns > 0 ? columns : 1;
  s->count = count;
  s->tag_count = 0;
}

/**
 * @brief Fill one tag, copying the name
 *
 * @param t tag
 * @param name tag name
 * @param first first frame
 * @param count frames
 * @param fps playback rate
 * @param loop repeat or stop
 * @return none
 */
static void set_tag(tag_t *t, const char *name, int first, int count, float fps,
                    bool loop) {
  *t = (tag_t){"", first, count, fps, loop};
  snprintf(t->name, TAG_NAME, "%s", name);
}

/**
 * @brief Whether a frame range lies inside the sheet
 *
 * @param s sheet
 * @param first first frame
 * @param count frames
 * @return true when every frame exists
 */
static bool in_sheet(const sheet_t *s, int first, int count) {
  return first >= 0 && count > 0 && count <= s->count - first;
}

int sheet_add_tag(sheet_t *s, const char *name, int first, int count, float fps,
                  bool loop) {
  if (s->tag_count >= TAG_MAX || name == NULL || !in_sheet(s, first, count))
    return -1;
  set_tag(&s->tags[s->tag_count], name, first, count, fps, loop);
  return s->tag_count++;
}

Rectangle sheet_rect(const sheet_t *s, int frame) {
  if (frame < 0 || frame >= s->count)
    return (Rectangle){0};
  int x = frame % s->columns, y = frame / s->columns;
  return (Rectangle){(float)(x * s->frame_w), (float)(y * s->frame_h),
                     (float)s->frame_w, (float)s->frame_h};
}

int sheet_find(const sheet_t *s, const char *name) {
  for (int i = 0; i < s->tag_count; ++i)
    if (strcmp(s->tags[i].name, name) == 0)
      return i;
  return -1;
}

/**
 * @brief Frame offset within a tag, wrapping or clamping
 *
 * @param t tag
 * @param n elapsed frame count
 * @return offset in 0..count-1
 */
static int wrap_frame(const tag_t *t, int n) {
  if (t->loop)
    return n % t->count;
  return n < t->count ? n : t->count - 1;
}

int sheet_frame(const sheet_t *s, int tag, float time) {
  if (tag < 0 || tag >= s->tag_count || s->tags[tag].fps <= 0.0f)
    return 0;
  const tag_t *t = &s->tags[tag];
  return t->first + wrap_frame(t, time > 0.0f ? (int)(time * t->fps) : 0);
}
