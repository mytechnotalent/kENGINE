/**
 * @file scene.h
 * @brief Header for the node hierarchy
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

#ifndef SCENE_H
#define SCENE_H

#include "mat3.h"
#include "raylib.h"
#include <stdbool.h>

// Maximum nodes.
#define SCENE_MAX 64

/**
 * @brief One node with a local transform
 */
typedef struct {
  Vector2 pos;      // Local position.
  float rot;        // Local rotation in radians.
  float scale;      // Local uniform scale.
  int parent;       // Parent, -1 for a root.
  int first_child;  // First child, -1 when none.
  int next_sibling; // Next sibling, -1 when none.
  bool alive;       // Slot in use.
} node_t;

/**
 * @brief A forest of nodes
 */
typedef struct {
  node_t nodes[SCENE_MAX]; // Slots.
  int count;               // Slots used.
} scene_t;

/**
 * @brief Empty the scene
 *
 * @param s scene
 * @return none
 */
void scene_init(scene_t *s);

/**
 * @brief Add a node, attached to a parent when given
 *
 * @param s scene
 * @param parent parent index, -1 for a root
 * @param pos local position
 * @return node index, or -1 on failure
 */
int scene_add(scene_t *s, int parent, Vector2 pos);

/**
 * @brief Move a node under a new parent
 *
 * @param s scene
 * @param child node to move
 * @param parent new parent
 * @return false on invalid indices, self-attach or a cycle
 */
bool scene_attach(scene_t *s, int child, int parent);

/**
 * @brief Detach a node from its parent
 *
 * @param s scene
 * @param child node
 * @return false when it is not attached
 */
bool scene_detach(scene_t *s, int child);

/**
 * @brief Local transform as a matrix
 *
 * @param s scene
 * @param i node
 * @return translation times rotation times scale
 */
mat3_t scene_local(const scene_t *s, int i);

/**
 * @brief World transform, the product of every ancestor's local
 *
 * @param s scene
 * @param i node
 * @return world matrix
 */
mat3_t scene_world(const scene_t *s, int i);

/**
 * @brief Number of direct children
 *
 * @param s scene
 * @param i node
 * @return child count
 */
int scene_children(const scene_t *s, int i);

#endif // SCENE_H
