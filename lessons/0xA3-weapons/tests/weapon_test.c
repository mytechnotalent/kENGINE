/**
 * @file weapon_test.c
 * @brief Tests for the weapon animation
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

#include "raylib.h"
#include "weapon.h"
#include <assert.h>

/**
 * @brief The shotgun: 4 frames, 2 shots per second
 *
 * @param none
 * @return weapon
 */
static weapon_t make(void) {
  weapon_t w;
  weapon_init(&w, 4, 2.0f);
  return w;
}

/**
 * @brief A new weapon is ready and at rest
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  weapon_t w = make();
  assert(weapon_ready(&w) && !w.firing && weapon_frame(&w) == 0);
}

/**
 * @brief One shot plays 1, 1, 2, 2, 3 and ends at rest, 0.11 seconds apart
 *
 * @param none
 * @return none
 */
static void test_animation(void) {
  static const int FRAMES[] = {1, 1, 2, 2, 3, 0};
  weapon_t w = make();
  assert(weapon_fire(&w));
  for (int i = 0; i < 6; ++i, weapon_update(&w, 0.11f))
    assert(weapon_frame(&w) == FRAMES[i]);
  assert(weapon_ready(&w));
}

/**
 * @brief The firing signal lasts until the next update
 *
 * @param none
 * @return none
 */
static void test_firing(void) {
  weapon_t w = make();
  weapon_fire(&w);
  assert(w.firing);
  weapon_update(&w, 0.01f);
  assert(!w.firing && !weapon_ready(&w));
}

/**
 * @brief A refused shot changes nothing
 *
 * @param none
 * @return none
 */
static void test_refused(void) {
  weapon_t w = make();
  weapon_fire(&w);
  assert(!weapon_fire(&w) && w.firing && w.cooldown == 0.5f);
  weapon_update(&w, 0.3f), assert(!weapon_fire(&w) && !w.firing);
  weapon_update(&w, 0.3f), assert(weapon_fire(&w));
}

/**
 * @brief Bad settings become one frame and one shot per second
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  weapon_t w;
  weapon_init(&w, 0, 0.0f);
  assert(weapon_fire(&w) && w.cooldown == 1.0f && weapon_frame(&w) == 0);
}

/**
 * @brief The image holds 4 frames of 512x256
 *
 * @param none
 * @return none
 */
static void test_image(void) {
  Image img = LoadImage("assets/shotgun.png");
  assert(img.width == 4 * 512 && img.height == 256);
  UnloadImage(img);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  test_init(), test_animation(), test_firing(), test_refused();
  test_clamp(), test_image();
  return 0;
}
