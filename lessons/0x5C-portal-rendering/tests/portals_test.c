/**
 * @file portals_test.c
 * @brief Tests for the portal graph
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

#include "portals.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

// Viewer at (1, 2) looking along +x, and a 90 degree picture.
static const view_t EAST = {{1, 2}, {1, 0}};
static const range_t FULL = {-1.0f, 1.0f};
// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Links are added and validated
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  portal_graph_t g;
  portals_init(&g);
  assert(portals_add(&g, 0, 1) && !portals_add(&g, 1, 1));
  assert(!portals_add(&g, -1, 2) && !portals_add(&g, 0, SECTOR_MAX));
  assert(g.count == 1);
}

/**
 * @brief Reachability follows chains
 *
 * @param none
 * @return none
 */
static void test_chain(void) {
  portal_graph_t g;
  portals_init(&g);
  portals_add(&g, 0, 1), portals_add(&g, 1, 2);
  unsigned m = portals_reach(&g, 0);
  assert((m & 0x7u) == 0x7u && (m & 0x8u) == 0);
}

/**
 * @brief Cycles terminate and disconnected sectors stay out
 *
 * @param none
 * @return none
 */
static void test_cycle(void) {
  portal_graph_t g;
  portals_init(&g);
  portals_add(&g, 0, 1), portals_add(&g, 1, 2), portals_add(&g, 2, 0);
  portals_add(&g, 3, 4);
  unsigned m = portals_reach(&g, 1);
  assert((m & 0x7u) == 0x7u && (m & 0x8u) == 0);
}

/**
 * @brief A lone sector reaches itself
 *
 * @param none
 * @return none
 */
static void test_lone(void) {
  portal_graph_t g;
  portals_init(&g);
  assert(portals_reach(&g, 5) == (1u << 5));
}

/**
 * @brief Invalid starts return zero
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  portal_graph_t g;
  portals_init(&g);
  assert(portals_reach(&g, -1) == 0u);
  assert(portals_reach(&g, SECTOR_MAX) == 0u);
}

/**
 * @brief The graph stops at capacity
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  portal_graph_t g;
  portals_init(&g);
  for (int i = 0; i < PORTAL_MAX; ++i)
    assert(portals_add(&g, i % SECTOR_MAX, (i + 1) % SECTOR_MAX));
  assert(!portals_add(&g, 0, 1));
}

/**
 * @brief Graph 0-1-2-3 along +x with the last doorway off to one side
 *
 * @param g graph to fill
 * @return none
 */
static void row(portal_graph_t *g) {
  portals_init(g);
  assert(portals_door(g, (portal_t){0, 1, {4, 1.5f}, {4, 2.5f}}));
  assert(portals_door(g, (portal_t){1, 2, {8, 1.5f}, {8, 2.5f}}));
  assert(portals_door(g, (portal_t){2, 3, {12, 3.5f}, {12, 3.9f}}));
  assert(!portals_door(g, (portal_t){2, 2, {0, 0}, {0, 0}}));
}

/**
 * @brief A doorway ahead narrows the range to its two sides
 *
 * @param none
 * @return none
 */
static void test_clip(void) {
  portal_t d = {0, 1, {5, 1}, {5, 4}};
  range_t r = FULL, small = {0.0f, 0.1f}, off = {-1.0f, -0.5f};
  assert(portal_clip(&d, EAST, &r));
  assert(fabsf(r.lo + 0.25f) < EPS && fabsf(r.hi - 0.5f) < EPS);
  assert(portal_clip(&d, EAST, &small) && small.hi == 0.1f);
  assert(!portal_clip(&d, EAST, &off));
}

/**
 * @brief Doorways behind the eye are skipped, half hidden ones are cut
 *
 * @param none
 * @return none
 */
static void test_behind(void) {
  portal_t back = {0, 1, {0, 1}, {0, 3}}, side = {0, 1, {0, 3}, {4, 3}};
  range_t r = FULL;
  assert(!portal_clip(&back, EAST, &r));
  assert(portal_clip(&side, EAST, &r));
  assert(fabsf(r.lo - 1.0f / 3.0f) < EPS && r.hi == 1.0f);
}

/**
 * @brief A sector can be reachable and still be out of sight
 *
 * @param none
 * @return none
 */
static void test_see(void) {
  portal_graph_t g;
  row(&g);
  assert(portals_reach(&g, 0) == 0xFu);
  assert(portals_see(&g, 0, EAST, FULL, NULL, NULL) == 0x7u);
  view_t west = {{1, 2}, {-1, 0}};
  assert(portals_see(&g, 0, west, FULL, NULL, NULL) == 0x1u);
}

/**
 * @brief Remember the range of the last visited sector
 *
 * @param sector visited sector
 * @param r visible range
 * @param user range_t to fill
 * @return none
 */
static void keep(int sector, range_t r, void *user) {
  assert(sector >= 0);
  *(range_t *)user = r;
}

/**
 * @brief Each doorway narrows the view of the one before
 *
 * @param none
 * @return none
 */
static void test_nested(void) {
  portal_graph_t g;
  range_t last = FULL;
  row(&g);
  portals_see(&g, 0, EAST, FULL, keep, &last);
  assert(fabsf(last.hi - 0.5f / 7.0f) < EPS);
}

/**
 * @brief Doorways that lead in a circle do not loop forever
 *
 * @param none
 * @return none
 */
static void test_ring(void) {
  portal_graph_t g;
  portals_init(&g);
  for (int i = 0; i < 3; ++i)
    portals_door(&g, (portal_t){i, (i + 1) % 3, {4, 1}, {4, 3}});
  assert(portals_see(&g, 0, EAST, FULL, NULL, NULL) == 0x7u);
}

int main(void) {
  test_clip(), test_behind(), test_see();
  test_nested(), test_ring();
  test_add(), test_chain();
  test_cycle(), test_lone();
  test_invalid(), test_capacity();
  return 0;
}
