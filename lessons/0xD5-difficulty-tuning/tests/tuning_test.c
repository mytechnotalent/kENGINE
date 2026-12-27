/**
 * @file tuning_test.c
 * @brief Tests for the comparison of the difficulties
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

#include "tuning.h"
#include <assert.h>
#include <math.h>

// Factors of the damage table in player.c and the pause table in enemy.c.
static const float DAMAGE[SKILLS] = {0.5f, 1.0f, 1.5f};
static const float PAUSE[SKILLS] = {1.4f, 1.0f, 0.75f};

/**
 * @brief The first table changes the size of a hit and nothing else
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    for (int s = 0; s < SKILLS; ++s) {
      float hurt = tuning_attack((kind_t)k, s).hurt;
      assert(fabsf(hurt - KINDS[k].damage * DAMAGE[s]) < 0.01f);
    }
}

/**
 * @brief The second table changes the time between attacks
 *
 * Attacks start on whole steps, so up to two steps may be added.
 *
 * @param none
 * @return none
 */
static void test_pause(void) {
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    for (int s = 0; s < SKILLS; ++s) {
      float want = KINDS[k].cooldown * PAUSE[s];
      float got = tuning_attack((kind_t)k, s).interval;
      assert(got > want * 0.97f && got < want * 1.03f + 2.0f * SIM_DT);
    }
}

/**
 * @brief Player, enemies and items are the same on every difficulty
 *
 * @param none
 * @return none
 */
static void test_same_start(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(tuning_same_start(i));
}

/**
 * @brief Every campaign ends once, won or lost
 *
 * @param r averages over four campaigns
 * @return none
 */
static void check_ends(const campaign_run_t *r) {
  int ends = r->won;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    ends += r->lost[i];
  assert(ends == 4 && r->hits > 0.0f && r->medkits > 0.0f);
}

/**
 * @brief Harder means more health lost
 *
 * @param none
 * @return none
 */
static void test_campaigns(void) {
  campaign_run_t r[SKILLS];
  for (int s = 0; s < SKILLS; ++s)
    r[s] = tuning_campaign(s, 4), check_ends(&r[s]);
  assert(r[0].won == 4 && r[1].won == 4);
  assert(r[0].health < r[1].health && r[1].health < r[2].health);
}

/**
 * @brief The same campaigns give the same averages
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  campaign_run_t a = tuning_campaign(1, 2), b = tuning_campaign(1, 2);
  assert(a.health == b.health && a.seconds == b.seconds && a.low == b.low);
}

int main(void) {
  test_damage(), test_pause(), test_same_start();
  test_campaigns(), test_repeat();
  return 0;
}
