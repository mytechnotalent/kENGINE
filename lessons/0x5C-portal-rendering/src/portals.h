/**
 * @file portals.h
 * @brief Header for the portal graph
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

#ifndef PORTALS_H
#define PORTALS_H

#include "raylib.h"
#include <stdbool.h>

// Maximum sectors addressable by the reach mask.
#define SECTOR_MAX 32
// Maximum links.
#define PORTAL_MAX 32
// Doorways that can be looked through one after the other.
#define PORTAL_DEPTH 8
// Doorways closer to the eye than this are cut off.
#define PORTAL_NEAR 0.0001f

/**
 * @brief A two-way opening between sectors
 */
typedef struct {
  int a;     // First sector.
  int b;     // Second sector.
  Vector2 p; // One side of the doorway.
  Vector2 q; // The other side.
} portal_t;

/**
 * @brief Links between sectors
 */
typedef struct {
  portal_t list[PORTAL_MAX]; // Links.
  int count;                 // Links added.
} portal_graph_t;

/**
 * @brief Empty the graph
 *
 * @param g graph
 * @return none
 */
void portals_init(portal_graph_t *g);

/**
 * @brief Add a two-way opening
 *
 * @param g graph
 * @param a first sector
 * @param b second sector
 * @return false on invalid ids, self-links or a full graph
 */
bool portals_add(portal_graph_t *g, int a, int b);

/**
 * @brief Bitmask of sectors reachable from one
 *
 * Follows links repeatedly, so cycles terminate and every sector
 * connected through any chain of portals is set.
 *
 * @param g graph
 * @param start starting sector
 * @return bitmask, bit i for sector i, 0 when start is invalid
 */
unsigned portals_reach(const portal_graph_t *g, int start);

/**
 * @brief Add a doorway with its place on the map
 *
 * @param g graph
 * @param d both sectors and both sides of the doorway
 * @return false when portals_add refuses the link
 */
bool portals_door(portal_graph_t *g, portal_t d);

/**
 * @brief Where the viewer stands and looks
 */
typedef struct {
  Vector2 eye;     // Position on the map.
  Vector2 forward; // Unit view direction.
} view_t;

/**
 * @brief Part of the picture, as sideways offset at distance 1
 */
typedef struct {
  float lo; // Left border.
  float hi; // Right border.
} range_t;

/**
 * @brief Called for each sector that is seen, near ones first
 */
typedef void (*portal_fn)(int sector, range_t r, void *user);

/**
 * @brief Narrow a range to what is visible through a doorway
 *
 * @param d doorway
 * @param v viewer
 * @param r range, narrowed on success
 * @return false when nothing of the doorway is in the range
 */
bool portal_clip(const portal_t *d, view_t v, range_t *r);

/**
 * @brief Visit every sector that is visible from the viewer
 *
 * A sector seen through two doorways is visited twice, with two ranges.
 *
 * @param g graph
 * @param sector where the viewer stands
 * @param v viewer
 * @param r range of the whole picture
 * @param fn called for each sector and range, may be NULL
 * @param user passed to fn
 * @return bitmask of the visible sectors
 */
unsigned portals_see(const portal_graph_t *g, int sector, view_t v, range_t r,
                     portal_fn fn, void *user);

#endif // PORTALS_H
