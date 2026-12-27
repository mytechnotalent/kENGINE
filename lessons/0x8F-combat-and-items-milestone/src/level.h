/**
 * @file level.h
 * @brief Header for the milestone level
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

#include "chase.h"
#include "hitscan.h"
#include "locks.h"
#include "raylib.h"
#include <stdbool.h>

// Level size in cells and cell size in pixels.
#define COLS 20
#define ROWS 10
#define CELL 40.0f
// Most boxes level_boxes can write.
#define LEVEL_BOXES (COLS * ROWS)
// Box id of every wall.
#define WALL_ID 100
// The cell of the red door.
#define DOOR_CELL ((cell_t){7, 5})

/**
 * @brief The walls and the one locked door
 */
typedef struct {
  char cells[ROWS][COLS + 1]; // '#' solid, '.' floor.
  door_t door;                // Lock of the door cell.
} level_t;

/**
 * @brief Load the level with its door closed
 *
 * @param l level
 * @return none
 */
void level_init(level_t *l);

/**
 * @brief Cell under a point
 *
 * @param p position in pixels
 * @return cell, possibly outside the level
 */
cell_t level_cell(Vector2 p);

/**
 * @brief Center of a cell
 *
 * @param c cell
 * @return position in pixels
 */
Vector2 level_center(cell_t c);

/**
 * @brief Whether a square body overlaps a wall or the closed door
 *
 * @param l level
 * @param p center of the body
 * @param r half the side of the body
 * @return true when blocked
 */
bool level_blocked(const level_t *l, Vector2 p, float r);

/**
 * @brief Push on the door when a point is inside its cell
 *
 * @param l level
 * @param p point that touches the door
 * @param k carried keys
 * @return true when the door opened
 */
bool level_bump(level_t *l, Vector2 p, const keys_t *k);

/**
 * @brief Write one box per solid cell
 *
 * @param l level
 * @param out receives the boxes, room for LEVEL_BOXES
 * @return boxes written
 */
int level_boxes(const level_t *l, hs_box_t *out);

/**
 * @brief Whether nothing solid lies between two points
 *
 * @param l level
 * @param a first point
 * @param b second point
 * @return true when the line is clear
 */
bool level_sees(const level_t *l, Vector2 a, Vector2 b);

/**
 * @brief Flood the distances from a point
 *
 * @param l level
 * @param f field to fill
 * @param target position the distances count from
 * @return none
 */
void level_field(const level_t *l, field_t *f, Vector2 target);

#endif // LEVEL_H
