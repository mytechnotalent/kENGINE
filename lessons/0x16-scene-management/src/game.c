/**
 * @file game.c
 * @brief Scenes that own their entities, switched at a safe point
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
#include "darray.h"
#include "raylib.h"
#include "raymath.h"

// Body radius in pixels.
#define RADIUS 6.0f
// Speed range in pixels per second.
#define SPEED 140

/**
 * @brief One bouncing body
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  Color color; // Fill color.
} body_t;

/**
 * @brief Static description of a scene
 */
typedef struct {
  const char *name; // Display name.
  Color bg;         // Background color.
  int bodies;       // Bodies to spawn on enter.
  Color body_color; // Body color.
} level_def_t;

// Scene descriptions indexed by scene id.
static const level_def_t LEVELS[SCENE_COUNT] = {
    [SCENE_MENU] = {"menu", RAYWHITE, 0, GRAY},
    [SCENE_LEVEL1] = {"level 1", (Color){30, 30, 40, 255}, 40, GREEN},
    [SCENE_LEVEL2] = {"level 2", (Color){40, 20, 30, 255}, 80, ORANGE},
};

// Scene switcher.
static scene_state_t state;
// Bodies owned by the current scene.
static darray_t bodies;
// Whether bodies holds a loaded scene.
static bool loaded;

/**
 * @brief Add one body with a random position and velocity
 *
 * @param color fill color
 * @return none
 */
static void spawn(Color color) {
  Vector2 pos = {(float)GetRandomValue(0, SCREEN_W),
                 (float)GetRandomValue(0, SCREEN_H)};
  Vector2 vel = {(float)GetRandomValue(-SPEED, SPEED),
                 (float)GetRandomValue(-SPEED, SPEED)};
  body_t b = {pos, vel, color};
  darray_push(&bodies, &b);
}

/**
 * @brief Load the bodies of one scene
 *
 * @param id scene
 * @return none
 */
static void level_load(scene_id_t id) {
  const level_def_t *l = &LEVELS[id];
  darray_init(&bodies, sizeof(body_t));
  for (int i = 0; i < l->bodies; ++i)
    spawn(l->body_color);
}

/**
 * @brief Reverse a velocity and pull a coordinate back inside
 *
 * @param pos coordinate
 * @param vel velocity on that axis
 * @param min smallest allowed value
 * @param max largest allowed value
 * @return none
 */
static void bounce(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max)
    *vel = -*vel, *pos = Clamp(*pos, min, max);
}

/**
 * @brief Move one body and keep it inside the window
 *
 * @param b body
 * @param dt seconds since the last frame
 * @return none
 */
static void update_body(body_t *b, float dt) {
  b->pos.x += b->vel.x * dt;
  b->pos.y += b->vel.y * dt;
  bounce(&b->pos.x, &b->vel.x, 0.0f, (float)SCREEN_W);
  bounce(&b->pos.y, &b->vel.y, 0.0f, (float)SCREEN_H);
}

/**
 * @brief Move every body
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_bodies(float dt) {
  for (int i = 0; i < bodies.count; ++i)
    update_body(darray_at(&bodies, i), dt);
}

/**
 * @brief Draw every body
 *
 * @param none
 * @return none
 */
static void draw_bodies(void) {
  for (int i = 0; i < bodies.count; ++i) {
    body_t *b = darray_at(&bodies, i);
    DrawCircleV(b->pos, RADIUS, b->color);
  }
}

/**
 * @brief Read the scene keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_ONE))
    scene_request(&state, SCENE_LEVEL1);
  if (IsKeyPressed(KEY_TWO))
    scene_request(&state, SCENE_LEVEL2);
  if (IsKeyPressed(KEY_M))
    scene_request(&state, SCENE_MENU);
}

/**
 * @brief Apply a pending scene change, unloading the old scene
 *
 * @param none
 * @return none
 */
static void update_scene(void) {
  if (!scene_apply(&state))
    return;
  if (loaded)
    darray_free(&bodies);
  level_load(scene_current(&state));
  loaded = true;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_keys();
  update_scene();
  update_bodies(dt);
}

/**
 * @brief Draw the scene statistics and the key hints
 *
 * @param l current level description
 * @return none
 */
static void draw_hud(const level_def_t *l) {
  DrawRectangle(0, 0, SCREEN_W, 50, (Color){0, 0, 0, 120});
  DrawText(TextFormat("scene: %s   bodies: %d", l->name, bodies.count), 10, 10,
           16, WHITE);
  DrawText("1/2: levels   M: menu   Esc: quit", 10, 30, 16, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  const level_def_t *l = &LEVELS[scene_current(&state)];
  BeginDrawing();
  ClearBackground(l->bg);
  draw_bodies();
  draw_hud(l);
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
 * @brief Start the menu scene
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  scene_init(&state);
  level_load(SCENE_MENU);
  loaded = true;
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x16: Scenes");
  game_init();
  loop();
  darray_free(&bodies);
  CloseWindow();
  return 0;
}
