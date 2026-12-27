/**
 * @file sim.c
 * @brief The whole state of a level in play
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

#include "sim.h"
#include "lines.h"
#include "mover.h"
#include "player.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Seconds a message stays on the HUD.
#define MESSAGE_TIME 3.0f
// Seed of every level, so that the same input gives the same game.
#define SEED 1993u

/**
 * @brief Count the secret lines
 *
 * @param s simulation
 * @return none
 */
static void count_secrets(sim_t *s) {
  for (int i = 0; i < s->level.map.line_count; ++i)
    if (s->level.map.lines[i].special == SP_SECRET)
      ++s->tally.secret_total;
}

/**
 * @brief Put all three keys into the player's pocket
 *
 * Only in this lesson: the keys on the map can be picked up from 0xC2 on.
 *
 * @param s simulation
 * @return none
 */
static void lend_keys(sim_t *s) {
  for (int i = 0; i < 3; ++i)
    s->player.keys[i] = true;
}

bool sim_load(sim_t *s, const char *path, int skill) {
  memset(s, 0, sizeof(*s));
  if (!level_load(&s->level, path))
    return false;
  s->skill = skill < 0 ? 0 : (skill > 2 ? 2 : skill);
  rng_seed(&s->rng, SEED), player_spawn(s), count_secrets(s);
  return lend_keys(s), true;
}

void sim_carry(sim_t *s, const player_t *from) {
  s->player.health = from->health;
  s->player.weapon = from->weapon;
  memcpy(s->player.ammo, from->ammo, sizeof(from->ammo));
  memcpy(s->player.owned, from->owned, sizeof(from->owned));
}

/**
 * @brief Mark the sectors touched by the player
 *
 * @param s simulation
 * @param busy flags per sector id
 * @return none
 */
static void mark_bodies(const sim_t *s, bool busy[DEF_MAX]) {
  level_mark(&s->level, s->player.pos, PLAYER_RADIUS, busy);
}

/**
 * @brief Move the doors, lifts and the message clock
 *
 * @param s simulation
 * @return none
 */
static void tick_world(sim_t *s) {
  bool busy[DEF_MAX] = {false};
  mark_bodies(s, busy);
  mover_tick(&s->level, busy, SIM_DT);
  s->message_time = fmaxf(0.0f, s->message_time - SIM_DT);
  ++s->tick;
}

void sim_tick(sim_t *s, const cmd_t *c) {
  s->events = 0;
  if (s->status != SIM_PLAYING)
    return;
  Vector2 before = s->player.pos;
  tick_world(s), player_tick(s, c), lines_walk(s, before);
}

void sim_say(sim_t *s, const char *text) {
  snprintf(s->message, sizeof(s->message), "%s", text);
  s->message_time = MESSAGE_TIME;
}

Vector3 sim_eye(const sim_t *s) {
  return (Vector3){s->player.pos.x, s->player.z + PLAYER_EYE, s->player.pos.y};
}

Vector3 sim_look(const sim_t *s) {
  float c = cosf(s->player.pitch);
  return (Vector3){sinf(s->player.yaw) * c, sinf(s->player.pitch),
                   -cosf(s->player.yaw) * c};
}
