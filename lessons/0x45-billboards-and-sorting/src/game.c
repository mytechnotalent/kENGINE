/**
 * @file game.c
 * @brief Overlapping billboards, sorted or not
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
#include "sprites.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

// Number of billboards.
#define COUNT 20
// Sprite size in world units.
#define SIZE 1.0f
// Camera speed and turn speed.
#define SPEED 6.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Sprite colors.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// All sprites.
static sprites_t list;
// Sorted copy for drawing.
static sprites_t draw_list;
// The camera.
static cam_t cam;
// The billboard texture.
static Texture2D tex;
// Sorting on.
static bool sorted = true;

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
 * @param none
 * @return none
 */
static void update_camera(void) {
  float dt = GetFrameTime();
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Add one random billboard
 *
 * @param i index, used for the color
 * @return none
 */
static void add_sprite(int i) {
  Vector3 p = {(float)GetRandomValue(-5, 5), (float)GetRandomValue(0, 4),
               (float)GetRandomValue(-15, 2)};
  sprites_add(&list, (sprite_t){p, SIZE, COLORS[i % 4], 0.0f});
}

/**
 * @brief Refill the list with random billboards
 *
 * @param none
 * @return none
 */
static void reset(void) {
  sprites_init(&list);
  for (int i = 0; i < COUNT; ++i)
    add_sprite(i);
}

/**
 * @brief Create a soft round sprite texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_sprite(void) {
  Image img = GenImageColor(64, 64, BLANK);
  ImageDrawCircle(&img, 32, 32, 28, (Color){200, 60, 60, 180});
  ImageDrawCircle(&img, 32, 32, 14, (Color){255, 200, 120, 220});
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Draw the billboards in list order
 *
 * @param view camera
 * @return none
 */
static void draw_sprites(Camera3D view) {
  for (int i = 0; i < draw_list.count; ++i)
    DrawBillboard(view, tex, draw_list.items[i].pos, draw_list.items[i].size,
                  draw_list.items[i].color);
}

/**
 * @brief Draw the billboards without writing depth
 *
 * @param view camera
 * @return none
 */
static void draw_transparent(Camera3D view) {
  rlDrawRenderBatchActive();
  rlDisableDepthMask();
  draw_sprites(view);
  rlDrawRenderBatchActive();
  rlEnableDepthMask();
}

/**
 * @brief Draw the grid and the billboards
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = cam_view(&cam, FOVY);
  BeginMode3D(view);
  DrawGrid(20, 1.0f);
  draw_transparent(view);
  EndMode3D();
}

/**
 * @brief Draw the sorting state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("sorted %s   sprites %d", sorted ? "on" : "off",
                      draw_list.count),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  T: sorting  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Copy the billboards in front of the camera into the draw list
 *
 * @param none
 * @return none
 */
static void gather(void) {
  Vector3 fwd = cam_forward(&cam);
  sprites_init(&draw_list);
  for (int i = 0; i < list.count; ++i)
    if (sprites_in_front(&list.items[i], cam.pos, fwd))
      sprites_add(&draw_list, list.items[i]);
}

/**
 * @brief Update the camera, distances and draw order
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_camera();
  sprites_update_dist(&list, cam.pos);
  gather();
  if (sorted)
    sprites_sort(&draw_list);
  sorted ^= IsKeyPressed(KEY_T);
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
 * @brief Set up the camera, sprites and texture
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  cam = (cam_t){{0, 2, 10}, 0.0f, 0.0f};
  reset();
  tex = make_sprite();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x45: Billboards");
  game_init();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
