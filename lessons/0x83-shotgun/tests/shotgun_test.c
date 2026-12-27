/**
 * @file shotgun_test.c
 * @brief Tests for the shotgun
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

#include "shotgun.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief A fresh shotgun
 *
 * @param none
 * @return shotgun
 */
static shotgun_t make(void) {
  shotgun_t s;
  shotgun_init(&s, 9);
  return s;
}

/**
 * @brief Init loads the magazine and clears the trigger and deviations
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  shotgun_t s = make();
  assert(s.gun.ammo == SHOTGUN_MAG && s.gun.state == WEAPON_READY);
  assert(!s.held);
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    assert(s.deviations[i] == 0.0f);
}

/**
 * @brief One shot per press, no matter how long the trigger is held
 *
 * @param none
 * @return none
 */
static void test_semi_auto(void) {
  shotgun_t s = make();
  assert(shotgun_pull(&s, true));
  assert(!shotgun_pull(&s, true));
}

/**
 * @brief A held trigger does not fire after the cooldown, a new press does
 *
 * @param none
 * @return none
 */
static void test_semi_auto_after_cooldown(void) {
  shotgun_t s = make();
  shotgun_pull(&s, true);
  shotgun_update(&s, SHOTGUN_FIRE);
  assert(!shotgun_pull(&s, true));
  assert(!shotgun_pull(&s, false));
  assert(shotgun_pull(&s, true));
}

/**
 * @brief Track deviations inside the cone
 *
 * @param s shotgun
 * @param lo lowest, updated
 * @param hi highest, updated
 * @return none
 */
static void track(const shotgun_t *s, float *lo, float *hi) {
  for (int i = 0; i < SHOTGUN_PELLETS; ++i) {
    assert(fabsf(s->deviations[i]) <= SHOTGUN_SPREAD + EPS);
    *lo = fminf(*lo, s->deviations[i]), *hi = fmaxf(*hi, s->deviations[i]);
  }
}

/**
 * @brief A shot scatters every pellet inside the cone and they vary
 *
 * @param none
 * @return none
 */
static void test_scatter(void) {
  shotgun_t s = make();
  float lo = SHOTGUN_SPREAD, hi = -SHOTGUN_SPREAD;
  assert(shotgun_pull(&s, true));
  track(&s, &lo, &hi);
  assert(hi - lo > EPS);
}

/**
 * @brief Holding does not resample the cone
 *
 * @param none
 * @return none
 */
static void test_no_resample(void) {
  shotgun_t s = make();
  shotgun_pull(&s, true);
  float first = s.deviations[0];
  shotgun_pull(&s, true);
  assert(s.deviations[0] == first);
}

/**
 * @brief Angle between two vectors
 *
 * @param a first
 * @param b second
 * @return angle in radians
 */
static float angle_between(Vector2 a, Vector2 b) {
  return atan2f(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y);
}

/**
 * @brief A shotgun that has fired, with its aim and pellet directions
 *
 * @param s shotgun
 * @param aim receives the aim
 * @param out receives the pellet directions
 * @return none
 */
static void fired(shotgun_t *s, Vector2 *aim, Vector2 *out) {
  *aim = (Vector2){0, -1};
  shotgun_pull(s, true);
  assert(shotgun_pellet_dirs(s, *aim, out, SHOTGUN_PELLETS) == SHOTGUN_PELLETS);
}

/**
 * @brief Pellet directions are unit length
 *
 * @param none
 * @return none
 */
static void test_pellet_dirs(void) {
  shotgun_t s;
  Vector2 aim, out[SHOTGUN_PELLETS];
  shotgun_init(&s, 9);
  fired(&s, &aim, out);
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    assert(fabsf(Vector2Length(out[i]) - 1.0f) < EPS);
}

/**
 * @brief Every pellet is turned by exactly its own deviation
 *
 * @param none
 * @return none
 */
static void test_pellet_cone(void) {
  shotgun_t s;
  Vector2 aim, out[SHOTGUN_PELLETS];
  shotgun_init(&s, 9);
  fired(&s, &aim, out);
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    assert(fabsf(angle_between(aim, out[i]) - s.deviations[i]) < EPS);
}

/**
 * @brief The capacity limits the directions written
 *
 * @param none
 * @return none
 */
static void test_pellet_cap(void) {
  shotgun_t s;
  Vector2 aim, out[SHOTGUN_PELLETS];
  shotgun_init(&s, 9);
  fired(&s, &aim, out);
  assert(shotgun_pellet_dirs(&s, aim, out, 3) == 3);
}

/**
 * @brief Fire the whole magazine
 *
 * @param s shotgun
 * @return none
 */
static void empty_mag(shotgun_t *s) {
  for (int i = 0; i < SHOTGUN_MAG; ++i) {
    assert(shotgun_pull(s, true));
    shotgun_pull(s, false);
    shotgun_update(s, SHOTGUN_FIRE);
  }
}

/**
 * @brief An empty magazine refuses to fire
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  shotgun_t s = make();
  empty_mag(&s);
  assert(!shotgun_pull(&s, true) && s.gun.ammo == 0);
}

int main(void) {
  test_init(), test_semi_auto(), test_semi_auto_after_cooldown();
  test_scatter(), test_no_resample();
  test_pellet_dirs(), test_pellet_cone(), test_pellet_cap();
  test_empty();
  return 0;
}
