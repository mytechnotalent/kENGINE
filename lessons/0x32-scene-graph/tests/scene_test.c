/**
 * @file scene_test.c
 * @brief Tests for the node hierarchy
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

#include "scene.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A root's world transform is its local transform
 *
 * @param none
 * @return none
 */
static void test_root(void) {
  scene_t s;
  scene_init(&s);
  int a = scene_add(&s, -1, (Vector2){10, 20});
  Vector2 p = mat3_apply(scene_world(&s, a), (Vector2){0, 0});
  assert(fabsf(p.x - 10.0f) < EPS && fabsf(p.y - 20.0f) < EPS);
}

/**
 * @brief A child inherits its parent's translation
 *
 * @param none
 * @return none
 */
static void test_translate(void) {
  scene_t s;
  scene_init(&s);
  int a = scene_add(&s, -1, (Vector2){100, 0});
  int b = scene_add(&s, a, (Vector2){10, 0});
  Vector2 p = mat3_apply(scene_world(&s, b), (Vector2){0, 0});
  assert(fabsf(p.x - 110.0f) < EPS && fabsf(p.y) < EPS);
}

/**
 * @brief A scene with a root and a child offset 10 to the right
 *
 * @param s scene
 * @param b receives the child index
 * @return the root index
 */
static int pair(scene_t *s, int *b) {
  scene_init(s);
  int a = scene_add(s, -1, (Vector2){0, 0});
  *b = scene_add(s, a, (Vector2){10, 0});
  return a;
}

/**
 * @brief Parent rotation rotates the child's offset
 *
 * @param none
 * @return none
 */
static void test_rotate(void) {
  scene_t s;
  int b;
  int a = pair(&s, &b);
  s.nodes[a].rot = PI / 2.0f;
  Vector2 p = mat3_apply(scene_world(&s, b), (Vector2){0, 0});
  assert(fabsf(p.x) < EPS && fabsf(p.y - 10.0f) < EPS);
}

/**
 * @brief Parent scale multiplies the child's offset
 *
 * @param none
 * @return none
 */
static void test_scale(void) {
  scene_t s;
  int b;
  int a = pair(&s, &b);
  s.nodes[a].scale = 2.0f;
  Vector2 p = mat3_apply(scene_world(&s, b), (Vector2){0, 0});
  assert(fabsf(p.x - 20.0f) < EPS);
}

/**
 * @brief A detached child at 5 and a node at 50
 *
 * @param s scene
 * @param a receives the 50 node
 * @param c receives the child
 * @return none
 */
static void attach_setup(scene_t *s, int *a, int *c) {
  scene_init(s);
  *a = scene_add(s, -1, (Vector2){50, 0});
  int b = scene_add(s, -1, (Vector2){0, 0});
  *c = scene_add(s, b, (Vector2){5, 0});
}

/**
 * @brief Attaching moves a node under its parent
 *
 * @param none
 * @return none
 */
static void test_attach(void) {
  scene_t s;
  int a, c;
  attach_setup(&s, &a, &c);
  assert(scene_attach(&s, c, a));
  assert(fabsf(mat3_apply(scene_world(&s, c), (Vector2){0, 0}).x - 55.0f) <
         EPS);
}

/**
 * @brief Detaching restores a node's own offset
 *
 * @param none
 * @return none
 */
static void test_detach(void) {
  scene_t s;
  int a, c;
  attach_setup(&s, &a, &c);
  scene_attach(&s, c, a);
  assert(scene_detach(&s, c));
  assert(fabsf(mat3_apply(scene_world(&s, c), (Vector2){0, 0}).x - 5.0f) < EPS);
}

/**
 * @brief Cycles and self-attach are refused
 *
 * @param none
 * @return none
 */
static void test_cycles(void) {
  scene_t s;
  scene_init(&s);
  int a = scene_add(&s, -1, (Vector2){0, 0});
  int b = scene_add(&s, a, (Vector2){0, 0});
  assert(!scene_attach(&s, a, b));
  assert(!scene_attach(&s, a, a));
}

/**
 * @brief Bad indices are refused
 *
 * @param none
 * @return none
 */
static void test_bad_index(void) {
  scene_t s;
  scene_init(&s);
  int a = scene_add(&s, -1, (Vector2){0, 0});
  assert(!scene_attach(&s, a, 99));
}

/**
 * @brief Child counts follow the sibling list
 *
 * @param none
 * @return none
 */
static void test_children(void) {
  scene_t s;
  scene_init(&s);
  int a = scene_add(&s, -1, (Vector2){0, 0});
  scene_add(&s, a, (Vector2){0, 0});
  scene_add(&s, a, (Vector2){0, 0});
  assert(scene_children(&s, a) == 2);
}

/**
 * @brief Detaching a child lowers the count
 *
 * @param none
 * @return none
 */
static void test_children_detach(void) {
  scene_t s;
  scene_init(&s);
  int a = scene_add(&s, -1, (Vector2){0, 0});
  scene_add(&s, a, (Vector2){0, 0});
  scene_detach(&s, 1);
  assert(scene_children(&s, a) == 0);
}

/**
 * @brief Adding stops at SCENE_MAX
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  scene_t s;
  scene_init(&s);
  for (int i = 0; i < SCENE_MAX; ++i)
    assert(scene_add(&s, -1, (Vector2){0, 0}) == i);
  assert(scene_add(&s, -1, (Vector2){0, 0}) == -1);
}

int main(void) {
  test_root(), test_translate(), test_rotate();
  test_scale(), test_attach(), test_detach();
  test_cycles(), test_bad_index();
  test_children(), test_children_detach(), test_capacity();
  return 0;
}
