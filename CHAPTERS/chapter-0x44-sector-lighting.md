# Lesson 0x44 - Sector Lighting

> **Before you start:** [Lesson 0x43 - Texture Sampling](chapter-0x43-texture-sampling.md)
>
> **Goal:** light a room the classic way - a base light level per sector, attenuated by distance, optionally quantized into colormap bands, and carried in vertex colors. Compare flat, distance and banded modes.
>
> **Files:** [`lessons/0x44-sector-lighting/`](../lessons/0x44-sector-lighting/)

Controls: `WASD` move, arrows look, `L` cycles lighting, `Esc` exits.

By the end you will be able to explain sector lighting, distance attenuation, what a colormap is, why banding is visible and cheap, how vertex colors carry light, and where real lighting differs.

## What you need

- Lesson `0x43` finished
- `clang-format` for the format check

## Why fake lighting

raylib's default shader does not light anything: a cube is the same color on every face. Real lighting needs normals, light positions and a shader doing diffuse and specular per pixel.

Before shaders, games faked it convincingly. DOOM had no lighting at all - it had a **light level** per sector, a **colormap** of pre-darkened palettes, and sprites and walls multiplied by distance. The result has depth, mood and readability at a fraction of the cost.

The reasoning still teaches: light is a number, attenuation is a formula, and applying it is a multiply.

## Sector light levels

```
sector: floor/ceiling area with a light level 0..255
```

Designers set it per sector - a bright courtyard, a dim corridor, a pitch-black trap. 255 is full, 0 is black.

Our room is one sector with a base of 255, and a point light near one corner adds distance falloff on top.

## Distance attenuation

```c
unsigned char light_attenuate(int base, float distance, float falloff) {
  float v = (float)base - distance * falloff;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}
```

Linear falloff: each world unit costs `falloff` levels, clamped to `0..255`. Physical light falls with the inverse square of distance, but a linear ramp is cheap, stable and easy to tune - the same reason DOOM used tables.

Example with base 255 and falloff 20: a wall 3 units away gets `255 - 60 = 195`, a wall 9 units away gets `255 - 180 = 75`. A negative distance would raise the level (base 100, distance -5, falloff 2 gives 110), and the clamp stops it at 255.

## Applying light

```c
float k = (float)level / 255.0f;
return (Color){(unsigned char)(c.r * k), ..., c.a};
```

Multiply the RGB channels, keep alpha. Level 255 is identity, 0 is black, 128 halves. Each channel is clamped after scaling, because the cast to `unsigned char` is undefined outside `0..255`.

This is the same "clamp before cast" rule from `0x23`'s blend and `0x2D`'s grade.

## The colormap and banding

DOOM's `COLORMAP` is 34 tables of 256 entries: for each light level, which palette color to use instead. A wall at a given distance looks up its color through the table for that light level.

Banding is the modern equivalent without a palette: quantize the level to N bands.

```c
int step = bands >= 256 ? 1 : 256 / bands;
return (level / step) * step;
```

The demo uses 8 bands, so `step` is 32: level 100 becomes 96, 195 becomes 192 and 75 becomes 64. Adjacent bands differ by 32 levels - visible steps at band edges, like a posterized image. Fewer bands mean a more stylized look and fewer distinct shades; more bands approximate continuous light.

Why band at all? In a palette engine the number of shades is fixed and the lookup is cheap. Visually, banding can be a deliberate retro style.

## Carrying light in vertex colors

The mesh from `0x40` already has a color attribute per vertex. Compute the light for each corner and store it there:

```c
Color corner_color(Vector3 p) {
  unsigned char level = light_at(p, LIGHT_POS, BASE_LIGHT, FALLOFF);
  if (mode == 2)
    level = light_band(level, LIGHT_BANDS);
  return light_apply(WHITE, mode == 0 ? 255 : level);
}
```

The default shader multiplies the texture by the vertex color, so the lighting rides along for free - no shader needed. Per-vertex light is computed only at corners; the GPU fills in the rest by interpolation. That has a trap: a 12-unit wall made of one quad knows the light at its two ends and nothing in between, so a lamp beside its middle leaves no bright spot. The room is therefore cut into 1x1 **tiles**. The floor has 12 * 9 = 108 and the walls have 42 * 3 = 126, together 234 quads and 936 vertices, which fits under the limit of 1024.

Interpolation would also smear the bands into a smooth ramp again. In banded mode all four corners of a tile use the light at the tile's *center*, so each tile has one flat shade and the steps stay visible.

The alternative is a **lightmap**: a texture storing light per texel, sampled in a shader with a second UV set. Finer detail, more machinery (`0x42`'s UV2 note).

## Mixing levels

```c
unsigned char light_mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0 ? 0 : (v > 255 ? 255 : v));
}
```

Used to interpolate between two sectors across a portal, or to fade a light over time. The same lerp-and-clamp as everywhere.

## The demo

A 12x9 room with a light at `(3, 1.5, 3)`, near one corner, drawn as a small sphere. It is off-center on purpose: from the exact center all four corners are equally far away and would get the same shade. `L` cycles:

- **flat:** every vertex at full brightness - the unlit baseline.
- **distance:** linear falloff from the light - walls and corners darken with distance.
- **banded:** the same, one shade per tile, quantized to 8 bands - visible steps, the colormap look.

The mesh is rebuilt on each toggle (234 quads), which is fine for a demo; a real engine would update only the color buffer.

## New words

| Word | Meaning |
| --- | --- |
| sector | region with its own floor, ceiling and light level |
| light level | brightness 0..255 assigned to a sector |
| attenuation | reduction with distance |
| falloff | levels lost per world unit |
| colormap | table mapping light levels to colors |
| banding | quantizing light into steps |
| vertex lighting | light stored per vertex, interpolated |
| lightmap | texture storing light per texel |
| fake contrast | brightness adjustment by wall orientation |
| dynamic light | a light that moves or changes at run time |

## The code

```
src/
  main.c      <- entry point
  game.c      <- room, modes and camera
  game.h
  light.c     <- attenuation, apply, band, mix
  light.h
  mesh.c      <- mesh builder, reused from 0x40
  mesh.h
  quad.c      <- wall and floor quads, reused from 0x41
  quad.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  light_test.c <- attenuate, apply, band, mix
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
// src/light.h
#ifndef LIGHT_H
#define LIGHT_H

#include "raylib.h"

// Colormap bands used by the demo.
#define LIGHT_BANDS 8

/**
 * @brief Attenuate a light level by distance
 *
 * @param base base level, 0..255
 * @param distance distance from the light
 * @param falloff level lost per world unit
 * @return level clamped to 0..255
 */
unsigned char light_attenuate(int base, float distance, float falloff);

/**
 * @brief Light level at a point lit by one point light
 *
 * @param p lit point
 * @param light light position
 * @param base level at the light itself
 * @param falloff level lost per world unit
 * @return level clamped to 0..255
 */
unsigned char light_at(Vector3 p, Vector3 light, int base, float falloff);

/**
 * @brief Scale a color by a light level
 *
 * @param c color
 * @param level light level, 0..255
 * @return darkened color, alpha unchanged
 */
Color light_apply(Color c, unsigned char level);

/**
 * @brief Quantize a level into bands, like a colormap
 *
 * @param level light level
 * @param bands number of bands; 1 or less leaves the level unchanged, and
 * 256 or more keeps every level
 * @return the band's level
 */
unsigned char light_band(unsigned char level, int bands);

/**
 * @brief Blend two light levels
 *
 * @param a first level
 * @param b second level
 * @param t fraction, 0 for a and 1 for b
 * @return blended level
 */
unsigned char light_mix(unsigned char a, unsigned char b, float t);

#endif // LIGHT_H
```

```c
// src/light.c
#include "light.h"
#include "raymath.h"

unsigned char light_attenuate(int base, float distance, float falloff) {
  float v = (float)base - distance * falloff;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

unsigned char light_at(Vector3 p, Vector3 light, int base, float falloff) {
  return light_attenuate(base, Vector3Distance(p, light), falloff);
}

/**
 * @brief Scale one channel
 *
 * @param v channel 0..255
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char scale(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color light_apply(Color c, unsigned char level) {
  float k = (float)level / 255.0f;
  return (Color){scale(c.r, k), scale(c.g, k), scale(c.b, k), c.a};
}

unsigned char light_band(unsigned char level, int bands) {
  if (bands <= 1)
    return level;
  int step = bands >= 256 ? 1 : 256 / bands;
  return (unsigned char)((level / step) * step);
}

unsigned char light_mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}
```

```c
// src/game.c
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
```

## Build and run

```sh
cd lessons/0x44-sector-lighting
make run
```

Press `L`: flat, then a distance gradient, then visible bands.

## Line by line

### `light_attenuate`

Linear falloff from a base, clamped to `0..255`. Distance is a float in world units, falloff is levels per unit.

### `light_at`

Measures the distance from a point to the light and attenuates by it. It lives in `light.c`, so the test and Lesson `0x5F` can use it.

### `scale`

One channel times a factor, clamped before the cast. The cast rule from earlier lessons.

### `light_apply`

Level to a `0..1` factor, three channels scaled, alpha kept. The core operation of all shaded rendering.

### `light_band`

Quantize to bands. `bands <= 1` returns the level unchanged (no banding). For 256 bands or more the step stays 1, because `256 / 300` is 0 in integer math and dividing by 0 is an error. `256 / bands` is the band size; integer division floors into a band and multiplication snaps to its start.

### `light_mix`

Lerp with clamp - for interpolating between sectors or fading lights.

### `corner_color`

Light level at the point, optionally banded, applied to white. Flat mode forces full level.

### `vtx` and `add_quad`

Per-corner color, then the two triangles. In banded mode `Vector3Lerp(corner 0, corner 2, 0.5)` finds the middle of the diagonal, which is the center of the tile. The lighting is carried entirely by vertex colors - no shader.

### `add_tile`, `add_column`, `add_wall` and `add_walls`

`add_wall` divides the distance by `TILE`: the 12-unit wall gives 12 columns. `add_column` stacks three tiles, at heights 0, 1 and 2. `add_tile` builds a 1-unit wall quad at the floor and lifts its corners.

### `add_floor_tile`, `add_floor` and `build_room`

One loop covers the grid: tile `i` is in column `i % cols` and row `i / cols`. With 12 columns, tile 25 is column 1, row 2.

### `mesh_release`

The helper from `0x40` that keeps `UnloadMesh` away from our static arrays.

### `fill_vertex` and `upload`

Deinterleave position, UV and color, then upload. The color array is what the default shader multiplies.

### `rebuild`

Free the old GPU mesh before uploading the new one - the leak lesson from `0x42`.

### `update`

Camera keys, and `L` cycles modes and rebuilds.

## Under the hood

- **Vertex vs pixel lighting.** Per-vertex light is interpolated across the triangle, so a gradient within one quad is smooth but a small bright spot inside a large quad cannot be represented. Per-pixel lighting needs normals and a shader.
- **Lightmaps.** Store light per texel in a second texture, sampled with UV2 - much finer detail than vertices, at the cost of a second UV set and a shader.
- **Forward vs deferred.** Forward shades each object with all lights; deferred writes normals and depth first, then lights the screen once. Modern engines use both, plus shadow maps.
- **Attenuation curves.** Inverse-square is physical, linear is tunable, and artists often author a curve. Banding is a style choice on top.
- **sRGB and gamma.** Multiplying sRGB-encoded channels by a light factor is not the same as lightening in linear space; the difference is subtle at mid levels and worth knowing (`0x43`).
- **Fake contrast.** DOOM brightened north/south walls and darkened east/west ones so corners read; a trick worth remembering.
- **Dynamic lights.** Add a colored contribution from moving lights on top of the sector base - a simple additive model.
- **Normals.** With the face normals from `0x40`, a dot product with the light direction gives proper diffuse instead of pure distance.
- **Baked vs realtime.** Static sectors bake; torches, muzzle flashes and the player's light are realtime. Most games combine both.

## Testing

`make test` runs `tests/light_test.c` against the real `light.c`:

- attenuation at zero, mid and extreme distances, and clamping for negative distance
- applying full, zero and half levels, with alpha preserved
- two points on opposite walls get 195 and 75, and land in different bands
- banding at 0 and 255 with 16 bands, a single band, more than 256 bands, and monotonicity
- mixing at both ends and the midpoint

The clamp tests are the ones that catch a missing bounds check before an unsigned cast.

## Common Mistakes

- **Casting a negative or over-255 float to `unsigned char`.** Undefined behavior; clamp first.
- **Forgetting alpha.** `light_apply` keeps it.
- **Banding with `bands = 0` or more than 256.** Divide by zero; guard both ends.
- **Lighting only the corners of a big wall.** The middle never sees the light. Cut the wall into tiles.
- **Treating level as a multiplier directly.** It is `0..255`, scale to `0..1`.
- **Assuming vertex light can show small highlights.** It cannot.
- **Ignoring gamma.** Colors shift.
- **Rebuilding the mesh every frame for a moving light.** Update the color buffer instead.
- **Unloading a mesh that is still drawn.** Order matters.

## Checkpoint

Before moving on, check that you can say yes to each line:

- In flat mode every wall has the same brightness.
- In distance mode the walls near the yellow sphere are bright, and the far corner is dark.
- In banded mode you see square steps, not a smooth ramp.
- You can compute the level 9 units from the light: `255 - 9 * 20 = 75`.

## Exercises

1. Move the light with the mouse and update only the color buffer with `UpdateMeshBuffer`.
2. Add a colored light and additively blend it with the sector base.
3. Use the face normals for a diffuse term instead of pure distance.
4. Implement a lightmap with a second UV set and a shader.
5. Add fake contrast by wall orientation.
6. Fade a light over time with `light_mix`.
7. Compare 4, 16 and 64 bands visually.
8. Bake the light into the texture instead of vertex colors.

## Answers

1. Move `LIGHT_POS` into a variable, refill `colors`, and call `UpdateMeshBuffer(gpu, 3, colors, cpu.vcount * 4, 0)`. Buffer 3 holds the vertex colors.
2. Compute each channel separately and add with a clamp at 255. A red light adds only to `r`.
3. Multiply the level by `max(dot(normal, direction to the light), 0)`. A wall edge-on to the light becomes dark even when it is close.
4. Give every tile its own small rectangle in a second texture, store its corners in `texcoords2`, and multiply the two samples in the shader.
5. Subtract 16 levels from walls whose normal points along x. Corners then show without any light.
6. Call `light_mix(from, to, elapsed / duration)` each frame. Halfway from 200 to 100 it gives 150.
7. With 4 bands the step is 64, with 16 it is 16, and with 64 it is 4, which looks nearly smooth.
8. Multiply the texels by the light while building the image. Every tile then needs its own texture area, which is what a lightmap avoids.

## What you learned

- Lighting can be faked with a base level, distance attenuation and a colormap.
- Attenuation is a clamped linear ramp; applying light is a per-channel multiply with alpha preserved.
- Banding quantizes levels for a stylized, cheap look.
- Vertex colors carry per-vertex light through the existing shader.
- Real lighting needs normals, light data and a shader; lightmaps sit between.
- Clamping before casting is required everywhere.

## Next

[Lesson 0x45 - Billboards and Sorting](chapter-0x45-billboards-and-sorting.md): sprites in a 3D world, drawn in the right order.
