/**
 * @file game.c
 * @brief A game registered into the engine as systems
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
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 260.0f

// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Move the player from the keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void input_update(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  player.x = Clamp(player.x + dx * SPEED * dt, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y + dy * SPEED * dt, HALF, SCREEN_H - HALF);
}

/**
 * @brief Draw the player and the hint
 *
 * @param none
 * @return none
 */
static void render_draw(void) {
  DrawRectangle((int)(player.x - HALF), (int)(player.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
  DrawText("WASD move   Esc quit", 10, 10, 16, GRAY);
}

/**
 * @brief Register the game's systems
 *
 * @param e engine
 * @return none
 */
static void game_register(engine_t *e) {
  systems_add(&e->systems, &(system_t){"input", input_update, NULL, true});
  systems_add(&e->systems, &(system_t){"render", NULL, render_draw, true});
}

int game_run(void) {
  engine_t engine;
  player = (Vector2){SCREEN_W / 2.0f, SCREEN_H / 2.0f};
  engine_init(&engine, "kENGINE - Lesson 0x20: Engine", SCREEN_W, SCREEN_H);
  game_register(&engine);
  engine_run(&engine);
  return 0;
}
