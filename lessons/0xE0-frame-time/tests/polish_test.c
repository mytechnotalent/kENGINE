/**
 * @file polish_test.c
 * @brief Tests of the effects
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

#include "bot.h"
#include "polish.h"
#include "raymath.h"
#include "savegame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Steps between two comparisons of the whole state.
#define CHECK_EVERY 60

// Sideways distance at which a shot meets the edge of a grunt, in units.
#define EDGE 0.35f
// A level with effects, the same level without them, bot, run and effects.
static sim_t with, plain;
static bot_t bot;
static flow_t flow;
static polish_t fx;
// Contents of two save files.
static unsigned char first[SAVE_MAX], second[SAVE_MAX];

/**
 * @brief Save a level and read the bytes of the file
 *
 * @param s level
 * @param to buffer of SAVE_MAX bytes
 * @return number of bytes
 */
static size_t freeze(const sim_t *s, unsigned char *to) {
  assert(save_write("build/polish.sav", &flow, s));
  FILE *f = fopen("build/polish.sav", "rb");
  assert(f != NULL);
  size_t n = fread(to, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Whether both levels are equal, byte for byte
 *
 * @param none
 * @return true when nothing differs
 */
static bool same(void) {
  size_t n = freeze(&with, first);
  return n == freeze(&plain, second) && memcmp(first, second, n) == 0;
}

/**
 * @brief One step in both levels, with effects in only one of them
 *
 * @param c command
 * @return none
 */
static void step_both(const cmd_t *c) {
  rng_t chance = with.rng;
  sim_tick(&with, c), polish_step(&fx, &with, chance);
  polish_camera(&fx, (Camera3D){0});
  sim_tick(&plain, c);
  assert(with.events == plain.events && with.rng.state == plain.rng.state);
}

/**
 * @brief Start one level twice
 *
 * @param level level from 0
 * @return none
 */
static void begin(int level) {
  flow_new(&flow, 1), flow.level = level, memset(&bot, 0, sizeof(bot));
  assert(flow_enter(&flow, &with) && flow_enter(&flow, &plain));
  polish_reset(&fx, &with);
}

/**
 * @brief Let the bot play one step in both levels
 *
 * @param none
 * @return none
 */
static void play_both(void) {
  cmd_t c = bot_think(&bot, &with);
  step_both(&c);
  assert(with.tick % CHECK_EVERY != 0 || same());
}

/**
 * @brief A level with effects ends exactly like one without
 *
 * @param level level from 0
 * @return number of steps
 */
static int compare_level(int level) {
  begin(level);
  while (with.status == SIM_PLAYING)
    play_both();
  assert(same() && with.status == SIM_DONE);
  return with.tick;
}

/**
 * @brief The effects never change the game, in all levels
 *
 * @param none
 * @return none
 */
static void test_same_game(void) {
  int steps = 0;
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    steps += compare_level(level);
  printf("polish: %d steps are the same with and without effects\n", steps);
}

/**
 * @brief One step with effects
 *
 * @param c command
 * @return none
 */
static void step(const cmd_t *c) {
  rng_t chance = with.rng;
  sim_tick(&with, c), polish_step(&fx, &with, chance);
}

/**
 * @brief Number of sparks in the air
 *
 * @param none
 * @return count
 */
static int alive(void) {
  int n = 0;
  for (int i = 0; i < SPARK_MAX; ++i)
    n += fx.sparks[i].life > 0.0f;
  return n;
}

/**
 * @brief Run the effects on a made-up step
 *
 * @param events event_t bits
 * @return none
 */
static void pretend(unsigned events) {
  with.events = events;
  polish_step(&fx, &with, with.rng);
}

/**
 * @brief Whether a spark flew where the weapon of the player aims
 *
 * @param k spark
 * @return true when angle and distance fit
 */
static bool on_target(const spark_t *k) {
  Vector3 eye = sim_eye(&with), look = sim_look(&with);
  Vector3 to = Vector3Subtract(k->pos, eye);
  float far = level_trace(&with.level, eye, look, 40.0f);
  return fabsf(Vector3Length(to) - far) < 0.2f &&
         Vector3Angle(to, look) <= WEAPONS[with.player.weapon].spread + 0.001f;
}

/**
 * @brief A pistol shot throws three sparks at the wall it meets
 *
 * @param none
 * @return none
 */
static void test_shot(void) {
  cmd_t fire = {.fire = true};
  begin(0), step(&fire);
  assert(with.events & EV_SHOT && alive() == 3);
  for (int i = 0; i < 3; ++i)
    assert(on_target(&fx.sparks[i]));
}

/**
 * @brief The seven pellets of the shotgun are found by their random numbers
 *
 * @param none
 * @return none
 */
static void test_pellets(void) {
  player_t *p = &with.player;
  begin(0), p->ammo[AMMO_SHELLS] = 1, p->weapon = WEAPON_SHOTGUN;
  step(&(cmd_t){.fire = true});
  assert(alive() == 7 * 3);
  Vector3 a = fx.sparks[0].pos, b = fx.sparks[20].pos;
  assert(Vector3Distance(a, b) > 0.05f);
}

/**
 * @brief Put a living grunt one unit in front of the player
 *
 * @param none
 * @return none
 */
static void place_grunt(void) {
  Vector3 look = sim_look(&with);
  Vector2 at = {with.player.pos.x + look.x, with.player.pos.y + look.z};
  with.ents[ENT_MAX - 1] =
      (ent_t){.kind = K_GRUNT, .hp = 90, .pos = at, .z = with.player.z};
}

/**
 * @brief Sparks fly from the enemy in the way, not from the wall behind
 *
 * @param none
 * @return none
 */
static void test_enemy(void) {
  begin(0), place_grunt(), step(&(cmd_t){.fire = true});
  assert(with.events & EV_HIT);
  assert(Vector3Distance(fx.sparks[0].pos, sim_eye(&with)) < 1.1f);
}

/**
 * @brief Put a tough grunt where only its edge is in the line of fire
 *
 * @param none
 * @return none
 */
static void place_edge(void) {
  Vector3 look = sim_look(&with);
  ent_t *e = &with.ents[ENT_MAX - 1];
  place_grunt(), e->hp = 9000.0f;
  e->pos.x -= look.z * EDGE, e->pos.y += look.x * EDGE;
}

/**
 * @brief Fire the shotgun at it, about half of the pellets fly past
 *
 * @param none
 * @return pellets that hit, counted by the damage of the simulation
 */
static int graze(void) {
  player_t *p = &with.player;
  p->ammo[AMMO_SHELLS] = 1, p->weapon = WEAPON_SHOTGUN, p->cooldown = 0.0f;
  polish_reset(&fx, &with), place_edge();
  step(&(cmd_t){.fire = true});
  float damage = 9000.0f - with.ents[ENT_MAX - 1].hp;
  return (int)roundf(damage / WEAPONS[WEAPON_SHOTGUN].damage);
}

/**
 * @brief Number of sparks close to the player
 *
 * @param none
 * @return count
 */
static int near_sparks(void) {
  int n = 0;
  for (int i = 0; i < SPARK_MAX; ++i)
    n += fx.sparks[i].life > 0.0f &&
         Vector3Distance(fx.sparks[i].pos, sim_eye(&with)) < 1.5f;
  return n;
}

/**
 * @brief The sparks show exactly the pellets that hit in the simulation
 *
 * @param none
 * @return none
 */
static void test_truth(void) {
  int hits = (begin(0), 0);
  for (int i = 0, n; i < 20; ++i, hits += n)
    n = graze(), assert(near_sparks() == n * 3);
  printf("polish: %d of 140 pellets hit, sparks agree\n", hits);
  assert(hits > 20 && hits < 120);
}

/**
 * @brief Sparks fall and are gone after their time
 *
 * @param none
 * @return none
 */
static void test_sparks(void) {
  float speed = (test_shot(), fx.sparks[0].vel.y);
  pretend(0);
  assert(fx.sparks[0].vel.y < speed && alive() == 3);
  for (int i = 0; i < 21; ++i)
    pretend(0);
  assert(alive() == 0);
}

/**
 * @brief Take health from the player and pretend it happened in a step
 *
 * @param damage health to take
 * @return none
 */
static void hurt(float damage) {
  with.player.health.hp -= damage;
  pretend(EV_HURT);
}

/**
 * @brief Damage turns the screen red and shakes it, more damage does it more
 *
 * @param none
 * @return none
 */
static void test_hurt(void) {
  begin(0), hurt(15.0f);
  assert(fabsf(fx.red - 0.5f) < 0.001f && fx.shake == fx.red);
  pretend(0);
  assert(fx.red < 0.5f && fx.red > 0.4f);
  hurt(60.0f);
  assert(fx.red == 1.0f && fx.white == 0.0f);
}

/**
 * @brief An item gives a white flash and nothing else
 *
 * @param none
 * @return none
 */
static void test_pickup(void) {
  begin(0), pretend(EV_PICKUP);
  assert(fx.white > 0.3f && fx.red == 0.0f && fx.shake == 0.0f);
  for (int i = 0; i < 30; ++i)
    pretend(0);
  assert(fx.white == 0.0f);
}

/**
 * @brief A rocket that is gone shakes the screen, less from far away
 *
 * @param none
 * @return none
 */
static void test_boom(void) {
  begin(0);
  Vector2 at = {with.player.pos.x + 7.0f, with.player.pos.y};
  with.ents[ENT_MAX - 1] = (ent_t){.kind = K_ROCKET, .pos = at}, pretend(0);
  assert(fx.shake == 0.0f && alive() == 0);
  with.ents[ENT_MAX - 1].kind = K_NONE, pretend(EV_BOOM);
  assert(fabsf(fx.shake - 0.5f) < 0.001f && alive() == 24);
}

/**
 * @brief Count the footsteps while walking a distance
 *
 * @param units distance
 * @return footsteps
 */
static int feet(float units) {
  int n = 0;
  begin(0);
  for (int i = 0; i < 60; ++i)
    with.player.pos.x += units / 60.0f, pretend(0), n += fx.footstep;
  return n;
}

/**
 * @brief One footstep for every two units, none for standing or teleporting
 *
 * @param none
 * @return none
 */
static void test_feet(void) {
  assert(feet(5.0f) == 2 && feet(0.0f) == 0);
  with.player.pos.x += 9.0f, pretend(EV_TELEPORT);
  assert(!fx.footstep && fx.walked == 0.0f);
  with.player.pos.x += 9.0f, with.player.vz = -1.0f, pretend(0);
  assert(!fx.footstep && fx.walked == 0.0f);
}

/**
 * @brief A quiet camera stays where it is, a shaking one stays close
 *
 * @param none
 * @return none
 */
static void test_camera(void) {
  Camera3D c = {.position = {3, 2, 1}, .target = {3, 2, 0}};
  begin(0);
  assert(Vector3Equals(polish_camera(&fx, c).position, c.position));
  for (fx.shake = 1.0f, fx.clock = 0; fx.clock < 600; ++fx.clock)
    assert(Vector3Distance(polish_camera(&fx, c).position, c.position) < 0.15f);
  assert(!Vector3Equals(polish_camera(&fx, c).position, c.position));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_same_game(), test_truth(), test_sparks(), test_pellets(), test_enemy();
  test_hurt(), test_pickup(), test_boom(), test_feet(), test_camera();
  puts("polish: every test passed");
  return 0;
}
