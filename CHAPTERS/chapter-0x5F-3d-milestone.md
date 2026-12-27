# Lesson 0x5F - 3D Milestone

> **Before you start:** [Lesson 0x5E - Sky and Clouds](chapter-0x5E-sky-and-clouds.md)
>
> **Goal:** put the 3D lessons together. One small level uses the sectors of `0x5B`, the light of `0x44`, the collision boxes of `0x48`, the picking ray of `0x49` and the sorted sprites of `0x45`. All rules of the level live in one tested module.
>
> **Files:** [`lessons/0x5F-3d-milestone/`](../lessons/0x5F-3d-milestone/)

Controls: `WASD` move, arrow keys look, `Space` pops the sprite under the crosshair, `R` brings all sprites back, `Esc` exits.

By the end you will have a small lit 3D world to walk in, and you will be able to explain how its modules work together and what is missing before it could be a real game.

## What you need

- Lessons `0x44` (lighting), `0x45` (billboards), `0x48` (collision), `0x49` (picking) and `0x5B` (sectors) finished
- `clang-format` for the format check

## The milestone

Each part comes from an earlier lesson, with its code unchanged:

| Part | Module | From |
| --- | --- | --- |
| heights and wall spans | `sectors.c` | `0x5B` |
| geometry | `mesh.c`, `quad.c` | `0x40`, `0x41` |
| light | `light.c` | `0x44` |
| collision | `collide3d.c` | `0x48` |
| picking | `raycast.c` | `0x49` |
| camera | `camera3d.c` | `0x1D` |

New is `level.c`. It owns the map and connects the modules:

```
              level.c: map, lamps, solid boxes
              /          |            \
     level_light    level_walk     level_target
     (light.c)     (collide3d.c)   (raycast.c + collide3d.c)
          |              |               |
     vertex colors    player          crosshair
```

There is only one copy of the map. `game.c` asks `level_map()` for it when it builds the geometry, so the walls you see and the walls that stop you cannot differ.

## Solid boxes

`collide3d.c` knows boxes, not sectors. So `level_init` turns every cell into boxes:

- a solid cell becomes one tall box
- an open cell becomes two: the ground below its floor, and the block above its ceiling

The level has 48 open and 32 solid cells: `48 * 2 + 32 = 128` boxes. The platform with floor 1 is a box from -1000 to 1. The low ceiling is a box from 1.4 to 1000.

## Walking

In `0x5B` the player was a point, so the eye could touch a wall and look through it. Now the player is a box, 0.6 units wide. One step works like this:

1. **Find the ground.** Of all boxes under the body, take the highest top that is at most `1.1` above the feet.
2. **Check the space.** Put a body box, `1.2` tall, on that ground. If it touches any solid box, the step is refused.
3. **Move,** and set the feet to the ground.

Example: the player stands on floor 0 next to the platform with height 1. `1 <= 0 + 1.1`, so the ground is 1. The body box from 1.01 to 2.2 is free, and the player climbs. The ledge has height 1.6. `1.6 > 1.1`, so the ground stays 0. The body box from 0.01 to 1.2 hits the ledge box, and the step is refused. From the platform, `1.6 <= 1 + 1.1`, and the ledge can be climbed.

DOOM does the same: it looks for the highest floor and the lowest ceiling under the player's box, then compares them with the step height and the player's height.

The eyes are 1.6 above the feet but always 0.2 below the ceiling. Under the low ceiling that is `min(1.6, 1.4 - 0.2) = 1.2`: the player ducks. Together, the box and this gap keep the camera out of all solid parts.

## Light

Two lamps hang in the room. The light at a point is that of the brighter lamp, but at least 60:

```
level = max(60, 255 - 45 * distance)
```

A floor corner 2 units from a lamp gets `255 - 90 = 165`. Each vertex is colored with its own level when the mesh is built, and the GPU blends the colors across the triangles. This is called **vertex lighting**. It costs nothing while the game runs, because lamps and walls do not move. The sprites use the same function at their own place, so they fit into the room.

A lamp also shines through walls here. Real shadows need a ray from every vertex to every lamp.

## Aiming

Every frame a ray goes from the eye through the middle of the screen:

```c
int i = pick_nearest(r, centers, radii, n, &t);
return i >= 0 && t < level_wall(r) ? i : -1;
```

`pick_nearest` finds the closest sprite, `t` units away. `level_wall` tests the ray against all solid boxes and gives the distance to the first one. If the wall is closer, the sprite is hidden and cannot be hit. That is how a shot in a game works.

## Billboards

The sprites are camera-facing quads drawn with `DrawBillboard`. Alpha blending is order-dependent (`0x45`), so they are sorted far to near every frame with a stable insertion sort by squared distance:

```c
while (j >= 0 && Vector3DistanceSqr(sprites[order[j]], cam.pos) < kd)
  order[j + 1] = order[j], --j;
```

They test depth but do not write it, so the soft edge of a near sprite cannot cut a hole into a far one.

## What is still missing

The level is walkable and populated, but a *game* needs much more:

- real textures per surface (walls, flats, billboards)
- moving doors (`0x5A`) and lifts
- falling: the player drops from a ledge in a single frame
- enemies, weapons, damage, sound
- a menu, saves, a goal

Those are the remaining lessons - Parts IV through VIII. The milestone proves the pipeline can carry them.

## New words

| Word | Meaning |
| --- | --- |
| milestone | a working integration of prior lessons |
| integration module | owns shared data and rules for the demo |
| source of truth | the single place data lives |
| step limit | maximum climbable floor difference |
| vertex lighting | one light level per vertex, blended between them |
| line of sight | nothing solid between eye and target |
| billboard sorting | far-to-near order for alpha blending |
| composition | combining modules into a program |
| regression | a broken feature caught after integration |

## The code

```
src/
  main.c      <- entry point
  game.c      <- geometry, input, sprites and HUD
  game.h
  level.c     <- map, walking, light and line of sight
  level.h
  sectors.c   <- heights and spans, reused from 0x5B
  sectors.h
  mesh.c      <- mesh builder, reused from 0x40
  mesh.h
  quad.c      <- wall and floor quads, reused from 0x41
  quad.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
  light.c     <- distance and tint, reused from 0x44
  light.h
  collide3d.c <- boxes and rays, reused from 0x48
  collide3d.h
  raycast.c   <- screen ray and picking, reused from 0x49
  raycast.h
tests/
  level_test.c <- spawn, walls, sliding, ledge, ducking, light, targets
```

`sectors`, `mesh`, `quad`, `camera3d`, `light`, `collide3d` and `raycast` are the same modules as in their lessons and are not repeated here.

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
// src/level.h
#ifndef LEVEL_H
#define LEVEL_H

#include "raycast.h"
#include "sectors.h"
#include "raylib.h"
#include <stdbool.h>

// Highest step the player climbs, and the height needed to pass.
#define LEVEL_STEP 1.1f
#define LEVEL_HEAD 1.2f
// Half the width of the player's box.
#define LEVEL_RADIUS 0.3f
// Eye height above the feet and space kept under a ceiling.
#define LEVEL_EYE 1.6f
#define LEVEL_GAP 0.2f
// Light where no lamp reaches.
#define LEVEL_DIM 60

/**
 * @brief The player in the level
 */
typedef struct {
  Vector2 pos; // Place on the map, y is depth.
  float feet;  // Height of the feet.
} player_t;

/**
 * @brief Build the collision boxes; call once before the other functions
 *
 * @param none
 * @return none
 */
void level_init(void);

/**
 * @brief The sector map, for building the geometry
 *
 * @param none
 * @return map
 */
const sectormap_t *level_map(void);

/**
 * @brief Sector id at a world position
 *
 * @param p map position, y is depth
 * @return sector id, 0 when solid or outside
 */
int level_sector(Vector2 p);

/**
 * @brief The player at the start of the level
 *
 * @param none
 * @return player standing on the floor
 */
player_t level_spawn(void);

/**
 * @brief Move the player, sliding along walls and climbing steps
 *
 * @param p player, updated
 * @param move wanted movement on the map
 * @return none
 */
void level_walk(player_t *p, Vector2 move);

/**
 * @brief Position of the eyes, lowered under low ceilings
 *
 * @param p player
 * @return world position
 */
Vector3 level_eye(const player_t *p);

/**
 * @brief Light at a point from all lamps
 *
 * @param p world position
 * @return level, LEVEL_DIM..255
 */
unsigned char level_light(Vector3 p);

/**
 * @brief Distance to the first wall, floor or ceiling along a ray
 *
 * @param r ray
 * @return distance, large when nothing is hit
 */
float level_wall(ray_t r);

/**
 * @brief Nearest sphere on a ray that is not hidden by the level
 *
 * @param r ray
 * @param centers sphere centers
 * @param radii sphere radii
 * @param n number of spheres
 * @return index, or -1
 */
int level_target(ray_t r, const Vector3 *centers, const float *radii, int n);

#endif // LEVEL_H
```

```c
// src/level.c
#include "level.h"
#include "collide3d.h"
#include "light.h"
#include "raymath.h"
#include <math.h>

// Grid size.
#define W 10
#define H 8
// Farther than anything in the level.
#define FAR 1000.0f
// Gap between the feet and the body box, so the floor does not block.
#define SKIN 0.01f
// Lamp brightness and its loss per unit of distance.
#define LAMP 255
#define FALLOFF 45.0f

// Cell sector ids, row-major.
static const int CELLS[W * H] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    0, 1, 2, 4, 1, 1, 3, 3, 1, 0, 0, 1, 2, 4, 1, 1, 3, 3, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
// Sector definitions, index 0 unused.
static const sector_t DEFS[] = {{0, 0}, {0, 3}, {1, 3}, {0, 1.4f}, {1.6f, 3}};
// The map.
static const sectormap_t MAP = {W, H, CELLS, DEFS, 5};
// Lamp positions.
static const Vector3 LAMPS[] = {{2.5f, 2.5f, 5.5f}, {8.0f, 2.5f, 1.5f}};
// Number of lamps.
#define LAMP_COUNT (int)(sizeof(LAMPS) / sizeof(LAMPS[0]))

// Solid parts of the level: at most a floor and a ceiling per cell.
static box_t blocks[W * H * 2];
// Boxes in use.
static int count;

/**
 * @brief Add the solid part of a cell between two heights
 *
 * @param x column
 * @param y row
 * @param low lower height
 * @param high upper height
 * @return none
 */
static void add_block(int x, int y, float low, float high) {
  blocks[count++] = (box_t){{(float)x, low, (float)y},
                            {(float)(x + 1), high, (float)(y + 1)}};
}

/**
 * @brief Add the ground and the ceiling of one cell, or a full block
 *
 * @param x column
 * @param y row
 * @return none
 */
static void add_cell(int x, int y) {
  int id = sector_id(&MAP, x, y);
  sector_t s = sector_get(&MAP, id);
  add_block(x, y, -FAR, id == 0 ? FAR : s.floor);
  if (id != 0)
    add_block(x, y, s.ceil, FAR);
}

void level_init(void) {
  count = 0;
  for (int i = 0; i < W * H; ++i)
    add_cell(i % W, i / W);
}

const sectormap_t *level_map(void) { return &MAP; }

int level_sector(Vector2 p) { return sector_at(&MAP, p); }

player_t level_spawn(void) {
  Vector2 p = {1.5f, 1.5f};
  return (player_t){p, sector_get(&MAP, level_sector(p)).floor};
}

/**
 * @brief Box as wide as the player between two heights
 *
 * @param p map position
 * @param low lower height
 * @param high upper height
 * @return box
 */
static box_t column(Vector2 p, float low, float high) {
  Vector3 center = {p.x, (low + high) / 2.0f, p.y};
  return box_make(center,
                  (Vector3){LEVEL_RADIUS, (high - low) / 2.0f, LEVEL_RADIUS});
}

/**
 * @brief Highest floor under the player that a step can reach
 *
 * @param p map position
 * @param feet current height of the feet
 * @return floor height, -FAR when there is none
 */
static float ground(Vector2 p, float feet) {
  box_t all = column(p, -FAR, FAR);
  float best = -FAR;
  for (int i = 0; i < count; ++i)
    if (blocks[i].max.y <= feet + LEVEL_STEP && box_overlap(all, blocks[i]))
      best = fmaxf(best, blocks[i].max.y);
  return best;
}

/**
 * @brief Whether the body fits at a place
 *
 * @param p map position
 * @param feet height of the feet
 * @return true when no solid part is touched
 */
static bool fits(Vector2 p, float feet) {
  box_t body = column(p, feet + SKIN, feet + LEVEL_HEAD);
  for (int i = 0; i < count; ++i)
    if (box_overlap(body, blocks[i]))
      return false;
  return true;
}

/**
 * @brief Take one step if the body fits at its end
 *
 * @param p player, updated
 * @param move step
 * @return none
 */
static void try_step(player_t *p, Vector2 move) {
  Vector2 to = Vector2Add(p->pos, move);
  float feet = ground(to, p->feet);
  if (fits(to, feet))
    *p = (player_t){to, feet};
}

void level_walk(player_t *p, Vector2 move) {
  try_step(p, (Vector2){move.x, 0.0f});
  try_step(p, (Vector2){0.0f, move.y});
}

/**
 * @brief Lowest ceiling above the player
 *
 * @param p player
 * @return ceiling height
 */
static float ceiling(const player_t *p) {
  box_t above = column(p->pos, p->feet + SKIN, FAR);
  float top = FAR;
  for (int i = 0; i < count; ++i)
    if (box_overlap(above, blocks[i]))
      top = fminf(top, blocks[i].min.y);
  return top;
}

Vector3 level_eye(const player_t *p) {
  float y = fminf(p->feet + LEVEL_EYE, ceiling(p) - LEVEL_GAP);
  return (Vector3){p->pos.x, y, p->pos.y};
}

/**
 * @brief The larger of two light levels
 *
 * @param a first level
 * @param b second level
 * @return larger level
 */
static int brighter(int a, int b) { return a > b ? a : b; }

unsigned char level_light(Vector3 p) {
  int best = LEVEL_DIM;
  for (int i = 0; i < LAMP_COUNT; ++i)
    best = brighter(best, light_at(p, LAMPS[i], LAMP, FALLOFF));
  return (unsigned char)best;
}

float level_wall(ray_t r) {
  float best = FAR, t;
  for (int i = 0; i < count; ++i)
    if (ray_box(r.origin, r.dir, blocks[i], &t))
      best = fminf(best, t);
  return best;
}

int level_target(ray_t r, const Vector3 *centers, const float *radii, int n) {
  float t;
  int i = pick_nearest(r, centers, radii, n, &t);
  return i >= 0 && t < level_wall(r) ? i : -1;
}
```

```c
// src/game.c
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
```

## Build and run

```sh
cd lessons/0x5F-3d-milestone
make run
```

Walk to the platform and from there up to the ledge. Go around the ledge and try it from the other side. Then walk under the low ceiling, where a sprite is waiting. Put the crosshair on a sprite: it turns yellow, and `Space` pops it. Hide behind the ledge, and the same sprite cannot be targeted.

## Line by line

### `add_block`, `add_cell` and `level_init`

The cells become boxes, as described in "Solid boxes". `i % W` and `i / W` turn a running number into column and row. `FAR` (1000) stands for "as far as needed".

### `level_spawn` and `player_t`

A place on the map and the height of the feet. The eyes are always computed from these two, never stored.

### `column`

A box as wide as the player between two heights. With the full height it answers "what is under or above me", with the body height it answers "do I fit".

### `ground`

The highest top among the boxes under the player that a step can reach. Solid cells and ceilings end at 1000, so they are never a ground.

### `fits`

`box_overlap` counts touching as overlapping. The body starts `SKIN` (0.01) above the ground, otherwise the floor would block every step.

### `try_step` and `level_walk`

Ground, space, move - first along x, then along y. If one of them is blocked, the other still counts, and the player slides along the wall.

### `ceiling` and `level_eye`

The lowest box bottom above the feet, and the eye height from "Walking". The whole width of the player counts, so the eyes go down *before* they reach the low ceiling.

### `brighter` and `level_light`

`light_at` from `0x44` for each lamp, and the largest result.

### `level_wall` and `level_target`

`ray_box` from `0x48` for all boxes, then the comparison from "Aiming".

### `move_player`

The WASD vector rotated by the camera yaw, passed to `level_walk`.

### `update`

Turn the camera, move, then ask `level_eye` for the camera position. `loop` limits `dt` to 0.05 seconds, so a slow frame moves the player by at most 0.2 units. That is less than his width of 0.6, and he cannot jump through a wall.

### `aim`, `reset_sprites` and `update_sprites`

`aim` builds the ray and stores the target. To pop a sprite, the last one of the list moves into its place and the list gets one shorter.

### `add_lit`

`mesh_add_vertex` with the color darkened by the light at that point. All flats and walls go through it.

### The geometry functions

`sectors` and the mesh builder from `0x5B`: flats for floors and ceilings, spans for walls, one mesh of everything. The map comes from `level_map()`.

### `sprite_pixel`, `fill_sprite`, `make_sprite`

A soft white disc generated as an image, colored when drawn and uploaded - a stand-in for an Aseprite export.

### `insert` and `sort_sprites`

Stable far-to-near insertion by squared distance, re-sorted each frame as the camera moves.

### `draw_sprite` and `draw_sprites`

`DrawBillboard` per sprite in sorted order, tinted by the light where it stands. Depth writing is off in between, with a batch flush before each change (`0x45`).

### `draw_world`

The 3D block: the level mesh with culling disabled (mixed winding from `0x5B`), then the billboards inside the same camera.

### `draw`, `loop`, `game_run`

The frame, the loop with aiming and sorting, and setup/release of all textures and buffers.

### `mesh_release`

The vertex arrays are static, so raylib must not free them. The function clears those pointers in its own copy of the mesh, then `UnloadMesh` frees only the GPU buffers.

## Under the hood

- **Integration is where bugs hide.** Each module passed its tests; the milestone can still fail from a mismatched convention (screen y, winding, units). The integration module concentrates the shared data.
- **Testing integration.** `level_test.c` plays the level without a window: it walks hundreds of small steps and checks where the player ends up.
- **Testing every box.** One step looks at 128 boxes, and one ray too. That is nothing for a small level. A big one looks only at the cells near the player, or walks the ray through the grid (`0x58`).
- **No camera arm.** The arm of `0x51` is for a camera behind the player. In first person the eye is inside the player's box, so the box itself keeps it out of the walls.
- **Billboard sorting.** Five sprites hardly need it; the code is written for thousands.
- **Fixed vertex capacity.** The mesh limits keep the level small (`0x5B`'s note).
- **What DOOM had that this does not.** Textured walls, doors and lifts as moving sectors, monsters with AI, weapons, sound, and a BSP renderer. The rest is the remaining book.
- **Engine architecture.** Data modules with tests, presentation modules with state, and a main that wires them - the same shape as `0x3F`'s review, now with 3D content.

## Testing

`make test` runs `tests/level_test.c` against the real `level.c`:

- the player starts in sector 1 with the eyes at 1.6
- 400 steps to the right end 0.3 units before the wall, and so do 400 steps down the map
- walking into a wall at an angle slides along it
- the ledge is reached over the platform and is a wall from the room
- the eyes go to 1.2 under the low ceiling and back to 1.6 behind it
- light is 255 at a lamp, 165 two units away, and never below 60
- a ray stops at the wall and at the floor
- a sprite behind the ledge is not a target, one in the open is

The wall test walks in both directions on purpose: the map is wider than deep, so mixing up x and y makes it fail.

## Common mistakes

- **Two copies of the map.** One is changed, the other is forgotten, and you walk through a wall you can see. Keep one.
- **Picking without a wall test.** Shots go through walls.
- **A point as the player.** The eye touches the wall and looks behind it.
- **Camera height from the previous position.** Update after movement.
- **Step limit smaller than the intended platform.** The route is blocked.
- **Unsorted billboards.** Wrong overlap.
- **Culling on with mixed winding.** Half the level disappears.
- **Mesh capacity overflow.** Silent holes.
- **Loading textures without unloading.**
- **Assuming integration needs no tests.** The rules module is exactly what needs them.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You reach the ledge over the platform, but not from the room.
- The view drops under the low ceiling, and you never see through a wall.
- Near the lamps the checkers are bright, in the far corner dark, and the sprites match.
- A sprite under the crosshair turns yellow, but not through the ledge or a wall.
- `make test` passes.

## Exercises

1. Let the player fall from a ledge instead of dropping in one frame.
2. Add door sectors driven by `0x5A`'s mover.
3. Texture walls and flats from the palette (`0x23`).
4. Add enemies as sprites with simple chasing (`0x36`).
5. Let sprites need three hits and flash when they are hit.
6. Add sound effects (`0x09`).
7. Add a menu and pause with `0x15`.
8. Package the milestone as an app (`0x3E`).

## Answers

1. Keep a height `z` and a speed: `speed -= 20 * dt; z += speed * dt`, and stop at `feet`. Use `z` for the eyes when it is above `feet`.
2. Let `level.c` keep a changeable copy of the sectors. When the mover changes a ceiling, call `level_init` again and rebuild the mesh.
3. Build one mesh per texture and give each its own material.
4. Move each sprite toward the player by `speed * dt`, and use a second `player_t` with `level_walk` so that it respects walls. Chase only when `level_wall` says the line of sight is free.
5. Add an array `hits` next to `radii`, count down on `Space`, and pop at 0. Draw the sprite white for 0.1 seconds after a hit.
6. Load the sounds after `InitAudioDevice` and call `PlaySound` where the sprite is popped.
7. Push a menu state on start and a pause state on `P`. Only the top state gets the input.
8. Add an icon and a bundle as in `0x3E`. The game needs no data files, so the program and raylib are enough.

## What you learned

- A 3D milestone combines sectors, light, collision, picking and sorted sprites.
- Sectors become boxes once, and walking, ducking and line of sight all use the same boxes.
- Light is computed per vertex for the level and per sprite for the actors, with the same function.
- Shared level data and rules belong in one tested module used by both geometry and gameplay.
- Step limits turn sector heights into collision, and the eyes follow floor and ceiling.
- Billboard sorting keeps alpha blending correct.
- Each module passing its tests does not guarantee the integration - conventions must match.
- The remaining lessons turn this walkable world into a game.

## Next

[Lesson 0x60 - Tiled Pipeline](chapter-0x60-tiled-pipeline.md): loading real level data, the start of block 13.
