/**
 * @file mesh.c
 * @brief The CPU mesh builder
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
#include "raymath.h"

void mesh_init(mesh_t *m) {
  m->vcount = 0;
  m->icount = 0;
}

int mesh_add_vertex(mesh_t *m, Vector3 pos, Vector2 uv, Color color) {
  if (m->vcount >= MESH_MAX_VERTS)
    return -1;
  vertex_t *v = &m->verts[m->vcount];
  *v = (vertex_t){pos, uv, color};
  return m->vcount++;
}

/**
 * @brief Whether an index names an existing vertex
 *
 * @param m mesh
 * @param i index
 * @return true when valid
 */
static bool index_ok(const mesh_t *m, int i) { return i >= 0 && i < m->vcount; }

/**
 * @brief Whether a triangle can be added
 *
 * @param m mesh
 * @param a first index
 * @param b second index
 * @param c third index
 * @return true when indices exist and there is room
 */
static bool tri_ok(const mesh_t *m, int a, int b, int c) {
  return index_ok(m, a) && index_ok(m, b) && index_ok(m, c) &&
         m->icount + 3 <= MESH_MAX_IDX;
}

bool mesh_add_triangle(mesh_t *m, int a, int b, int c) {
  if (!tri_ok(m, a, b, c))
    return false;
  m->idx[m->icount] = (unsigned short)a,
  m->idx[m->icount + 1] = (unsigned short)b,
  m->idx[m->icount + 2] = (unsigned short)c, m->icount += 3;
  return true;
}

bool mesh_add_quad(mesh_t *m, const Vector3 corners[4], Color color) {
  int a = mesh_add_vertex(m, corners[0], (Vector2){0, 1}, color);
  int b = mesh_add_vertex(m, corners[1], (Vector2){1, 1}, color);
  int c = mesh_add_vertex(m, corners[2], (Vector2){1, 0}, color);
  int d = mesh_add_vertex(m, corners[3], (Vector2){0, 0}, color);
  return mesh_add_triangle(m, a, b, c) && mesh_add_triangle(m, a, c, d);
}

/**
 * @brief Position of one corner of a triangle
 *
 * @param m mesh
 * @param tri triangle
 * @param k corner 0..2
 * @return position
 */
static Vector3 corner(const mesh_t *m, int tri, int k) {
  return m->verts[m->idx[tri * 3 + k]].pos;
}

/**
 * @brief Unnormalized normal of one triangle
 *
 * @param m mesh
 * @param tri triangle
 * @return cross product of two edges
 */
static Vector3 tri_cross(const mesh_t *m, int tri) {
  Vector3 a = corner(m, tri, 0);
  return Vector3CrossProduct(Vector3Subtract(corner(m, tri, 1), a),
                             Vector3Subtract(corner(m, tri, 2), a));
}

Vector3 mesh_normal(const mesh_t *m, int tri) {
  if (tri < 0 || tri * 3 + 2 >= m->icount)
    return (Vector3){0};
  Vector3 n = tri_cross(m, tri);
  float len = Vector3Length(n);
  return len > 0.0001f ? Vector3Scale(n, 1.0f / len) : (Vector3){0};
}

int mesh_triangles(const mesh_t *m) { return m->icount / 3; }
