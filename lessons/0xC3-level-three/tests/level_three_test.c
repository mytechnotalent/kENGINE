/**
 * @file level_three_test.c
 * @brief Tests for weapons, rockets and the third level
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
#include "hud.h"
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
 * @param none
 * @return none
 */
static void begin(void) { assert(sim_load(&s, CAMPAIGN[2].file, 1)); }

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
 * @brief Give the player a weapon with some rounds
 *
 * @param w weapon
 * @param rounds ammunition
 * @return none
 */
static void arm(int w, int rounds) {
  s.player.owned[w] = true, s.player.weapon = w;
  s.player.ammo[WEAPONS[w].ammo] = rounds, s.player.cooldown = 0.0f;
}

/**
 * @brief A weapon the player does not own stays out of the hands
 *
 * @param none
 * @return none
 */
static void test_switch(void) {
  begin(), run((cmd_t){.weapon = 2}, 1);
  assert(s.player.weapon == WEAPON_PISTOL);
  s.player.owned[WEAPON_SHOTGUN] = true, run((cmd_t){.weapon = 2}, 1);
  assert(s.player.weapon == WEAPON_SHOTGUN);
  run((cmd_t){.weapon = 0}, 1);
  assert(s.player.weapon == WEAPON_SHOTGUN);
}

/**
 * @brief Rounds fired while the trigger is held for some seconds
 *
 * @param w weapon
 * @param seconds time
 * @return rounds
 */
static int fired(int w, int seconds) {
  begin(), arm(w, 100);
  run((cmd_t){.fire = true}, seconds * SECOND);
  return 100 - s.player.ammo[WEAPONS[w].ammo];
}

/**
 * @brief The cooldown sets the rate of fire
 *
 * @param none
 * @return none
 */
static void test_rate(void) {
  int pistol = fired(WEAPON_PISTOL, 7), gun = fired(WEAPON_CHAINGUN, 7);
  int shotgun = fired(WEAPON_SHOTGUN, 9);
  assert(pistol >= 19 && pistol <= 20 && gun >= 60 && gun <= 70);
  assert(shotgun >= 9 && shotgun <= 10);
  printf("7 s of fire: pistol %d, chaingun %d; 9 s: shotgun %d\n", pistol, gun,
         shotgun);
}

/**
 * @brief Without rounds the weapon clicks and hits nothing
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  begin(), arm(WEAPON_PISTOL, 0);
  const ent_t *e = lone(K_GRUNT, 17.5f, 22.5f);
  run((cmd_t){.fire = true}, 1);
  assert(s.events == EV_EMPTY && e->hp == 30.0f);
  assert(s.player.ammo[AMMO_BULLETS] == 0);
}

/**
 * @brief One pistol shot of 12 wakes a grunt of 30 and shows its pain
 *
 * @param none
 * @return none
 */
static void test_hit(void) {
  begin();
  const ent_t *e = lone(K_GRUNT, 17.5f, 22.5f);
  run((cmd_t){.fire = true}, 1);
  assert(e->hp == 18.0f && e->awake && e->hurt > 0.0f);
}

/**
 * @brief Three shots lay the grunt down
 *
 * @param none
 * @return none
 */
static void test_kill(void) {
  begin();
  const ent_t *e = lone(K_GRUNT, 17.5f, 22.5f);
  run((cmd_t){.fire = true}, SECOND);
  assert(e->dead && s.tally.kills == 1 && s.tally.score == 100);
  assert(s.player.ammo[AMMO_BULLETS] == 47);
}

/**
 * @brief All seven pellets hit at close range: 63 damage
 *
 * @param none
 * @return none
 */
static void test_shotgun(void) {
  begin(), arm(WEAPON_SHOTGUN, 1);
  const ent_t *e = lone(K_GUNNER, 17.5f, 24.0f);
  run((cmd_t){.fire = true}, 1);
  assert(fabsf(e->hp - 7.0f) < 0.01f);
}

/**
 * @brief From far away some pellets pass the target
 *
 * @param none
 * @return none
 */
static void test_spread(void) {
  begin(), arm(WEAPON_SHOTGUN, 1);
  s.player.pos = (Vector2){11.5f, 9.5f}, s.player.yaw = PI / 2.0f;
  const ent_t *e = lone(K_BRUTE, 23.5f, 9.5f);
  run((cmd_t){.fire = true}, 1);
  assert(e->hp > 160.0f - 63.0f);
}

/**
 * @brief Fire once at a grunt in the way north
 *
 * @param y place of the grunt
 * @param tilt view up in radians
 * @return true when the shot hit
 */
static bool hits(float y, float tilt) {
  begin();
  const ent_t *e = lone(K_GRUNT, 17.5f, y);
  run((cmd_t){.fire = true, .tilt = tilt}, 1);
  return e->hp < 30.0f;
}

/**
 * @brief A closed door stops a shot, and so does aiming over the head
 *
 * @param none
 * @return none
 */
static void test_miss(void) {
  assert(hits(22.5f, 0.0f));
  assert(!hits(19.5f, 0.0f));
  assert(!hits(22.5f, 0.4f));
}

/**
 * @brief A bullet stops in the first enemy
 *
 * @param none
 * @return none
 */
static void test_first_only(void) {
  begin(), lone(K_GRUNT, 17.5f, 22.5f);
  s.ents[1] = s.ents[0], s.ents[1].pos.y = 23.5f;
  run((cmd_t){.fire = true}, 1);
  assert(s.ents[0].hp == 30.0f && s.ents[1].hp == 18.0f);
}

/**
 * @brief Let a rocket of 90 explode in the first of three brutes
 *
 * @param none
 * @return none
 */
static void explode(void) {
  static const Vector3 AT = {17.5f, 1.0f, 22.5f};
  begin(), lone(K_BRUTE, 17.5f, 22.5f);
  s.ents[1] = s.ents[2] = s.ents[0];
  s.ents[1].pos.x = 18.75f, s.ents[2].pos.x = 20.4f;
  shot_launch(&s, K_ROCKET, AT, (Vector3){0, 0, -14}, 90.0f);
  run((cmd_t){0}, 1);
}

/**
 * @brief An explosion halves with half the radius and ends at 2.5 units
 *
 * @param none
 * @return none
 */
static void test_blast(void) {
  explode();
  assert(s.events & EV_BOOM && s.ents[0].hp < 80.0f);
  assert(fabsf(s.ents[1].hp - 115.0f) < 5.0f && s.ents[2].hp == 160.0f);
}

/**
 * @brief Steps until something explodes
 *
 * @param none
 * @return steps
 */
static int steps_to_boom(void) {
  int steps = 0;
  for (; !(s.events & EV_BOOM); ++steps)
    run((cmd_t){0}, 1);
  return steps;
}

/**
 * @brief A rocket flies 14 units per second and never hurts its owner
 *
 * @param none
 * @return none
 */
static void test_rocket(void) {
  begin(), arm(WEAPON_LAUNCHER, 1), lone(K_NONE, 1.5f, 1.5f);
  run((cmd_t){.fire = true}, 1);
  int steps = steps_to_boom();
  assert(steps >= 13 && steps <= 16 && s.player.health.hp == HEALTH_MAX);
}

/**
 * @brief A dead enemy takes no more shots and counts once
 *
 * @param none
 * @return none
 */
static void test_dead(void) {
  begin(), lone(K_GRUNT, 17.5f, 22.5f);
  shot_hurt(&s, 0, 50.0f), shot_hurt(&s, 0, 50.0f);
  assert(s.ents[0].dead && s.tally.kills == 1);
  run((cmd_t){0}, SECOND);
  assert(s.ents[0].hurt == 0.0f);
}

/**
 * @brief Without a free slot a projectile is dropped, not written elsewhere
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  begin();
  for (int i = 0; i < ENT_MAX; ++i)
    s.ents[i].kind = K_MEDKIT;
  shot_launch(&s, K_ROCKET, (Vector3){0}, (Vector3){0}, 1.0f);
  for (int i = 0; i < ENT_MAX; ++i)
    assert(s.ents[i].kind == K_MEDKIT);
}

/**
 * @brief Weapon picture some seconds before the pistol is ready again
 *
 * @param left cooldown that is left
 * @return picture 0 to 3
 */
static int kick(float left) {
  player_t p = {.weapon = WEAPON_PISTOL, .cooldown = left};
  return hud_frame(&p);
}

/**
 * @brief The kick runs through three pictures and returns to rest
 *
 * @param none
 * @return none
 */
static void test_hud_frame(void) {
  assert(kick(0.35f) == 1 && kick(0.25f) == 2 && kick(0.18f) == 3);
  assert(kick(0.05f) == 0 && kick(0.0f) == 0);
}

/**
 * @brief The map holds 955 health and enough rounds against it
 *
 * @param none
 * @return none
 */
static void test_ammo_budget(void) {
  float hp = 0.0f, damage = 50.0f * WEAPONS[WEAPON_PISTOL].damage;
  begin();
  for (const ent_t *e = s.ents; e < s.ents + ENT_MAX; ++e)
    hp += e->hp, damage += e->kind == K_SHELLS ? 8.0f * 63.0f : 0.0f;
  assert(hp == 955.0f && damage > 2.0f * hp);
}

// Every test, in the order they run.
static void (*const TESTS[])(void) = {
    test_switch,  test_rate,   test_empty, test_hit,        test_kill,
    test_shotgun, test_spread, test_miss,  test_first_only, test_blast,
    test_rocket,  test_dead,   test_full,  test_hud_frame,  test_ammo_budget};

/**
 * @brief Run every test
 *
 * @param none
 * @return 0 when all pass
 */
int main(void) {
  for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); ++i)
    TESTS[i]();
  puts("level three: all tests passed");
  return 0;
}
