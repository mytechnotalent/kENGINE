/**
 * @file game.c
 * @brief A textured room built from quads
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
#include "raylib.h"
#include "raymath.h"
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

/**
 * @brief Append a quad's four vertices and two triangles
 *
 * @param m mesh
 * @param q quad
 * @param c color
 * @return none
 */
static void add_quad(mesh_t *m, const quad_t *q, Color c) {
  int a = mesh_add_vertex(m, q->corners[0], q->uvs[0], c);
  int b = mesh_add_vertex(m, q->corners[1], q->uvs[1], c);
  int d = mesh_add_vertex(m, q->corners[2], q->uvs[2], c);
  int e = mesh_add_vertex(m, q->corners[3], q->uvs[3], c);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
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
  quad_t q = quad_wall(a, b, WALL_H, TEX_SCALE);
  add_quad(m, &q, WHITE);
}

/**
 * @brief Append the four walls of a room, clockwise so they face inward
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
  add_quad(&cpu, &floor, WHITE);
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
 * @brief Create the checker texture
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
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) { update_camera(GetFrameTime()); }

/**
 * @brief Draw the room and a reference cube
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawMesh(gpu, material, MatrixIdentity());
  DrawCube((Vector3){ROOM_W / 2, 0.5f, ROOM_H / 2}, 1, 1, 1, MAROON);
  EndMode3D();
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
  DrawText("WASD move   arrows look   Esc quit", 10, 10, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x41: 3D Quads");
  game_init();
  loop();
  game_close();
  return 0;
}
