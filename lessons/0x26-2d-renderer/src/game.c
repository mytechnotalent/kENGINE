/**
 * @file game.c
 * @brief A sorted sprite list drawn through a 2D camera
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
#include "rlist.h"
#include "view2d.h"
#include "raylib.h"
#include <math.h>

// Number of world sprites.
#define SPRITES 60
// Sprite size in world units.
#define SPRITE_SIZE 40.0f
// Camera speed in world units per second.
#define CAM_SPEED 400.0f
// Zoom limits.
#define ZOOM_MIN 0.25f
#define ZOOM_MAX 4.0f

// Colors by layer, from background to foreground.
static const Color LAYER_COLORS[] = {LIGHTGRAY, GREEN, ORANGE, RED};
// Number of layers.
#define LAYERS (int)(sizeof(LAYER_COLORS) / sizeof(LAYER_COLORS[0]))

// Sprites collected this frame.
static rlist_t list;
// The camera.
static view2d_t view;

/**
 * @brief Add one random sprite
 *
 * @param i index, used for position and layer
 * @return none
 */
static void add_sprite(int i) {
  sprite_t s = {{(float)GetRandomValue(-500, 500),
                 (float)GetRandomValue(-400, 400), SPRITE_SIZE, SPRITE_SIZE},
                LAYER_COLORS[i % LAYERS],
                i % LAYERS};
  rlist_push(&list, s);
}

/**
 * @brief Fill the list with random sprites and sort it
 *
 * @param none
 * @return none
 */
static void fill_world(void) {
  rlist_init(&list);
  for (int i = 0; i < SPRITES; ++i)
    add_sprite(i);
  rlist_sort(&list);
}

/**
 * @brief Draw one sprite through the camera
 *
 * @param s sprite
 * @return none
 */
static void draw_one(const sprite_t *s) {
  Vector2 center = {(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  Vector2 p = view2d_to_screen(&view, (Vector2){s->rect.x, s->rect.y}, center);
  Rectangle r = {p.x, p.y, s->rect.width * view.zoom,
                 s->rect.height * view.zoom};
  DrawRectangleRec(r, s->color);
}

/**
 * @brief Draw every sprite in sorted order
 *
 * @param none
 * @return none
 */
static void draw_sprites(void) {
  for (int i = 0; i < rlist_count(&list); ++i)
    draw_one(rlist_at(&list, i));
}

/**
 * @brief Draw the fixed UI layer
 *
 * @param none
 * @return none
 */
static void draw_ui(void) {
  DrawRectangle(SCREEN_W - 110, 10, 100, 30, (Color){0, 0, 0, 40});
  DrawText("UI layer", SCREEN_W - 100, 18, 16, DARKGRAY);
}

/**
 * @brief Draw the statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("sprites %d  zoom %.2f  target %.0f,%.0f",
                      rlist_count(&list), view.zoom, view.target.x,
                      view.target.y),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move   wheel zoom   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Pan the camera with the keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_move(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  view.target.x += dx * CAM_SPEED * dt;
  view.target.y += dy * CAM_SPEED * dt;
}

/**
 * @brief Zoom with the wheel
 *
 * @param none
 * @return none
 */
static void update_zoom(void) {
  float wheel = GetMouseWheelMove();
  view.zoom =
      view2d_clamp_zoom(view.zoom * powf(1.1f, wheel), ZOOM_MIN, ZOOM_MAX);
}

/**
 * @brief Advance the camera
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_move(dt);
  update_zoom();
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
  draw_sprites();
  draw_ui();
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
 * @brief Open the window and fill the world
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x26: 2D Renderer");
  view = (view2d_t){{0, 0}, 1.0f};
  fill_world();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
