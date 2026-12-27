/**
 * @file game.c
 * @brief Pong as systems on the engine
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
#include "match.h"
#include "particles.h"
#include "raylib.h"
#include "rules.h"
#include <math.h>
#include <stddef.h>

// Particles in one burst.
#define BURST 16

/**
 * @brief Modes of the game
 */
typedef enum {
  MODE_PLAY, // A match is going on.
  MODE_WON,  // Somebody reached the winning score.
} game_mode_t;

/**
 * @brief Events that change the mode
 */
typedef enum {
  GO_POINT,   // Somebody scored.
  GO_RESTART, // The player pressed R.
} mode_event_t;

// The engine that owns the window and the loop.
static engine_t engine;
// The current match.
static match_t match;
// Playing or won.
static fsm_t mode;
// Particles for bounces and points.
static pool_t sparks;

/**
 * @brief Restart on R, only when the match is won
 *
 * @param dt unused
 * @return none
 */
static void control_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_R) && fsm_fire(&mode, GO_RESTART))
    match_reset(&match);
}

/**
 * @brief Feed the paddle keys to the match
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void match_update(float dt) {
  match_step(&match, (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)), dt);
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
    Vector2 vel = {cosf(a) * 120.0f, sinf(a) * 120.0f};
    pool_spawn(&sparks,
               (particle_t){{e->x, e->y}, vel, 0.4f, 0.4f, 3.0f, color, true});
  }
}

/**
 * @brief The ball left a paddle
 *
 * @param e event
 * @return none
 */
static void on_bounce(const event_t *e) { burst(e, DARKGRAY); }

/**
 * @brief Somebody scored; the guard decides whether the match is won
 *
 * @param e event, a is the scorer
 * @return none
 */
static void on_point(const event_t *e) {
  burst(e, e->a == 1 ? MAROON : BLUE);
  fsm_fire(&mode, GO_POINT);
}

/**
 * @brief React to what happened, then move the particles
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void effects_update(float dt) {
  static const event_handler_t HANDLERS[EV_TYPES] = {[EV_BOUNCE] = on_bounce,
                                                     [EV_POINT] = on_point};
  eventq_dispatch(&match.events, HANDLERS);
  pool_update(&sparks, dt, (Vector2){0, 0}, 1.0f);
}

/**
 * @brief Draw the particles
 *
 * @param none
 * @return none
 */
static void effects_draw(void) { pool_draw(&sparks); }

/**
 * @brief Draw the field border and the center line
 *
 * @param none
 * @return none
 */
static void draw_field(void) {
  DrawRectangleLines(0, 0, SCREEN_W, SCREEN_H, LIGHTGRAY);
  for (int y = 0; y < SCREEN_H; y += 24)
    DrawRectangle(SCREEN_W / 2 - 1, y, 2, 12, LIGHTGRAY);
}

/**
 * @brief Draw the field, the paddles and the ball
 *
 * @param none
 * @return none
 */
static void scene_draw(void) {
  draw_field();
  DrawRectangleRec(match.left, MAROON);
  DrawRectangleRec(match.right, BLUE);
  DrawCircleV(match.ball, BALL_R, DARKGRAY);
}

/**
 * @brief Draw the two scores and the winner
 *
 * @param none
 * @return none
 */
static void hud_draw(void) {
  static const char *WINNER[] = {"", "YOU WIN - press R", "AI WINS - press R"};
  DrawText(TextFormat("%d", match.score_left), 320, 20, 48, DARKGRAY);
  DrawText(TextFormat("%d", match.score_right), 448, 20, 48, DARKGRAY);
  if (fsm_state(&mode) == MODE_WON)
    DrawText(WINNER[match_winner(&match)], 290, 160, 24, MAROON);
}

/**
 * @brief Guard: whether somebody has enough points
 *
 * @param user match
 * @return true when the match is over
 */
static bool is_won(void *user) { return match_winner(user) != 0; }

/**
 * @brief Build the mode table, the pool and the first match
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fsm_init(&mode, MODE_PLAY, &match);
  fsm_add(&mode, MODE_PLAY, GO_POINT, MODE_WON, is_won);
  fsm_add(&mode, MODE_WON, GO_RESTART, MODE_PLAY, NULL);
  pool_init(&sparks);
  match_reset(&match);
}

/**
 * @brief Register the systems in the order they run
 *
 * @param s systems of the engine
 * @return none
 */
static void game_register(systems_t *s) {
  systems_add(s, &(system_t){"control", control_update, NULL, true});
  systems_add(s, &(system_t){"match", match_update, NULL, true});
  systems_add(s, &(system_t){"scene", NULL, scene_draw, true});
  systems_add(s, &(system_t){"effects", effects_update, effects_draw, true});
  systems_add(s, &(system_t){"hud", NULL, hud_draw, true});
}

int game_run(void) {
  engine_init(&engine, "kENGINE - Lesson 0x3C: Pong", SCREEN_W, SCREEN_H);
  game_init();
  game_register(&engine.systems);
  engine_run(&engine);
  return 0;
}
