/**
 * @file level.h
 * @brief Header for the milestone level queries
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

#ifndef LEVEL_H
#define LEVEL_H

#include "raycast.h"
#include "sectors.h"
#include "raylib.h"
#include <stdbool.h>

// Highest step the player climbs, and the height needed to pass.
#define LEVEL_STEP 1.1f
#define LEVEL_HEAD 1.2f
// Half the width of the player's box.
#define LEVEL_RADIUS 0.3f
// Eye height above the feet and space kept under a ceiling.
#define LEVEL_EYE 1.6f
#define LEVEL_GAP 0.2f
// Light where no lamp reaches.
#define LEVEL_DIM 60

/**
 * @brief The player in the level
 */
typedef struct {
  Vector2 pos; // Place on the map, y is depth.
  float feet;  // Height of the feet.
} player_t;

/**
 * @brief Build the collision boxes; call once before the other functions
 *
 * @param none
 * @return none
 */
void level_init(void);

/**
 * @brief The sector map, for building the geometry
 *
 * @param none
 * @return map
 */
const sectormap_t *level_map(void);

/**
 * @brief Sector id at a world position
 *
 * @param p map position, y is depth
 * @return sector id, 0 when solid or outside
 */
int level_sector(Vector2 p);

/**
 * @brief The player at the start of the level
 *
 * @param none
 * @return player standing on the floor
 */
player_t level_spawn(void);

/**
 * @brief Move the player, sliding along walls and climbing steps
 *
 * @param p player, updated
 * @param move wanted movement on the map
 * @return none
 */
void level_walk(player_t *p, Vector2 move);

/**
 * @brief Position of the eyes, lowered under low ceilings
 *
 * @param p player
 * @return world position
 */
Vector3 level_eye(const player_t *p);

/**
 * @brief Light at a point from all lamps
 *
 * @param p world position
 * @return level, LEVEL_DIM..255
 */
unsigned char level_light(Vector3 p);

/**
 * @brief Distance to the first wall, floor or ceiling along a ray
 *
 * @param r ray
 * @return distance, large when nothing is hit
 */
float level_wall(ray_t r);

/**
 * @brief Nearest sphere on a ray that is not hidden by the level
 *
 * @param r ray
 * @param centers sphere centers
 * @param radii sphere radii
 * @param n number of spheres
 * @return index, or -1
 */
int level_target(ray_t r, const Vector3 *centers, const float *radii, int n);

#endif // LEVEL_H
