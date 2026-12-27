/**
 * @file game.c
 * @brief The survival game as systems on the engine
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "engine.h"
#include "eventq.h"
#include "fsm.h"
#include "particles.h"
#include "raylib.h"
#include "rules.h"
#include "world.h"
#include <math.h>
#include <stddef.h>

// Particles in one burst.
#define BURST 24

/**
 * @brief Modes of the game
 */
typedef enum {
  MODE_PLAY, // A run is going on.
  MODE_OVER, // The player was hit.
} game_mode_t;

/**
 * @brief Events that change the mode
 */
typedef enum {
  GO_HIT,     // An enemy touched the player.
  GO_RESTART, // The player pressed R.
} mode_event_t;

// The engine that owns the window and the loop.
static engine_t engine;
// The current run.
static world_t world;
// Play or game over.
static fsm_t mode;
// Particles for coins and hits.
static pool_t sparks;

/**
 * @brief Restart on R, and freeze the world while the game is over
 *
 * @param dt unused
 * @return none
 */
static void control_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_R) && fsm_fire(&mode, GO_RESTART))
    world_reset(&world);
  systems_set_active(&engine.systems, "world", fsm_state(&mode) == MODE_PLAY);
}

/**
 * @brief Feed the direction keys to the world
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void world_update(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  world_step(&world, (Vector2){dx, dy}, dt);
}

/**
 * @brief Throw a ring of particles from the place of an event
 *
 * @param e event with a position
 * @param color particle color
 * @return none
 */
static void burst(const event_t *e, Color color) {
  for (int i = 0; i < BURST; ++i) {
    float a = 2.0f * PI * (float)i / BURST;
    Vector2 vel = {cosf(a) * 160.0f, sinf(a) * 160.0f};
    pool_spawn(&sparks,
               (particle_t){{e->x, e->y}, vel, 0.5f, 0.5f, 4.0f, color, true});
  }
}

/**
 * @brief A coin was collected
 *
 * @param e event
 * @return none
 */
static void on_coin(const event_t *e) { burst(e, GOLD); }

/**
 * @brief The player was hit: the game is over
 *
 * @param e event
 * @return none
 */
static void on_hit(const event_t *e) {
  burst(e, MAROON);
  fsm_fire(&mode, GO_HIT);
}

/**
 * @brief React to what happened, then move the particles
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void effects_update(float dt) {
  static const event_handler_t HANDLERS[EV_TYPES] = {[EV_COIN] = on_coin,
                                                     [EV_HIT] = on_hit};
  eventq_dispatch(&world.events, HANDLERS);
  pool_update(&sparks, dt, (Vector2){0, 200}, 1.0f);
}

/**
 * @brief Draw the particles
 *
 * @param none
 * @return none
 */
static void effects_draw(void) { pool_draw(&sparks); }

/**
 * @brief Draw the coins, the enemies and the player
 *
 * @param none
 * @return none
 */
static void scene_draw(void) {
  for (int i = 0; i < COINS; ++i)
    DrawCircleV(world.coins[i], COIN_R, GOLD);
  for (int i = 0; i < world.enemy_count; ++i)
    DrawCircleV(world.enemies[i], ENEMY_R, RED);
  DrawRectangleRec(world_player_box(&world), MAROON);
}

/**
 * @brief Draw the score line
 *
 * @param none
 * @return none
 */
static void draw_score(void) {
  int score = rules_score(world.coin_count, world.elapsed);
  DrawText(TextFormat("score %d   coins %d   time %.1f   enemies %d", score,
                      world.coin_count, world.elapsed, world.enemy_count),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the score, the hints and the game over message
 *
 * @param none
 * @return none
 */
static void hud_draw(void) {
  draw_score();
  DrawText("WASD move   R restart when over   Esc quit", 10, 30, 16, GRAY);
  if (fsm_state(&mode) == MODE_OVER)
    DrawText("GAME OVER - press R", SCREEN_W / 2 - 130, SCREEN_H / 2 - 60, 24,
             RED);
}

/**
 * @brief Build the mode table, the pool and the first run
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fsm_init(&mode, MODE_PLAY, NULL);
  fsm_add(&mode, MODE_PLAY, GO_HIT, MODE_OVER, NULL);
  fsm_add(&mode, MODE_OVER, GO_RESTART, MODE_PLAY, NULL);
  pool_init(&sparks);
  world_reset(&world);
}

/**
 * @brief Register the systems in the order they run
 *
 * @param s systems of the engine
 * @return none
 */
static void game_register(systems_t *s) {
  systems_add(s, &(system_t){"control", control_update, NULL, true});
  systems_add(s, &(system_t){"world", world_update, NULL, true});
  systems_add(s, &(system_t){"scene", NULL, scene_draw, true});
  systems_add(s, &(system_t){"effects", effects_update, effects_draw, true});
  systems_add(s, &(system_t){"hud", NULL, hud_draw, true});
}

int game_run(void) {
  engine_init(&engine, "kENGINE - Lesson 0x3B: Small Game", SCREEN_W, SCREEN_H);
  game_init();
  game_register(&engine.systems);
  engine_run(&engine);
  return 0;
}
