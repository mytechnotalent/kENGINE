/**
 * @file material.h
 * @brief Header for material state and draw sorting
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

#ifndef MATERIAL_H
#define MATERIAL_H

#include "raylib.h"
#include <stdbool.h>

// Maximum draws in one list.
#define DRAW_MAX 256

/**
 * @brief State that travels with one draw
 */
typedef struct {
  int shader;  // Shader id.
  int texture; // Diffuse texture id.
  int blend;   // Blend mode.
  bool cull;   // Backface culling.
  Color tint;  // Multiplicative color.
} material_t;

/**
 * @brief One draw request
 */
typedef struct {
  material_t mat; // Material.
  Vector2 pos;    // Top-left in pixels.
  float size;     // Square size.
  int id;         // Original order, for stability checks.
} draw_t;

/**
 * @brief Build a material
 *
 * @param shader shader id
 * @param texture texture id
 * @param blend blend mode
 * @param cull culling flag
 * @param tint tint color
 * @return material
 */
material_t material_make(int shader, int texture, int blend, bool cull,
                         Color tint);

/**
 * @brief Whether every field matches
 *
 * @param a first
 * @param b second
 * @return true when equal
 */
bool material_equal(material_t a, material_t b);

/**
 * @brief Strict ordering by shader, texture, blend, cull
 *
 * @param a first
 * @param b second
 * @return true when a sorts before b
 */
bool material_less(material_t a, material_t b);

/**
 * @brief Whether two draws can share a batch; the tint may differ
 *
 * @param a first material
 * @param b second material
 * @return true when shader, texture, blend and culling are equal
 */
bool material_batches(material_t a, material_t b);

/**
 * @brief Sort draws by material, keeping order inside a group
 *
 * @param items draws
 * @param n count
 * @return none
 */
void draws_sort(draw_t *items, int n);

/**
 * @brief Number of state changes a draw list needs
 *
 * @param items draws
 * @param n count
 * @return batches, 0 when empty
 */
int draws_batches(const draw_t *items, int n);

/**
 * @brief Multiply a color by a material's tint
 *
 * @param m material
 * @param c base color
 * @return tinted color
 */
Color material_shade(material_t m, Color c);

#endif // MATERIAL_H
