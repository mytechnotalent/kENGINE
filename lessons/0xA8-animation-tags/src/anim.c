/**
 * @file anim.c
 * @brief An animation player for sheet tags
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

#include "anim.h"
#include <math.h>
#include <stddef.h>

void anim_init(anim_t *a, const sheet_t *s, int tag) {
  a->sheet = s;
  a->tag = tag;
  a->time = 0.0f;
  a->playing = false;
}

void anim_play(anim_t *a) { a->playing = true; }

void anim_stop(anim_t *a) {
  a->playing = false;
  a->time = 0.0f;
}

float anim_length(const sheet_t *s, int tag) {
  if (s == NULL || tag < 0 || tag >= s->tag_count || s->tags[tag].fps <= 0.0f)
    return 0.0f;
  return (float)s->tags[tag].count / s->tags[tag].fps;
}

/**
 * @brief Keep the time inside one pass of the tag
 *
 * @param a anim with a positive length
 * @param length seconds for one pass
 * @return none
 */
static void end_pass(anim_t *a, float length) {
  if (a->sheet->tags[a->tag].loop) {
    a->time = fmodf(a->time, length);
    return;
  }
  a->time = length;
  a->playing = false;
}

void anim_update(anim_t *a, float dt) {
  if (!a->playing)
    return;
  a->time += dt;
  float length = anim_length(a->sheet, a->tag);
  if (length > 0.0f && a->time >= length)
    end_pass(a, length);
}

int anim_frame(const anim_t *a) {
  if (a->sheet == NULL)
    return 0;
  return sheet_frame(a->sheet, a->tag, a->time);
}

bool anim_playing(const anim_t *a) { return a->playing; }
