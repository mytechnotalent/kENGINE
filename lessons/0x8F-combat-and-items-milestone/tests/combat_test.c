/**
 * @file combat_test.c
 * @brief Tests for the full combat loop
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

#include "combat.h"
#include "raymath.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// One fixed step.
#define DT (1.0f / 60.0f)

// A command that does nothing.
static const combat_cmd_t IDLE = {{0, 0}, {0, 0}, false, false};

/**
 * @brief A fresh combat loop
 *
 * @param none
 * @return combat
 */
static combat_t make(void) {
  combat_t c;
  combat_init(&c);
  return c;
}

/**
 * @brief The start has full health, four shells and a closed door
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  combat_t c = make();
  assert(c.pl.health.hp == HEALTH_MAX && c.pl.ammo == SHELLS_START);
  assert(!c.level.door.open && !keys_has(&c.keys, KEY_RED));
  assert(!combat_won(&c) && !combat_lost(&c));
}

/**
 * @brief The start shells cannot win alone, with the crate they can
 *
 * @param none
 * @return none
 */
static void test_ammo_budget(void) {
  float need = 0.0f;
  combat_t c = make();
  for (int i = 0; i < ENEMIES; ++i)
    need += c.enemies[i].hp;
  assert((float)SHELLS_START * SHOT_DAMAGE < need);
  assert(((float)SHELLS_START + c.items[1].amount) * SHOT_DAMAGE >= need);
}

/**
 * @brief Without shells nothing is fired
 *
 * @param none
 * @return none
 */
static void test_fire_empty(void) {
  combat_t c = make();
  c.pl.ammo = 0;
  assert(!combat_fire(&c, (Vector2){200, 180}));
  assert(!combat_rocket(&c, (Vector2){200, 180}));
}

/**
 * @brief A second shot has to wait for the weapon
 *
 * @param none
 * @return none
 */
static void test_fire_rate(void) {
  combat_t c = make();
  assert(combat_fire(&c, (Vector2){200, 180}));
  assert(!combat_fire(&c, (Vector2){200, 180}));
  assert(c.pl.ammo == SHELLS_START - 1);
}

/**
 * @brief A shot at an enemy behind the wall hits the wall
 *
 * @param none
 * @return none
 */
static void test_wall_stops_shot(void) {
  combat_t c = make();
  assert(combat_fire(&c, c.enemies[0].pos));
  assert(c.shot.hit && c.shot.id == WALL_ID);
  assert(c.enemies[0].hp == 50.0f);
}

/**
 * @brief A shot with a clear line takes 25 health
 *
 * @param none
 * @return none
 */
static void test_shot_hurts(void) {
  combat_t c = make();
  c.at = (Vector2){560, 100};
  assert(combat_fire(&c, c.enemies[0].pos));
  assert(c.enemies[0].hp == 25.0f && c.awake[0]);
}

/**
 * @brief Update without any input
 *
 * @param c combat
 * @param steps steps to run
 * @return none
 */
static void idle(combat_t *c, int steps) {
  for (int i = 0; i < steps; ++i)
    combat_update(c, &IDLE, DT);
}

/**
 * @brief A rocket costs two shells, flies, and takes 50 health
 *
 * @param none
 * @return none
 */
static void test_rocket(void) {
  combat_t c = make();
  c.at = (Vector2){560, 100};
  assert(combat_rocket(&c, c.enemies[0].pos));
  assert(c.pl.ammo == SHELLS_START - 2 && c.enemies[0].hp == 50.0f);
  idle(&c, 15);
  assert(!c.rocket.alive && enemy_dead(&c.enemies[0]));
}

/**
 * @brief Enemies behind the closed door stay where they are
 *
 * @param none
 * @return none
 */
static void test_asleep(void) {
  combat_t c = make();
  Vector2 before = c.enemies[0].pos;
  for (int i = 0; i < 300; ++i)
    combat_update(&c, &IDLE, DT);
  assert(Vector2Equals(before, c.enemies[0].pos) && !c.awake[0]);
}

/**
 * @brief The armor item gives exactly 50 armor
 *
 * @param none
 * @return none
 */
static void test_armor(void) {
  combat_t c = make();
  c.at = c.items[2].pos;
  combat_update(&c, &IDLE, DT);
  assert(c.pl.health.armor == 50.0f && !pickup_visible(&c.items[2]));
}

/**
 * @brief A medkit under the player counts before the bite
 *
 * @param none
 * @return none
 */
static void test_item_order(void) {
  combat_t c = make();
  c.pl.health.hp = 5.0f;
  c.at = c.enemies[0].pos = c.items[0].pos;
  c.awake[0] = true, c.enemies[0].state = ES_ATTACK;
  combat_update(&c, &IDLE, DT);
  assert(fabsf(c.pl.health.hp - 45.0f) < EPS);
}

/**
 * @brief The dead do not pick up a medkit
 *
 * @param none
 * @return none
 */
static void test_no_revive(void) {
  combat_t c = make();
  health_damage(&c.pl.health, 1000.0f);
  c.at = c.items[0].pos;
  combat_update(&c, &IDLE, DT);
  assert(combat_lost(&c) && pickup_visible(&c.items[0]));
}

/**
 * @brief Push right against the door for one second
 *
 * @param c combat
 * @return none
 */
static void push(combat_t *c) {
  combat_cmd_t right = {{1, 0}, {0, 0}, false, false};
  c->at = (Vector2){260, 220};
  for (int i = 0; i < 60; ++i)
    combat_update(c, &right, DT);
}

/**
 * @brief The door needs the red key
 *
 * @param none
 * @return none
 */
static void test_door(void) {
  combat_t c = make();
  push(&c);
  assert(!c.level.door.open && c.at.x < 280.0f);
  keys_add(&c.keys, KEY_RED);
  push(&c);
  assert(c.level.door.open && c.at.x > 320.0f);
}

// Route of the bot: shells, key, door, the far side of the gap.
static const Vector2 ROUTE[] = {
    {220, 60}, {220, 340}, {260, 220}, {340, 220}, {580, 260}};
#define ROUTE_LEN 5

/**
 * @brief One axis of a walk toward a goal
 *
 * @param d distance left on this axis
 * @return -1, 0 or 1
 */
static float axis(float d) {
  return fabsf(d) < 3.0f ? 0.0f : copysignf(1.0f, d);
}

/**
 * @brief Walk along the route
 *
 * @param c combat
 * @param leg route point to reach, advanced on arrival
 * @return command
 */
static combat_cmd_t follow(const combat_t *c, int *leg) {
  Vector2 d = Vector2Subtract(ROUTE[*leg], c->at);
  combat_cmd_t cmd = IDLE;
  cmd.move = (Vector2){axis(d.x), axis(d.y)};
  *leg += cmd.move.x == 0.0f && cmd.move.y == 0.0f;
  return cmd;
}

/**
 * @brief Shoot at the first living enemy in sight
 *
 * @param c combat
 * @return command
 */
static combat_cmd_t shoot(const combat_t *c) {
  combat_cmd_t cmd = IDLE;
  for (int i = 0; i < ENEMIES && !cmd.fire; ++i)
    if (!enemy_dead(&c->enemies[i]) &&
        level_sees(&c->level, c->at, c->enemies[i].pos))
      cmd.aim = c->enemies[i].pos, cmd.fire = true;
  return cmd;
}

/**
 * @brief Play up to a minute with a bot that uses only commands
 *
 * @param c combat
 * @return steps played
 */
static int play(combat_t *c) {
  int leg = 0, step = 0;
  for (; step < 3600 && !combat_won(c) && !combat_lost(c); ++step) {
    combat_cmd_t cmd = leg < ROUTE_LEN ? follow(c, &leg) : shoot(c);
    combat_update(c, &cmd, DT);
  }
  return step;
}

/**
 * @brief The milestone can be won with the shells it provides
 *
 * @param none
 * @return none
 */
static void test_winnable(void) {
  combat_t c = make();
  int steps = play(&c);
  assert(combat_won(&c) && !combat_lost(&c) && steps < 3600);
  assert(c.pl.ammo >= 0);
}

/**
 * @brief Standing still among the enemies loses
 *
 * @param none
 * @return none
 */
static void test_can_lose(void) {
  combat_t c = make();
  c.at = (Vector2){600, 220};
  for (int i = 0; i < 3600; ++i)
    combat_update(&c, &IDLE, DT);
  assert(combat_lost(&c) && !combat_won(&c));
}

/**
 * @brief Run the shooting tests
 *
 * @param none
 * @return none
 */
static void run_shots(void) {
  test_fire_empty(), test_fire_rate();
  test_wall_stops_shot(), test_shot_hurts();
  test_rocket();
}

int main(void) {
  test_init(), test_ammo_budget();
  run_shots();
  test_asleep(), test_armor(), test_item_order();
  test_no_revive(), test_door();
  test_winnable(), test_can_lose();
  return 0;
}
