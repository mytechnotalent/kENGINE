/**
 * @file reload_test.c
 * @brief Tests for the reload animation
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

#include "reload.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief The ends of the reload are at rest
 *
 * @param none
 * @return none
 */
static void test_ends(void) {
  reload_pose_t a, b;
  reload_pose(0.0f, &a);
  reload_pose(1.0f, &b);
  assert(a.stage == RELOAD_DOWN && a.frame == 0 && a.dip == 0.0f);
  assert(b.stage == RELOAD_RISE && b.frame == RELOAD_FRAMES - 1);
  assert(fabsf(b.dip) < EPS);
}

/**
 * @brief The middle swaps the magazine at the deepest dip
 *
 * @param none
 * @return none
 */
static void test_middle(void) {
  reload_pose_t p;
  reload_pose(0.5f, &p);
  assert(p.stage == RELOAD_SWAP);
  assert(fabsf(p.dip - RELOAD_DIP) < EPS);
}

/**
 * @brief Check one sample against the previous stage
 *
 * @param p pose
 * @param last previous stage, updated
 * @param seen stage flags
 * @return none
 */
static void sample(const reload_pose_t *p, reload_stage_t *last, int *seen) {
  assert(p->stage >= *last);
  *last = p->stage, seen[p->stage] = 1;
}

/**
 * @brief Sweep progress, checking the stage never decreases
 *
 * @param seen receives one flag per stage
 * @return none
 */
static void sweep(int *seen) {
  reload_pose_t p;
  reload_stage_t last = RELOAD_DOWN;
  for (int i = 0; i <= 100; ++i) {
    reload_pose((float)i / 100.0f, &p);
    sample(&p, &last, seen);
  }
}

/**
 * @brief The stages come in order across the whole reload
 *
 * @param none
 * @return none
 */
static void test_stage_order(void) {
  int seen[3] = {0, 0, 0};
  sweep(seen);
  assert(seen[0] && seen[1] && seen[2]);
}

/**
 * @brief The dip at a progress
 *
 * @param progress 0..1
 * @return dip in pixels
 */
static float dip_at(float progress) {
  reload_pose_t p;
  reload_pose(progress, &p);
  return p.dip;
}

/**
 * @brief The dip rises to the middle
 *
 * @param none
 * @return none
 */
static void test_dip_rise(void) {
  float prev = -1.0f;
  for (int i = 0; i <= 50; ++i) {
    float d = dip_at((float)i / 100.0f);
    assert(d >= prev - EPS && d <= RELOAD_DIP + EPS);
    prev = d;
  }
}

/**
 * @brief The dip falls after the middle
 *
 * @param none
 * @return none
 */
static void test_dip_fall(void) {
  float prev = RELOAD_DIP;
  for (int i = 50; i <= 100; ++i) {
    float d = dip_at((float)i / 100.0f);
    assert(d <= prev + EPS && d >= -EPS);
    prev = d;
  }
}

/**
 * @brief Out-of-range progress clamps to the ends
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  reload_pose_t lo, hi, zero, one;
  reload_pose(-3.0f, &lo), reload_pose(0.0f, &zero);
  reload_pose(4.0f, &hi), reload_pose(1.0f, &one);
  assert(lo.stage == zero.stage && lo.frame == zero.frame);
  assert(hi.stage == one.stage && hi.frame == one.frame);
}

/**
 * @brief Frames stay inside the animation across the sweep
 *
 * @param none
 * @return none
 */
static void test_frames(void) {
  reload_pose_t p;
  for (int i = 0; i <= 200; ++i) {
    reload_pose((float)i / 200.0f, &p);
    assert(p.frame >= 0 && p.frame < RELOAD_FRAMES);
  }
}

int main(void) {
  test_ends(), test_middle();
  test_stage_order();
  test_dip_rise(), test_dip_fall();
  test_clamp(), test_frames();
  return 0;
}
