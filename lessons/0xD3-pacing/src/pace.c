/**
 * @file pace.c
 * @brief The timeline of a level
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

#include "pace.h"
#include "bot.h"
#include "flow.h"
#include "player.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// Steps behind one letter.
#define SLICE_STEPS (PACE_SLICE * 60)
// Longest try for one level in steps, as long as the timeline.
#define LEVEL_STEPS (PACE_MAX * SLICE_STEPS)
// Height of an enemy's chest above its feet, as the bot sees it.
#define CHEST 0.9f
// Part of the full walking speed that counts as walking.
#define MOVING 0.25f

// Letter of each mood.
static const char LETTERS[PACE_COUNT] = {'F', 'w', 'l'};
// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Steps of each mood in the current slice, and steps since the last enemy.
static int votes[PACE_COUNT], calm;

/**
 * @brief Whether one thing is a living enemy in plain sight
 *
 * @param e thing
 * @return true when the player can see it
 */
static bool visible(const ent_t *e) {
  Vector3 chest = {e->pos.x, e->z + CHEST, e->pos.y};
  return kind_is_enemy(e->kind) && !e->dead &&
         level_sees(&sim.level, sim_eye(&sim), chest);
}

/**
 * @brief Whether any living enemy is in plain sight
 *
 * @param none
 * @return true when the player can see one
 */
static bool in_fight(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (visible(&sim.ents[i]))
      return true;
  return false;
}

/**
 * @brief Name what the player did in the last step
 *
 * @param before position before the step
 * @return mood
 */
static mood_t mood_of(Vector2 before) {
  float moved = Vector2Distance(before, sim.player.pos);
  if (in_fight())
    return PACE_FIGHT;
  return moved > MOVING * PLAYER_SPEED * SIM_DT ? PACE_WALK : PACE_LOOK;
}

/**
 * @brief Keep the longest time without an enemy
 *
 * @param p timeline
 * @param m mood of the last step
 * @return none
 */
static void note_quiet(pace_t *p, mood_t m) {
  calm = m == PACE_FIGHT ? 0 : calm + 1;
  if ((float)calm * SIM_DT <= p->quiet)
    return;
  p->quiet = (float)calm * SIM_DT;
  p->quiet_at = (float)(sim.tick - calm) * SIM_DT;
}

/**
 * @brief Mood with the most steps in the current slice
 *
 * @param none
 * @return mood, the earlier one on a tie
 */
static mood_t winner(void) {
  int best = PACE_FIGHT;
  for (int m = 1; m < PACE_COUNT; ++m)
    best = votes[m] > votes[best] ? m : best;
  return (mood_t)best;
}

/**
 * @brief Write one letter and one digit, then start a new slice
 *
 * @param p timeline
 * @return none
 */
static void close_slice(pace_t *p) {
  int tens = (int)(sim.player.health.hp / 10.0f);
  p->mood[p->slices] = LETTERS[winner()];
  p->health[p->slices++] = (char)('0' + (tens > 9 ? 9 : tens));
  memset(votes, 0, sizeof(votes));
}

/**
 * @brief Play one step and book it
 *
 * @param p timeline
 * @return none
 */
static void step(pace_t *p) {
  Vector2 before = sim.player.pos;
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  mood_t m = mood_of(before);
  p->seconds[m] += SIM_DT, ++votes[m], note_quiet(p, m);
  p->low = fminf(p->low, sim.player.health.hp);
}

/**
 * @brief Play one level that is already loaded
 *
 * @param p timeline to fill
 * @return none
 */
static void play(pace_t *p) {
  *p = (pace_t){.low = sim.player.health.hp}, calm = 0;
  memset(&bot, 0, sizeof(bot)), memset(votes, 0, sizeof(votes));
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS)
    step(p), sim.tick % SLICE_STEPS == 0 ? close_slice(p) : (void)0;
  p->total = (float)sim.tick * SIM_DT, p->done = sim.status == SIM_DONE;
}

bool pace_campaign(int skill, pace_t out[CAMPAIGN_COUNT]) {
  flow_t f;
  bool all = true;
  for (flow_new(&f, skill); flow_enter(&f, &sim); flow_finish(&f, &sim))
    play(&out[f.level]), all = all && out[f.level].done;
  return all && f.level == CAMPAIGN_COUNT;
}
