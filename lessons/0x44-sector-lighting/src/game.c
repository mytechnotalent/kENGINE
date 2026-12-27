/**
 * @file game.c
 * @brief A room lit by distance, flat or banded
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
#include "light.h"
#include "mesh.h"
#include "quad.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

// Room size in world units.
#define ROOM_W 12.0f
#define ROOM_H 9.0f
// Wall height in world units.
#define WALL_H 3.0f
// World units per texture repeat.
#define TEX_SCALE 2.0f
// Field of view in degrees.
#define FOVY 60.0f
// Camera speed and turn speed.
#define SPEED 4.0f
#define TURN 1.8f
// Base sector light and falloff per world unit.
#define BASE_LIGHT 255
#define FALLOFF 20.0f
// Side of one lit tile in world units.
#define TILE 1.0f
// Texture size in pixels.
#define TEX_PX 64

// The light hangs in one corner of the room, away from the center.
static const Vector3 LIGHT_POS = {3.0f, 1.5f, 3.0f};
// Mode names.
static const char *MODE_NAMES[] = {"flat", "distance", "banded"};

// CPU mesh of the room.
static mesh_t cpu;
// GPU mesh and material.
static Mesh gpu;
static Material material;
// Checker texture.
static Texture2D tex;
// GPU vertex arrays, kept alive while the mesh lives.
static float verts[MESH_MAX_VERTS * 3];
static float uvs[MESH_MAX_VERTS * 2];
static unsigned char colors[MESH_MAX_VERTS * 4];
// The camera.
static cam_t cam;
// Lighting mode: 0 flat, 1 distance, 2 banded.
static int mode;

/**
 * @brief Vertex color for a position under the current mode
 *
 * @param p world position
 * @return lit color
 */
static Color corner_color(Vector3 p) {
  unsigned char level = light_at(p, LIGHT_POS, BASE_LIGHT, FALLOFF);
  if (mode == 2)
    level = light_band(level, LIGHT_BANDS);
  return light_apply(WHITE, mode == 0 ? 255 : level);
}

/**
 * @brief Append one lit corner; banded tiles use their center for all four
 *
 * @param m mesh
 * @param q quad
 * @param k corner index
 * @return vertex index
 */
static int vtx(mesh_t *m, const quad_t *q, int k) {
  Vector3 lit = q->corners[k];
  if (mode == 2)
    lit = Vector3Lerp(q->corners[0], q->corners[2], 0.5f);
  return mesh_add_vertex(m, q->corners[k], q->uvs[k], corner_color(lit));
}

/**
 * @brief Append a quad's four vertices and two triangles
 *
 * @param m mesh
 * @param q quad
 * @return none
 */
static void add_quad(mesh_t *m, const quad_t *q) {
  int a = vtx(m, q, 0), b = vtx(m, q, 1);
  int d = vtx(m, q, 2), e = vtx(m, q, 3);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append one wall tile at a height
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @param y height of the tile bottom
 * @return none
 */
static void add_tile(mesh_t *m, Vector2 a, Vector2 b, float y) {
  quad_t q = quad_wall(a, b, TILE, TEX_SCALE);
  for (int k = 0; k < 4; ++k)
    q.corners[k].y += y;
  add_quad(m, &q);
}

/**
 * @brief Append a floor-to-top column of wall tiles
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @return none
 */
static void add_column(mesh_t *m, Vector2 a, Vector2 b) {
  for (int j = 0; j < (int)(WALL_H / TILE); ++j)
    add_tile(m, a, b, (float)j * TILE);
}

/**
 * @brief Append one wall
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @return none
 */
static void add_wall(mesh_t *m, Vector2 a, Vector2 b) {
  int n = (int)roundf(Vector2Distance(a, b) / TILE);
  for (int i = 0; i < n; ++i)
    add_column(m, Vector2Lerp(a, b, (float)i / (float)n),
               Vector2Lerp(a, b, (float)(i + 1) / (float)n));
}

/**
 * @brief Append the four walls, clockwise so they face inward
 *
 * @param m mesh
 * @param r room rectangle
 * @return none
 */
static void add_walls(mesh_t *m, Rectangle r) {
  add_wall(m, (Vector2){r.x, r.y}, (Vector2){r.x + r.width, r.y});
  add_wall(m, (Vector2){r.x + r.width, r.y},
           (Vector2){r.x + r.width, r.y + r.height});
  add_wall(m, (Vector2){r.x + r.width, r.y + r.height},
           (Vector2){r.x, r.y + r.height});
  add_wall(m, (Vector2){r.x, r.y + r.height}, (Vector2){r.x, r.y});
}

/**
 * @brief Append one floor tile
 *
 * @param m mesh
 * @param x left edge
 * @param z near edge
 * @return none
 */
static void add_floor_tile(mesh_t *m, float x, float z) {
  quad_t q = quad_floor((Rectangle){x, z, TILE, TILE}, 0.0f, TEX_SCALE);
  add_quad(m, &q);
}

/**
 * @brief Append the floor as a grid of tiles
 *
 * @param m mesh
 * @param r room rectangle
 * @return none
 */
static void add_floor(mesh_t *m, Rectangle r) {
  int cols = (int)(r.width / TILE), rows = (int)(r.height / TILE);
  for (int i = 0; i < cols * rows; ++i)
    add_floor_tile(m, r.x + (float)(i % cols) * TILE,
                   r.y + (float)(i / cols) * TILE);
}

/**
 * @brief Build the floor and walls of the room
 *
 * @param none
 * @return none
 */
static void build_room(void) {
  Rectangle r = {0, 0, ROOM_W, ROOM_H};
  mesh_init(&cpu);
  add_floor(&cpu, r);
  add_walls(&cpu, r);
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
 * @brief Rebuild the room after a mode change
 *
 * @param none
 * @return none
 */
static void rebuild(void) {
  mesh_release(gpu);
  build_room();
  upload();
}

/**
 * @brief Create the checker texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_checker(void) {
  Image img = GenImageChecked(TEX_PX, TEX_PX, 8, 8, LIGHTGRAY, GRAY);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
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
 * @brief Move and turn the camera, keeping it in the room
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
  cam.pos.x = Clamp(cam.pos.x, 0.5f, ROOM_W - 0.5f);
  cam.pos.z = Clamp(cam.pos.z, 0.5f, ROOM_H - 0.5f);
}

/**
 * @brief Read the camera keys and the mode key
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_camera(GetFrameTime());
  if (IsKeyPressed(KEY_L)) {
    mode = (mode + 1) % 3;
    rebuild();
  }
}

/**
 * @brief Draw the room
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawMesh(gpu, material, MatrixIdentity());
  DrawSphere(LIGHT_POS, 0.2f, YELLOW);
  EndMode3D();
}

/**
 * @brief Draw the mode and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("lighting: %s", MODE_NAMES[mode]), 10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  L: lighting  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Load the default material with the checker texture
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
 * @brief Set up the camera, room mesh, material and texture
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  cam = (cam_t){{ROOM_W / 2, 1.6f, ROOM_H - 2}, 0.0f, 0.0f};
  build_room();
  upload();
  load_material();
  SetTargetFPS(60);
}

/**
 * @brief Release the mesh, material, texture and window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  mesh_release(gpu);
  UnloadMaterial(material);
  UnloadTexture(tex);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x44: Lighting");
  game_init();
  loop();
  game_close();
  return 0;
}
