/**
 * @file aseprite_test.c
 * @brief Tests for the Aseprite JSON reader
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
#include <assert.h>
#include <math.h>
#include <string.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// Four frames of 32x32 with mixed durations and three tags.
static const char *SAMPLE =
    "{\"frames\": ["
    "{\"frame\": {\"x\": 0, \"y\": 0, \"w\": 32, \"h\": 32}, \"duration\": "
    "100},"
    "{\"frame\": {\"x\": 32, \"y\": 0, \"w\": 32, \"h\": 32}, \"duration\": "
    "100},"
    "{\"frame\": {\"x\": 64, \"y\": 0, \"w\": 32, \"h\": 32}, \"duration\": "
    "200},"
    "{\"frame\": {\"x\": 96, \"y\": 0, \"w\": 32, \"h\": 32}, \"duration\": "
    "100}],"
    "\"meta\": {\"size\": {\"w\": 128, \"h\": 32}, \"frameTags\": ["
    "{\"name\": \"walk\", \"from\": 0, \"to\": 3, \"direction\": \"forward\"},"
    "{\"name\": \"back\", \"from\": 0, \"to\": 1, \"direction\": \"reverse\"},"
    "{\"name\": \"ping\", \"from\": 0, \"to\": 1, \"direction\": "
    "\"pingpong\"}]}}";

// Two frames, two good tags and four that must be skipped.
static const char *BAD_TAGS =
    "{\"frames\": [{\"duration\": 100}, {\"duration\": 100}],"
    "\"meta\": {\"frameTags\": ["
    "{\"name\": \"ok\", \"from\": 0, \"to\": 1},"
    "{\"name\": \"a name that is too long\", \"from\": 1, \"to\": 1},"
    "{\"name\": \"past\", \"from\": 0, \"to\": 2},"
    "{\"name\": \"neg\", \"from\": -1, \"to\": 1},"
    "{\"name\": \"swap\", \"from\": 1, \"to\": 0},"
    "{\"name\": \"none\"}]}}";

/**
 * @brief Frames, tags and size are read
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  ase_sheet_t s;
  assert(ase_load(&s, SAMPLE));
  assert(s.count == 4 && s.tag_count == 3);
  assert(s.width == 128 && s.height == 32);
  assert(strcmp(s.tags[0].name, "walk") == 0);
}

/**
 * @brief Rectangles and durations come through
 *
 * @param none
 * @return none
 */
static void test_data(void) {
  ase_sheet_t s;
  ase_load(&s, SAMPLE);
  assert(s.frames[1].rect.x == 32 && s.frames[1].rect.width == 32);
  assert(fabsf(s.frames[0].duration - 0.1f) < EPS);
  assert(fabsf(s.frames[2].duration - 0.2f) < EPS);
}

/**
 * @brief Forward playback respects durations and wraps
 *
 * @param none
 * @return none
 */
static void test_forward(void) {
  ase_sheet_t s;
  ase_load(&s, SAMPLE);
  assert(ase_frame_at(&s, 0, 0.0f) == 0);
  assert(ase_frame_at(&s, 0, 0.1f) == 1);
  assert(ase_frame_at(&s, 0, 0.25f) == 2);
  assert(ase_frame_at(&s, 0, 0.5f) == 0);
}

/**
 * @brief Reverse and ping-pong map time
 *
 * @param none
 * @return none
 */
static void test_directions(void) {
  ase_sheet_t s;
  ase_load(&s, SAMPLE);
  assert(ase_frame_at(&s, 1, 0.05f) == 1);
  assert(ase_frame_at(&s, 1, 0.15f) == 0);
  assert(ase_frame_at(&s, 2, 0.05f) == 0 && ase_frame_at(&s, 2, 0.15f) == 1);
  assert(ase_frame_at(&s, 2, 0.25f) == 0);
}

/**
 * @brief Bad JSON and bad tags are safe
 *
 * @param none
 * @return none
 */
static void test_guards(void) {
  ase_sheet_t s;
  assert(!ase_load(&s, "nope"));
  ase_load(&s, SAMPLE);
  assert(ase_frame_at(&s, -1, 1.0f) == 0);
}

/**
 * @brief Three frames of an eighth of a second under one ping-pong tag
 *
 * @param none
 * @return sheet
 */
static ase_sheet_t three_frames(void) {
  ase_sheet_t s = {.count = 3, .tag_count = 1};
  for (int i = 0; i < 3; ++i)
    s.frames[i].duration = 0.125f;
  s.tags[0] = (ase_tag_t){"p", 0, 2, ASE_PINGPONG};
  return s;
}

/**
 * @brief Ping-pong over three frames plays 0 1 2 1 and starts again
 *
 * @param none
 * @return none
 */
static void test_pingpong(void) {
  static const int EXPECT[] = {0, 1, 2, 1, 0, 1, 2, 1};
  ase_sheet_t s = three_frames();
  for (int i = 0; i < 8; ++i)
    assert(ase_frame_at(&s, 0, (float)i * 0.125f + 0.01f) == EXPECT[i]);
}

/**
 * @brief Tags outside the frames are skipped, missing fields get defaults
 *
 * @param none
 * @return none
 */
static void test_tags(void) {
  ase_sheet_t s;
  memset(&s, 'x', sizeof(s));
  assert(ase_load(&s, BAD_TAGS));
  assert(s.tag_count == 2 && s.tags[0].dir == ASE_FORWARD);
  assert(strcmp(s.tags[0].name, "ok") == 0 && s.tags[1].name[0] == '\0');
  assert(ase_frame_at(&s, 1, 0.0f) == 1);
}

/**
 * @brief A frame without a rectangle and odd numbers are safe
 *
 * @param none
 * @return none
 */
static void test_odd_frames(void) {
  ase_sheet_t s;
  assert(ase_load(&s, "{\"frames\": [{}, {\"frame\": {\"x\": 1e300}, "
                      "\"duration\": -5}]}"));
  assert(s.count == 2 && s.frames[0].rect.width == 0);
  assert(s.frames[1].rect.x == 0 && fabsf(s.frames[1].duration - 0.1f) < EPS);
  assert(!ase_load(&s, "{\"frames\": 5}") && !ase_load(&s, "[]"));
}

/**
 * @brief The hash export keyed by file name reads like the array
 *
 * @param none
 * @return none
 */
static void test_hash(void) {
  ase_sheet_t s;
  assert(ase_load(&s, "{\"frames\": {\"a 0.png\": {\"frame\": {\"w\": 8}},"
                      "\"a 1.png\": {\"frame\": {\"x\": 8, \"w\": 8}}}}"));
  assert(s.count == 2 && s.frames[1].rect.x == 8);
}

int main(void) {
  test_load(), test_data();
  test_forward(), test_directions(), test_guards();
  test_pingpong(), test_tags(), test_odd_frames(), test_hash();
  return 0;
}
