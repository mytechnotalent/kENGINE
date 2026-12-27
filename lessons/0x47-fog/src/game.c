/**
 * @file game.c
 * @brief A corridor fading into fog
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
#include "camera3d.h"
#include "fog.h"
#include "raylib.h"
#include "raymath.h"

// Number of pillars, two per row.
#define COUNT 48
// Distance of each pillar row from the middle of the corridor.
#define HALF_W 3.0f
// Spacing along -z.
#define SPACING 4.0f
// Pillar size.
#define PILLAR 2.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Background and fog color.
static const Color SKY = {36, 40, 54, 255};
// Pillar base colors.
static const Color BASES[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// Fog settings.
static fog_t fog = {SKY, 8.0f, 90.0f, 0.02f};
// The camera.
static cam_t cam;
// Exponential mode.
static bool exponential;

/**
 * @brief Fog factor under the current mode
 *
 * @param dist distance from the eye
 * @return 0..1
 */
static float factor(float dist) {
  return exponential ? fog_exp(&fog, dist) : fog_linear(&fog, dist);
}

/**
 * @brief Center of one pillar; even on the left, odd on the right
 *
 * @param i pillar index
 * @return world position
 */
static Vector3 pillar_pos(int i) {
  float x = i % 2 ? HALF_W : -HALF_W;
  return (Vector3){x, 1.0f, -(float)(i / 2 + 1) * SPACING};
}

/**
 * @brief Draw the pillars, each fogged by its distance
 *
 * @param none
 * @return none
 */
static void draw_pillars(void) {
  for (int i = 0; i < COUNT; ++i) {
    Vector3 p = pillar_pos(i);
    float d = Vector3Distance(p, cam.pos);
    DrawCube(p, PILLAR, PILLAR, PILLAR,
             fog_apply(&fog, BASES[i % 4], factor(d)));
  }
}

/**
 * @brief One key pair as -1, 0 or 1
 *
 * @param pos key for the positive direction
 * @param neg key for the negative direction
 * @return axis value
 */
static float axis(int pos, int neg) {
  return (float)IsKeyDown(pos) - (float)IsKeyDown(neg);
}

/**
 * @brief Turn and move the camera
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Move the fog range or density
 *
 * @param dfar change in far distance
 * @param dden change in density
 * @return none
 */
static void adjust(float dfar, float dden) {
  fog.far = Clamp(fog.far + dfar, 10.0f, 200.0f);
  fog.density = Clamp(fog.density + dden, 0.0f, 0.2f);
}

/**
 * @brief Read the mode and adjustment keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_F))
    exponential = !exponential;
  if (IsKeyPressed(KEY_X))
    adjust(10.0f, 0.005f);
  if (IsKeyPressed(KEY_Z))
    adjust(-10.0f, -0.005f);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  update_keys();
}

/**
 * @brief Draw the mode and the fog values
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s  far %.0f  density %.3f",
                      exponential ? "exp" : "linear", fog.far, fog.density),
           10, 10, 16, RAYWHITE);
  DrawText("WASD move  arrows look  F: mode  Z/X: adjust  Esc quit", 10, 30, 16,
           LIGHTGRAY);
}

/**
 * @brief Draw the 3D corridor
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(40, 1.0f);
  draw_pillars();
  EndMode3D();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(SKY);
  draw_world();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x47: Fog");
  cam = (cam_t){{0, 2, 8}, 0.0f, -0.1f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
