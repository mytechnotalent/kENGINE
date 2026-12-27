# Lesson 0x41 - 3D Quads

> **Before you start:** [Lesson 0x40 - Mesh Basics](chapter-0x40-mesh-basics.md)
>
> **Goal:** the wall and floor primitive. Build a quad from four corners and four texture coordinates, generate walls from floor segments, floors from rectangles, and assemble a textured room you can walk through.
>
> **Files:** [`lessons/0x41-3d-quads/`](../lessons/0x41-3d-quads/)

Controls: `WASD` move, arrow keys look, `Esc` exits.

By the end you will be able to explain why quads are the workhorse of a sector engine, how winding decides which side is visible, how UVs tile a texture across a wall, and how a room becomes a handful of quads in one mesh.

## What you need

- Lesson `0x40` finished
- `clang-format` for the format check

## Why quads

Most 3D geometry is triangles, but most *level* geometry is naturally quads:

- a **wall** between two floor points, from floor to ceiling
- a **floor** or **ceiling** tile
- a **sprite** facing the camera (`0x1F`)
- a **decal** on a surface

A quad is four corners with a texture coordinate each, split into two triangles. In a sector engine like DOOM, a wall is exactly this: a line segment with a height, textured between its vertical edges, and a floor is a flat polygon.

```
wall quad:

  a_top ---- b_top
    |          |
    |          |   height
    |          |
  a_bot ---- b_bot
      length
```

## Corners, UVs and winding

```c
typedef struct {
  Vector3 corners[4]; // Counter-clockwise from the front.
  Vector2 uvs[4];     // Matching texture coordinates.
} quad_t;
```

The corner order matters twice:

- **Winding** decides the front face and therefore what backface culling keeps (`0x40`). The normal is the cross product of two edges, so reversing the order flips it.
- **UV correspondence** decides how the texture maps: corner `k` gets `uvs[k]`. Swap two UVs and the texture twists.

For a wall from `a` to `b`, the order bottom-a, bottom-b, top-b, top-a gives a normal pointing to the *right* of the `a -> b` direction. That is the rule the room builder relies on.

## The wall normal

```
e1 = b_bot - a_bot      (along the wall)
e2 = b_top - a_bot      (along and up)
n  = normalize(cross(e1, e2))
```

With `a = (0,0)` and `b = (1,0)` (east), `e1 = (1,0,0)`, `e2 = (1,h,0)`, and the cross is `(0, 0, h)` - pointing +z. In y-down map coordinates, +z is south, which is the right-hand side of an eastern wall. Walking a room's perimeter clockwise on screen (top wall left-to-right, right wall top-to-bottom, bottom right-to-left, left bottom-to-top) therefore puts every normal *inward*, where the camera is.

Get the order wrong and the walls vanish under culling - you are looking at their backs.

## Floors

A floor rectangle on the xz plane at height `y`, with corners:

```
(x, y, z) -> (x, y, z+h) -> (x+w, y, z+h) -> (x+w, y, z)
```

The cross product of the first two edges points +y - the floor faces up. Reverse the order and it faces down, invisible from above.

## UVs and tiling

A texture repeats when coordinates exceed 1, if the sampler's wrap mode is repeat (raylib's default). So:

```
u = length / tex_scale
v = height / tex_scale
```

`tex_scale` is world units per texture repeat. With a 64-pixel checker at `tex_scale = 2`, a 4-unit wall shows two repeats across and one and a half up. This is how a small texture covers a big surface, and it is why texture resolution and world scale matter together.

```
uvs: (0,0) (len,0)     top edge
     (0,v) (len,v)     bottom edge
```

`v` grows *downward*. raylib uploads the top row of an image first, so `v = 0` is the top of the picture. A 3-unit wall at `tex_scale = 2` has `v = 0` along its top edge and `v = 1.5` along the floor. Swap the two and bricks look fine, but a poster hangs upside down.

The floor maps the rectangle's width and height to u and v.

## The room

A 12x9 room, 3 units tall:

- one floor quad
- four wall quads

Five quads = 20 vertices, 30 indices, 10 triangles. Small, and yet it is a walkable textured room. The demo merges them into one mesh and uploads it once, exactly as `0x40` uploaded a cube.

The walls and floor do **not** share vertices: each quad has its own corners and UVs. Sharing would force common UVs and normals, and a floor corner has a different texture coordinate than the wall corner above it. Duplicated vertices are normal in a mesh - the vertex is the unique combination of attributes.

## Texturing the mesh

The upload fills raylib's `texcoords` array from our `vertex_t`, and the material's diffuse texture is set:

```c
material = LoadMaterialDefault();
SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, tex);
```

raylib's default shader samples `texture0` at the interpolated UV and multiplies by the vertex color. The checker texture makes the tiling and seams visible at a glance.

## The camera

`cam_view` from `0x1D` looks around; `cam_move` walks. The position is clamped inside the room so the walls always surround you. A reference cube in the middle gives depth cues.

## New words

| Word | Meaning |
| --- | --- |
| quad | four-cornered polygon, two triangles |
| wall segment | a floor line with height, textured as a quad |
| UV | texture coordinate per corner |
| tiling | repeating a texture by UV beyond 1 |
| tex_scale | world units per texture repeat |
| texel density | texture pixels per world unit |
| winding | corner order establishing the front side |
| inward normal | facing the room's interior |
| seam | visible discontinuity between surfaces |
| merge | combining quads into one mesh |

## The code

```
src/
  main.c      <- entry point
  game.c      <- room mesh, texture and camera
  game.h
  quad.c      <- wall, floor and normal
  quad.h
  mesh.c      <- CPU mesh builder, reused from 0x40
  mesh.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  quad_test.c <- wall corners, normal, UVs, floor, degenerate
```

`mesh.c/.h` and `camera3d.c/.h` are identical to Lessons `0x40` and `0x1D` and are not repeated here.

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
// src/quad.h
#ifndef QUAD_H
#define QUAD_H

#include "raylib.h"

/**
 * @brief A quad with corners and matching texture coordinates
 */
typedef struct {
  Vector3 corners[4]; // Corners, counter-clockwise from the front.
  Vector2 uvs[4];     // Texture coordinates per corner.
} quad_t;

/**
 * @brief A vertical wall between two floor points
 *
 * The normal points to the right of the a-to-b direction, so walking a
 * room's perimeter clockwise (in y-down coordinates) faces the walls inward.
 *
 * @param a first floor point
 * @param b second floor point
 * @param height wall height
 * @param tex_scale world units per texture repeat
 * @return wall quad
 */
quad_t quad_wall(Vector2 a, Vector2 b, float height, float tex_scale);

/**
 * @brief A horizontal floor rectangle
 *
 * @param r rectangle on the xz plane
 * @param y height
 * @param tex_scale world units per texture repeat
 * @return floor quad facing up
 */
quad_t quad_floor(Rectangle r, float y, float tex_scale);

/**
 * @brief Unit normal from the first three corners
 *
 * @param q quad
 * @return normal, zero when degenerate
 */
Vector3 quad_normal(const quad_t *q);

#endif // QUAD_H
```

```c
// src/quad.c
#include "quad.h"
#include "raymath.h"

/**
 * @brief Fill the wall corners
 *
 * @param c corners
 * @param a first floor point
 * @param b second floor point
 * @param h height
 * @return none
 */
static void wall_corners(Vector3 *c, Vector2 a, Vector2 b, float h) {
  c[0] = (Vector3){a.x, 0, a.y}, c[1] = (Vector3){b.x, 0, b.y};
  c[2] = (Vector3){b.x, h, b.y}, c[3] = (Vector3){a.x, h, a.y};
}

/**
 * @brief Fill the wall texture coordinates
 *
 * @param uv coordinates
 * @param len horizontal repeats
 * @param v vertical repeats
 * @return none
 */
static void wall_uvs(Vector2 *uv, float len, float v) {
  uv[0] = (Vector2){0, v}, uv[1] = (Vector2){len, v};
  uv[2] = (Vector2){len, 0}, uv[3] = (Vector2){0, 0};
}

quad_t quad_wall(Vector2 a, Vector2 b, float height, float tex_scale) {
  quad_t q;
  wall_corners(q.corners, a, b, height);
  wall_uvs(q.uvs, Vector2Distance(a, b) / tex_scale, height / tex_scale);
  return q;
}

/**
 * @brief Fill the floor corners, counter-clockwise seen from above
 *
 * @param c corners
 * @param r rectangle
 * @param y height
 * @return none
 */
static void floor_corners(Vector3 *c, Rectangle r, float y) {
  c[0] = (Vector3){r.x, y, r.y}, c[1] = (Vector3){r.x, y, r.y + r.height};
  c[2] = (Vector3){r.x + r.width, y, r.y + r.height};
  c[3] = (Vector3){r.x + r.width, y, r.y};
}

/**
 * @brief Fill the floor texture coordinates
 *
 * @param uv coordinates
 * @param r rectangle
 * @param tex_scale world units per repeat
 * @return none
 */
static void floor_uvs(Vector2 *uv, Rectangle r, float tex_scale) {
  float u = r.width / tex_scale, v = r.height / tex_scale;
  uv[0] = (Vector2){0, 0}, uv[1] = (Vector2){0, v};
  uv[2] = (Vector2){u, v}, uv[3] = (Vector2){u, 0};
}

quad_t quad_floor(Rectangle r, float y, float tex_scale) {
  quad_t q;
  floor_corners(q.corners, r, y);
  floor_uvs(q.uvs, r, tex_scale);
  return q;
}

Vector3 quad_normal(const quad_t *q) {
  Vector3 e1 = Vector3Subtract(q->corners[1], q->corners[0]);
  Vector3 e2 = Vector3Subtract(q->corners[2], q->corners[0]);
  Vector3 n = Vector3CrossProduct(e1, e2);
  float len = Vector3Length(n);
  return len > 0.0001f ? Vector3Scale(n, 1.0f / len) : (Vector3){0};
}
```

```c
// src/game.c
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
```

## Build and run

```sh
cd lessons/0x41-3d-quads
make run
```

Walk around the room with `WASD` and look with the arrows. The checker shows the tiling scale and any seams.

## Line by line

### `wall_corners`

The four corners of a wall: two bottom, two top, in the order that makes the normal point to the right of `a -> b`.

### `wall_uvs`

u runs from 0 to the wall length in texture repeats. v runs from 0 at the top edge to the height in repeats at the floor, because `v = 0` is the top row of an image. Every corner gets its matching coordinate.

### `quad_wall`

Fill corners, fill UVs from the segment length and height divided by the texture scale, return. Five lines, no allocation.

### `floor_corners`

Counter-clockwise seen from above, so the cross product points up. The order matters exactly as for walls.

### `floor_uvs`

The rectangle's dimensions in repeats. A floor and a wall of the same world size show the same texel density.

### `quad_floor`

Corners plus UVs at a height. The ceiling would be the same quad with reversed order and a different y.

### `quad_normal`

Two edges from the first corner, cross product, normalize with a degenerate guard. This single function is how winding becomes visible.

### `add_quad`

Four vertices with their UVs, then two triangles `(a,b,d)` and `(a,d,e)` - the quad's diagonal is `a-d`. Both triangles inherit the quad's winding.

### `add_wall` and `add_walls`

One wall per segment, in clockwise perimeter order so all normals face inward.

### `build_room`

Initialize, add the floor, add the walls. The room is one CPU mesh.

### `fill_vertex` and `upload`

Deinterleave into raylib's arrays, fill the Mesh by field name, upload - the same pattern as `0x40`, now with meaningful UVs.

### `make_checker`

`GenImageChecked` makes an 8x8 checker in a 64x64 image, uploaded as a texture. Its contrast exposes UV scale and seams.

### `update_camera`

Turn from the arrows, move from WASD, clamp the position inside the room. The clamp is what keeps the camera from walking through the walls - a simple version of `0x1E`'s collision.

### `mesh_release`

The same helper as in `0x40`: clear the pointers to our static arrays in a copy of the struct, then let `UnloadMesh` free the GPU buffers.

### `draw_world`

`BeginMode3D`, `DrawMesh` with an identity model matrix, a reference cube, `EndMode3D`. The material supplies the texture.

## Under the hood

- **Tiling and wrap.** UVs beyond 1 repeat because the sampler wraps (`TEXTURE_WRAP_REPEAT` is raylib's default). Clamp mode would smear the edge instead.
- **Texel density.** `tex_scale` ties texture size to world size. Mismatched densities between walls and floors look wrong.
- **Seams.** Two adjacent quads have independent UVs, so a texture can misalign at the corner unless the UVs are chosen from world coordinates consistently. Our walls start each face at u=0, which can create a visible seam at corners.
- **Sector walls.** DOOM stores walls as linedefs with upper, middle and lower textures for different floor and ceiling heights - richer than a single quad but the same idea.
- **Floor orientation.** Floors and ceilings differ only in winding and height; ceilings often need a different texture rotation.
- **Culling.** Inward normals are required; without culling you would not notice, which is why the toggle in `0x40` is a debugging tool.
- **Merging and dedup.** The room is five quads with duplicated corners. A real builder merges by attribute combination, trading memory for a more complex pipeline.
- **Lightmaps.** A second UV set maps into a light texture; the struct is the same, one more attribute.
- **Billboards and decals.** The same quad structure is used for sprites (`0x1F`) and wall decals, with different placement rules.
- **Scaling up.** A level could be thousands of quads: batch them by texture, cull by sector, and stream them. The primitive stays this one.

## Testing

`make test` runs `tests/quad_test.c` against the real `quad.c`:

- wall corners sit at the floor line and the wall height
- a wall along +x has a +z normal
- UVs scale with length, height and texture scale, and the top edge has `v = 0`
- a floor faces up and covers its rectangle with the right UV span
- a zero-length wall has a zero normal

The normal tests pin the winding convention; the UV test pins the tiling math.

## Common mistakes

- **Wrong corner order.** The wall faces outward and vanishes under culling.
- **Wrong UV correspondence.** The texture is mirrored or twisted.
- **`v = 0` at the floor.** The picture hangs upside down. A checker hides this, so test with a texture that has an obvious top.
- **Forgetting to divide by the texture scale.** The texture stretches over the whole wall.
- **Floor wound downward.** Invisible from above.
- **Sharing vertices between wall and floor.** Broken UVs and normals.
- **Not clamping the camera.** You walk through the wall.
- **Non-repeat texture wrap.** UVs above 1 smear.
- **Mismatched texel density.** Walls and floors look like different games.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The right arrow turns the view right and the up arrow looks up.
- Each wall shows 1.5 checker textures from floor to top (3 units at 2 units per repeat).
- Reverse the two points of one `add_wall` call: that wall disappears, because you now look at its back.
- `make test` passes, including the check that `v = 0` lies on the top edge.

## Exercises

1. Add a ceiling quad with a different texture.
2. Build an L-shaped room from two rectangles.
3. Add a texture scale slider.
4. Create pillars as four-wall boxes.
5. Add a second texture and use raylib's texture atlas.
6. Compute UVs from world coordinates so corners align seamlessly.
7. Add a wall decal quad offset from a wall.
8. Build a level from the Tiled map in `0x1B`.

## Answers

1. Take `quad_floor` at `y = WALL_H` and reverse the order of its corners and UVs, so the normal points down into the room. A different texture needs a second mesh and material.
2. Use rectangles that touch, add both floors, and leave out the wall pieces on the shared edge. An L has six walls.
3. Keep the scale in a variable, change it with two keys, and rebuild the mesh. Scale 1 gives 12 repeats on the 12-unit wall, scale 4 gives 3.
4. A pillar is `add_walls` with the direction reversed, so the normals point outward.
5. Remap each UV into its cell first. An atlas cell cannot tile with the repeat mode, so cut walls into one-repeat quads or do the wrapping in a shader.
6. Use the position divided by the texture scale. Lesson `0x42` does exactly this.
7. Build the small quad on the wall and add its normal times 0.01 to every corner, so the depth test does not flicker between the two surfaces.
8. For each solid cell, add one wall for every neighbor that is open. Lesson `0x62` builds that generator.

## What you learned

- A quad is four corners plus four UVs, split into two triangles.
- Walls are floor segments with height; floors are rectangles at a height.
- Winding decides the normal and therefore visibility under culling.
- UVs tile a texture by world size divided by a texture scale.
- A room is a handful of quads merged into one mesh.
- Quads do not share vertices across faces because attributes differ.
- The same primitive covers walls, floors, ceilings, sprites and decals.

## Next

[Lesson 0x42 - UV Mapping](chapter-0x42-uv-mapping.md): projecting textures onto surfaces and keeping texel density consistent.
