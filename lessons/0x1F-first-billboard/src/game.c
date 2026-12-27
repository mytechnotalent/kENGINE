/**
 * @file game.c
 * @brief Billboards that always face the camera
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
#include "art.h"
#include "billboard.h"
#include "camera3d.h"
#include "grid.h"
#include "walk.h"
#include "raylib.h"
#include "raymath.h"

// Sprite side in world units.
#define SPRITE_SIZE 1.5f
// Movement speed in units per second.
#define SPEED 4.0f
// Turn speed in radians per second.
#define TURN_SPEED 1.8f
// Field of view in degrees.
#define FOVY 60.0f
// Collision radius in map units.
#define RADIUS 0.3f
// Wall height and eye height in units.
#define WALL_H 2.0f
#define EYE 1.6f

// The level from 0x1E: '#' is solid, '.' is floor.
static const char *const LEVEL[] = {
    "############", "#..........#", "#..##......#",
    "#..##..###.#", "#......#...#", "#..#...#...#",
    "#..#.......#", "#..........#", "############",
};
// Grid over the level.
static const grid_t grid = {12, 9, LEVEL};
// Where each actor's feet are.
static const Vector3 ACTORS[] = {
    {8.5f, 0, 1.5f}, {5.5f, 0, 4.5f}, {9.5f, 0, 5.5f}, {1.5f, 0, 6.5f}};
// Number of actors.
#define ACTOR_COUNT (int)(sizeof(ACTORS) / sizeof(ACTORS[0]))

// Sprite sheet.
static Texture2D sheet;
// Brick texture.
static Texture2D bricks;
// One textured wall cube, drawn once per solid cell.
static Model wall;
// The camera.
static cam_t cam;

/**
 * @brief Upload an image and release the CPU copy
 *
 * @param img image, freed here
 * @return texture
 */
static Texture2D upload(Image img) {
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Build the textures and the wall cube
 *
 * @param none
 * @return none
 */
static void load_art(void) {
  sheet = upload(art_sheet());
  bricks = upload(art_bricks());
  wall = LoadModelFromMesh(GenMeshCube(1.0f, WALL_H, 1.0f));
  wall.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = bricks;
}

/**
 * @brief Release the textures and the wall cube
 *
 * @param none
 * @return none
 */
static void unload_art(void) {
  UnloadModel(wall);
  UnloadTexture(bricks), UnloadTexture(sheet);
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
 * @brief Turn and tilt with the arrow keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_look(float dt) {
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
}

/**
 * @brief Walk with collision
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_move(float dt) {
  Vector2 p = {cam.pos.x, cam.pos.z};
  Vector2 step =
      walk_delta(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), SPEED * dt);
  p = grid_move(&grid, p, step, RADIUS);
  cam.pos.x = p.x, cam.pos.z = p.y;
}

/**
 * @brief Draw one textured cube per solid cell
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid_solid(&grid, x, y))
        DrawModel(wall, (Vector3){x + 0.5f, WALL_H / 2, y + 0.5f}, 1.0f, WHITE);
}

/**
 * @brief Draw the floor and the walls
 *
 * @param none
 * @return none
 */
static void draw_room(void) {
  DrawPlane((Vector3){(float)grid.width / 2, 0, (float)grid.height / 2},
            (Vector2){(float)grid.width, (float)grid.height}, DARKGRAY);
  draw_walls();
}

/**
 * @brief Draw every actor as a billboard
 *
 * @param view camera
 * @return none
 */
static void draw_actors(Camera3D view) {
  for (int i = 0; i < ACTOR_COUNT; ++i) {
    int frame = billboard_rotation(view.position, ACTORS[i], ART_FRAMES);
    Rectangle src = billboard_frame(frame, ART_FRAMES, ART_FRAME, ART_FRAME);
    DrawBillboardRec(view, sheet, src, billboard_center(ACTORS[i], SPRITE_SIZE),
                     (Vector2){SPRITE_SIZE, SPRITE_SIZE}, WHITE);
  }
}

/**
 * @brief Draw the 3D world through the camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = cam_view(&cam, FOVY);
  BeginMode3D(view);
  draw_room();
  draw_actors(view);
  EndMode3D();
}

/**
 * @brief Draw the camera state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.1f %.1f  yaw %.0f", cam.pos.x, cam.pos.z,
                      cam.yaw * RAD2DEG),
           10, 10, 16, WHITE);
  DrawText("WASD move  arrows look  Esc quit", 10, 30, 16, WHITE);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(SKYBLUE);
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
    float dt = GetFrameTime();
    update_look(dt);
    update_move(dt);
    draw();
  }
}

/**
 * @brief Open the window and load the resources
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1F: Billboard");
  cam = (cam_t){{1.5f, EYE, 1.5f}, PI / 2, 0.0f};
  load_art();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  unload_art();
  CloseWindow();
  return 0;
}
