/**
 * @file level_four_test.c
 * @brief Tests for enemies, fireballs, the teleporter and the fourth level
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
#include "enemy.h"
#include "player.h"
#include "raymath.h"
#include "shot.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

// Steps in one second.
#define SECOND 60

// Level under test.
static sim_t s;

/**
 * @brief Start the level of this lesson
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @return none
 */
static void begin(int skill) { assert(sim_load(&s, CAMPAIGN[3].file, skill)); }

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
 * @brief Remove every thing and put one enemy on the map
 *
 * @param k kind
 * @param x position to the right
 * @param y position downward
 * @return the enemy
 */
static ent_t *lone(kind_t k, float x, float y) {
  for (int i = 0; i < ENT_MAX; ++i)
    s.ents[i].kind = K_NONE;
  s.ents[0] = (ent_t){.kind = k, .pos = {x, y}, .hp = KINDS[k].hp};
  s.ents[0].z = level_floor(&s.level, s.ents[0].pos, 0.1f);
  return &s.ents[0];
}

/**
 * @brief Count the fireballs in the air
 *
 * @param none
 * @return number of fireballs
 */
static int fireballs(void) {
  int n = 0;
  for (int i = 0; i < ENT_MAX; ++i)
    n += s.ents[i].kind == K_FIREBALL;
  return n;
}

/**
 * @brief Behind a closed door nobody wakes up
 *
 * @param none
 * @return none
 */
static void test_sleep(void) {
  begin(1), run((cmd_t){0}, 5 * SECOND);
  for (int i = 0; i < ENT_MAX; ++i)
    assert(!s.ents[i].awake);
  assert(s.player.health.hp == HEALTH_MAX);
}

/**
 * @brief An enemy with a free view wakes up
 *
 * @param none
 * @return none
 */
static void test_sight(void) {
  begin(1), put(2.5f, 5.5f, 0.0f);
  const ent_t *e = lone(K_GRUNT, 2.5f, 2.5f);
  run((cmd_t){0}, 1);
  assert(e->awake);
}

/**
 * @brief A wall in between hides the player
 *
 * @param none
 * @return none
 */
static void test_hidden(void) {
  begin(1), put(2.5f, 5.5f, 0.0f);
  const ent_t *e = lone(K_GRUNT, 9.5f, 5.5f);
  run((cmd_t){0}, SECOND);
  assert(!e->awake);
}

/**
 * @brief Fire one shot in a corner of the library with one grunt far away
 *
 * @param x place of the grunt
 * @param y place of the grunt
 * @return steps to the grunt, negative when it slept on
 */
static int shoot_near(float x, float y) {
  begin(1), put(10.5f, 1.5f, -PI / 2.0f);
  const ent_t *e = lone(K_GRUNT, x, y);
  enemy_navigate(&s), run((cmd_t){.fire = true}, 1);
  return e->awake ? enemy_steps(&s, e->pos) : -enemy_steps(&s, e->pos);
}

/**
 * @brief A shot is heard up to 14 steps away, and not through a door
 *
 * @param none
 * @return none
 */
static void test_noise(void) {
  assert(shoot_near(12.5f, 12.5f) == 13);
  assert(shoot_near(12.5f, 13.5f) == 14);
  assert(shoot_near(13.5f, 13.5f) == -15);
  assert(enemy_steps(&s, (Vector2){2.5f, 2.5f}) == -1);
}

/**
 * @brief An attack lands 0.35 seconds after its warning
 *
 * @param none
 * @return none
 */
static void test_warning(void) {
  begin(1), put(2.5f, 5.5f, 0.0f);
  const ent_t *e = lone(K_IMP, 2.5f, 2.5f);
  run((cmd_t){0}, 2), assert(e->wind > 0.0f);
  run((cmd_t){0}, 20), assert(fireballs() == 0);
  run((cmd_t){0}, 2), assert(fireballs() == 1);
}

/**
 * @brief Health after one fireball from eight units away
 *
 * @param strafe step to the side, 0 stands still
 * @return health
 */
static float after_fireball(float strafe) {
  begin(1), put(12.5f, 12.5f, 0.0f);
  lone(K_IMP, 12.5f, 4.5f), run((cmd_t){0}, SECOND);
  assert(fireballs() == 1);
  run((cmd_t){.strafe = strafe}, SECOND);
  return s.player.health.hp;
}

/**
 * @brief A fireball takes 10 health, and a step to the side avoids it
 *
 * @param none
 * @return none
 */
static void test_dodge(void) {
  assert(after_fireball(0.0f) == 90.0f);
  assert(after_fireball(1.0f) == 100.0f);
}

/**
 * @brief Compare damage and waiting time of one difficulty
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @param loss health a hit of 10 takes
 * @param wait seconds between two attacks of an imp
 * @return none
 */
static void check_skill(int skill, float loss, float wait) {
  begin(skill), put(2.5f, 5.5f, 0.0f);
  const ent_t *e = lone(K_IMP, 2.5f, 2.5f);
  run((cmd_t){0}, 2), player_hurt(&s, 10.0f);
  assert(fabsf(e->timer - wait) < 0.001f);
  assert(fabsf(s.player.health.hp - (100.0f - loss)) < 0.001f);
}

/**
 * @brief The difficulty scales damage and waiting time
 *
 * @param none
 * @return none
 */
static void test_skill(void) {
  check_skill(0, 5.0f, 2.52f);
  check_skill(1, 10.0f, 1.8f);
  check_skill(2, 15.0f, 1.35f);
}

/**
 * @brief Steps until an enemy stands next to the player
 *
 * @param e enemy
 * @return steps
 */
static int steps_to_reach(const ent_t *e) {
  int steps = 0;
  for (; Vector2Distance(e->pos, s.player.pos) > 1.1f; ++steps)
    run((cmd_t){0}, 1);
  return steps;
}

/**
 * @brief An awake enemy walks around the shelves to the player
 *
 * @param none
 * @return none
 */
static void test_chase(void) {
  begin(1), put(12.5f, 7.5f, 0.0f);
  ent_t *e = lone(K_HOUND, 18.5f, 7.5f);
  e->awake = true, enemy_navigate(&s);
  assert(enemy_steps(&s, e->pos) == 16);
  float seconds = (float)steps_to_reach(e) * SIM_DT;
  assert(seconds < 6.0f), printf("hound: 16 cells in %.1f s\n", seconds);
}

/**
 * @brief Two enemies never stand in each other
 *
 * @param none
 * @return none
 */
static void test_crowd(void) {
  begin(1), put(12.5f, 12.5f, 0.0f), lone(K_HOUND, 12.5f, 4.5f);
  s.ents[1] = s.ents[0], s.ents[1].pos.y = 6.5f;
  for (int i = 0; i < 3 * SECOND; ++i) {
    run((cmd_t){0}, 1);
    assert(Vector2Distance(s.ents[0].pos, s.ents[1].pos) > 0.75f);
  }
}

/**
 * @brief Without health the level ends and time stops
 *
 * @param none
 * @return none
 */
static void test_death(void) {
  begin(1), player_hurt(&s, 100.0f);
  assert(s.status == SIM_DEAD);
  int tick = s.tick;
  run((cmd_t){.forward = 1.0f}, SECOND);
  assert(s.tick == tick);
}

/**
 * @brief Armor takes half of the damage
 *
 * @param none
 * @return none
 */
static void test_armor(void) {
  begin(1), s.player.health.armor = 50.0f;
  player_hurt(&s, 20.0f);
  assert(s.player.health.hp == 90.0f && s.player.health.armor == 40.0f);
}

/**
 * @brief The teleporter leads to the arrival room and not back
 *
 * @param none
 * @return none
 */
static void test_teleport(void) {
  begin(1), lone(K_NONE, 1.5f, 1.5f), put(4.5f, 27.5f, PI);
  run((cmd_t){.forward = 1.0f}, SECOND / 3);
  Vector2 there = s.player.pos;
  assert(there.x > 33.0f && there.y < 6.0f);
  run((cmd_t){0}, SECOND);
  assert(Vector2Distance(there, s.player.pos) == 0.0f);
}

// Every test, in the order they run.
static void (*const TESTS[])(void) = {test_sleep, test_sight,   test_hidden,
                                      test_noise, test_warning, test_dodge,
                                      test_skill, test_chase,   test_crowd,
                                      test_death, test_armor,   test_teleport};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("level four: all tests passed");
  return 0;
}
