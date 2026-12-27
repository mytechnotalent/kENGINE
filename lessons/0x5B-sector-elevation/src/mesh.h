/**
 * @file mesh.h
 * @brief Header for the CPU mesh builder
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

#ifndef MESH_H
#define MESH_H

#include "raylib.h"
#include <stdbool.h>

// Maximum vertices and indices.
#define MESH_MAX_VERTS 1024
#define MESH_MAX_IDX 3072

/**
 * @brief One vertex
 */
typedef struct {
  Vector3 pos; // Position.
  Vector2 uv;  // Texture coordinate.
  Color color; // Vertex color.
} vertex_t;

/**
 * @brief CPU mesh being built
 */
typedef struct {
  vertex_t verts[MESH_MAX_VERTS];   // Vertices.
  unsigned short idx[MESH_MAX_IDX]; // Indices.
  int vcount;                       // Vertices used.
  int icount;                       // Indices used.
} mesh_t;

/**
 * @brief Empty the mesh
 *
 * @param m mesh
 * @return none
 */
void mesh_init(mesh_t *m);

/**
 * @brief Add one vertex
 *
 * @param m mesh
 * @param pos position
 * @param uv texture coordinate
 * @param color vertex color
 * @return new index, or -1 when full
 */
int mesh_add_vertex(mesh_t *m, Vector3 pos, Vector2 uv, Color color);

/**
 * @brief Add a triangle, counter-clockwise when seen from the front
 *
 * @param m mesh
 * @param a first index
 * @param b second index
 * @param c third index
 * @return false on invalid indices or a full buffer
 */
bool mesh_add_triangle(mesh_t *m, int a, int b, int c);

/**
 * @brief Add a quad as four vertices and two triangles
 *
 * @param m mesh
 * @param corners four corners, counter-clockwise: bottom-left first
 * @param color vertex color
 * @return false when full
 */
bool mesh_add_quad(mesh_t *m, const Vector3 corners[4], Color color);

/**
 * @brief Unit normal of one triangle
 *
 * @param m mesh
 * @param tri triangle index
 * @return normal, zero for a degenerate or invalid triangle
 */
Vector3 mesh_normal(const mesh_t *m, int tri);

/**
 * @brief Number of complete triangles
 *
 * @param m mesh
 * @return count
 */
int mesh_triangles(const mesh_t *m);

#endif // MESH_H
