# Lesson 0x5B - Sector Elevation

> **Before you start:** [Lesson 0x5A - Door and Lift Animation](chapter-0x5A-door-and-lift-animation.md)
>
> **Goal:** the DOOM world model. Cells belong to sectors, and each sector has a floor and ceiling height. Generate floor and ceiling quads plus wall spans wherever neighboring sectors differ, then walk the result with height-aware movement. The span logic is tested.
>
> **Files:** [`lessons/0x5B-sector-elevation/`](../lessons/0x5B-sector-elevation/)

Controls: `WASD` move, arrow keys look, `Esc` exits. Try stepping onto the platform, up to the ledge behind it, and into the low-ceiling room, where the camera ducks.

By the end you will be able to explain sectors, floor and ceiling heights, lower and upper wall spans, how geometry is generated from height differences, and how a player's floor height follows the sector.

## What you need

- Lessons `0x41` (quads) and `0x5A` (moving heights) finished
- `clang-format` for the format check

## Sectors

A **sector** is a region of the map with its own floor and ceiling height (and in DOOM, light level, special, tag):

```c
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
} sector_t;
```

The grid stores a sector id per cell:

```c
typedef struct {
  int width, height;
  const int *cells;     // Row-major id, 0 solid.
  const sector_t *defs; // Heights by id.
  int count;
} sectormap_t;
```

Id 0 is solid (outside the level). Any other id reads its heights from the table.

```
cells:                defs:
+---+---+---+         id 1: floor 0, ceil 3    the room
| 1 | 1 | 2 |         id 2: floor 1, ceil 3    a platform
+---+---+---+         id 3: floor 0, ceil 1.4  a low ceiling
| 1 | 3 | 0 |         id 4: floor 1.6, ceil 3  a ledge
+---+---+---+
```

This is why DOOM levels can have steps, balconies, pits and doors: heights are per region, not per map.

## Wall spans

Two adjacent open sectors with different heights create a wall between their volumes:

```
sector A: floor 0, ceil 3
sector B: floor 1, ceil 3
                ceil 3 ---- both
                 [  ]      upper: none
                 [  ]      lower: 0..1  (a step)
  floor 1 ------ [  ]
  floor 0 ---------- 
```

- **Lower span:** between the two floors - a step up or down.
- **Upper span:** between the two ceilings - a lintel or low ceiling.
- **Solid neighbor:** one full wall from the sector's floor to its ceiling.

```c
span_t sector_lower(const sectormap_t *m, int x, int y, int dx, int dy) {
  sector_t a = sector_get(m, sector_id(m, x, y));
  int b = sector_id(m, x + dx, y + dy);
  if (b == 0)
    return solid_span(a);
  sector_t n = sector_get(m, b);
  return n.floor == a.floor ? none() : between(a.floor, n.floor, SPAN_FLOOR);
}
```

`between` orders the two heights with min/max, so the span works from either side. `sector_upper` mirrors it for ceilings and returns nothing against a solid (the full wall already covers it).

## Geometry generation

For every open cell:

1. A floor quad at its floor height.
2. A ceiling quad at its ceiling height.
3. For each of the four edges: the lower span and the upper span as vertical quads.

```c
static void add_span(mesh_t *m, Vector2 a, Vector2 b, span_t sp) {
  if (sp.kind == SPAN_NONE)
    return;
  quad_t q = quad_wall(a, b, sp.top - sp.bottom, TEX_SCALE);
  for (int k = 0; k < 4; ++k)
    q.corners[k].y += sp.bottom;
  add_quad(m, &q, sp.kind == SPAN_CEIL ? DARKGRAY : GRAY);
}
```

Build the wall at height zero with `quad_wall`, then shift every corner up by `sp.bottom`. Two spans of the same edge stack into a proper wall.

Each edge is processed from **both** adjacent cells, so interior walls are generated twice. That is wasteful but correct, and it shows how a simple builder works before sector-based merging.

Backface culling is disabled while drawing: quads from both sides have mixed winding, and without normals there is no cost to drawing both anyway. A production builder would emit each edge once with consistent winding.

## The player on the floor

The player's floor height is the current cell's sector floor. The eyes are 1.6 units above it, but always 0.2 units below the ceiling:

```c
float sector_eye(sector_t s, float eye, float gap) {
  return fminf(s.floor + eye, s.ceil - gap);
}
```

In the room that is `min(0 + 1.6, 3 - 0.2) = 1.6`. In the low sector it is `min(1.6, 1.4 - 0.2) = 1.2`: the player ducks. On the ledge it is `min(3.2, 2.8) = 2.8`.

Movement is refused in three cases: the destination is solid, its floor is more than `step` higher, or the opening between the two sectors is lower than `head`:

```c
float open = fminf(a.ceil, b.ceil) - fmaxf(a.floor, b.floor);
return to != 0 && b.floor - a.floor <= step && open >= head;
```

With `step = 1.1` the platform at height 1 can be climbed from the room, because `1 - 0 = 1`. The ledge at 1.6 cannot. From the platform it can: `1.6 - 1 = 0.6`. That is the seed of DOOM's sector collision, where the step limit is 24 units.

## Capacity

The mesh builder has fixed limits (`MESH_MAX_VERTS`), so the demo level is small: 48 open cells give 640 vertices, of 1024. A flat costs 4 and every span 4 more. A full-size level would overflow, and the honest fixes are merging shared vertices, emitting each edge once, or using larger dynamic buffers. The lesson keeps the map small rather than bending the module.

## New words

| Word | Meaning |
| --- | --- |
| sector | region with floor and ceiling heights |
| floor height | lower bound of the space |
| ceiling height | upper bound |
| lower span | wall between two floors |
| upper span | wall between two ceilings |
| solid | cell with id 0, no space |
| step up | maximum floor difference the player climbs |
| headroom | space between floor and ceiling of an opening |
| flats | floor and ceiling surfaces |
| BSP | DOOM's tree for ordering sectors and walls |
| visplane | a span of ceiling or floor DOOM draws at once |

## The code

```
src/
  main.c      <- entry point
  game.c      <- level, geometry and player
  game.h
  sectors.c   <- ids, heights and spans
  sectors.h
  mesh.c      <- mesh builder, reused from 0x40
  mesh.h
  quad.c      <- wall and floor quads, reused from 0x41
  quad.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  sectors_test.c <- ids, heights, spans, entering, eyes, sliding
```

`mesh.c/.h`, `quad.c/.h` and `camera3d.c/.h` are identical to Lessons `0x40`, `0x41` and `0x1D` and are not repeated here.

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/sectors.h
#ifndef SECTORS_H
#define SECTORS_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief One sector's heights
 */
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
} sector_t;

/**
 * @brief A grid of sector ids with their definitions
 */
typedef struct {
  int width, height;    // Grid size.
  const int *cells;     // Row-major sector id, 0 solid.
  const sector_t *defs; // Sector table, index 0 unused.
  int count;            // Entries in defs.
} sectormap_t;

/**
 * @brief Kinds of wall span
 */
typedef enum {
  SPAN_NONE,  // Nothing to draw.
  SPAN_FLOOR, // Step between two floors.
  SPAN_CEIL,  // Step between two ceilings.
  SPAN_WALL,  // Full wall against a solid.
} span_kind_t;

/**
 * @brief A vertical wall piece
 */
typedef struct {
  float bottom;     // Lower height.
  float top;        // Upper height.
  span_kind_t kind; // What it is.
} span_t;

/**
 * @brief Sector id at a cell, 0 outside
 *
 * @param m map
 * @param x column
 * @param y row
 * @return id
 */
int sector_id(const sectormap_t *m, int x, int y);

/**
 * @brief Heights of a sector, zeros for an invalid id
 *
 * @param m map
 * @param id sector id
 * @return heights
 */
sector_t sector_get(const sectormap_t *m, int id);

/**
 * @brief Lower wall span between a cell and its neighbor
 *
 * A floor step, or the full wall when the neighbor is solid.
 *
 * @param m map
 * @param x column
 * @param y row
 * @param dx neighbor step x
 * @param dy neighbor step y
 * @return span
 */
span_t sector_lower(const sectormap_t *m, int x, int y, int dx, int dy);

/**
 * @brief Upper wall span between a cell and its neighbor
 *
 * A ceiling step when both sides are open.
 *
 * @param m map
 * @param x column
 * @param y row
 * @param dx neighbor step x
 * @param dy neighbor step y
 * @return span
 */
span_t sector_upper(const sectormap_t *m, int x, int y, int dx, int dy);

/**
 * @brief Whether somebody can walk from one sector into another
 *
 * @param m sector map
 * @param from sector id being left
 * @param to sector id being entered
 * @param step highest floor difference that can be climbed
 * @param head room needed between floor and ceiling
 * @return false for solid cells, tall ledges and openings that are too low
 */
bool sector_can_enter(const sectormap_t *m, int from, int to, float step,
                      float head);

/**
 * @brief Height of the eyes in a sector, lowered under a low ceiling
 *
 * @param s sector
 * @param eye eye height when standing upright
 * @param gap space to keep under the ceiling
 * @return world height of the eyes
 */
float sector_eye(sector_t s, float eye, float gap);

/**
 * @brief Sector id under a position
 *
 * @param m sector map
 * @param p position in map units, y is depth
 * @return sector id, 0 in solid cells and outside
 */
int sector_at(const sectormap_t *m, Vector2 p);

/**
 * @brief Move along both axes, one after the other, and stop at obstacles
 *
 * @param m sector map
 * @param p start position
 * @param move wanted movement
 * @param step highest floor difference that can be climbed
 * @param head room needed between floor and ceiling
 * @return new position
 */
Vector2 sector_slide(const sectormap_t *m, Vector2 p, Vector2 move, float step,
                     float head);

#endif // SECTORS_H
```

```c
// src/sectors.c
#include "sectors.h"
#include <math.h>

int sector_id(const sectormap_t *m, int x, int y) {
  if (x < 0 || y < 0 || x >= m->width || y >= m->height)
    return 0;
  return m->cells[y * m->width + x];
}

sector_t sector_get(const sectormap_t *m, int id) {
  if (id <= 0 || id >= m->count)
    return (sector_t){0, 0};
  return m->defs[id];
}

/**
 * @brief An empty span
 *
 * @param none
 * @return span
 */
static span_t none(void) { return (span_t){0, 0, SPAN_NONE}; }

/**
 * @brief A span between two heights, ordered
 *
 * @param a first height
 * @param b second height
 * @param kind span kind
 * @return span
 */
static span_t between(float a, float b, span_kind_t kind) {
  return (span_t){fminf(a, b), fmaxf(a, b), kind};
}

/**
 * @brief The full wall against a solid neighbor
 *
 * @param a the open sector
 * @return span
 */
static span_t solid_span(sector_t a) {
  return (span_t){a.floor, a.ceil, SPAN_WALL};
}

span_t sector_lower(const sectormap_t *m, int x, int y, int dx, int dy) {
  sector_t a = sector_get(m, sector_id(m, x, y));
  int b = sector_id(m, x + dx, y + dy);
  if (b == 0)
    return solid_span(a);
  sector_t n = sector_get(m, b);
  return n.floor == a.floor ? none() : between(a.floor, n.floor, SPAN_FLOOR);
}

span_t sector_upper(const sectormap_t *m, int x, int y, int dx, int dy) {
  sector_t a = sector_get(m, sector_id(m, x, y));
  int b = sector_id(m, x + dx, y + dy);
  if (b == 0)
    return none();
  sector_t n = sector_get(m, b);
  return n.ceil == a.ceil ? none() : between(a.ceil, n.ceil, SPAN_CEIL);
}

bool sector_can_enter(const sectormap_t *m, int from, int to, float step,
                      float head) {
  sector_t a = sector_get(m, from), b = sector_get(m, to);
  float open = fminf(a.ceil, b.ceil) - fmaxf(a.floor, b.floor);
  return to != 0 && b.floor - a.floor <= step && open >= head;
}

float sector_eye(sector_t s, float eye, float gap) {
  return fminf(s.floor + eye, s.ceil - gap);
}

int sector_at(const sectormap_t *m, Vector2 p) {
  return sector_id(m, (int)floorf(p.x), (int)floorf(p.y));
}

Vector2 sector_slide(const sectormap_t *m, Vector2 p, Vector2 move, float step,
                     float head) {
  Vector2 x = {p.x + move.x, p.y};
  p = sector_can_enter(m, sector_at(m, p), sector_at(m, x), step, head) ? x : p;
  Vector2 y = {p.x, p.y + move.y};
  return sector_can_enter(m, sector_at(m, p), sector_at(m, y), step, head) ? y
                                                                           : p;
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "mesh.h"
#include "quad.h"
#include "sectors.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

// World units per texture repeat.
#define TEX_SCALE 1.0f
// Eye height above the floor.
#define EYE 1.6f
// Space kept between the eyes and a ceiling.
#define EYE_GAP 0.2f
// Maximum step up and the room a crouching player needs.
#define STEP_UP 1.1f
#define HEAD 1.3f
// Player speed and turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Field of view in degrees.
#define FOVY 60.0f
// Grid size.
#define MAP_W 10
#define MAP_H 8

// Cell sector ids, row-major.
static const int CELLS[MAP_W * MAP_H] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    0, 1, 2, 4, 1, 1, 3, 3, 1, 0, 0, 1, 2, 4, 1, 1, 3, 3, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
// Sector definitions, index 0 unused.
static const sector_t DEFS[] = {{0, 0}, {0, 3}, {1, 3}, {0, 1.4f}, {1.6f, 3}};
// Number of sectors including 0.
#define SECTOR_COUNT (int)(sizeof(DEFS) / sizeof(DEFS[0]))
// The map.
static const sectormap_t map = {MAP_W, MAP_H, CELLS, DEFS, SECTOR_COUNT};
// Neighbor directions.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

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
static Vector2 player = {1.5f, 1.5f};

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
  int a = mesh_add_vertex(m, q[0], (Vector2){0}, c);
  int b = mesh_add_vertex(m, q[1], (Vector2){1, 0}, c);
  int d = mesh_add_vertex(m, q[2], (Vector2){1, 1}, c);
  int e = mesh_add_vertex(m, q[3], (Vector2){0, 1}, c);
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
  int a = mesh_add_vertex(m, q->corners[0], q->uvs[0], c);
  int b = mesh_add_vertex(m, q->corners[1], q->uvs[1], c);
  int d = mesh_add_vertex(m, q->corners[2], q->uvs[2], c);
  int e = mesh_add_vertex(m, q->corners[3], q->uvs[3], c);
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
  add_quad(m, &q, sp.kind == SPAN_CEIL ? DARKGRAY : GRAY);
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
  add_span(&cpu, a, b, sector_lower(&map, x, y, dx, dy));
  add_span(&cpu, a, b, sector_upper(&map, x, y, dx, dy));
}

/**
 * @brief Build the flats and walls of one cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void build_cell(int x, int y) {
  sector_t s = sector_get(&map, sector_id(&map, x, y));
  add_flat(&cpu, x, y, s.floor, LIGHTGRAY);
  add_flat(&cpu, x, y, s.ceil, DARKGRAY);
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
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      if (sector_id(&map, x, y) != 0)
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
 * @brief Move and strafe with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 f = {sinf(cam.yaw), -cosf(cam.yaw)};
  Vector2 step = {f.x * m - f.y * s, f.y * m + f.x * s};
  player = sector_slide(&map, player, step, STEP_UP, HEAD);
}

/**
 * @brief Advance the camera and the player
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, ((float)IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * turn,
           ((float)IsKeyDown(KEY_UP) - IsKeyDown(KEY_DOWN)) * turn);
  move_player(dt);
  sector_t here = sector_get(&map, sector_at(&map, player));
  cam.pos = (Vector3){player.x, sector_eye(here, EYE, EYE_GAP), player.y};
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
 * @brief Draw the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("WASD move   arrows look   Esc quit", 10, 10, 16, GRAY);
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
 * @brief Open the window and build the room
 *
 * @param none
 * @return none
 */
static void load(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5B: Sector Elevation");
  cam = (cam_t){{1.5f, 1.6f, 1.5f}, 0.0f, 0.0f};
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
  loop();
  unload();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x5B-sector-elevation
make run
```

Turn right and walk to the raised platform: you step up. From there you reach the higher ledge behind it. Jump down on the far side and try to climb the ledge from the room: it is too high. Then walk into the low-ceiling part, and the camera dips.

## Line by line

### `sector_t` and `sectormap_t`

Two heights per sector, and a grid of ids pointing into a table. The world is data.

### `sector_id`

Bounds-checked; outside the map is solid (id 0) - the same rule as every grid in the book.

### `sector_get`

Invalid ids return zero heights rather than reading out of bounds.

### `none`, `between`, `solid_span`

The span constructors: empty, ordered pair, and the full wall against solid geometry.

### `sector_lower`

A solid neighbor needs the whole wall; otherwise a floor difference makes a step span from the lower to the higher floor. Equal floors make nothing.

### `sector_upper`

Only between two open sectors, and only when the ceilings differ - the lintel above a low doorway or the underside of a balcony.

### `add_flat`

A horizontal quad at a height, textured with unit UVs. Floor and ceiling share it; the color differs and culling is off.

### `add_quad`

Four vertices and two triangles - the wall primitive.

### `add_span`

Skip empty spans, build a wall of the span's height at zero, shift it up to the span's bottom, and color ceiling spans differently so upper walls read separately.

### `edge`

The shared boundary between a cell and a neighbor, as two floor points. The wall goes there.

### `build_edge`

Both spans for one direction, at the same edge.

### `build_cell`

Floor, ceiling, four edges. The unit of geometry generation.

### `build_room`

Every open cell. Solid cells contribute nothing; their walls come from the open neighbors.

### `fill_vertex` and `upload`

Deinterleave and upload, as in `0x40`.

### `mesh_release`

The vertex arrays are static, so raylib must not free them. The function clears those pointers in its own copy of the mesh, then `UnloadMesh` frees only the GPU buffers.

### `sector_can_enter` and `sector_eye`

The rules from "The player on the floor". The opening is the space both sectors share: the lower ceiling minus the higher floor.

### `sector_at` and `sector_slide`

The sector under a point, and the move: first x, then y from the new place, so the player slides along walls. Each try is a whole point, x first and y second, so the axes cannot be mixed up.

### `move_player`, `update`

The slide plus camera turning, with the camera height from `sector_eye`.

### `draw_world`

One mesh draw with culling disabled, because the quads were generated from both sides with mixed winding.

## Under the hood

- **Sector-based rendering.** DOOM does not draw this as a mesh. It walks a BSP of subsectors, builds visplanes for floors and ceilings, and draws wall segments with texture columns - the `0x58` raycaster's descendant. A mesh is the modern, easier equivalent.
- **Portal rendering.** Adjacent sectors connect through openings; the renderer only draws what is visible through them - the basis of DOOM's and Duke's engines.
- **Duplicate walls.** Processing each edge from both sides doubles interior walls. A sector-based builder walks edges once with a known front side.
- **Merging vertices.** Flats and walls share corners; deduplicating by position and attributes cuts the vertex count substantially - the capacity problem above.
- **Slopes.** DOOM's floors and ceilings are flat; later engines add slopes, which change the quad generation to a plane.
- **Moving heights.** `0x5A`'s mover changes `defs[id].floor` or `.ceil` at run time - doors and lifts are sector heights in motion. The geometry would be rebuilt or updated per frame.
- **Texture alignment.** World-space UVs (`0x42`) keep textures continuous across sector boundaries.

## Testing

`make test` runs `tests/sectors_test.c` against the real `sectors.c`:

- ids outside the map are solid
- invalid ids give zero heights
- equal neighbors produce no spans
- a floor step produces a lower span from either side, ordered
- a ceiling step produces an upper span
- a solid neighbor produces one full wall and no upper span
- a step of 1 passes with a limit of 1.1 and fails with 0.9; walking down always passes; an opening of 1 unit is too low
- the eyes follow the floor and stay under a low ceiling
- sliding tests x against columns and y against rows

The ordering test (span from either side is the same) is the one that catches a missing min/max.

## Common mistakes

- **Reading heights for solid cells.** Id 0 has no heights; guard.
- **Not ordering the span ends.** Negative-height quads.
- **Generating the full wall twice from both sides.** Correct but wasteful - know it.
- **Forgetting ceilings.** You see through the roof.
- **Wrong winding with culling on.** Faces vanish; disable culling or wind consistently.
- **Overflowing the vertex buffer.** The builder silently refuses; the level has holes.
- **Player floor not following the sector.** The camera clips into steps.
- **No step limit.** Climbing walls.

## Checkpoint

Before moving on, check that you can say yes to each line:

- From the room you can step onto the platform but not onto the ledge.
- The view drops by 0.4 units under the low ceiling and rises again outside.
- You see a dark wall piece above the entrance of the low part: the upper span from 1.4 to 3.
- `make test` passes.

## Exercises

1. Add slopes to a sector and generate the geometry.
2. Merge duplicate vertices before upload.
3. Emit each edge once with consistent winding.
4. Drive a sector's ceiling with `0x5A`'s mover as a door.
5. Texture walls and flats differently.
6. Add a sector light level (`0x44`) per sector.
7. Render the level with a raycaster and compare.
8. Load the map from the Tiled schema in `0x1B`.

## Answers

1. Give the sector a height per corner, or a plane `floor + sx * x + sy * y`, and use it for the four corners of each flat.
2. Before adding a vertex, search for one with equal position, color and texture coordinate, and return its index.
3. Build an edge only when the neighbor is solid or has a larger cell index, and pick the winding by which side is open.
4. Set the ceiling of one sector to `floor + mover.height` each frame, rebuild the mesh and use `UpdateMeshBuffer`. The headroom rule closes the door for the player by itself.
5. Use two meshes with two materials: one for flats, one for spans.
6. Add `int light` to `sector_t` and color the vertices with `light_apply`. Lesson `0x5F` does this with lamps.
7. In `0x58` a cell is solid or open. Here a ray must continue behind a step, and draw a strip for every span it meets.
8. Read the layer of ids from the JSON file and keep the heights in a table. Lesson `0x62` builds exactly this.

## What you learned

- Sectors give regions their own floor and ceiling heights.
- Neighboring sectors with different heights create lower and upper wall spans; solid neighbors create full walls.
- Ordering span ends with min/max makes the generation side-independent.
- Geometry is generated per cell from flats and edges, and duplicated across boundaries in a simple builder.
- The player's floor follows the sector, and a step limit turns heights into collision.
- Fixed mesh capacity constrains the level size, and the fixes are merging and single-sided emission.
- DOOM renders sectors with BSP and visplanes; a mesh is the modern equivalent.

## Next

[Lesson 0x5C - Portal Rendering](chapter-0x5C-portal-rendering.md): seeing through openings from sector to sector.
