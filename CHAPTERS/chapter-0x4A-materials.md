# Lesson 0x4A - Materials

> **Before you start:** [Lesson 0x49 - Raycasts and Picking](chapter-0x49-raycasts-and-picking.md)
>
> **Goal:** treat the state that travels with a draw - shader, texture, blend, culling, tint - as a material, sort draws by it, and measure how many state changes sorting saves.
>
> **Files:** [`lessons/0x4A-materials/`](../lessons/0x4A-materials/)

Controls: `S` toggles sorting, `R` respawns the draws, `Esc` exits.

By the end you will be able to explain what a material is, why state changes cost more than draw calls, how sorting by material groups batches, why the sort must be stable, and when sorting by material conflicts with sorting by depth.

## What you need

- Lesson `0x49` finished
- `clang-format` for the format check

## What a material is

A **material** is everything the GPU needs to know to shade a draw, except the geometry:

```c
typedef struct {
  int shader;  // Shader id.
  int texture; // Diffuse texture id.
  int blend;   // Blend mode.
  bool cull;   // Backface culling.
  Color tint;  // Multiplicative color.
} material_t;
```

Shader program, textures bound to its samplers, blend mode, cull and depth state, and the uniform values (tint, roughness, time). In raylib this is `Material` - a shader, an array of texture maps and parameter floats.

Two draws with the same material share a GPU state; two with different materials force the driver to reconfigure.

## Why state changes cost

The GPU is a state machine. Before a draw, the driver must ensure the pipeline matches: shader program bound, textures bound to the right units, blend equation set, culling and depth flags right. Each change is a driver call, sometimes a pipeline recompile-cache lookup, and often a **batch flush**:

```
draw A (texture 0)
draw B (texture 1)   <- flush the batch, bind a new texture
draw C (texture 0)  <- flush again
```

Batching (`0x07`, `0x26`) accumulates geometry with the same state and submits it once. Every state change ends the current batch. So the cost model is:

```
cost ~ draw calls + w * state changes      (w much larger)
```

Sorting draws so equal materials are adjacent minimizes state changes:

```
unsorted:  A B A C B A   -> 6 state changes
sorted:    A A A B B C   -> 3 state changes
```

With 200 draws over 4 materials the unsorted list has roughly 150 transitions and the sorted one has 4 - a huge reduction in driver work, even though the number of draws is identical.

## Stable sorting

The sort groups by material but must not reorder draws within a group arbitrarily: a stable sort keeps their original order.

```c
while (j >= 0 && material_less(key.mat, items[j].mat))
  items[j + 1] = items[j], --j;
```

The comparison is strict, so equal materials never move past each other - the same insertion sort as `0x26` and `0x45`, now keyed by material.

## The sort key

Ordering fields by how expensive they are to change matters:

```
shader -> texture -> blend -> cull
```

Changing the shader program is the most expensive, then texture binding, then blend and cull flags. Sorting by that hierarchy groups the expensive changes.

`tint` is deliberately *not* part of the ordering: a color is a uniform (or a vertex attribute), not a pipeline change. Two draws with the same shader and texture but different tints can batch. `material_equal` still compares it because it defines "identical material". `material_batches` leaves it out because it answers a different question: can these two draws share a batch? Six red and blue squares that alternate, all with shader 1 and texture 1, are two materials but one batch.

## The demo

200 squares with four materials, scattered randomly. Every frame the draw list is copied and - if sorting is on - sorted by material. The HUD shows the batch count of the sorted and unsorted lists side by side, computed by `draws_batches`. Press `S`: the batch count falls from about 150 to 4. The squares stay where they are, because sorting changes the order of drawing and not the positions. You can still see it where squares overlap: sorted, every dark blue square lies on top and every maroon one at the bottom, since dark blue has the highest shader and texture ids and is drawn last.

## New words

| Word | Meaning |
| --- | --- |
| material | shader, textures, state and uniforms for a draw |
| state change | reconfiguring the GPU between draws |
| batch | geometry submitted together under one state |
| batch flush | ending a batch because the state changed |
| draw call | one submission of geometry |
| sort key | the fields that determine batching |
| stable sort | equal keys keep their order |
| grouping | making equal keys adjacent |
| pipeline state | the full GPU configuration |
| instancing | drawing many copies in one call |

## The code

```
src/
  main.c      <- entry point
  game.c      <- random draws, sorting toggle and HUD
  game.h
  material.c  <- equality, ordering, stable sort and batch counting
  material.h
tests/
  material_test.c <- equal, less, sort stability, batches, shade
```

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
// src/material.h
#ifndef MATERIAL_H
#define MATERIAL_H

#include "raylib.h"
#include <stdbool.h>

// Maximum draws in one list.
#define DRAW_MAX 256

/**
 * @brief State that travels with one draw
 */
typedef struct {
  int shader;  // Shader id.
  int texture; // Diffuse texture id.
  int blend;   // Blend mode.
  bool cull;   // Backface culling.
  Color tint;  // Multiplicative color.
} material_t;

/**
 * @brief One draw request
 */
typedef struct {
  material_t mat; // Material.
  Vector2 pos;    // Top-left in pixels.
  float size;     // Square size.
  int id;         // Original order, for stability checks.
} draw_t;

/**
 * @brief Build a material
 *
 * @param shader shader id
 * @param texture texture id
 * @param blend blend mode
 * @param cull culling flag
 * @param tint tint color
 * @return material
 */
material_t material_make(int shader, int texture, int blend, bool cull,
                         Color tint);

/**
 * @brief Whether every field matches
 *
 * @param a first
 * @param b second
 * @return true when equal
 */
bool material_equal(material_t a, material_t b);

/**
 * @brief Strict ordering by shader, texture, blend, cull
 *
 * @param a first
 * @param b second
 * @return true when a sorts before b
 */
bool material_less(material_t a, material_t b);

/**
 * @brief Whether two draws can share a batch; the tint may differ
 *
 * @param a first material
 * @param b second material
 * @return true when shader, texture, blend and culling are equal
 */
bool material_batches(material_t a, material_t b);

/**
 * @brief Sort draws by material, keeping order inside a group
 *
 * @param items draws
 * @param n count
 * @return none
 */
void draws_sort(draw_t *items, int n);

/**
 * @brief Number of state changes a draw list needs
 *
 * @param items draws
 * @param n count
 * @return batches, 0 when empty
 */
int draws_batches(const draw_t *items, int n);

/**
 * @brief Multiply a color by a material's tint
 *
 * @param m material
 * @param c base color
 * @return tinted color
 */
Color material_shade(material_t m, Color c);

#endif // MATERIAL_H
```

```c
// src/material.c
#include "material.h"

material_t material_make(int shader, int texture, int blend, bool cull,
                         Color tint) {
  return (material_t){shader, texture, blend, cull, tint};
}

bool material_equal(material_t a, material_t b) {
  return a.shader == b.shader && a.texture == b.texture && a.blend == b.blend &&
         a.cull == b.cull && ColorIsEqual(a.tint, b.tint);
}

bool material_less(material_t a, material_t b) {
  int x[] = {a.shader, a.texture, a.blend, a.cull};
  int y[] = {b.shader, b.texture, b.blend, b.cull};
  for (int i = 0; i < 4; ++i)
    if (x[i] != y[i])
      return x[i] < y[i];
  return false;
}

bool material_batches(material_t a, material_t b) {
  return !material_less(a, b) && !material_less(b, a);
}

/**
 * @brief Move one draw into its sorted place
 *
 * @param items draws
 * @param i index to insert
 * @return none
 */
static void insert(draw_t *items, int i) {
  draw_t key = items[i];
  int j = i - 1;
  while (j >= 0 && material_less(key.mat, items[j].mat))
    items[j + 1] = items[j], --j;
  items[j + 1] = key;
}

void draws_sort(draw_t *items, int n) {
  for (int i = 1; i < n; ++i)
    insert(items, i);
}

int draws_batches(const draw_t *items, int n) {
  int batches = n > 0 ? 1 : 0;
  for (int i = 1; i < n; ++i)
    if (!material_batches(items[i - 1].mat, items[i].mat))
      ++batches;
  return batches;
}

/**
 * @brief Scale one channel
 *
 * @param v channel
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char scale(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color material_shade(material_t m, Color c) {
  return (Color){scale(c.r, (float)m.tint.r / 255.0f),
                 scale(c.g, (float)m.tint.g / 255.0f),
                 scale(c.b, (float)m.tint.b / 255.0f), c.a};
}
```

```c
// src/game.c
#include "game.h"
#include "material.h"
#include "raylib.h"

// Number of draws.
#define COUNT 200

// Four materials, ordered by shader then texture.
static const material_t MATS[] = {{0, 0, 0, true, MAROON},
                                  {0, 1, 0, true, ORANGE},
                                  {1, 0, 0, true, DARKGREEN},
                                  {1, 1, 0, true, DARKBLUE}};
// Draws as spawned.
static draw_t list[DRAW_MAX];
// Draws as shown, sorted or not.
static draw_t view[DRAW_MAX];
// Sorting on.
static bool sorted = true;

/**
 * @brief Fill the list with random draws
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < COUNT; ++i)
    list[i] = (draw_t){MATS[GetRandomValue(0, 3)],
                       {(float)GetRandomValue(0, SCREEN_W - 20),
                        (float)GetRandomValue(60, SCREEN_H - 20)},
                       18.0f,
                       i};
}

/**
 * @brief Read the respawn and sort keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    spawn();
  if (IsKeyPressed(KEY_S))
    sorted = !sorted;
}

/**
 * @brief Copy the list and optionally sort it
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  for (int i = 0; i < COUNT; ++i)
    view[i] = list[i];
  if (sorted)
    draws_sort(view, COUNT);
}

/**
 * @brief Draw every square in view order
 *
 * @param none
 * @return none
 */
static void draw_squares(void) {
  for (int i = 0; i < COUNT; ++i)
    DrawRectangleV(view[i].pos, (Vector2){view[i].size, view[i].size},
                   view[i].mat.tint);
}

/**
 * @brief Draw the batch counts and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s   batches %d (unsorted %d)",
                      sorted ? "sorted" : "raw", draws_batches(view, COUNT),
                      draws_batches(list, COUNT)),
           10, 10, 16, DARKGRAY);
  DrawText("S: sorting  R: respawn  Esc quit", 10, 30, 16, GRAY);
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
  draw_squares();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4A: Materials");
  spawn();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x4A-materials
make run
```

Press `S`: the batch count switches between about 150 and 4, and the overlapping squares change which one is on top.

## Line by line

### `material_make`

A compound literal filling the struct - the standard constructor style in this book.

### `material_equal`

Field-by-field comparison, including the color via `ColorIsEqual` (which compares the four bytes). This is *identity*: same everything.

### `material_less`

Puts the four fields of each material in an array, most expensive first, and compares position by position. The first difference decides. Material (0, 10, 0) comes before (1, 0, 0) because 0 is less than 1 in the shader column; the texture id is never looked at. Words in a dictionary are ordered the same way. Tint is excluded on purpose: it is a uniform, not a pipeline state.

### `material_batches`

If neither material comes before the other, all four fields are equal, and the draws can share a batch.

### `insert` and `draws_sort`

Stable insertion sort with `material_less` as the comparator. Equal materials never swap - the original order survives, which keeps any per-object ordering (such as depth among equal materials) intact.

### `draws_batches`

Counts transitions: one batch, then one more whenever `material_batches` says no. A sorted list has one batch per distinct material; an unsorted one has roughly one per draw.

### `scale` and `material_shade`

Tint multiplication with a clamp - the same color math as `0x23` and `0x44`.

### The game

`spawn` fills 200 draws with random materials and positions, `update` copies and optionally sorts, `draw_squares` paints in view order, and the HUD compares batch counts.

## Under the hood

- **Pipeline state objects.** Modern APIs (Metal, Vulkan, D3D12) bundle the whole pipeline into one object; switching is expensive, which makes sorting even more valuable.
- **Bindless textures and descriptor sets.** They reduce per-texture cost, but shader and pipeline changes remain.
- **Instancing.** Many copies of one mesh with one material become one draw - the ultimate batching, and a different tool from sorting.
- **Atlases.** Packing textures into one atlas turns texture changes into UV changes, collapsing batches (`0x2E`).
- **Ubershaders and permutations.** One shader with branches versus many variants - a material-system design trade.
- **Sorting by depth versus material.** Transparent objects must be back-to-front (`0x45`), which conflicts with material grouping. The usual answer: opaque sorted by material, transparent sorted by depth, batching within each.
- **Sort cost.** O(n log n) or our O(n²) insertion for small n; the saved driver calls usually dominate.
- **Stable sort necessity.** `qsort` is not stable; to use it you sort by `(material, original index)` as a combined key.
- **Render graph.** Modern engines express passes with state transitions, and the driver/hardware handles much of the batching - the concept remains.

## Testing

`make test` runs `tests/material_test.c` against the real `material.c`:

- equality across every field
- ordering is lexicographic and strict
- sorting groups materials while preserving order within a group
- batch counting for empty, one and mixed lists, and one batch for draws that differ only in tint
- tint multiplication with clamping

The stability test is the important one: it fails if the comparator becomes non-strict or the sort stops being stable.

## Common mistakes

- **Sorting by a field that does not affect batching.** Tint in the key breaks groups needlessly.
- **An unstable sort.** Per-object order changes between frames.
- **Forgetting transparent objects.** They must stay depth-sorted.
- **Comparing only the shader.** Texture changes still flush.
- **Sorting every frame without need.** Static lists sort once.
- **Assuming fewer draws is the goal.** Fewer *state changes* is.
- **Packing a key with overflowing ids.** With `shader * 100 + texture * 10 + blend`, shader 0 with texture 10 gets the same key as shader 1 with texture 0. Give each field enough room, or compare field by field.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The HUD shows about 150 unsorted batches and exactly 4 sorted ones.
- `S` changes which square is on top, but no square moves.
- You can say why two draws with different tints can share a batch.
- `make test` passes, including the large-id case.

## Exercises

1. Pack all four fields into a 64-bit key.
2. Sort opaque by material and transparent by depth, separately.
3. Measure frame time sorted versus unsorted with `0x18`.
4. Add instancing: draw identical-material squares in one call.
5. Use an atlas so tints vary within one texture.
6. Add a priority field so some materials always draw first.
7. Compare insertion sort with `qsort` on a `(key, id)` struct.
8. Count shader changes, texture changes and blend changes separately.

## Answers

1. Give each field 16 bits: `(uint64_t)shader << 48 | (uint64_t)texture << 32 | blend << 16 | cull`. One comparison replaces the loop, and ids up to 65,535 are safe.
2. Keep two lists. Sort the opaque one with `draws_sort` and draw it first, then sort the transparent one far to near and draw it with depth writes off.
3. raylib already batches these squares, since they share one real texture, so the times are close. Give the materials real shaders to see a difference.
4. Collect the positions of one material into an array of matrices and call `DrawMeshInstanced` once per material: 4 calls instead of 200.
5. Pack the textures as in `0x2E`. The texture field becomes equal for all draws, so shader and blend are the only things left that break a batch.
6. Put the priority first in both arrays of `material_less`. The first column wins over everything after it.
7. `qsort` with `(key, id)` gives the same order, because `id` breaks ties. At 200 items both take well under a millisecond.
8. Compare neighbors field by field and keep three counters. In the sorted demo: 1 shader change, 3 texture changes, 0 blend changes.

## What you learned

- A material is the full state of a draw: shader, textures, blend, cull and uniforms.
- State changes cost more than draws, and each one flushes the batch.
- Sorting draws to group equal materials minimizes state changes.
- A stable sort groups without disturbing order within a group.
- The sort key orders fields by cost, and uniforms such as tint do not belong in it.
- Opaque and transparent draws have competing sorting needs.
- Batching, atlasing and instancing are the ways to reduce state changes.

## Next

[Lesson 0x4B - Blend Modes](chapter-0x4B-blend-modes.md): alpha, additive, multiply and the equations behind them.
