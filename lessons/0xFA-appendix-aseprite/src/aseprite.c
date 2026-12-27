/**
 * @file aseprite.c
 * @brief Reading Aseprite's JSON export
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "aseprite.h"
#include "json.h"
#include <math.h>
#include <string.h>

// Milliseconds a frame shows when the file does not say.
#define DEFAULT_MS 100.0
// Largest whole number accepted from the file.
#define WHOLE_MAX 1000000.0

/**
 * @brief Read a whole number that is safe to store in an int
 *
 * @param v node, or NULL
 * @return the number, -1 when missing, negative or too large
 */
static int whole(const json_node_t *v) {
  double n = json_number(v, -1.0);
  return n >= 0.0 && n <= WHOLE_MAX ? (int)n : -1;
}

/**
 * @brief Read one number of a rectangle
 *
 * @param j document
 * @param f frame object, or NULL
 * @param key member name
 * @return the number, 0 when missing
 */
static float side(const json_t *j, const json_node_t *f, const char *key) {
  int n = whole(json_get(j, f, key));
  return n > 0 ? (float)n : 0.0f;
}

/**
 * @brief Read the source rectangle of a frame
 *
 * @param j document
 * @param o frame entry
 * @return rectangle, empty when missing
 */
static Rectangle read_rect(const json_t *j, const json_node_t *o) {
  const json_node_t *f = json_get(j, o, "frame");
  return (Rectangle){side(j, f, "x"), side(j, f, "y"), side(j, f, "w"),
                     side(j, f, "h")};
}

/**
 * @brief Append one frame
 *
 * @param s sheet
 * @param j document
 * @param o frame entry
 * @return none
 */
static void read_frame(ase_sheet_t *s, const json_t *j, const json_node_t *o) {
  if (s->count >= ASE_MAX)
    return;
  ase_frame_t *f = &s->frames[s->count++];
  double ms = json_number(json_get(j, o, "duration"), DEFAULT_MS);
  f->rect = read_rect(j, o);
  f->duration = (float)(ms > 0.0 ? ms : DEFAULT_MS) / 1000.0f;
}

/**
 * @brief Playback direction from its name
 *
 * @param dir name in the file
 * @return direction, forward when unknown
 */
static ase_dir_t direction_of(const char *dir) {
  if (strcmp(dir, "reverse") == 0)
    return ASE_REVERSE;
  if (strncmp(dir, "pingpong", 8) == 0)
    return ASE_PINGPONG;
  return ASE_FORWARD;
}

/**
 * @brief Read the playback direction of a tag
 *
 * @param j document
 * @param o tag entry
 * @return direction, forward when missing
 */
static ase_dir_t read_dir(const json_t *j, const json_node_t *o) {
  char dir[32] = "";
  json_string(json_get(j, o, "direction"), dir, sizeof(dir));
  return direction_of(dir);
}

/**
 * @brief Read one tag, every missing field gets a safe value
 *
 * @param j document
 * @param o tag entry
 * @return tag
 */
static ase_tag_t tag_from(const json_t *j, const json_node_t *o) {
  ase_tag_t t = {"", whole(json_get(j, o, "from")), whole(json_get(j, o, "to")),
                 read_dir(j, o)};
  json_string(json_get(j, o, "name"), t.name, ASE_NAME);
  return t;
}

/**
 * @brief Append one tag when its range lies inside the sheet
 *
 * @param s sheet, its frames already read
 * @param j document
 * @param o tag entry
 * @return none
 */
static void read_tag(ase_sheet_t *s, const json_t *j, const json_node_t *o) {
  ase_tag_t t = tag_from(j, o);
  if (s->tag_count >= ASE_TAGS || t.from < 0 || t.to < t.from ||
      t.to >= s->count)
    return;
  s->tags[s->tag_count++] = t;
}

/**
 * @brief Read the sheet size
 *
 * @param s sheet
 * @param j document
 * @param meta meta object, or NULL
 * @return none
 */
static void read_size(ase_sheet_t *s, const json_t *j,
                      const json_node_t *meta) {
  const json_node_t *size = json_get(j, meta, "size");
  s->width = (int)side(j, size, "w");
  s->height = (int)side(j, size, "h");
}

/**
 * @brief Read every frame, from an array or from an object keyed by file name
 *
 * @param s sheet
 * @param j document
 * @param root document root
 * @return none
 */
static void read_frames(ase_sheet_t *s, const json_t *j,
                        const json_node_t *root) {
  const json_node_t *frames = json_get(j, root, "frames");
  for (int i = 0; i < json_child_count(j, frames) && i < ASE_MAX; ++i)
    read_frame(s, j, json_at(j, frames, i));
}

/**
 * @brief Read every tag
 *
 * @param s sheet, its frames already read
 * @param j document
 * @param meta meta object, or NULL
 * @return none
 */
static void read_tags(ase_sheet_t *s, const json_t *j,
                      const json_node_t *meta) {
  const json_node_t *tags = json_get(j, meta, "frameTags");
  for (int i = 0; i < json_child_count(j, tags); ++i)
    read_tag(s, j, json_at(j, tags, i));
}

/**
 * @brief Read every part, frames before the tags that refer to them
 *
 * @param s sheet
 * @param j document
 * @return none
 */
static void read_all(ase_sheet_t *s, const json_t *j) {
  const json_node_t *root = json_root(j), *meta = json_get(j, root, "meta");
  read_size(s, j, meta);
  read_frames(s, j, root);
  read_tags(s, j, meta);
}

bool ase_load(ase_sheet_t *s, const char *json) {
  static json_t doc;
  memset(s, 0, sizeof(*s));
  if (json_parse(&doc, json))
    read_all(s, &doc);
  return s->count > 0;
}

/**
 * @brief Steps in one cycle of a tag
 *
 * @param t tag
 * @return frame count, or both ways without repeating the ends for ping-pong
 */
static int step_count(const ase_tag_t *t) {
  int n = t->to - t->from + 1;
  return t->dir == ASE_PINGPONG && n > 2 ? 2 * n - 2 : n;
}

/**
 * @brief Frame shown at one step of the cycle
 *
 * @param t tag
 * @param k step, from 0
 * @return frame index
 */
static int step_frame(const ase_tag_t *t, int k) {
  int n = t->to - t->from + 1;
  int i = k < n ? k : 2 * n - 2 - k;
  return t->dir == ASE_REVERSE ? t->to - i : t->from + i;
}

/**
 * @brief Seconds in one cycle of a tag
 *
 * @param s sheet
 * @param t tag
 * @return sum of the durations of all steps
 */
static float cycle_time(const ase_sheet_t *s, const ase_tag_t *t) {
  float sum = 0.0f;
  for (int k = 0; k < step_count(t); ++k)
    sum += s->frames[step_frame(t, k)].duration;
  return sum;
}

/**
 * @brief Walk the steps of a cycle until the time is used up
 *
 * @param s sheet
 * @param t tag
 * @param left seconds into the cycle
 * @return frame index
 */
static int walk(const ase_sheet_t *s, const ase_tag_t *t, float left) {
  int k = 0, last = step_count(t) - 1;
  while (k < last && left >= s->frames[step_frame(t, k)].duration)
    left -= s->frames[step_frame(t, k++)].duration;
  return step_frame(t, k);
}

int ase_frame_at(const ase_sheet_t *s, int tag, float time) {
  if (tag < 0 || tag >= s->tag_count)
    return 0;
  const ase_tag_t *t = &s->tags[tag];
  return walk(s, t, fmodf(time, cycle_time(s, t)));
}
