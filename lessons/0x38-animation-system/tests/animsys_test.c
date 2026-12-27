/**
 * @file animsys_test.c
 * @brief Tests for the animation system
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

#include "animsys.h"
#include <assert.h>

// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Init leaves an empty player at speed 1
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  player_t p;
  anim_init(&p);
  assert(p.count == 0 && p.speed == 1.0f && p.blend == 0.0f);
}

/**
 * @brief Valid clips are added, invalid ones refused
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  player_t p;
  anim_init(&p);
  assert(anim_add(&p, (clip_t){4, 8.0f, ANIM_LOOP}) == 0);
  assert(anim_add(&p, (clip_t){0, 8.0f, ANIM_LOOP}) == -1);
  assert(anim_add(&p, (clip_t){4, 0.0f, ANIM_LOOP}) == -1);
}

/**
 * @brief A player with two clips and some elapsed time
 *
 * @param p player
 * @return none
 */
static void two_clips(player_t *p) {
  anim_init(p);
  anim_add(p, (clip_t){4, 8.0f, ANIM_LOOP});
  anim_add(p, (clip_t){4, 8.0f, ANIM_LOOP});
  p->time = 0.3f;
}

/**
 * @brief Playing resets time and switches clips
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  player_t p;
  two_clips(&p);
  anim_play(&p, 1);
  assert(p.current == 1 && p.previous == 0 && p.time == 0.0f);
}

/**
 * @brief Playing starts a blend
 *
 * @param none
 * @return none
 */
static void test_play_blend(void) {
  player_t p;
  two_clips(&p);
  anim_play(&p, 1);
  assert(p.blend == 1.0f);
}

/**
 * @brief Time advances into frames
 *
 * @param none
 * @return none
 */
static void test_frames(void) {
  player_t p;
  anim_init(&p);
  anim_add(&p, (clip_t){4, 10.0f, ANIM_LOOP});
  anim_update(&p, 0.25f);
  assert(anim_frame(&p) == 2);
}

/**
 * @brief Loop clips wrap around
 *
 * @param none
 * @return none
 */
static void test_loop(void) {
  player_t p;
  anim_init(&p);
  anim_add(&p, (clip_t){4, 10.0f, ANIM_LOOP});
  anim_update(&p, 0.45f);
  assert(p.time < 0.06f);
}

/**
 * @brief Once clips finish and hold the last frame
 *
 * @param none
 * @return none
 */
static void test_once(void) {
  player_t p;
  anim_init(&p);
  anim_add(&p, (clip_t){4, 10.0f, ANIM_ONCE});
  anim_update(&p, 0.5f);
  assert(anim_done(&p) && anim_frame(&p) == 3);
}

/**
 * @brief A playing player with two 10-frame clips
 *
 * @param p player
 * @return none
 */
static void playing(player_t *p) {
  anim_init(p);
  anim_add(p, (clip_t){10, 10.0f, ANIM_LOOP});
  anim_add(p, (clip_t){10, 10.0f, ANIM_LOOP});
  anim_play(p, 1);
}

/**
 * @brief Speed scales the time step
 *
 * @param none
 * @return none
 */
static void test_speed(void) {
  player_t p;
  playing(&p);
  p.speed = 2.0f;
  anim_update(&p, ANIM_BLEND);
  assert(p.time > 0.39f && p.time < 0.41f);
}

/**
 * @brief The blend decays to zero
 *
 * @param none
 * @return none
 */
static void test_blend_decays(void) {
  player_t p;
  playing(&p);
  anim_update(&p, ANIM_BLEND);
  assert(p.blend == 0.0f);
}

/**
 * @brief Progress reaches 1 at the end of a once clip
 *
 * @param none
 * @return none
 */
static void test_progress(void) {
  player_t p;
  anim_init(&p);
  anim_add(&p, (clip_t){4, 10.0f, ANIM_ONCE});
  anim_update(&p, 0.2f);
  assert(anim_progress(&p) > 0.49f && anim_progress(&p) < 0.51f);
}

/**
 * @brief A finished ONCE clip can be played again, a running one cannot
 *
 * @param none
 * @return none
 */
static void test_replay(void) {
  player_t p;
  anim_init(&p), anim_add(&p, (clip_t){4, 10.0f, ANIM_ONCE});
  anim_update(&p, 0.25f), anim_play(&p, 0);
  assert(anim_frame(&p) == 2);
  anim_update(&p, 0.5f), anim_play(&p, 0);
  assert(!anim_done(&p) && anim_frame(&p) == 0 && p.blend == 0.0f);
}

/**
 * @brief Updating before any clip is added leaves the time at zero
 *
 * @param none
 * @return none
 */
static void test_no_clips(void) {
  player_t p;
  anim_init(&p), anim_update(&p, 0.1f);
  assert(p.time == 0.0f && anim_frame(&p) == 0);
  anim_add(&p, (clip_t){4, 10.0f, ANIM_LOOP}), anim_update(&p, 0.25f);
  assert(anim_frame(&p) == 2);
}

int main(void) {
  test_init(), test_add(), test_play(), test_play_blend();
  test_frames(), test_loop();
  test_once(), test_replay(), test_no_clips();
  test_speed(), test_blend_decays(), test_progress();
  return 0;
}
