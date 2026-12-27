/**
 * @file enemy.h
 * @brief A guard whose decisions are a behavior tree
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

#ifndef ENEMY_H
#define ENEMY_H

#include "bt.h"
#include "raylib.h"

/**
 * @brief Shared context for every leaf
 */
typedef struct {
  Vector2 player;     // Player center.
  Vector2 enemy;      // Enemy center.
  Vector2 home;       // Center of the wander circle.
  float sight;        // Sight radius.
  float range;        // Attack radius.
  float dt;           // Frame time.
  float phase;        // Wander phase in radians.
  float flash;        // Seconds spent attacking.
  const char *action; // Last executed leaf.
} ai_ctx_t;

/**
 * @brief Build the guard's tree
 *
 * The nodes live inside the module, so every call returns the same tree.
 *
 * @param none
 * @return root node to tick with an ai_ctx_t
 */
bt_node_t *enemy_tree(void);

#endif // ENEMY_H
