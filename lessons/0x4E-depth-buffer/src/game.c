/**
 * @file game.c
 * @brief Drawing boxes in a deliberately bad order, with depth toggled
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

#include "game.h"
#include "camera3d.h"
#include "depth.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

// Boxes drawn.
#define COUNT 8
// Box size in world units.
#define SIZE 3.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f
// Near and far used for the precision display.
#define NEAR_Z 0.1f
#define FAR_Z 1000.0f

// Box centers, near to far.
static Vector3 boxes[COUNT];
// Colors by box.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};
// The camera.
static cam_t cam;
// Depth test on.
static bool depth_on = true;

/**
 * @brief Place the boxes from the camera outward
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < COUNT; ++i)
    boxes[i] = (Vector3){(float)(i % 2 ? 2 : -2), 1.0f, -(float)i * 3.0f};
}

/**
 * @brief Draw the boxes nearest first, the wrong order without depth
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < COUNT; ++i) {
    DrawCube(boxes[i], SIZE, SIZE, SIZE, COLORS[i % 4]);
    DrawCubeWires(boxes[i], SIZE, SIZE, SIZE, DARKGRAY);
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
 * @brief Read the depth key
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_T))
    depth_on = !depth_on;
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
 * @brief Draw the boxes, bypassing the depth test when off
 *
 * @param none
 * @return none
 */
static void draw_boxes_maybe(void) {
  rlDrawRenderBatchActive();
  if (!depth_on)
    rlDisableDepthTest();
  draw_boxes();
  rlDrawRenderBatchActive();
  rlEnableDepthTest();
}

/**
 * @brief Draw the scene with or without the depth test
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(30, 1.0f);
  draw_boxes_maybe();
  EndMode3D();
}

/**
 * @brief Draw the precision table line
 *
 * @param none
 * @return none
 */
static void draw_table(void) {
  DrawText(TextFormat("window depth 0.5/0.9/0.99 -> %.1f/%.1f/%.1f units",
                      depth_linearize(0.5f, NEAR_Z, FAR_Z),
                      depth_linearize(0.9f, NEAR_Z, FAR_Z),
                      depth_linearize(0.99f, NEAR_Z, FAR_Z)),
           10, 30, 16, GRAY);
}

/**
 * @brief Draw the depth state and the precision table
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("depth test %s", depth_on ? "on" : "off"), 10, 10, 16,
           DARKGRAY);
  draw_table();
  DrawText("T: depth test   WASD move   arrows look   Esc quit", 10, 50, 16,
           GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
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

/**
 * @brief Open the window and spawn the boxes
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4E: Depth Buffer");
  cam = (cam_t){{0, 4, 12}, 0.0f, -0.2f};
  spawn();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
