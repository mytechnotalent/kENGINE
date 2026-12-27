/**
 * @file game.c
 * @brief Projected labels and x-ray wireframes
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
#include "project.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

// Field of view in degrees.
#define FOVY 60.0f
// Camera speeds.
#define SPEED 8.0f
#define TURN 1.8f

/**
 * @brief One labeled cube
 */
typedef struct {
  Vector3 pos;      // Center.
  const char *name; // Label.
  Color color;      // Fill.
} object_t;

// Objects in the scene.
static object_t objs[] = {
    {{-4, 1, -6}, "left", MAROON},
    {{0, 1, -8}, "center", ORANGE},
    {{5, 1, -10}, "right", DARKGREEN},
    {{2, 3, -14}, "high", DARKBLUE},
};
// Number of objects.
#define COUNT (int)(sizeof(objs) / sizeof(objs[0]))

// The camera.
static cam_t cam;
// Draw wireframes through walls.
static bool xray;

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
 * @brief Read the x-ray key
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_X))
    xray = !xray;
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
 * @brief Draw the world axes
 *
 * @param none
 * @return none
 */
static void draw_axes(void) {
  DrawLine3D((Vector3){0}, (Vector3){5, 0, 0}, RED);
  DrawLine3D((Vector3){0}, (Vector3){0, 5, 0}, GREEN);
  DrawLine3D((Vector3){0}, (Vector3){0, 0, 5}, BLUE);
}

/**
 * @brief Draw the cubes
 *
 * @param none
 * @return none
 */
static void draw_objects(void) {
  for (int i = 0; i < COUNT; ++i) {
    DrawCubeV(objs[i].pos, (Vector3){1, 1, 1}, objs[i].color);
    DrawCubeWiresV(objs[i].pos, (Vector3){1, 1, 1}, DARKGRAY);
  }
}

/**
 * @brief Draw every bounding box as red lines
 *
 * @param none
 * @return none
 */
static void draw_wires(void) {
  for (int i = 0; i < COUNT; ++i)
    DrawCubeWiresV(objs[i].pos, (Vector3){1, 1, 1}, RED);
}

/**
 * @brief Draw wireframes with depth disabled
 *
 * @param none
 * @return none
 */
static void draw_xray(void) {
  if (!xray)
    return;
  rlDrawRenderBatchActive(), rlDisableDepthTest();
  draw_wires();
  rlDrawRenderBatchActive();
  rlEnableDepthTest();
}

/**
 * @brief Draw the grid, axes and objects
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(30, 1.0f);
  draw_axes();
  draw_objects();
  draw_xray();
  EndMode3D();
}

/**
 * @brief Project one object and report its screen point
 *
 * @param i object index
 * @param out receives the pixel position
 * @return true when the object is in front
 */
static bool screen_of(int i, Vector2 *out) {
  projected_t p = project_point(objs[i].pos, cam.pos, cam_forward(&cam), FOVY,
                                (Vector2){SCREEN_W, SCREEN_H});
  *out = p.screen;
  return p.front;
}

/**
 * @brief Draw one object's label
 *
 * @param i object index
 * @return none
 */
static void draw_label(int i) {
  Vector2 p;
  if (!screen_of(i, &p))
    return;
  float d = Vector3Distance(objs[i].pos, cam.pos);
  const char *t = TextFormat("%s %.1f", objs[i].name, d);
  DrawText(t, (int)p.x, (int)p.y, 16, DARKGRAY);
}

/**
 * @brief Draw every label
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_label(i);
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
  draw_labels();
  DrawText("X: x-ray wires  Esc quit", 10, 10, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x55: Debug 3D");
  cam = (cam_t){{0, 3, 8}, 0.0f, -0.15f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
