/**
 * @file game.c
 * @brief The 3D milestone: a sector level with billboards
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "game.h"
#include "camera3d.h"
#include "level.h"
#include "light.h"
#include "mesh.h"
#include "quad.h"
#include "raycast.h"
#include "sectors.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

// World units per texture repeat.
#define TEX_SCALE 1.0f
// Player speed and camera turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Field of view in degrees.
#define FOVY 60.0f
// Neighbor directions.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Starting places of the sprites; the fourth is under the low ceiling.
static const Vector3 HOME[] = {{3.5f, 0.5f, 1.5f},
                               {7.5f, 0.5f, 1.5f},
                               {5.5f, 0.5f, 5.5f},
                               {6.5f, 0.5f, 3.0f},
                               {2.5f, 0.5f, 6.0f}};
// Number of sprites at the start.
#define SPRITE_COUNT (int)(sizeof(HOME) / sizeof(HOME[0]))
// Radius of a sprite for the picking ray.
#define SPRITE_R 0.45f

// Sprites still in the level, their radii and their number.
static Vector3 sprites[SPRITE_COUNT];
static float radii[SPRITE_COUNT];
static int left;
// Draw order, far to near, and the sprite under the crosshair or -1.
static int order[SPRITE_COUNT];
static int target = -1;

// CPU mesh of the level.
static mesh_t cpu;
// GPU mesh and material.
static Mesh gpu;
static Material material;
// Checker and sprite textures.
static Texture2D tex;
static Texture2D sprite_tex;
// GPU arrays, kept alive while the mesh lives.
static float verts[MESH_MAX_VERTS * 3];
static float uvs[MESH_MAX_VERTS * 2];
static unsigned char colors[MESH_MAX_VERTS * 4];
// Camera and player.
static cam_t cam;
static player_t player;

/**
 * @brief Append one vertex, lit by the lamps
 *
 * @param m mesh
 * @param p position
 * @param uv texture coordinate
 * @param c surface color
 * @return vertex index
 */
static int add_lit(mesh_t *m, Vector3 p, Vector2 uv, Color c) {
  return mesh_add_vertex(m, p, uv, light_apply(c, level_light(p)));
}

/**
 * @brief Append one horizontal quad
 *
 * @param m mesh
 * @param x cell column
 * @param y cell row
 * @param h height
 * @param c color
 * @return none
 */
static void add_flat(mesh_t *m, int x, int y, float h, Color c) {
  Vector3 q[4] = {{x, h, y}, {x + 1, h, y}, {x + 1, h, y + 1}, {x, h, y + 1}};
  int a = add_lit(m, q[0], (Vector2){0}, c);
  int b = add_lit(m, q[1], (Vector2){1, 0}, c);
  int d = add_lit(m, q[2], (Vector2){1, 1}, c);
  int e = add_lit(m, q[3], (Vector2){0, 1}, c);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append a vertical quad
 *
 * @param m mesh
 * @param q corners
 * @param c color
 * @return none
 */
static void add_quad(mesh_t *m, const quad_t *q, Color c) {
  int a = add_lit(m, q->corners[0], q->uvs[0], c);
  int b = add_lit(m, q->corners[1], q->uvs[1], c);
  int d = add_lit(m, q->corners[2], q->uvs[2], c);
  int e = add_lit(m, q->corners[3], q->uvs[3], c);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append a wall span between two floor points
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @param sp span
 * @return none
 */
static void add_span(mesh_t *m, Vector2 a, Vector2 b, span_t sp) {
  if (sp.kind == SPAN_NONE)
    return;
  quad_t q = quad_wall(a, b, sp.top - sp.bottom, TEX_SCALE);
  for (int k = 0; k < 4; ++k)
    q.corners[k].y += sp.bottom;
  add_quad(m, &q, sp.kind == SPAN_CEIL ? GRAY : LIGHTGRAY);
}

/**
 * @brief Vertical edge segment
 *
 * @param x column
 * @param y row
 * @param dx step x
 * @param a first point
 * @param b second point
 * @return none
 */
static void edge_vertical(int x, int y, int dx, Vector2 *a, Vector2 *b) {
  float ex = (float)(x + (dx > 0));
  *a = (Vector2){ex, (float)y};
  *b = (Vector2){ex, (float)(y + 1)};
}

/**
 * @brief Horizontal edge segment
 *
 * @param x column
 * @param y row
 * @param dy step y
 * @param a first point
 * @param b second point
 * @return none
 */
static void edge_horizontal(int x, int y, int dy, Vector2 *a, Vector2 *b) {
  float ey = (float)(y + (dy > 0));
  *a = (Vector2){(float)x, ey};
  *b = (Vector2){(float)(x + 1), ey};
}

/**
 * @brief Edge between a cell and a neighbor
 *
 * @param x column
 * @param y row
 * @param dx step x
 * @param dy step y
 * @param a receives the first point
 * @param b receives the second point
 * @return none
 */
static void edge(int x, int y, int dx, int dy, Vector2 *a, Vector2 *b) {
  if (dx != 0)
    edge_vertical(x, y, dx, a, b);
  else
    edge_horizontal(x, y, dy, a, b);
}

/**
 * @brief Build the wall spans of one edge
 *
 * @param x column
 * @param y row
 * @param d direction index
 * @return none
 */
static void build_edge(int x, int y, int d) {
  Vector2 a, b;
  int dx = DIRS[d][0], dy = DIRS[d][1];
  edge(x, y, dx, dy, &a, &b);
  add_span(&cpu, a, b, sector_lower(level_map(), x, y, dx, dy));
  add_span(&cpu, a, b, sector_upper(level_map(), x, y, dx, dy));
}

/**
 * @brief Build the flats and walls of one cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void build_cell(int x, int y) {
  sector_t s = sector_get(level_map(), sector_id(level_map(), x, y));
  add_flat(&cpu, x, y, s.floor, WHITE);
  add_flat(&cpu, x, y, s.ceil, LIGHTGRAY);
  for (int d = 0; d < 4; ++d)
    build_edge(x, y, d);
}

/**
 * @brief Build the whole level mesh
 *
 * @param none
 * @return none
 */
static void build_room(void) {
  mesh_init(&cpu);
  for (int y = 0; y < level_map()->height; ++y)
    for (int x = 0; x < level_map()->width; ++x)
      if (sector_id(level_map(), x, y) != 0)
        build_cell(x, y);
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
  Image img = GenImageChecked(64, 64, 8, 8, WHITE, LIGHTGRAY);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief One pixel of the soft sprite
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void sprite_pixel(Image *img, int x, int y) {
  float d = hypotf((float)x - 32.0f, (float)y - 32.0f);
  int a = d < 28.0f ? (int)(255.0f * (1.0f - d / 28.0f)) : 0;
  if (a > 0)
    ImageDrawPixel(img, x, y, (Color){255, 255, 255, (unsigned char)a});
}

/**
 * @brief Fill the sprite image
 *
 * @param img image
 * @return none
 */
static void fill_sprite(Image *img) {
  for (int y = 0; y < 64; ++y)
    for (int x = 0; x < 64; ++x)
      sprite_pixel(img, x, y);
}

/**
 * @brief Build the billboard texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_sprite(void) {
  Image img = GenImageColor(64, 64, BLANK);
  fill_sprite(&img);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Insert one index into the far-to-near order
 *
 * @param i index in order
 * @return none
 */
static void insert(int i) {
  int key = order[i], j = i - 1;
  float kd = Vector3DistanceSqr(sprites[key], cam.pos);
  while (j >= 0 && Vector3DistanceSqr(sprites[order[j]], cam.pos) < kd)
    order[j + 1] = order[j], --j;
  order[j + 1] = key;
}

/**
 * @brief Sort the billboards far to near
 *
 * @param none
 * @return none
 */
static void sort_sprites(void) {
  for (int i = 0; i < left; ++i)
    order[i] = i;
  for (int i = 1; i < left; ++i)
    insert(i);
}

/**
 * @brief Draw one sprite, lit where it stands, yellow under the crosshair
 *
 * @param view camera
 * @param i sprite index
 * @return none
 */
static void draw_sprite(Camera3D view, int i) {
  Color base = i == target ? YELLOW : ORANGE;
  Color c = light_apply(base, level_light(sprites[i]));
  DrawBillboard(view, sprite_tex, sprites[i], 1.0f, c);
}

/**
 * @brief Draw the sprites far to near without writing depth
 *
 * @param view camera
 * @return none
 */
static void draw_sprites(Camera3D view) {
  rlDrawRenderBatchActive();
  rlDisableDepthMask();
  for (int i = 0; i < left; ++i)
    draw_sprite(view, order[i]);
  rlDrawRenderBatchActive();
  rlEnableDepthMask();
}

/**
 * @brief Draw the level mesh without culling
 *
 * @param none
 * @return none
 */
static void draw_level(void) {
  rlDisableBackfaceCulling();
  DrawMesh(gpu, material, MatrixIdentity());
  rlEnableBackfaceCulling();
}

/**
 * @brief Draw the level and the billboards
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = cam_view(&cam, FOVY);
  BeginMode3D(view);
  draw_level();
  draw_sprites(view);
  EndMode3D();
}

/**
 * @brief Draw the crosshair, the count and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawCircleLines(SCREEN_W / 2, SCREEN_H / 2, 6, target >= 0 ? YELLOW : GRAY);
  DrawText("WASD move   arrows look   Space pop   R reset   Esc quit", 10, 10,
           16, RAYWHITE);
  DrawText(TextFormat("sprites left: %d", left), 10, 30, 16, RAYWHITE);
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
 * @brief Move the player with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 f = {sinf(cam.yaw), -cosf(cam.yaw)};
  level_walk(&player, (Vector2){f.x * m - f.y * s, f.y * m + f.x * s});
}

/**
 * @brief Find the sprite under the crosshair
 *
 * @param none
 * @return none
 */
static void aim(void) {
  Vector2 size = {SCREEN_W, SCREEN_H}, middle = Vector2Scale(size, 0.5f);
  ray_t r = ray_from_screen(middle, size, cam.pos, cam_forward(&cam), FOVY);
  target = level_target(r, sprites, radii, left);
}

/**
 * @brief Bring back every sprite
 *
 * @param none
 * @return none
 */
static void reset_sprites(void) {
  left = SPRITE_COUNT;
  for (int i = 0; i < SPRITE_COUNT; ++i)
    sprites[i] = HOME[i], radii[i] = SPRITE_R;
}

/**
 * @brief Pop the targeted sprite or bring back all
 *
 * @param none
 * @return none
 */
static void update_sprites(void) {
  if (IsKeyPressed(KEY_R))
    reset_sprites();
  aim();
  if (target >= 0 && IsKeyPressed(KEY_SPACE))
    sprites[target] = sprites[--left], target = -1;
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
  cam.pos = level_eye(&player);
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update(fminf(GetFrameTime(), 0.05f));
    update_sprites();
    sort_sprites();
    draw();
  }
}

/**
 * @brief Load the checker material and the sprite texture
 *
 * @param none
 * @return none
 */
static void load_assets(void) {
  tex = make_checker();
  material = LoadMaterialDefault();
  SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, tex);
  sprite_tex = make_sprite();
}

/**
 * @brief Set up the level, the player, the camera and the sprites
 *
 * @param none
 * @return none
 */
static void place_all(void) {
  level_init();
  player = level_spawn();
  cam = (cam_t){level_eye(&player), 2.2f, 0.0f};
  reset_sprites();
}

/**
 * @brief Open the window and build the level
 *
 * @param none
 * @return none
 */
static void load(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5F: 3D Milestone");
  place_all();
  build_room();
  upload();
  load_assets();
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
 * @brief Free the mesh, material, textures and window
 *
 * @param none
 * @return none
 */
static void unload(void) {
  mesh_release(gpu);
  UnloadMaterial(material);
  UnloadTexture(tex);
  UnloadTexture(sprite_tex);
  CloseWindow();
}

int game_run(void) {
  load();
  loop();
  unload();
  return 0;
}
