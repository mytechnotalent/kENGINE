/**
 * @file game.c
 * @brief Walking a level generated from a Tiled map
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "camera3d.h"
#include "levelmesh.h"
#include "mesh.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Eye height above the floor.
#define EYE 1.6f
// Maximum step up.
#define STEP 1.1f
// Player speed and turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Field of view in degrees.
#define FOVY 60.0f

// Loaded map and its text.
static tiled_map_t map;
static char text[TEXT_MAX];
// CPU mesh of the level.
static mesh_t cpu;
// GPU mesh and material.
static Mesh gpu;
static Material material;
// Checker texture.
static Texture2D tex;
// GPU arrays, kept alive while the mesh lives.
static float verts[MESH_MAX_VERTS * 3];
static float uvs[MESH_MAX_VERTS * 2];
static unsigned char colors[MESH_MAX_VERTS * 4];
// Camera and player.
static cam_t cam;
static Vector2 player;

/**
 * @brief Sector id at a cell
 *
 * @param x column
 * @param y row
 * @return id, 0 outside
 */
static int cell_id(int x, int y) {
  if (x < 0 || y < 0 || x >= map.width || y >= map.height)
    return 0;
  return map.cells[y * map.width + x];
}

/**
 * @brief Floor height under a position
 *
 * @param p position
 * @return floor height
 */
static float floor_at(Vector2 p) {
  int id = cell_id((int)floorf(p.x), (int)floorf(p.y));
  return tiled_defined(&map, id) ? map.defs[id].floor : 0.0f;
}

/**
 * @brief Whether a cell can be entered from here
 *
 * @param x column
 * @param y row
 * @return true when open and not too high
 */
static bool can_walk(int x, int y) {
  int id = cell_id(x, y);
  if (!tiled_defined(&map, id))
    return false;
  return map.defs[id].floor - floor_at(player) <= STEP;
}

/**
 * @brief Take one step if the destination is free
 *
 * @param step change along one axis
 * @return none
 */
static void try_move(Vector2 step) {
  Vector2 t = {player.x + step.x, player.y + step.y};
  if (can_walk((int)floorf(t.x), (int)floorf(t.y)))
    player = t;
}

/**
 * @brief Move and strafe with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 f = {sinf(cam.yaw), -cosf(cam.yaw)};
  try_move((Vector2){f.x * m - f.y * s, 0.0f});
  try_move((Vector2){0.0f, f.y * m + f.x * s});
}

/**
 * @brief Advance camera and player
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, ((float)IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * turn,
           ((float)IsKeyDown(KEY_UP) - IsKeyDown(KEY_DOWN)) * turn);
  move_player(dt);
  cam.pos = (Vector3){player.x, floor_at(player) + EYE, player.y};
}

/**
 * @brief Copy one CPU vertex into the GPU arrays
 *
 * @param i vertex index
 * @return none
 */
static void fill_vertex(int i) {
  vertex_t *v = &cpu.verts[i];
  verts[i * 3] = v->pos.x, verts[i * 3 + 1] = v->pos.y,
            verts[i * 3 + 2] = v->pos.z;
  uvs[i * 2] = v->uv.x, uvs[i * 2 + 1] = v->uv.y;
  colors[i * 4] = v->color.r, colors[i * 4 + 1] = v->color.g;
  colors[i * 4 + 2] = v->color.b, colors[i * 4 + 3] = v->color.a;
}

/**
 * @brief GPU mesh view over the CPU buffers
 *
 * @param none
 * @return mesh description
 */
static Mesh gpu_mesh(void) {
  return (Mesh){.vertexCount = cpu.vcount,
                .triangleCount = mesh_triangles(&cpu),
                .vertices = verts,
                .texcoords = uvs,
                .colors = colors,
                .indices = cpu.idx};
}

/**
 * @brief Upload the CPU mesh to the GPU
 *
 * @param none
 * @return none
 */
static void upload(void) {
  for (int i = 0; i < cpu.vcount; ++i)
    fill_vertex(i);
  gpu = gpu_mesh();
  UploadMesh(&gpu, false);
}

/**
 * @brief Checker texture for the level
 *
 * @param none
 * @return texture
 */
static Texture2D make_checker(void) {
  Image img = GenImageChecked(64, 64, 8, 8, LIGHTGRAY, GRAY);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Draw the level
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  rlDisableBackfaceCulling();
  DrawMesh(gpu, material, MatrixIdentity());
  rlEnableBackfaceCulling();
  EndMode3D();
}

/**
 * @brief Draw the controls, or why there is no level
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("WASD move   arrows look   Esc quit", 10, 10, 16, GRAY);
  if (map.error != TILED_OK)
    DrawText(tiled_error_name(map.error), 10, 40, 20, MAROON);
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
    update(GetFrameTime());
    draw();
  }
}

/**
 * @brief Load the checker material
 *
 * @param none
 * @return none
 */
static void load_material(void) {
  tex = make_checker();
  material = LoadMaterialDefault();
  SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, tex);
}

/**
 * @brief Place the player and the camera in the middle of the spawn cell
 *
 * @param none
 * @return none
 */
static void place_player(void) {
  player = Vector2AddValue(map.spawn, 0.5f);
  cam = (cam_t){{player.x, EYE, player.y}, 0.0f, 0.0f};
}

/**
 * @brief Read and parse the map, logging a failure
 *
 * @param none
 * @return none
 */
static void read_map(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (!tiled_load(&map, text))
    TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
}

/**
 * @brief Open the window and build the level
 *
 * @param none
 * @return none
 */
static void load(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x62: Geometry");
  read_map();
  build_level(&cpu, &map);
  upload();
  load_material();
  place_player();
}

/**
 * @brief Free a mesh whose CPU arrays are static
 *
 * UnloadMesh calls free on every array pointer. Static arrays must never be
 * freed, so the pointers are cleared first in this local copy.
 *
 * @param m mesh, passed by value
 * @return none
 */
static void mesh_release(Mesh m) {
  m.vertices = NULL, m.texcoords = NULL, m.normals = NULL;
  m.colors = NULL, m.indices = NULL;
  UnloadMesh(m);
}

/**
 * @brief Free the mesh, material, texture and window
 *
 * @param none
 * @return none
 */
static void unload(void) {
  mesh_release(gpu);
  UnloadMaterial(material);
  UnloadTexture(tex);
  CloseWindow();
}

int game_run(void) {
  load();
  SetTargetFPS(60);
  loop();
  unload();
  return 0;
}
