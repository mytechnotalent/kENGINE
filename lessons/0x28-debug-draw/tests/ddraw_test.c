/**
 * @file ddraw_test.c
 * @brief Tests for the debug draw queue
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

#include "ddraw.h"
#include <assert.h>

/**
 * @brief A new queue is empty and enabled
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  ddraw_t d;
  ddraw_init(&d);
  assert(d.count == 0 && d.enabled);
}

/**
 * @brief A queued line keeps its endpoints and color
 *
 * @param none
 * @return none
 */
static void test_line(void) {
  ddraw_t d;
  ddraw_init(&d);
  assert(ddraw_line(&d, (Vector3){1, 2, 3}, (Vector3){4, 5, 6}, RED));
  assert(d.count == 1 && d.items[0].kind == DEBUG_LINE);
  assert(d.items[0].a.x == 1 && d.items[0].b.z == 6);
}

/**
 * @brief Box and sphere store their sizes
 *
 * @param none
 * @return none
 */
static void test_box_sphere(void) {
  ddraw_t d;
  ddraw_init(&d);
  ddraw_box(&d, (Vector3){0, 0, 0}, (Vector3){2, 2, 2}, GREEN);
  ddraw_sphere(&d, (Vector3){0, 0, 0}, 3.0f, BLUE);
  assert(d.items[0].b.x == 2.0f && d.items[1].b.x == 3.0f);
}

/**
 * @brief Text stores the borrowed string
 *
 * @param none
 * @return none
 */
static void test_text(void) {
  ddraw_t d;
  ddraw_init(&d);
  ddraw_text(&d, (Vector3){0, 0, 0}, "hi", WHITE);
  assert(d.items[0].text[0] == 'h');
}

/**
 * @brief The queue stops at its capacity
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  ddraw_t d;
  ddraw_init(&d);
  for (int i = 0; i < DDRAW_MAX; ++i)
    assert(ddraw_line(&d, (Vector3){0}, (Vector3){1, 0, 0}, RED));
  assert(!ddraw_line(&d, (Vector3){0}, (Vector3){1, 0, 0}, RED));
}

/**
 * @brief Clearing drops the commands but keeps the toggle
 *
 * @param none
 * @return none
 */
static void test_clear(void) {
  ddraw_t d;
  ddraw_init(&d);
  ddraw_line(&d, (Vector3){0}, (Vector3){1, 0, 0}, RED);
  d.enabled = false;
  ddraw_clear(&d);
  assert(d.count == 0 && !d.enabled);
}

/**
 * @brief Points behind the camera are told apart from points ahead
 *
 * @param none
 * @return none
 */
static void test_in_front(void) {
  Camera3D cam = {{0, 2, 4}, {0, 2, 3}, {0, 1, 0}, 60.0f, CAMERA_PERSPECTIVE};
  assert(ddraw_in_front((Vector3){0, 2, -6}, cam));
  assert(ddraw_in_front((Vector3){9, 0, 3}, cam));
  assert(!ddraw_in_front((Vector3){1, 2, 14}, cam));
  assert(!ddraw_in_front(cam.position, cam));
}

int main(void) {
  test_init(), test_line();
  test_box_sphere(), test_text(), test_full(), test_clear();
  test_in_front();
  return 0;
}
