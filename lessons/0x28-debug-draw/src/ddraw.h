/**
 * @file ddraw.h
 * @brief Header for the debug draw queue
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

#ifndef DDRAW_H
#define DDRAW_H

#include "raylib.h"
#include <stdbool.h>

// Maximum queued commands.
#define DDRAW_MAX 512

/**
 * @brief Kinds of debug primitive
 */
typedef enum {
  DEBUG_LINE,   // Segment from a to b.
  DEBUG_BOX,    // Wire box at a with size b.
  DEBUG_SPHERE, // Wire sphere at a with radius b.x.
  DEBUG_TEXT,   // Label at a.
} debug_kind_t;

/**
 * @brief One queued primitive
 */
typedef struct {
  debug_kind_t kind; // Kind.
  Vector3 a;         // Start, center or position.
  Vector3 b;         // End, size or radius in x.
  Color color;       // Draw color.
  const char *text;  // Label text, borrowed.
} debug_cmd_t;

/**
 * @brief Queued primitives for one frame
 */
typedef struct {
  debug_cmd_t items[DDRAW_MAX]; // Commands in push order.
  int count;                    // Number queued.
  bool enabled;                 // Master switch.
} ddraw_t;

/**
 * @brief Start an enabled empty queue
 *
 * @param d queue
 * @return none
 */
void ddraw_init(ddraw_t *d);

/**
 * @brief Drop every command
 *
 * @param d queue
 * @return none
 */
void ddraw_clear(ddraw_t *d);

/**
 * @brief Queue a line
 *
 * @param d queue
 * @param a start
 * @param b end
 * @param c color
 * @return false when full
 */
bool ddraw_line(ddraw_t *d, Vector3 a, Vector3 b, Color c);

/**
 * @brief Queue a wire box
 *
 * @param d queue
 * @param center center
 * @param size full size
 * @param c color
 * @return false when full
 */
bool ddraw_box(ddraw_t *d, Vector3 center, Vector3 size, Color c);

/**
 * @brief Queue a wire sphere
 *
 * @param d queue
 * @param center center
 * @param radius radius
 * @param c color
 * @return false when full
 */
bool ddraw_sphere(ddraw_t *d, Vector3 center, float radius, Color c);

/**
 * @brief Queue a screen-space label
 *
 * @param d queue
 * @param at world position
 * @param text borrowed text
 * @param c color
 * @return false when full
 */
bool ddraw_text(ddraw_t *d, Vector3 at, const char *text, Color c);

/**
 * @brief Draw the lines, boxes and spheres
 *
 * Must be called between BeginMode3D and EndMode3D.
 *
 * @param d queue
 * @return none
 */
void ddraw_render3d(const ddraw_t *d);

/**
 * @brief Whether a point is in front of the camera
 *
 * @param at world position
 * @param cam camera
 * @return true when the camera looks toward the point's side
 */
bool ddraw_in_front(Vector3 at, Camera3D cam);

/**
 * @brief Draw the labels in screen space
 *
 * Must be called after EndMode3D.
 *
 * @param d queue
 * @param cam camera used to project the positions
 * @return none
 */
void ddraw_render2d(const ddraw_t *d, Camera3D cam);

#endif // DDRAW_H
