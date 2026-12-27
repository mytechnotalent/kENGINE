/**
 * @file shape_test.c
 * @brief Tests of the triangles of a level
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "campaign.h"
#include "shape.h"
#include "world.h"
#include "raymath.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A level made by hand, and one from the campaign.
static level_t room, big;
// Shape under test.
static shape_t shape;

/**
 * @brief Make a map of 4 by 3 cells with two open cells side by side
 *
 * @param none
 * @return none
 */
static void make_room(void) {
  memset(&room, 0, sizeof(room));
  room.map.width = 4, room.map.height = 3, room.map.def_count = 3;
  room.map.cells[5] = 1, room.map.cells[6] = 2;
  for (int i = 0; i < 12; ++i)
    room.map.walls[i] = room.map.floors[i] = room.map.ceilings[i] = 1 + i % 3;
}

/**
 * @brief Collect the triangles of the room
 *
 * @param left floor and ceiling of the left cell
 * @param right floor and ceiling of the right cell
 * @return number of pieces, two triangles each
 */
static int pieces(sector_t left, sector_t right) {
  make_room();
  room.live[1] = left, room.live[2] = right;
  assert(shape_build(&shape, &room) && shape.count % 6 == 0);
  return shape.count / 6;
}

/**
 * @brief Count the pieces of small rooms by hand
 *
 * @param none
 * @return none
 */
static void test_count(void) {
  sector_t open = {0, 2}, step = {0.5f, 2}, shut = {0, 0};
  assert(pieces(open, open) == 4 + 6 * 2);
  assert(pieces(open, step) == 4 + 6 * 2 + 1);
  assert(pieces(open, shut) == 2 + 3 * 2 + 2);
  assert(pieces(shut, shut) == 0);
}

/**
 * @brief Whether a triangle turns its front to a point
 *
 * @param p its three corners
 * @param to point
 * @return true when the point sees the front
 */
static bool faces(const Vector3 *p, Vector3 to) {
  Vector3 a = Vector3Subtract(p[1], p[0]), b = Vector3Subtract(p[2], p[0]);
  Vector3 way = Vector3Subtract(to, p[0]);
  return Vector3DotProduct(Vector3CrossProduct(a, b), way) > 0.0f;
}

/**
 * @brief Every triangle turns its front to the inside of the room
 *
 * The graphics card does not draw the back of a triangle.
 *
 * @param none
 * @return none
 */
static void test_front(void) {
  pieces((sector_t){0, 2}, (sector_t){0, 2});
  Vector3 inside = {2.0f, 1.0f, 1.5f};
  for (const Vector3 *p = shape.pos; p < shape.pos + shape.count; p += 3)
    assert(faces(p, inside));
}

/**
 * @brief Light and picture places stay in their limits
 *
 * @param s shape
 * @return none
 */
static void check_values(const shape_t *s) {
  for (int i = 0; i < s->count; ++i) {
    assert(s->uv[i].x > 0.0f && s->uv[i].x < 1.0f);
    assert(s->uv[i].y > 0.0f && s->uv[i].y < 1.0f);
    assert(s->light[i] >= 0.8f && s->light[i] <= 1.0f);
  }
}

/**
 * @brief Collect the triangles of one level twice
 *
 * @param s level of the campaign
 * @return none
 */
static void check_level(const stage_t *s) {
  assert(level_load(&big, s->file) && shape_build(&shape, &big));
  int count = shape.count;
  printf("%-14s %5d triangles\n", s->name, count / 3);
  check_values(&shape);
  assert(shape_build(&shape, &big) && shape.count == count);
}

/**
 * @brief A corner is bright at the eye and dark far away
 *
 * @param none
 * @return none
 */
static void test_light(void) {
  pieces((sector_t){0, 2}, (sector_t){0, 2});
  Vector3 eye = shape.pos[0];
  float base = 255.0f * shape.light[0];
  shape_light(&shape, eye), assert(shape.color[0].r == (int)base);
  eye.x += 100.0f, shape_light(&shape, eye);
  assert(shape.color[0].r == (int)(base * 0.12f) && shape.color[0].a == 255);
}

/**
 * @brief Every level of the campaign, with memory that is used again
 *
 * @param none
 * @return none
 */
static void test_campaign(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    check_level(&CAMPAIGN[i]);
}

/**
 * @brief Freeing leaves an empty shape that can be used again
 *
 * @param none
 * @return none
 */
static void test_free(void) {
  shape_free(&shape);
  assert(shape.count == 0 && shape.capacity == 0 && shape.pos == NULL);
  assert(pieces((sector_t){0, 1}, (sector_t){0, 1}) == 4 + 6);
  shape_free(&shape), shape_free(&shape);
}

int main(void) {
  test_count(), test_front(), test_light(), test_campaign(), test_free();
  puts("shape: every test passed");
  return 0;
}
