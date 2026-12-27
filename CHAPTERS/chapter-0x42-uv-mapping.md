# Lesson 0x42 - UV Mapping

> **Before you start:** [Lesson 0x41 - 3D Quads](chapter-0x41-3d-quads.md)
>
> **Goal:** put textures on surfaces correctly. Compare per-face UVs with world-space planar projection, choose a projection by the dominant normal axis, remap tiling coordinates into an atlas cell, and reason about texel density.
>
> **Files:** [`lessons/0x42-uv-mapping/`](../lessons/0x42-uv-mapping/)

Controls: `WASD` move, arrows look, `U` toggles face/world mapping, `Esc` exits.

By the end you will be able to explain what a UV coordinate is, why world projection has no seams but can stretch, how triplanar mapping fixes stretching, what texel density means and why it must be consistent, and how wrap modes affect negative coordinates.

## What you need

- Lesson `0x41` finished
- `clang-format` for the format check

## UV coordinates

Every vertex carries a texture coordinate `(u, v)`, conventionally in `0..1` where `(0,0)` is one corner of the texture and `(1,1)` the opposite. The GPU interpolates UVs across the triangle and samples the texture at each pixel.

Values outside `0..1` depend on the sampler's **wrap mode**:

- **repeat:** tiling - `1.5` samples the same texel as `0.5` (`0x41` relies on this)
- **clamp:** the edge texel is stretched
- **mirror:** alternating flipped copies

Good mapping has three properties: no seams where surfaces meet, uniform texel density, and minimal stretching.

## Two ways to assign UVs

**Per-face (authored):** each quad carries its own UVs, typically `0..1` per face. Artists control exactly where each texture goes, and atlases pack many faces.

**World-space (projected):** compute UVs from the vertex position:

```c
uv = (p.x / scale, p.z / scale);    // top-down floor projection
uv = (p.x / scale, -p.y / scale);   // wall facing z
```

The minus sign is there because `v` grows downward while `y` grows upward. At height 0 the wall has `v = 0`, and at height 2 with scale 2 it has `v = -1`: one full picture further *up*, which repeat mode wraps correctly.

Adjacent surfaces that share a world position *and the same projection* get the same UV, so the texture is continuous across them without extra work. Two pieces of one wall qualify. Two walls that meet at a corner do not: one takes `u` from `x` and the other from `z`, so the texture may or may not line up there.

The catch: a projection ignores one axis. A top-down projection on a vertical wall collapses it to a line - infinite stretching. That is why the projection must be chosen per surface, usually by the dominant axis of the normal:

```c
if (|n.y| > 0.5)      project xz   // floors, ceilings
else if (|n.x| > 0.5) project zy   // walls facing x
else                 project xy   // walls facing z
```

Each face gets the projection that sees it most directly, so stretching is bounded by the angle between the face and the projection plane (45 degrees worst case, giving a factor of 1.41).

## Triplanar mapping

A shader can do better: sample the texture three times, once per projection, and blend by the normal:

```
color = texture(tex, p.zy) * |n.x|
      + texture(tex, p.xz) * |n.y|
      + texture(tex, p.xy) * |n.z|;
```

No stretching anywhere and no seams, at the cost of three texture samples. This is the standard for terrain and arbitrary meshes, and it is a shader exercise.

## Texel density

**Texel density** is texture pixels per world unit:

```
density = texture_px / world_units_per_repeat
```

A 64-pixel texture repeating every 2 units is 32 px/unit. If a wall uses 1 repeat per 2 units and a floor 1 repeat per 4 units, the floor looks half as detailed - a visible inconsistency. Matching density across all surfaces makes a level look coherent, and it is a number you can compute and display.

Density is also how you choose texture resolution: a 256-pixel wall texture on a 3-unit wall is ~85 px/unit; a 64-pixel one is ~21.

## Atlas cells

A tiling UV of any range can be remapped into one cell of an atlas:

```c
Vector2 uv_atlas(Vector2 uv, Rectangle cell) {
  float x = uv.x - floorf(uv.x), y = uv.y - floorf(uv.y);
  return (Vector2){cell.x + x * cell.width, cell.y + y * cell.height};
}
```

`uv - floorf(uv)` is `fract`, giving `0..1` for any input including negatives (`-0.25` becomes `0.75`). Multiply by the cell size and offset by its origin.

In practice you inset by half a texel (or use the padding from `0x2E`) so bilinear sampling at the cell edge does not blend in the neighboring glyph.

## The demo

The same room as `0x41`, with the checker texture, but every wall is built from two quads. The cut is at 30% of the wall's length, the way a level builder cuts a wall where a door or a new sector begins:

- **Face mapping:** each piece starts its texture at `u = 0`. The first piece of the 12-unit wall is 3.6 units long, which is 1.8 repeats or 14.4 checks. The second piece starts again at check 0, so the last check is cut off: a seam in the middle of a flat wall.
- **World mapping:** UVs come from the world position. Both pieces compute 1.8 at the cut, check 14.4 continues, and the seam vanishes.

World mapping has its own costs. A wall at an angle to the projection stretches. At two corners of this room, `(0, 0)` and `(12, 9)`, two checks of the same color meet and look like one wide check, because `u` switches from `x` to `z`. And on the walls you see while looking toward +z or -x, `u` grows to your left, so text in a texture would read backwards.

Press `U` to switch and watch the trade-off. The HUD shows the mode and the texel density.

## New words

| Word | Meaning |
| --- | --- |
| UV | per-vertex texture coordinate |
| texture space | normalized coordinate system of the texture |
| wrap mode | repeat, clamp or mirror outside 0..1 |
| planar projection | UV from two world axes |
| triplanar | three projections blended by the normal |
| dominant axis | largest component of the normal |
| texel density | texture pixels per world unit |
| seam | visible discontinuity between surfaces |
| stretching | texels distorted by projection angle |
| atlas cell | sub-rectangle of a texture |
| fract | fractional part, for tiling |
| perspective-correct | interpolation done in clip space |

## The code

```
src/
  main.c      <- entry point
  game.c      <- room, mapping modes and camera
  game.h
  uv.c        <- projections, atlas and density
  uv.h
  mesh.c      <- mesh builder, reused from 0x40
  mesh.h
  quad.c      <- wall and floor quads, reused from 0x41
  quad.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  uv_test.c   <- xz, xy/zy, atlas, density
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
// src/uv.h
#ifndef UV_H
#define UV_H

#include "raylib.h"

/**
 * @brief Project a world point onto the xz plane
 *
 * @param p world point
 * @param scale world units per texture repeat
 * @return texture coordinate
 */
Vector2 uv_world_xz(Vector3 p, float scale);

/**
 * @brief Project a world point onto the xy plane, v growing downward
 *
 * @param p world point
 * @param scale world units per texture repeat
 * @return texture coordinate
 */
Vector2 uv_world_xy(Vector3 p, float scale);

/**
 * @brief Project a world point onto the zy plane, v growing downward
 *
 * @param p world point
 * @param scale world units per texture repeat
 * @return texture coordinate
 */
Vector2 uv_world_zy(Vector3 p, float scale);

/**
 * @brief Remap a tiling UV into one atlas cell
 *
 * @param uv tiling coordinate, any range
 * @param cell cell rectangle inside the atlas
 * @return texture coordinate inside the cell
 */
Vector2 uv_atlas(Vector2 uv, Rectangle cell);

/**
 * @brief Texture pixels per world unit
 *
 * @param texture_px texture size in pixels
 * @param scale world units per texture repeat
 * @return texels per world unit
 */
float uv_density(float texture_px, float scale);

#endif // UV_H
```

```c
// src/uv.c
#include "uv.h"
#include <math.h>

Vector2 uv_world_xz(Vector3 p, float scale) {
  return (Vector2){p.x / scale, p.z / scale};
}

Vector2 uv_world_xy(Vector3 p, float scale) {
  return (Vector2){p.x / scale, -p.y / scale};
}

Vector2 uv_world_zy(Vector3 p, float scale) {
  return (Vector2){p.z / scale, -p.y / scale};
}

Vector2 uv_atlas(Vector2 uv, Rectangle cell) {
  float x = uv.x - floorf(uv.x), y = uv.y - floorf(uv.y);
  return (Vector2){cell.x + x * cell.width, cell.y + y * cell.height};
}

float uv_density(float texture_px, float scale) { return texture_px / scale; }
```

```c
// src/game.c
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
```

## Build and run

```sh
cd lessons/0x42-uv-mapping
make run
```

Look at a wall about a third of the way along. In face mode the checker is cut there. Press `U`: in world mode it runs straight through.

## Line by line

### `uv_world_xz`

Divide the two chosen components by the world scale. The third is ignored - that is the projection. `scale` is world units per repeat, so bigger scale means smaller texels.

### `uv_world_xy` and `uv_world_zy`

The same projection for walls facing z and x, with the height negated so that pictures stand upright. Together with xz they cover all three dominant axes.

### `uv_atlas`

`uv - floorf(uv)` is `fract`: `0..1` for any input, including negatives. Multiply into the cell and offset. This is exactly the glyph-into-atlas mapping from `0x2E`.

### `uv_density`

Pixels per unit - a division. The HUD shows it to make the concept visible.

### `project_uv`

Dominant axis of the normal chooses the projection. Face mode ignores the position and uses the quad's own UVs.

### `add_corner` and `add_quad`

One vertex per corner with the chosen UV, then two triangles. The mesh code from `0x40` handles the rest.

### `add_piece`, `add_wall` and `add_walls`

`add_wall` finds the cut with `Vector2Lerp`, which walks the given fraction from `a` to `b`: from `(0, 0)` to `(12, 0)` at 0.3 it returns `(3.6, 0)`. Two `add_piece` calls build the two quads. The perimeter order is the same as in `0x41`, so normals face inward.

### `build_room`

The floor plus four walls, all in one CPU mesh.

### `fill_vertex` and `upload`

Deinterleave and upload, with the UVs now carrying projection results instead of per-face values.

### `mesh_release`

The helper from `0x40`. It hides our static arrays from `UnloadMesh`, which would otherwise try to `free` them.

### `rebuild`

Unload the GPU mesh before uploading a new one - the old VAO/VBOs must be freed, or every toggle leaks GPU memory.

### `update`

Camera keys, and `U` rebuilds on toggle. Rebuilding nine quads takes far less than a millisecond; in a big level you would update only the UV buffer.

## Under the hood

- **Continuity vs stretching.** World projection is continuous between surfaces that share a projection, but stretches where the surface is parallel to the projection axis. Per-face mapping never stretches but seams at every face boundary. Triplanar blending in a shader gets both at the cost of three samples.
- **Texel density and mipmaps.** A consistent density keeps the mip level consistent across surfaces; mismatched density makes one wall shimmer while another is crisp.
- **Anisotropy and filtering.** Grazing angles to a wall stretch texels along one axis; anisotropic filtering compensates (`0x07`).
- **Atlas bleeding.** Sampling near a cell edge blends with neighbors; padding or half-texel insets prevent it (`0x2E`).
- **Lightmaps and second UV sets.** Lighting needs a non-overlapping UV layout, often a second set - the same struct with one more attribute.
- **Unwrapping.** Artists cut seams and unfold a model into a flat UV layout in Blender; projection is the procedural alternative for generated geometry.
- **Model formats.** glTF, OBJ and FBX store per-vertex UVs; the same data we generate here.
- **Mirror and clamp.** Negative UVs under repeat are fine (fract), but clamp would smear; mirror helps symmetric textures.
- **Perspective correctness.** The GPU interpolates `u/w`, `v/w` and `1/w` linearly in screen space and divides per pixel, so textures do not swim on large triangles.
- **Scale invariance.** World UVs are stable as geometry moves or merges; per-face UVs must be updated when vertices change.

## Testing

`make test` runs `tests/uv_test.c` against the real `uv.c`:

- the xz projection ignores height and divides by scale
- xy and zy ignore their remaining axis, and `v` falls as height rises
- a tiling UV remaps into an atlas cell, with negative inputs
- density is texture pixels per world unit

The atlas test pins the `fract` behavior for negatives, the easiest place for a wrap bug.

## Common mistakes

- **Projecting a wall with a floor projection.** Infinite stretching.
- **Forgetting the texture scale.** The whole texture covers one face.
- **Inconsistent density between surfaces.** One area looks blurrier.
- **Seams from per-face UVs on continuous surfaces.** Use world projection or align the UV origins.
- **Sampling at atlas edges without padding.** Bleeding.
- **Clamping instead of repeating with UVs beyond 1.** Smears.
- **Not freeing the old mesh on rebuild.** GPU leaks.
- **Assuming UVs are in 0..1.** With tiling they are not.

## Checkpoint

Before moving on, check that you can say yes to each line:

- In face mode you can point at the cut in each wall; in world mode it is gone.
- You can explain why the cut on the 12-unit wall falls at check 14.4 (3.6 units / 2 units per repeat * 8 checks).
- The HUD shows 32 texels per unit, which is 64 / 2.
- `U` can be pressed many times without an error, and `Esc` exits cleanly.

## Exercises

1. Implement triplanar sampling in a fragment shader.
2. Add a density slider and show both walls and floors at matching density.
3. Align per-face UVs to world coordinates so corners match.
4. Build UVs for a sloped surface and compare projections.
5. Add a second texture as an atlas and use `uv_atlas`.
6. Add an inset of half a texel to the atlas mapping.
7. Load a glTF model and inspect its UVs.
8. Compare repeat, clamp and mirror modes visually.

## Answers

1. Pass the world position to the fragment shader, sample with `p.zy`, `p.xz` and `p.xy`, weight by `abs(normal)`, and divide by the sum of the weights.
2. Change `TEX_SCALE` into a variable and rebuild. `uv_density(64, 1)` is 64 and `uv_density(64, 4)` is 16.
3. Give `quad_wall` a starting `u`, and pass the end of one piece as the start of the next: 1.8 for the second piece of the long wall.
4. For a 45 degree slope the projected length is 0.707 of the real length, so the texture stretches by 1.41. A per-face UV from the real length does not stretch.
5. Call `uv_atlas(uv, (Rectangle){0.5f, 0, 0.5f, 1})` to use the right half. Because `fract` runs per vertex, each quad must stay inside one repeat.
6. Shrink the cell by half a texel per side: add `0.5 / 64` to `x` and `y` and subtract `1.0 / 64` from the width and height.
7. Load it with `LoadModel` and print `model.meshes[0].texcoords[0..7]`.
8. Use `SetTextureWrap(tex, TEXTURE_WRAP_CLAMP)` and compare: clamp smears the edge row, mirror flips every second copy.

## What you learned

- UVs are per-vertex texture coordinates; values beyond 0..1 tile according to the wrap mode.
- World-space projection derives UVs from position, giving continuity between pieces that share a projection.
- The dominant normal axis picks the projection; triplanar blends all three in a shader.
- Texel density is texture pixels per world unit and should be consistent.
- Atlas remapping uses `fract` plus a cell rectangle, with insets to avoid bleeding.
- Per-face mapping avoids stretching but seams; world mapping avoids seams within a plane but can stretch or mirror.
- Rebuilding GPU meshes requires freeing the old ones.

## Next

[Lesson 0x43 - Texture Sampling](chapter-0x43-texture-sampling.md): filtering, mipmaps, wrapping and anisotropy up close.
