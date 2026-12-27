/**
 * @file soak_test.c
 * @brief Tests of the soak test, and a short soak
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

#include "damage.h"
#include "mover.h"
#include "soakrun.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Random games for each level, and the longest one in steps.
#define SEEDS 6
#define STEPS 6000

// Level that the tests break on purpose.
static sim_t s;

/**
 * @brief A way to break a level
 */
typedef void (*break_fn)(void);

/**
 * @brief Give the player a number that is no number
 *
 * @param none
 * @return none
 */
static void nan_player(void) { s.player.yaw = NAN; }

/**
 * @brief Give a thing an infinite speed
 *
 * @param none
 * @return none
 */
static void inf_thing(void) { s.ents[0].vel.x = INFINITY; }

/**
 * @brief Put the player into a wall
 *
 * @param none
 * @return none
 */
static void wall_player(void) { s.player.pos = (Vector2){0.5f, 0.5f}; }

/**
 * @brief Put the player outside the map
 *
 * @param none
 * @return none
 */
static void lost_player(void) { s.player.pos = (Vector2){-5.0f, 500.0f}; }

/**
 * @brief First living enemy
 *
 * @param none
 * @return enemy
 */
static ent_t *enemy(void) {
  ent_t *e = s.ents;
  while (!kind_is_enemy(e->kind))
    ++e;
  return e;
}

/**
 * @brief Put an enemy into a wall
 *
 * @param none
 * @return none
 */
static void wall_enemy(void) { enemy()->pos = (Vector2){0.5f, 0.5f}; }

/**
 * @brief Lower the ceiling onto the player
 *
 * @param none
 * @return none
 */
static void squeeze(void) {
  for (int i = 0; i < DEF_MAX; ++i)
    s.level.live[i].ceil = 1.0f;
}

/**
 * @brief Give the player too much health
 *
 * @param none
 * @return none
 */
static void too_healthy(void) { s.player.health.hp = 101.0f; }

/**
 * @brief Take all health but let the player live
 *
 * @param none
 * @return none
 */
static void undead(void) { s.player.health.hp = 0.0f; }

/**
 * @brief Give the player less than no shells
 *
 * @param none
 * @return none
 */
static void minus_ammo(void) { s.player.ammo[AMMO_SHELLS] = -1; }

/**
 * @brief Give the player a weapon that was never found
 *
 * @param none
 * @return none
 */
static void stolen(void) { s.player.weapon = WEAPON_LAUNCHER; }

/**
 * @brief Remove an enemy without counting it
 *
 * @param none
 * @return none
 */
static void lose_enemy(void) { enemy()->kind = K_NONE; }

/**
 * @brief Count an item that is still there
 *
 * @param none
 * @return none
 */
static void extra_item(void) { ++s.tally.items; }

/**
 * @brief Find more secrets than exist
 *
 * @param none
 * @return none
 */
static void extra_secret(void) { s.tally.secrets = s.tally.secret_total + 1; }

/**
 * @brief Break one rule and expect its text
 *
 * @param change way to break it
 * @param text text of the rule
 * @return none
 */
static void expect(break_fn change, const char *text) {
  assert(sim_load(&s, CAMPAIGN[0].file, 1) && soak_broken(&s) == NULL);
  change();
  assert(soak_broken(&s) != NULL && strcmp(soak_broken(&s), text) == 0);
}

/**
 * @brief Every rule about places and numbers notices when it is broken
 *
 * @param none
 * @return none
 */
static void test_places(void) {
  expect(nan_player, "a number of the player is not finite");
  expect(inf_thing, "a number of a thing is not finite");
  expect(wall_player, "the player is in a wall");
  expect(lost_player, "the player is in a wall");
  expect(wall_enemy, "an enemy is in a wall");
  expect(squeeze, "the player is squeezed");
}

/**
 * @brief Every rule about the player's things and counters notices, too
 *
 * @param none
 * @return none
 */
static void test_counters(void) {
  expect(too_healthy, "health or armor is out of range");
  expect(undead, "dead and alive are mixed up");
  expect(minus_ammo, "ammunition is out of range");
  expect(stolen, "the weapon in hand is not owned");
  expect(lose_enemy, "the kills do not add up");
  expect(extra_item, "the items do not add up");
}

/**
 * @brief Count the steps in which two pairs of hands do the same
 *
 * @param one seed of the first hands
 * @param two seed of the second hands
 * @return 0 to 1000
 */
static int same_hands(unsigned one, unsigned two) {
  hands_t a, b;
  int same = 0;
  soak_hands(&a, one), soak_hands(&b, two);
  for (int i = 0; i < 1000; ++i)
    same += soak_command(&a).turn == soak_command(&b).turn;
  return same;
}

/**
 * @brief The same seed gives the same hands, another seed other ones
 *
 * @param none
 * @return none
 */
static void test_hands(void) {
  assert(same_hands(5, 5) == 1000);
  assert(same_hands(5, 6) < 100);
}

/**
 * @brief Play random games in every level
 *
 * @param none
 * @return counters of all games
 */
static soak_result_t soak(void) {
  soak_result_t r = {0};
  for (int i = 0; i < CAMPAIGN_COUNT * SEEDS; ++i)
    soak_run(&r, i % CAMPAIGN_COUNT, i / CAMPAIGN_COUNT + 1, STEPS);
  return r;
}

/**
 * @brief Random games break no rule in any level, and a lot happens in them
 *
 * @param none
 * @return none
 */
static void test_soak(void) {
  soak_result_t r = soak();
  printf("soak: %ld steps, %d exits, %d deaths, %d broken\n", r.steps, r.done,
         r.dead, r.broken);
  assert(r.broken == 0 && r.steps > 50000);
  assert(r.events[0] > 0 && r.events[3] > 0 && r.events[6] > 0);
}

/**
 * @brief The two games in which the soak test found the lift bug
 *
 * @param none
 * @return none
 */
static void test_found(void) {
  soak_result_t r = {0};
  soak_run(&r, 1, 54, 12000), soak_run(&r, 2, 36, 12000);
  assert(r.broken == 0 && r.steps > 8516);
}

/**
 * @brief Give the same command for some steps
 *
 * @param steps number of steps
 * @param c command
 * @return none
 */
static void hold(int steps, cmd_t c) {
  for (int i = 0; i < steps; ++i)
    sim_tick(&s, &c);
}

/**
 * @brief Lower the lift of the second level and step onto it
 *
 * @param walk steps toward the lift
 * @return none
 */
static void step_on(int walk) {
  assert(sim_load(&s, CAMPAIGN[1].file, 0));
  memset(s.ents, 0, sizeof(s.ents));
  s.player.pos = (Vector2){22.6f, 18.5f}, s.player.yaw = PI / 2.0f;
  hold(1, (cmd_t){.use = true}), hold(60, (cmd_t){0});
  hold(walk, (cmd_t){.forward = 1.0f});
}

/**
 * @brief Whether the player fits between floor and ceiling
 *
 * @param none
 * @return true when walking is possible
 */
static bool fits(void) {
  return level_fits(&s.level, s.player.pos, s.player.z, PLAYER_RADIUS,
                    PLAYER_HEIGHT);
}

/**
 * @brief Raise the lift like the game did before the fix
 *
 * Only doors looked for a body in their way.
 *
 * @param steps number of steps
 * @return none
 */
static void rise_old(int steps) {
  bool busy[DEF_MAX] = {false};
  for (int i = 0; i < steps; ++i) {
    mover_tick(&s.level, busy, SIM_DT);
    s.player.z = level_floor(&s.level, s.player.pos, PLAYER_RADIUS);
  }
}

/**
 * @brief The old lift traps the player, in the place where the new one does not
 *
 * @param none
 * @return none
 */
static void test_old_lift(void) {
  step_on(4), rise_old(600);
  assert(s.player.z == 1.5f && !fits());
}

/**
 * @brief A shoulder on a lift is no trap
 *
 * @param none
 * @return none
 */
static void test_shoulder(void) {
  step_on(4), hold(600, (cmd_t){0});
  assert(s.player.pos.x > 22.9f && s.player.pos.x < 23.0f && fits());
  hold(60, (cmd_t){.forward = -1.0f});
  assert(s.player.pos.x < 20.0f);
}

/**
 * @brief A player who stands on the lift with both feet still rides up
 *
 * @param none
 * @return none
 */
static void test_rider(void) {
  step_on(11), hold(600, (cmd_t){0});
  assert(s.player.pos.x > 23.3f && s.player.z == 1.5f && fits());
}

/**
 * @brief A file with one wrong bit is never loaded
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  static flow_t f;
  assert(flow_enter(&f, &s));
  damage_t d = damage_try(&f, &s, 500, false);
  printf("damage: %d refused, %d accepted\n", d.refused, d.accepted);
  assert(d.refused == 500 && d.accepted == 0);
}

/**
 * @brief With a repaired checksum some files are loaded
 *
 * @param none
 * @return none
 */
static void test_repaired(void) {
  static flow_t f;
  assert(flow_enter(&f, &s));
  damage_t d = damage_try(&f, &s, 100, true);
  assert(d.accepted > 0 && d.accepted + d.refused == 100);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_places(), test_counters(), test_hands();
  expect(extra_secret, "too many secrets were found");
  test_old_lift(), test_shoulder(), test_rider(), test_found();
  test_soak(), test_damage(), test_repaired();
  return 0;
}
