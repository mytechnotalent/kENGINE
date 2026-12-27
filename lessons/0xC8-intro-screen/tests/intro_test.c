/**
 * @file intro_test.c
 * @brief Tests for the story and the start of a run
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

#include "flow.h"
#include "intro.h"
#include <assert.h>
#include <stdio.h>

// One frame at 60 per second.
#define DT (1.0f / 60.0f)

// Level started after the story.
static sim_t sim;

/**
 * @brief Forty letters per second, never more than the page has
 *
 * @param none
 * @return none
 */
static void test_typing(void) {
  assert(intro_letters(&(intro_t){0, 0.0f}) == 0);
  assert(intro_letters(&(intro_t){0, 0.25f}) == 10);
  assert(intro_letters(&(intro_t){0, 0.5f}) == 20);
  assert(intro_letters(&(intro_t){0, 1.0f}) == 39);
  assert(intro_letters(&(intro_t){0, 500.0f}) == 39);
}

/**
 * @brief Without a press the page fills up and then waits
 *
 * @param none
 * @return none
 */
static void test_waiting(void) {
  intro_t t = {0};
  for (int i = 0; i < 60 * 60; ++i)
    assert(!intro_tick(&t, false, DT));
  assert(t.page == 0 && intro_letters(&t) == 39);
}

/**
 * @brief The first press shows the page, the second one turns it
 *
 * @param none
 * @return none
 */
static void test_two_presses(void) {
  intro_t t = {0};
  assert(!intro_tick(&t, false, 0.25f) && intro_letters(&t) == 10);
  assert(!intro_tick(&t, true, 0.0f));
  assert(t.page == 0 && intro_letters(&t) == 39);
  assert(!intro_tick(&t, true, 0.0f));
  assert(t.page == 1 && intro_letters(&t) == 0);
}

/**
 * @brief One press is enough for a page that is already whole
 *
 * @param none
 * @return none
 */
static void test_patient_reader(void) {
  intro_t t = {0};
  assert(!intro_tick(&t, false, 5.0f));
  assert(!intro_tick(&t, true, 0.0f) && t.page == 1);
}

/**
 * @brief Six quick presses pass three pages, and more presses do no harm
 *
 * @param none
 * @return none
 */
static void test_end(void) {
  intro_t t = {0};
  for (int i = 1; i <= 5; ++i)
    assert(!intro_tick(&t, true, 0.0f));
  assert(intro_tick(&t, true, 0.0f) && intro_letters(&t) == 0);
  assert(intro_tick(&t, true, 0.0f) && t.page == 3);
}

/**
 * @brief The story promises one pistol and fifty bullets, and the game agrees
 *
 * @param none
 * @return none
 */
static void test_true_story(void) {
  flow_t flow;
  flow_new(&flow, 1);
  assert(flow_enter(&flow, &sim) && sim.status == SIM_PLAYING);
  assert(sim.player.ammo[AMMO_BULLETS] == 50);
  for (int i = 0; i < WEAPON_COUNT; ++i)
    assert(sim.player.owned[i] == (i == WEAPON_PISTOL));
}

int main(void) {
  test_typing(), test_waiting(), test_two_presses();
  test_patient_reader(), test_end(), test_true_story();
  printf("intro: 3 pages, 40 letters per second, 50 bullets: ok\n");
  return 0;
}
