/**
 * @file game.c
 * @brief A sun, a planet and moons driven by the hierarchy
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
#include "scene.h"
#include "raylib.h"

// Rotation speeds in radians per second per node.
static const float SPEEDS[] = {0.3f, 1.2f, 2.0f, 2.6f};
// Colors by node.
static const Color COLORS[] = {GOLD, BLUE, LIGHTGRAY, MAROON};

// The hierarchy.
static scene_t scene;
// Animation paused.
static bool paused;

/**
 * @brief Scale the sun and the planet
 *
 * @param planet planet node
 * @return none
 */
static void scale_nodes(int planet) {
  scene.nodes[planet].scale = 0.7f;
  scene.nodes[0].scale = 1.4f;
}

/**
 * @brief Build the sun, planet and two moons
 *
 * @param none
 * @return none
 */
static void build(void) {
  scene_init(&scene);
  int sun = scene_add(&scene, -1, (Vector2){400, 225});
  int planet = scene_add(&scene, sun, (Vector2){120, 0});
  scene_add(&scene, planet, (Vector2){50, 0});
  scene_add(&scene, planet, (Vector2){0, 50});
  scale_nodes(planet);
}

/**
 * @brief World position of a node
 *
 * @param i node
 * @return position in screen pixels
 */
static Vector2 world_pos(int i) {
  return mat3_apply(scene_world(&scene, i), (Vector2){0, 0});
}

/**
 * @brief Draw one node and the link to its parent
 *
 * @param i node
 * @return none
 */
static void draw_node(int i) {
  Vector2 p = world_pos(i);
  DrawCircleV(p, scene.nodes[i].scale * 10.0f, COLORS[i % 4]);
  if (scene.nodes[i].parent >= 0)
    DrawLineV(world_pos(scene.nodes[i].parent), p, LIGHTGRAY);
}

/**
 * @brief Draw every live node
 *
 * @param none
 * @return none
 */
static void draw_nodes(void) {
  for (int i = 0; i < scene.count; ++i)
    if (scene.nodes[i].alive)
      draw_node(i);
}

/**
 * @brief Spin the nodes and read the pause key
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (!paused)
    for (int i = 0; i < 4; ++i)
      scene.nodes[i].rot += SPEEDS[i] * dt;
  if (IsKeyPressed(KEY_SPACE))
    paused = !paused;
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
  draw_nodes();
  DrawText("Space: pause   Esc: quit", 10, 10, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x32: Scene Graph");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
