# Lesson 0x40 - Mesh Basics

> **Before you start:** [Lesson 0x3F - Part II Review](chapter-0x3F-part-ii-review.md)
>
> **Goal:** the first lesson of Part III. Build our own 3D geometry on the CPU - vertices, indices, triangles, normals - upload it to the GPU and draw it. A cube is assembled from six quads and rendered with toggles for culling and wireframe so the winding order becomes visible.
>
> **Files:** [`lessons/0x40-mesh-basics/`](../lessons/0x40-mesh-basics/)

Controls: `C` toggles backface culling, `W` toggles wireframe, `Space` pauses the spin, `Esc` exits.

By the end you will be able to explain what a mesh is, why indexed triangles share vertices, what winding order means and how culling uses it, how a normal comes from a cross product, and what has to be true before a mesh can be drawn.

## What you need

- Lesson `0x3F` finished
- `clang-format` for the format check

## What a mesh is

A **mesh** is the geometry of a 3D object:

```
vertices:  positions (+ uv, color, normal)
indices:   which vertices make each triangle
topology:  triangles, strips, lines ...
```

The GPU draws triangles. Everything - cubes, characters, terrain - is triangles, usually with shared vertices referenced by index.

```
vertices:  v0 ---- v1
           |      / |
           |    /   |
           |  /     |
           v2 ---- v3

indices:   0 1 2   1 3 2     (two triangles, four vertices)
```

Six indices referencing four vertices - a quad - instead of six full vertices. Indices save memory and, more importantly, let the GPU's vertex cache reuse transformed vertices.

## Vertex attributes

Each vertex carries data per attribute:

- **position:** three floats
- **uv:** two floats for texture coordinates (`0x07`)
- **color:** four bytes
- **normal:** three floats for lighting (later lessons)

In memory these can be interleaved (`x y z u v r g b a n x n y n z` per vertex) or separate arrays per attribute. raylib's `Mesh` uses separate arrays. Ours stores a `vertex_t` struct - interleaved - and copies into the arrays before upload.

## Winding order

A triangle has no intrinsic front. By convention, the front is the side where its vertices appear **counter-clockwise**:

```
front view (CCW)          back view (CW)
     c                         c
    / \                       / \
   a---b  CCW                a---b  CW
```

The GPU computes the signed area of the projected triangle and discards one orientation when **backface culling** is enabled. Get the winding wrong and faces vanish when viewed from outside.

Press `C` in the demo: with culling on, any face wound the wrong way disappears. It is the fastest way to debug geometry.

## Normals

A **normal** is the unit vector perpendicular to a surface, used for lighting and collision. For a triangle `(a, b, c)`:

```
n = normalize(cross(b - a, c - a))
```

The cross product of two edges is perpendicular to both, and its length is the doubled area. Normalizing gives the unit normal. The order of the edges determines the direction - with CCW winding the normal points toward the viewer, consistent with the winding convention.

Degenerate triangles (collinear points) give a zero-length cross product. Normalizing that is a division by zero, so the guard returns a zero vector instead.

## The CPU mesh builder

```c
typedef struct {
  vertex_t verts[MESH_MAX_VERTS];
  unsigned short idx[MESH_MAX_IDX];
  int vcount, icount;
} mesh_t;
```

- `mesh_add_vertex` appends and returns the index, or -1 when full.
- `mesh_add_triangle` validates all three indices and the room for three more indices, then appends.
- `mesh_add_quad` adds four vertices with UV corners `(0,1) (1,1) (1,0) (0,0)` and two triangles `(a,b,c)` and `(a,c,d)`.
- `mesh_normal` computes the triangle normal with the degenerate guard.
- `mesh_triangles` is `icount / 3`.

Every write is bounded and validated - the same discipline as every container in the book.

## Uploading to raylib

```c
gpu = (Mesh){.vertexCount = cpu.vcount,
             .triangleCount = mesh_triangles(&cpu),
             .vertices = verts,
             .texcoords = uvs,
             .colors = colors,
             .indices = cpu.idx};
UploadMesh(&gpu, false);
```

Designated initializers matter here: `Mesh` has many fields in a fixed order, and filling the wrong slot (say, texcoords into normals) compiles and draws garbage. Name each field.

`UploadMesh` copies the data to the GPU, but raylib also keeps the pointers in the struct, and `UnloadMesh` calls `free` on every one of them. `free` is only allowed on memory that came from `malloc` (or raylib's `MemAlloc`). Our arrays are file-scope statics: they are part of the program itself, so freeing one stops the program with an error. The helper `mesh_release` receives its own copy of the struct, sets the array pointers to `NULL` in that copy, and then calls `UnloadMesh`. `free(NULL)` does nothing, so only the GPU buffers are released.

## The cube

Eight corners, six faces, each face four corners in outward-CCW order:

```
corners 0..7 of a unit cube
faces = {4,5,6,7}, {1,0,3,2}, {5,1,2,6}, {0,4,7,3}, {7,6,2,3}, {0,1,5,4}
```

Each face adds four vertices (its own copy, so each can have its own color and UV) and six indices. Total: 24 vertices, 36 indices, 12 triangles.

The face table is the winding order written as data. Reordering two entries flips a face, and culling reveals it.

## Drawing

```c
BeginMode3D(cam_view(&cam, 60.0f));
  DrawGrid(20, 1.0f);
  DrawMesh(gpu, material, MatrixMultiply(MatrixRotateY(angle), MatrixTranslate(0, 1, 0)));
EndMode3D();
```

`DrawMesh` submits the mesh with a material and a model transform. The camera matrices come from `BeginMode3D` (`0x1D`). `LoadMaterialDefault` gives raylib's default shader, which uses the vertex colors when present.

The `rlgl` functions `rlEnableWireMode`, `rlDisableWireMode`, `rlEnableBackfaceCulling` and `rlDisableBackfaceCulling` change the GPU state directly - a peek below raylib into the graphics layer.

## New words

| Word | Meaning |
| --- | --- |
| mesh | vertex and index data describing geometry |
| vertex | one point with its attributes |
| index | reference to a vertex |
| triangle | the primitive the GPU draws |
| winding | clockwise or counter-clockwise order |
| culling | discarding back-facing triangles |
| normal | unit vector perpendicular to a face |
| cross product | vector perpendicular to two others |
| attribute | per-vertex data like position or uv |
| VAO / VBO / EBO | vertex array, vertex buffer, index buffer objects |
| interleaved | attributes packed per vertex |
| upload | copying mesh data to the GPU |

## The code

```
src/
  main.c      <- entry point
  game.c      <- cube, toggles and drawing
  game.h
  mesh.c      <- vertices, triangles, quads and normals
  mesh.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  mesh_test.c <- empty, triangle, quad, invalid, degenerate, capacity
```

`camera3d.c/.h` are identical to Lesson `0x1D` and are not repeated here.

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
// src/mesh.h
#ifndef MESH_H
#define MESH_H

#include "raylib.h"
#include <stdbool.h>

// Maximum vertices and indices.
#define MESH_MAX_VERTS 1024
#define MESH_MAX_IDX 3072

/**
 * @brief One vertex
 */
typedef struct {
  Vector3 pos; // Position.
  Vector2 uv;  // Texture coordinate.
  Color color; // Vertex color.
} vertex_t;

/**
 * @brief CPU mesh being built
 */
typedef struct {
  vertex_t verts[MESH_MAX_VERTS];   // Vertices.
  unsigned short idx[MESH_MAX_IDX]; // Indices.
  int vcount;                       // Vertices used.
  int icount;                       // Indices used.
} mesh_t;

/**
 * @brief Empty the mesh
 *
 * @param m mesh
 * @return none
 */
void mesh_init(mesh_t *m);

/**
 * @brief Add one vertex
 *
 * @param m mesh
 * @param pos position
 * @param uv texture coordinate
 * @param color vertex color
 * @return new index, or -1 when full
 */
int mesh_add_vertex(mesh_t *m, Vector3 pos, Vector2 uv, Color color);

/**
 * @brief Add a triangle, counter-clockwise when seen from the front
 *
 * @param m mesh
 * @param a first index
 * @param b second index
 * @param c third index
 * @return false on invalid indices or a full buffer
 */
bool mesh_add_triangle(mesh_t *m, int a, int b, int c);

/**
 * @brief Add a quad as four vertices and two triangles
 *
 * @param m mesh
 * @param corners four corners, counter-clockwise: bottom-left first
 * @param color vertex color
 * @return false when full
 */
bool mesh_add_quad(mesh_t *m, const Vector3 corners[4], Color color);

/**
 * @brief Unit normal of one triangle
 *
 * @param m mesh
 * @param tri triangle index
 * @return normal, zero for a degenerate or invalid triangle
 */
Vector3 mesh_normal(const mesh_t *m, int tri);

/**
 * @brief Number of complete triangles
 *
 * @param m mesh
 * @return count
 */
int mesh_triangles(const mesh_t *m);

#endif // MESH_H
```

```c
// src/mesh.c
#include "mesh.h"
#include "raymath.h"

void mesh_init(mesh_t *m) {
  m->vcount = 0;
  m->icount = 0;
}

int mesh_add_vertex(mesh_t *m, Vector3 pos, Vector2 uv, Color color) {
  if (m->vcount >= MESH_MAX_VERTS)
    return -1;
  vertex_t *v = &m->verts[m->vcount];
  *v = (vertex_t){pos, uv, color};
  return m->vcount++;
}

/**
 * @brief Whether an index names an existing vertex
 *
 * @param m mesh
 * @param i index
 * @return true when valid
 */
static bool index_ok(const mesh_t *m, int i) { return i >= 0 && i < m->vcount; }

/**
 * @brief Whether a triangle can be added
 *
 * @param m mesh
 * @param a first index
 * @param b second index
 * @param c third index
 * @return true when indices exist and there is room
 */
static bool tri_ok(const mesh_t *m, int a, int b, int c) {
  return index_ok(m, a) && index_ok(m, b) && index_ok(m, c) &&
         m->icount + 3 <= MESH_MAX_IDX;
}

bool mesh_add_triangle(mesh_t *m, int a, int b, int c) {
  if (!tri_ok(m, a, b, c))
    return false;
  m->idx[m->icount] = (unsigned short)a,
  m->idx[m->icount + 1] = (unsigned short)b,
  m->idx[m->icount + 2] = (unsigned short)c, m->icount += 3;
  return true;
}

bool mesh_add_quad(mesh_t *m, const Vector3 corners[4], Color color) {
  int a = mesh_add_vertex(m, corners[0], (Vector2){0, 1}, color);
  int b = mesh_add_vertex(m, corners[1], (Vector2){1, 1}, color);
  int c = mesh_add_vertex(m, corners[2], (Vector2){1, 0}, color);
  int d = mesh_add_vertex(m, corners[3], (Vector2){0, 0}, color);
  return mesh_add_triangle(m, a, b, c) && mesh_add_triangle(m, a, c, d);
}

/**
 * @brief Position of one corner of a triangle
 *
 * @param m mesh
 * @param tri triangle
 * @param k corner 0..2
 * @return position
 */
static Vector3 corner(const mesh_t *m, int tri, int k) {
  return m->verts[m->idx[tri * 3 + k]].pos;
}

/**
 * @brief Unnormalized normal of one triangle
 *
 * @param m mesh
 * @param tri triangle
 * @return cross product of two edges
 */
static Vector3 tri_cross(const mesh_t *m, int tri) {
  Vector3 a = corner(m, tri, 0);
  return Vector3CrossProduct(Vector3Subtract(corner(m, tri, 1), a),
                             Vector3Subtract(corner(m, tri, 2), a));
}

Vector3 mesh_normal(const mesh_t *m, int tri) {
  if (tri < 0 || tri * 3 + 2 >= m->icount)
    return (Vector3){0};
  Vector3 n = tri_cross(m, tri);
  float len = Vector3Length(n);
  return len > 0.0001f ? Vector3Scale(n, 1.0f / len) : (Vector3){0};
}

int mesh_triangles(const mesh_t *m) { return m->icount / 3; }
```

```c
// src/game.c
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
```

## Build and run

```sh
cd lessons/0x40-mesh-basics
make run
```

Press `C` to see culling hide (or not hide) faces, and `W` for wireframe.

## Line by line

### `vertex_t` and `mesh_t`

A vertex is its attributes; a mesh is two bounded arrays and their counts. `unsigned short` indices limit the mesh to 65,535 vertices, plenty for this scale and half the memory of `int`.

### `mesh_add_vertex`

Capacity check, store, return the index and increment. The returned index is what triangles reference.

### `index_ok`, `tri_ok` and `mesh_add_triangle`

Validate before writing: every index must exist and three slots must remain. The three index writes use a running `icount`, so the next triangle starts after this one.

### `mesh_add_quad`

Four vertices with UV corners, then two triangles sharing the diagonal `a-c`. The bottom corners get `v = 1` and the top corners get `v = 0`, because raylib stores the top row of an image first: `v = 0` is the top of the picture. Give the bottom `v = 0` and every picture hangs upside down. The quad is CCW if the corners are, and both triangles inherit that orientation.

### `corner`, `tri_cross` and `mesh_normal`

Edges from the first corner, cross product, normalize with a degenerate guard. The normal follows the winding: CCW gives a normal toward the viewer.

### `CORNERS`, `FACES` and `COLORS`

The cube as data. The face table is the winding order; its order per face determines which side is front.

### `add_face` and `build_cube`

Gather four corners for a face and add the quad. Six faces make 24 vertices and 12 triangles.

### `fill_vertex` and `upload`

Deinterleave the vertex array into raylib's separate attribute arrays, then fill the `Mesh` struct by field name and upload. The static arrays are the mesh's CPU-side lifetime.

### `begin_scene`, `end_scene`

Apply the toggles with rlgl before drawing and restore defaults afterwards - leaving global GPU state changed would affect later frames.

### `draw_cube`

`MatrixRotateY(angle)` spins the cube about its own center, then `MatrixTranslate(0, SIZE, 0)` lifts it one unit. The cube reaches from -1 to 1, so after the lift it stands on the grid, from 0 to 2. Order matters: rotate first, move second. The camera stands at `(0, 3, 5)` and looks down by 0.4 radians, about 23 degrees, so the top face is in view. Keep the camera outside the mesh: from inside, every face shows its back and culling removes the whole cube. Under `BeginMode3D`, `DrawMesh` combines this model matrix with the view and projection.

### `mesh_release`

The parameter `m` is a copy of the `Mesh` struct, so changing it does not touch the global `gpu`. The five pointers to our static arrays become `NULL`, and `UnloadMesh` then frees the GPU buffers and nothing else.

### `update_keys`, `update`, `draw`, `loop`

The toggles, the spin, the HUD and the loop - the same frame skeleton as every lesson.

## Under the hood

- **VAO, VBO, EBO.** raylib's `UploadMesh` creates a vertex array object, vertex buffer(s) for the attribute arrays, and an element buffer for indices. Drawing binds the VAO and issues `glDrawElements`.
- **Interleaved vs separate.** Separate arrays mean several buffers and attribute pointers; interleaved means one buffer and offsets. Both are one VAO. Cache behavior differs slightly; raylib uses separate.
- **Index size.** 16-bit indices cap at 65,536 vertices; 32-bit allow huge meshes at double the index memory.
- **Vertex cache.** The GPU reuses recently transformed vertices; good index ordering (locality) matters for large meshes.
- **Deduplication.** Our cube uses 24 vertices instead of 8 because each face needs its own normal, UV and color. Shared corners would average the normals - sometimes wanted (smooth shading), sometimes not (flat faces).
- **Normals and lighting.** The normal attribute is what makes lighting possible; this lesson computes face normals so the concept is concrete, and later material lessons use them.
- **Topology.** Triangles are universal; strips and fans exist but are rarely worth it.
- **Model formats.** glTF, OBJ and FBX store meshes plus materials and animation; raylib loads several. Our builder is the procedural path, used for generated levels and shapes.
- **Instancing and LOD.** Many copies of one mesh can be drawn with instancing; distant copies with fewer triangles. Both are later.
- **Lifetime.** Whoever allocates memory decides how it is released. GPU buffers created by `UploadMesh` are released by `UnloadMesh`. Static arrays live as long as the program and are never freed, which is why `mesh_release` hides them from `UnloadMesh`.

## Testing

`make test` runs `tests/mesh_test.c` against the real `mesh.c`:

- a fresh mesh is empty
- a triangle stores three vertices and three indices
- a quad stores four vertices, six indices, two triangles, a +z normal for CCW corners in the XY plane, and UV corners with `v = 1` at the bottom and `v = 0` at the top
- out-of-range indices are refused without changing the mesh
- a degenerate triangle has a zero normal
- repeated quads stop at the fixed capacity

The quad normal test pins the winding convention, and the capacity test pins the bounds.

## Common mistakes

- **Wrong winding.** Faces disappear under culling; toggle culling to see it.
- **Index out of range.** Validate before writing.
- **Forgetting to upload.** `DrawMesh` on an unuploaded mesh draws nothing.
- **Mesh field order.** Use designated initializers.
- **GPU arrays going out of scope.** Keep them alive as long as the mesh.
- **Not unloading.** Leaks GPU objects.
- **Normalizing a zero normal.** Guard degenerate triangles.
- **Assuming 8 cube vertices.** Flat faces need 24.
- **Shared indices with different attributes.** A vertex is a unique combination of attributes.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With culling on, all visible faces of the cube are drawn; with `C` off the picture stays the same, because the back faces are hidden behind the front ones.
- `W` shows the diagonal that splits each face into two triangles.
- Swap two numbers in one row of `FACES`, rebuild, and that face disappears until you press `C`.
- `make test` prints no assertion message and `Esc` closes the program without an error.

## Exercises

1. Build a pyramid and a plane with the mesh module.
2. Generate a terrain grid from noise (`0x0E`).
3. Add normals as a vertex attribute and a simple lit shader.
4. Draw the same mesh with instancing.
5. Load a glTF model and compare with `DrawModel`.
6. Build the walls of the level in `0x1E` as one merged mesh.
7. Add a wireframe overlay drawn from the index buffer.
8. Compute smooth normals by averaging shared positions.

## Answers

1. A square pyramid has 5 corners, 4 side triangles and 1 base quad. Because each flat face keeps its own colors, that is 4 * 3 + 4 = 16 vertices and 6 triangles. A plane is one `mesh_add_quad`.
2. Make a vertex for each grid point with `y = noise(x, z)`, then one quad per cell. A 20 x 20 point grid shares vertices: 400 vertices and 19 * 19 * 2 = 722 triangles, which fits the limits of 1024 vertices and 3072 indices.
3. Add `Vector3 normal` to `vertex_t`, copy it into a float array, and set the `.normals` field. In the shader, multiply the color by `max(dot(normal, lightDir), 0.0)`.
4. Call `DrawMeshInstanced` with an array of matrices and a material whose shader reads the `instanceTransform` attribute. The default shader does not read it.
5. `LoadModel("file.glb")` uploads for you, and `DrawModel` calls `DrawMesh` once for each mesh inside the model.
6. Add every wall quad to one `mesh_t` and upload once. The result is one draw call instead of one per wall.
7. For each index triple, draw three `DrawLine3D` calls between the three positions. They sit exactly on the faces, so push them out by about 0.01 along the normal to avoid flicker.
8. For each vertex, add the normals of all triangles whose corner has the same position, then normalize the sum. A cube corner then points along `(1, 1, 1) / 1.732`.

## What you learned

- A mesh is vertices with attributes plus indices forming triangles.
- Indexing shares vertices and reduces memory.
- Winding order defines the front face, and culling relies on it.
- A triangle's normal is the normalized cross product of two edges, with a degenerate guard.
- A CPU mesh builder validates capacities and indices at every step.
- Uploading means deinterleaving into raylib's arrays and naming the Mesh fields.
- A cube needs 24 vertices for flat faces and 12 triangles.
- rlgl exposes the GPU state toggles beneath raylib.

## Next

[Lesson 0x41 - 3D Quads](chapter-0x41-3d-quads.md): textured quads, the wall and floor primitive of the whole game.
