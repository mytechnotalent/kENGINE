/**
 * @file game.c
 * @brief Building a cube mesh and drawing it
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
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <stddef.h>

// Cube half size.
#define SIZE 1.0f
// Rotation speed in radians per second.
#define SPIN 0.8f
// Field of view in degrees.
#define FOVY 60.0f

// Cube corners.
static const Vector3 CORNERS[8] = {{-SIZE, -SIZE, -SIZE}, {SIZE, -SIZE, -SIZE},
                                   {SIZE, SIZE, -SIZE},   {-SIZE, SIZE, -SIZE},
                                   {-SIZE, -SIZE, SIZE},  {SIZE, -SIZE, SIZE},
                                   {SIZE, SIZE, SIZE},    {-SIZE, SIZE, SIZE}};
// Faces as corner indices, counter-clockwise seen from outside.
static const int FACES[6][4] = {{4, 5, 6, 7}, {1, 0, 3, 2}, {5, 1, 2, 6},
                                {0, 4, 7, 3}, {7, 6, 2, 3}, {0, 1, 5, 4}};
// Face colors.
static const Color COLORS[6] = {MAROON,     DARKBLUE, DARKGREEN,
                                DARKPURPLE, ORANGE,   GRAY};

// CPU mesh.
static mesh_t cpu;
// GPU mesh and material.
static Mesh gpu;
static Material material;
// GPU vertex arrays, kept alive while the mesh lives.
static float verts[MESH_MAX_VERTS * 3];
static float uvs[MESH_MAX_VERTS * 2];
static unsigned char colors[MESH_MAX_VERTS * 4];
// Camera.
static cam_t cam;
// Rotation angle.
static float angle;
// Toggles.
static bool paused, cull = true, wire;

/**
 * @brief Add one cube face to the CPU mesh
 *
 * @param f face index
 * @return none
 */
static void add_face(int f) {
  Vector3 quad[4];
  for (int k = 0; k < 4; ++k)
    quad[k] = CORNERS[FACES[f][k]];
  mesh_add_quad(&cpu, quad, COLORS[f]);
}

/**
 * @brief Build the cube
 *
 * @param none
 * @return none
 */
static void build_cube(void) {
  mesh_init(&cpu);
  for (int f = 0; f < 6; ++f)
    add_face(f);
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
 * @brief Start a 3D block with the toggles applied
 *
 * @param none
 * @return none
 */
static void begin_scene(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  if (!cull)
    rlDisableBackfaceCulling();
  if (wire)
    rlEnableWireMode();
}

/**
 * @brief End the 3D block, restoring the defaults
 *
 * @param none
 * @return none
 */
static void end_scene(void) {
  rlDisableWireMode();
  rlEnableBackfaceCulling();
  EndMode3D();
}

/**
 * @brief Draw the rotating cube
 *
 * @param none
 * @return none
 */
static void draw_cube(void) {
  Matrix m = MatrixMultiply(MatrixRotateY(angle), MatrixTranslate(0, SIZE, 0));
  DrawMesh(gpu, material, m);
}

/**
 * @brief Draw the grid and the cube
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  begin_scene();
  DrawGrid(20, 1.0f);
  draw_cube();
  end_scene();
}

/**
 * @brief Read the toggle keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_C))
    cull = !cull;
  if (IsKeyPressed(KEY_W))
    wire = !wire;
  if (IsKeyPressed(KEY_SPACE))
    paused = !paused;
}

/**
 * @brief Advance the rotation and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (!paused)
    angle += SPIN * GetFrameTime();
  update_keys();
}

/**
 * @brief Draw the toggle states and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("cull %s  wire %s  pause %s", cull ? "on" : "off",
                      wire ? "on" : "off", paused ? "on" : "off"),
           10, 10, 16, DARKGRAY);
  DrawText("C: culling  W: wireframe  Space: pause  Esc: quit", 10, 30, 16,
           GRAY);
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
 * @brief Set up the camera, mesh and material
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  cam = (cam_t){{0, 3, 5}, 0.0f, -0.4f};
  build_cube();
  upload();
  material = LoadMaterialDefault();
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
 * @brief Release the mesh, the material and the window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  mesh_release(gpu);
  UnloadMaterial(material);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x40: Mesh Basics");
  game_init();
  loop();
  game_close();
  return 0;
}
