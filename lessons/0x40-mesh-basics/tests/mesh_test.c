/**
 * @file mesh_test.c
 * @brief Tests for the CPU mesh builder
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

#include "mesh.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A fresh mesh is empty
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  mesh_t m;
  mesh_init(&m);
  assert(m.vcount == 0 && m.icount == 0 && mesh_triangles(&m) == 0);
}

/**
 * @brief A mesh holding one triangle
 *
 * @param m mesh
 * @return true when the triangle was added
 */
static bool one_triangle(mesh_t *m) {
  mesh_init(m);
  int a = mesh_add_vertex(m, (Vector3){0, 0, 0}, (Vector2){0, 0}, WHITE);
  int b = mesh_add_vertex(m, (Vector3){1, 0, 0}, (Vector2){1, 0}, WHITE);
  int c = mesh_add_vertex(m, (Vector3){0, 1, 0}, (Vector2){0, 1}, WHITE);
  return mesh_add_triangle(m, a, b, c);
}

/**
 * @brief A triangle stores three vertices and three indices
 *
 * @param none
 * @return none
 */
static void test_triangle(void) {
  mesh_t m;
  assert(one_triangle(&m));
  assert(m.vcount == 3 && m.icount == 3 && mesh_triangles(&m) == 1);
}

/**
 * @brief A mesh holding one unit quad
 *
 * @param m mesh
 * @return none
 */
static void one_quad(mesh_t *m) {
  Vector3 q[4] = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}};
  mesh_init(m);
  mesh_add_quad(m, q, WHITE);
}

/**
 * @brief A quad becomes four vertices and two triangles
 *
 * @param none
 * @return none
 */
static void test_quad(void) {
  mesh_t m;
  one_quad(&m);
  assert(m.vcount == 4 && m.icount == 6 && mesh_triangles(&m) == 2);
}

/**
 * @brief A CCW quad in the xy plane faces +z with matching UVs
 *
 * @param none
 * @return none
 */
static void test_quad_normal_uv(void) {
  mesh_t m;
  one_quad(&m);
  Vector3 n = mesh_normal(&m, 0);
  assert(fabsf(n.z - 1.0f) < EPS);
  assert(m.verts[0].uv.x == 0.0f && m.verts[0].uv.y == 1.0f);
  assert(m.verts[2].uv.x == 1.0f && m.verts[2].uv.y == 0.0f);
}

/**
 * @brief Out-of-range indices are refused without changing the mesh
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  mesh_t m;
  mesh_init(&m);
  assert(!mesh_add_triangle(&m, 0, 1, 2));
  assert(m.icount == 0);
}

/**
 * @brief A mesh holding a collinear triangle
 *
 * @param m mesh
 * @return none
 */
static void collinear(mesh_t *m) {
  mesh_init(m);
  int a = mesh_add_vertex(m, (Vector3){0, 0, 0}, (Vector2){0}, WHITE);
  int b = mesh_add_vertex(m, (Vector3){1, 0, 0}, (Vector2){0}, WHITE);
  int c = mesh_add_vertex(m, (Vector3){2, 0, 0}, (Vector2){0}, WHITE);
  mesh_add_triangle(m, a, b, c);
}

/**
 * @brief A degenerate triangle has no normal
 *
 * @param none
 * @return none
 */
static void test_degenerate(void) {
  mesh_t m;
  collinear(&m);
  Vector3 n = mesh_normal(&m, 0);
  assert(n.x == 0.0f && n.y == 0.0f && n.z == 0.0f);
}

/**
 * @brief The index buffer stops at capacity
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  mesh_t m;
  mesh_init(&m);
  Vector3 q[4] = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}};
  while (mesh_add_quad(&m, q, WHITE))
    ;
  assert(m.icount <= MESH_MAX_IDX && m.vcount <= MESH_MAX_VERTS);
}

int main(void) {
  test_empty(), test_triangle();
  test_quad(), test_quad_normal_uv(), test_invalid();
  test_degenerate(), test_capacity();
  return 0;
}
