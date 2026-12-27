/**
 * @file level_two_test.c
 * @brief Tests for items, keys, lifts and the second level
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
#include "campaign.h"
#include "item.h"
#include "mover.h"
#include "raymath.h"
#include "sprites.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
// Steps in one second.
#define SECOND 60

// Level under test.
static sim_t s;

/**
 * @brief Start the level of this lesson
 *
 * @param none
 * @return none
 */
static void begin(void) { assert(sim_load(&s, CAMPAIGN[1].file, 1)); }

/**
 * @brief Run some steps with the same command, using only in the first one
 *
 * @param c command
 * @param steps steps
 * @return none
 */
static void run(cmd_t c, int steps) {
  for (int i = 0; i < steps; ++i, c.use = false)
    sim_tick(&s, &c);
}

/**
 * @brief Put the player somewhere, standing on the floor
 *
 * @param x position to the right
 * @param y position downward
 * @param yaw view direction
 * @return none
 */
static void put(float x, float y, float yaw) {
  s.player.pos = (Vector2){x, y}, s.player.yaw = yaw;
  s.player.z = level_floor(&s.level, s.player.pos, PLAYER_RADIUS);
}

/**
 * @brief First thing of a kind
 *
 * @param k kind
 * @return thing, or NULL
 */
static ent_t *find(kind_t k) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (s.ents[i].kind == k)
      return &s.ents[i];
  return NULL;
}

/**
 * @brief Put one item under the feet of the player and run one step
 *
 * @param k item kind
 * @return true when it was taken
 */
static bool take(kind_t k) {
  ent_t *e = &s.ents[ENT_MAX - 1];
  int before = s.tally.items;
  *e = (ent_t){.kind = k, .pos = s.player.pos, .z = s.player.z};
  run((cmd_t){0}, 1), e->kind = K_NONE;
  return s.tally.items > before;
}

/**
 * @brief Every thing on the map stands in the level, and the totals fit
 *
 * @param none
 * @return none
 */
static void test_populate(void) {
  begin();
  assert(s.tally.enemies == 13 && s.tally.item_total == 14);
  assert(s.tally.secret_total == 1);
  assert(find(K_KEY_BLUE)->z == 1.5f && find(K_IMP)->z == -0.5f);
  assert(find(K_IMP)->hp == 55.0f);
}

/**
 * @brief In this lesson nobody moves and nobody attacks
 *
 * @param none
 * @return none
 */
static void test_enemies_stand_still(void) {
  begin(), put(13.5f, 5.5f, 0.0f);
  Vector2 before = find(K_IMP)->pos;
  run((cmd_t){0}, 10 * SECOND);
  Vector2 after = find(K_IMP)->pos;
  assert(before.x == after.x && before.y == after.y);
  assert(s.player.health.hp == HEALTH_MAX);
}

/**
 * @brief A full player leaves a medkit, a hurt one takes it, up to the cap
 *
 * @param none
 * @return none
 */
static void test_medkit(void) {
  begin();
  assert(!take(K_MEDKIT));
  s.player.health.hp = 60.0f;
  assert(take(K_MEDKIT) && s.player.health.hp == 85.0f);
  assert(take(K_MEDKIT) && s.player.health.hp == 100.0f);
  assert(!take(K_MEDKIT));
}

/**
 * @brief Two armor items fill the armor, a third one stays
 *
 * @param none
 * @return none
 */
static void test_armor(void) {
  begin();
  assert(take(K_ARMOR) && s.player.health.armor == 50.0f);
  assert(take(K_ARMOR) && s.player.health.armor == 100.0f);
  assert(!take(K_ARMOR));
}

/**
 * @brief Ammunition stops at its cap
 *
 * @param none
 * @return none
 */
static void test_ammo(void) {
  begin();
  s.player.ammo[AMMO_BULLETS] = 190;
  assert(take(K_BULLETS) && s.player.ammo[AMMO_BULLETS] == 200);
  assert(!take(K_BULLETS));
  assert(take(K_SHELLS) && s.player.ammo[AMMO_SHELLS] == 8);
  assert(take(K_ROCKETS) && s.player.ammo[AMMO_ROCKETS] == 4);
}

/**
 * @brief A new weapon goes into the hands, a second one gives only shells
 *
 * @param none
 * @return none
 */
static void test_weapon(void) {
  begin();
  assert(take(K_SHOTGUN) && s.player.weapon == WEAPON_SHOTGUN);
  assert(s.player.owned[WEAPON_SHOTGUN]);
  s.player.weapon = WEAPON_PISTOL;
  assert(take(K_SHOTGUN) && s.player.weapon == WEAPON_PISTOL);
  assert(s.player.ammo[AMMO_SHELLS] == 16);
}

/**
 * @brief Every item gives 25 points and a message
 *
 * @param none
 * @return none
 */
static void test_score(void) {
  begin();
  assert(take(K_ARMOR) && s.tally.score == 25);
  assert(strcmp(s.message, "Picked up armor") == 0);
  assert(s.events & EV_PICKUP);
}

/**
 * @brief An item one unit above or below is out of reach
 *
 * @param none
 * @return none
 */
static void test_height(void) {
  begin();
  s.ents[ENT_MAX - 1] =
      (ent_t){.kind = K_ARMOR, .pos = s.player.pos, .z = 1.5f};
  run((cmd_t){0}, 1);
  assert(s.tally.items == 0);
}

/**
 * @brief Height of the lift
 *
 * @param none
 * @return floor height
 */
static float lift(void) {
  return s.level.live[s.level.map.cells[18 * s.level.map.width + 23]].floor;
}

/**
 * @brief A lift comes down, waits three seconds and goes up again
 *
 * @param none
 * @return none
 */
static void test_lift(void) {
  begin(), put(22.5f, 18.5f, PI / 2.0f);
  assert(lift() == 1.5f);
  run((cmd_t){.use = true}, SECOND);
  assert(lift() == 0.0f);
  run((cmd_t){0}, 4 * SECOND);
  assert(lift() == 1.5f);
}

/**
 * @brief The lift carries the player up to the ledge with the blue key
 *
 * @param none
 * @return none
 */
static void test_ride(void) {
  begin(), put(22.5f, 18.5f, PI / 2.0f);
  run((cmd_t){.use = true}, SECOND);
  run((cmd_t){.forward = 1.0f}, SECOND / 4);
  run((cmd_t){0}, 5 * SECOND), assert(s.player.z == 1.5f);
  run((cmd_t){.forward = 1.0f}, SECOND);
  assert(s.player.keys[1] && s.tally.items == 1);
}

/**
 * @brief Whether the player gets away in one direction, on trial
 *
 * @param yaw direction to walk for one second
 * @return true when the player moved; the level is put back afterwards
 */
static bool gets_away(float yaw) {
  static sim_t still;
  still = s, s.player.yaw = yaw;
  run((cmd_t){.forward = 1.0f}, SECOND);
  bool away = Vector2Distance(s.player.pos, still.player.pos) > 0.3f;
  s = still;
  return away;
}

/**
 * @brief Try 32 directions
 *
 * @param none
 * @return number of directions that lead away
 */
static int ways_out(void) {
  int ways = 0;
  for (int i = 0; i < 32; ++i)
    ways += gets_away((float)i * PI / 16.0f);
  return ways;
}

/**
 * @brief A rising lift does not trap a player who stands half on it
 *
 * @param none
 * @return none
 */
static void test_half_on_lift(void) {
  begin(), put(22.5f, 18.5f, PI / 2.0f);
  run((cmd_t){.use = true}, SECOND), s.player.pos.x = 23.0f;
  for (int i = 0; i < 10; ++i) {
    run((cmd_t){0}, SECOND);
    assert(ways_out() >= 30 && s.player.z < 1.3f);
  }
}

/**
 * @brief The blue door asks for the blue key
 *
 * @param none
 * @return none
 */
static void test_blue_door(void) {
  begin(), put(9.5f, 17.5f, -PI / 2.0f);
  run((cmd_t){.use = true}, 1);
  assert(s.events & EV_DENIED);
  assert(take(K_KEY_BLUE));
  run((cmd_t){.use = true}, 1);
  assert(s.events & EV_DOOR);
}

/**
 * @brief The pool can be left on foot: its edge is half a unit high
 *
 * @param none
 * @return none
 */
static void test_pool(void) {
  begin(), put(13.5f, 5.5f, -PI / 2.0f);
  assert(s.player.z == -0.5f);
  run((cmd_t){.forward = 1.0f}, SECOND);
  assert(s.player.z == 0.0f && s.player.pos.x < 11.5f);
}

/**
 * @brief A living enemy in the door frame keeps the door open too
 *
 * @param none
 * @return none
 */
static void test_door_spares_enemy(void) {
  begin(), put(7.5f, 3.5f, PI / 2.0f);
  run((cmd_t){.use = true}, SECOND + 10);
  find(K_GRUNT)->pos = (Vector2){8.5f, 3.5f}, put(4.5f, 2.5f, 0.0f);
  run((cmd_t){0}, 10 * SECOND);
  assert(s.level.live[s.level.map.cells[3 * 32 + 8]].ceil == 3.0f);
}

/**
 * @brief An awake enemy moves its legs, a sleeping one does not
 *
 * @param none
 * @return none
 */
static void test_walk_frames(void) {
  ent_t e = {.kind = K_GRUNT};
  assert(sprites_frame(&e, 0) == 0 && sprites_frame(&e, 9) == 0);
  e.awake = true;
  assert(sprites_frame(&e, 9) == 1 && sprites_frame(&e, 36) == 0);
}

/**
 * @brief Pain and death have their own pictures, and death wins
 *
 * @param none
 * @return none
 */
static void test_pain_frames(void) {
  ent_t e = {.kind = K_GRUNT, .awake = true, .hurt = 0.1f};
  assert(sprites_frame(&e, 9) == 6);
  e.dead = true;
  assert(sprites_frame(&e, 9) == 7);
}

// Every test, in the order they run.
static void (*const TESTS[])(void) = {
    test_populate,     test_enemies_stand_still,
    test_medkit,       test_armor,
    test_ammo,         test_weapon,
    test_score,        test_height,
    test_lift,         test_ride,
    test_half_on_lift, test_blue_door,
    test_pool,         test_door_spares_enemy,
    test_walk_frames,  test_pain_frames};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("level two: all tests passed");
  return 0;
}
