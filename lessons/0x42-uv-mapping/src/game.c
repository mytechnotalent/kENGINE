/**
 * @file game.c
 * @brief Comparing per-face and world-space UV projection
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
#include "mesh.h"
#include "quad.h"
#include "uv.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

// Room size in world units.
#define ROOM_W 12.0f
#define ROOM_H 9.0f
// Wall height in world units.
#define WALL_H 3.0f
// Where each wall is cut into two quads, as a fraction of its length.
#define SPLIT 0.3f
// World units per texture repeat.
#define TEX_SCALE 2.0f
// Texture size in pixels.
#define TEX_PX 64.0f
// Field of view in degrees.
#define FOVY 60.0f
// Camera speed and turn speed.
#define SPEED 4.0f
#define TURN 1.8f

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
// World projection on, per-face off.
static bool world_mode;

/**
 * @brief Project a point on the axis the normal faces most
 *
 * @param p point
 * @param n normal
 * @return texture coordinate
 */
static Vector2 axis_uv(Vector3 p, Vector3 n) {
  if (fabsf(n.y) > 0.5f)
    return uv_world_xz(p, TEX_SCALE);
  if (fabsf(n.x) > 0.5f)
    return uv_world_zy(p, TEX_SCALE);
  return uv_world_xy(p, TEX_SCALE);
}

/**
 * @brief UV for one corner, world-projected or from the quad
 *
 * @param p corner position
 * @param n quad normal
 * @return texture coordinate
 */
static Vector2 project_uv(Vector3 p, Vector3 n) {
  if (!world_mode)
    return (Vector2){0, 0};
  return axis_uv(p, n);
}

/**
 * @brief Append one corner of a quad
 *
 * @param m mesh
 * @param q quad
 * @param k corner index
 * @param n quad normal
 * @return vertex index
 */
static int add_corner(mesh_t *m, const quad_t *q, int k, Vector3 n) {
  Vector2 uv = world_mode ? project_uv(q->corners[k], n) : q->uvs[k];
  return mesh_add_vertex(m, q->corners[k], uv, WHITE);
}

/**
 * @brief Append a quad's four vertices and two triangles
 *
 * @param m mesh
 * @param q quad
 * @return none
 */
static void add_quad(mesh_t *m, const quad_t *q) {
  Vector3 n = quad_normal(q);
  int a = add_corner(m, q, 0, n), b = add_corner(m, q, 1, n);
  int d = add_corner(m, q, 2, n), e = add_corner(m, q, 3, n);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append one piece of a wall
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @return none
 */
static void add_piece(mesh_t *m, Vector2 a, Vector2 b) {
  quad_t q = quad_wall(a, b, WALL_H, TEX_SCALE);
  add_quad(m, &q);
}

/**
 * @brief Append one wall as two pieces, so the join between them can be seen
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @return none
 */
static void add_wall(mesh_t *m, Vector2 a, Vector2 b) {
  Vector2 cut = Vector2Lerp(a, b, SPLIT);
  add_piece(m, a, cut);
  add_piece(m, cut, b);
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
 * @brief Build the floor and walls of the room
 *
 * @param none
 * @return none
 */
static void build_room(void) {
  Rectangle r = {0, 0, ROOM_W, ROOM_H};
  quad_t floor = quad_floor(r, 0.0f, TEX_SCALE);
  mesh_init(&cpu);
  add_quad(&cpu, &floor);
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
  if (IsKeyPressed(KEY_U)) {
    world_mode = !world_mode;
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
  EndMode3D();
}

/**
 * @brief Draw the mode and density
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s mapping   %.0f px/unit",
                      world_mode ? "world" : "face",
                      uv_density(TEX_PX, TEX_SCALE)),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  U: UV mode  Esc quit", 10, 30, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x42: UV Mapping");
  game_init();
  loop();
  game_close();
  return 0;
}
