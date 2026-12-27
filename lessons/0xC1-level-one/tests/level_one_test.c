/**
 * @file level_one_test.c
 * @brief Tests for walking, doors and the first level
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
#include "mover.h"
#include "player.h"
#include "raymath.h"
#include "world.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Steps in one second.
#define SECOND 60
// Cells of the two doors on the way: the plain one and the red one.
#define PLAIN_X 15
#define PLAIN_Y 9
#define RED_X 20
#define RED_Y 14

// Points on the way from the start to the red key and on to the exit.
static const Vector2 WAY[] = {{10.5f, 16.5f}, {12.5f, 13.0f}, {15.5f, 10.5f},
                              {15.5f, 6.5f},  {19.5f, 3.5f},  {15.5f, 6.5f},
                              {15.5f, 10.5f}, {17.5f, 14.5f}, {21.5f, 14.5f},
                              {24.5f, 17.5f}, {24.5f, 18.9f}};
// Level under test.
static sim_t s;

/**
 * @brief Start level one
 *
 * @param none
 * @return none
 */
static void begin(void) { assert(sim_load(&s, CAMPAIGN[0].file, 1)); }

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
 * @brief Height of the ceiling in one cell
 *
 * @param x column
 * @param y row
 * @return height, 0 for a closed door
 */
static float ceiling(int x, int y) {
  return s.level.live[s.level.map.cells[y * s.level.map.width + x]].ceil;
}

/**
 * @brief The level starts with a full player who looks east
 *
 * @param none
 * @return none
 */
static void test_start(void) {
  begin();
  assert(s.player.pos.x == 2.5f && s.player.pos.y == 16.5f);
  assert(s.player.health.hp == 100.0f && s.player.ammo[AMMO_BULLETS] == 50);
  assert(fabsf(s.player.yaw - PI / 2.0f) < EPS);
}

/**
 * @brief In this lesson nobody else is in the level
 *
 * @param none
 * @return none
 */
static void test_empty_level(void) {
  begin();
  assert(s.tally.secret_total == 1 && s.tally.enemies == 0);
  for (int i = 0; i < ENT_MAX; ++i)
    assert(s.ents[i].kind == K_NONE);
}

/**
 * @brief One second of walking is five units, also diagonally
 *
 * @param none
 * @return none
 */
static void test_speed(void) {
  begin(), run((cmd_t){.forward = 1.0f}, SECOND);
  assert(fabsf(s.player.pos.x - 7.5f) < 0.01f);
  begin(), put(12.5f, 12.5f, 0.0f);
  run((cmd_t){.forward = 1.0f, .strafe = 1.0f}, SECOND / 4);
  float d = Vector2Distance(s.player.pos, (Vector2){12.5f, 12.5f});
  assert(fabsf(d - 1.25f) < 0.01f);
}

/**
 * @brief Looking up and down stops at a limit
 *
 * @param none
 * @return none
 */
static void test_look(void) {
  begin(), run((cmd_t){.tilt = 0.1f}, SECOND);
  assert(fabsf(s.player.pitch - 1.2f) < EPS);
  begin(), run((cmd_t){.turn = 0.1f}, 5);
  assert(fabsf(s.player.yaw - (PI / 2.0f + 0.5f)) < EPS);
}

/**
 * @brief A wall stops the player a body radius before it
 *
 * @param none
 * @return none
 */
static void test_wall(void) {
  begin(), put(2.5f, 16.5f, -PI / 2.0f);
  run((cmd_t){.forward = 1.0f}, 2 * SECOND);
  assert(s.player.pos.x >= 1.3f && s.player.pos.x < 1.4f);
}

/**
 * @brief Two half steps can be climbed one after the other
 *
 * @param none
 * @return none
 */
static void test_climb(void) {
  begin(), put(15.5f, 3.5f, PI / 2.0f);
  run((cmd_t){.forward = 1.0f}, SECOND);
  assert(s.player.pos.x > 18.0f && s.player.z == 1.0f);
}

/**
 * @brief Walking off a ledge of one unit takes about a third of a second
 *
 * @param none
 * @return none
 */
static void test_fall(void) {
  begin(), put(12.5f, 3.5f, 0.0f), s.player.z = 1.0f;
  int steps = 0;
  for (; s.player.z > 0.0f; ++steps)
    run((cmd_t){0}, 1);
  assert(steps == 19);
}

/**
 * @brief Stand in front of the plain door and open it completely
 *
 * @param none
 * @return none
 */
static void open_plain_door(void) {
  begin(), put(15.5f, 10.5f, 0.0f);
  run((cmd_t){.use = true}, SECOND + 10);
  assert(ceiling(PLAIN_X, PLAIN_Y) == 3.0f);
}

/**
 * @brief A door takes one second up, three seconds of waiting, one down
 *
 * @param none
 * @return none
 */
static void test_door_cycle(void) {
  begin(), put(15.5f, 10.5f, 0.0f), run((cmd_t){.use = true}, SECOND / 2);
  assert(fabsf(ceiling(PLAIN_X, PLAIN_Y) - 1.5f) < 0.1f);
  run((cmd_t){0}, SECOND);
  assert(ceiling(PLAIN_X, PLAIN_Y) == 3.0f);
  run((cmd_t){0}, 4 * SECOND);
  assert(ceiling(PLAIN_X, PLAIN_Y) == 0.0f);
}

/**
 * @brief A door never closes on the player, not even on a shoulder
 *
 * The regression test for the first bug of this game. The center of the player
 * is at 10.2, in front of the door. The body reaches to 9.9, into the door.
 *
 * @param none
 * @return none
 */
static void test_door_spares_shoulder(void) {
  open_plain_door(), put(15.5f, 10.2f, 0.0f);
  for (int i = 0; i < 10 * SECOND; ++i) {
    run((cmd_t){0}, 1);
    assert(ceiling(PLAIN_X, PLAIN_Y) >= PLAYER_HEIGHT);
  }
  run((cmd_t){.forward = -1.0f}, SECOND), assert(s.player.pos.y > 11.0f);
}

/**
 * @brief The door closes as soon as the body is out of it
 *
 * @param none
 * @return none
 */
static void test_door_closes_after(void) {
  open_plain_door();
  put(15.5f, 10.2f, 0.0f), run((cmd_t){0}, 10 * SECOND);
  put(15.5f, 10.31f, 0.0f), run((cmd_t){0}, 5 * SECOND);
  assert(ceiling(PLAIN_X, PLAIN_Y) == 0.0f);
}

/**
 * @brief The red door asks for its key and opens with it
 *
 * @param none
 * @return none
 */
static void test_red_door(void) {
  begin(), put(19.5f, 14.5f, PI / 2.0f), s.player.keys[0] = false;
  run((cmd_t){.use = true}, 1);
  assert(s.events & EV_DENIED && strstr(s.message, "red key") != NULL);
  s.player.keys[0] = true, run((cmd_t){.use = true}, SECOND);
  assert(ceiling(RED_X, RED_Y) > 2.9f);
}

/**
 * @brief The secret counts once, however often the player walks in
 *
 * @param none
 * @return none
 */
static void test_secret(void) {
  begin(), put(8.65f, 3.5f, -PI / 2.0f);
  run((cmd_t){.forward = 1.0f}, SECOND / 4);
  assert(s.tally.secrets == 1);
  run((cmd_t){.forward = -1.0f}, SECOND / 4);
  run((cmd_t){.forward = 1.0f}, SECOND / 4);
  assert(s.tally.secrets == 1);
}

/**
 * @brief Command that walks toward a point and uses what is in the way
 *
 * @param to point on the map
 * @return command
 */
static cmd_t toward(Vector2 to) {
  Vector2 d = Vector2Subtract(to, s.player.pos);
  float turn = remainderf(atan2f(d.x, -d.y) - s.player.yaw, 2.0f * PI);
  return (cmd_t){.forward = 1.0f, .turn = turn, .use = s.tick % 20 == 0};
}

/**
 * @brief Walk to one point, or fail after ten seconds
 *
 * @param to point on the map
 * @return none
 */
static void walk_to(Vector2 to) {
  int limit = s.tick + 10 * SECOND;
  while (s.status == SIM_PLAYING && Vector2Distance(to, s.player.pos) > 0.1f) {
    cmd_t c = toward(to);
    sim_tick(&s, &c);
    assert(s.tick < limit);
  }
}

/**
 * @brief Commands alone walk from the start to the key and to the exit
 *
 * @param none
 * @return none
 */
static void test_walk_through(void) {
  begin();
  for (size_t i = 0; i < sizeof(WAY) / sizeof(WAY[0]); ++i)
    walk_to(WAY[i]);
  assert(s.status == SIM_DONE);
  printf("start to key room to exit: %.1f s\n", (float)s.tick * SIM_DT);
}

/**
 * @brief After the exit nothing moves any more
 *
 * @param none
 * @return none
 */
static void test_done_is_still(void) {
  int tick = s.tick;
  run((cmd_t){.forward = 1.0f}, SECOND);
  assert(s.status == SIM_DONE && s.tick == tick);
}

/**
 * @brief Light fades from 1 at the eye to 0.12 far away
 *
 * @param none
 * @return none
 */
static void test_light(void) {
  assert(world_light(0.0f) == 1.0f && world_light(100.0f) == 0.12f);
  assert(fabsf(world_light(10.0f) - 0.5f) < EPS);
}

// Every test, in the order they run.
static void (*const TESTS[])(void) = {test_start,
                                      test_empty_level,
                                      test_speed,
                                      test_look,
                                      test_wall,
                                      test_climb,
                                      test_fall,
                                      test_door_cycle,
                                      test_door_spares_shoulder,
                                      test_door_closes_after,
                                      test_red_door,
                                      test_secret,
                                      test_walk_through,
                                      test_done_is_still,
                                      test_light};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("level one: all tests passed");
  return 0;
}
