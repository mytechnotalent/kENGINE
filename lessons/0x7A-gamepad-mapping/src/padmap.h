/**
 * @file padmap.h
 * @brief Header for action mapping across devices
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#ifndef PADMAP_H
#define PADMAP_H

#include "raylib.h"

// Actions and key sources tracked.
#define MAP_ACTIONS 4

/**
 * @brief Raw device state for one frame
 */
typedef struct {
  float keys[MAP_ACTIONS]; // Digital axes or buttons per key source.
  Vector2 stick;           // Left stick, -1..1.
  float trigger;           // Right trigger, -1 released to 1 pressed.
} raw_t;

/**
 * @brief Where an action gets its value
 */
typedef enum {
  SRC_KEY,     // One digital source.
  SRC_STICK_X, // Left stick horizontal.
  SRC_STICK_Y, // Left stick vertical.
  SRC_TRIGGER, // Right trigger.
  SRC_KINDS,   // Number of source kinds.
} src_t;

/**
 * @brief One action source
 */
typedef struct {
  int action; // Action filled.
  src_t src;  // Source kind.
  int key;    // Key index for SRC_KEY.
} binding_t;

/**
 * @brief Final value per action
 */
typedef struct {
  float value[MAP_ACTIONS]; // -1..1
} mapped_t;

/**
 * @brief Larger magnitude of two values, keeping its sign
 *
 * @param a first value
 * @param b second value
 * @return the one farther from zero
 */
float pad_merge(float a, float b);

/**
 * @brief Value produced by one binding
 *
 * @param b binding
 * @param r raw state
 * @param dead stick dead zone
 * @return value, -1..1
 */
float binding_value(const binding_t *b, const raw_t *r, float dead);

/**
 * @brief Fill every action from a binding table
 *
 * Duplicate actions merge by magnitude.
 *
 * @param out mapped values, cleared first
 * @param bindings table
 * @param n bindings
 * @param r raw state
 * @param dead stick dead zone
 * @return none
 */
void map_actions(mapped_t *out, const binding_t *bindings, int n,
                 const raw_t *r, float dead);

#endif // PADMAP_H
