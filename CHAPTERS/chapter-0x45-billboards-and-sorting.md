# Lesson 0x45 - Billboards and Sorting

> **Before you start:** [Lesson 0x44 - Sector Lighting](chapter-0x44-sector-lighting.md)
>
> **Goal:** draw many camera-facing sprites in a 3D scene and get the draw order right. Transparent billboards must paint far to near; the list computes distances, sorts stably, and culls what is behind the camera. Toggle sorting to see the difference.
>
> **Files:** [`lessons/0x45-billboards-and-sorting/`](../lessons/0x45-billboards-and-sorting/)

Controls: `WASD` move, arrows look, `T` toggles sorting, `Esc` exits.

By the end you will be able to explain why transparency needs sorting, why the depth buffer does not solve it, why the sort must be stable, why distance is squared, and what order-independent alternatives exist.

## What you need

- Lesson `0x44` finished
- `clang-format` for the format check

## Billboards, briefly

`0x1F` built a camera-facing quad: centered on a point, oriented by the view direction, textured with a sprite. Billboards are 2D art in a 3D world - DOOM's monsters, smoke, sparks, health packs.

raylib draws one with `DrawBillboard(camera, texture, position, size, tint)`: it builds the facing quad for you.

Many billboards raise a new problem: **order**.

## Why transparency needs sorting

Opaque geometry can draw in any order because the depth buffer keeps the nearest fragment. Transparent fragments cannot overwrite: they must **blend** with whatever is already in the framebuffer.

```
result = src * src_alpha + dst * (1 - src_alpha)
```

The result depends on `dst` - what was already drawn. Draw near first and a far sprite blends *over* it, incorrectly. Draw far first and each nearer sprite blends on top, which is what your eye expects.

This is the **painter's algorithm**: back to front, like layers of paint.

The depth buffer does not help: a transparent fragment that fails the depth test is discarded (so you lose the far sprite behind a near one), and one that passes writes depth and blocks later sprites. Standard practice: opaque with depth writes, transparent with depth *testing* but no depth writes, sorted back to front.

In raylib that means switching the depth mask off around the sprites:

```c
rlDrawRenderBatchActive();
rlDisableDepthMask();
draw_sprites(view);
rlDrawRenderBatchActive();
rlEnableDepthMask();
```

raylib does not draw a billboard at once. It collects quads in a **batch** and sends them to the GPU later. The switch, though, acts at once. `rlDrawRenderBatchActive` sends everything collected so far, so the grid is drawn with the old setting and the sprites with the new one. Leave the two calls out and the mask is already back on when the sprites reach the GPU.

## Sorting the list

```c
sprites_update_dist(&list, cam.pos);
gather();
if (sorted)
  sprites_sort(&draw_list);
```

- Distances: squared length from the eye, `Vector3DistanceSqr` - no square root, and ordering is preserved.
- Sort: far first, by descending distance.
- Stable: equal distances keep insertion order, so the frame is deterministic and overlapping equal-distance sprites do not flicker.
- Copy: `gather` copies the sprites in front of the camera into `draw_list`. `list` keeps its original order, so toggling sorting off shows the insertion order again instead of the last sorted order.

The stable sort is an insertion sort, the same as `0x26`:

```c
while (j >= 0 && s->items[j].dist2 < key.dist2)
  s->items[j + 1] = s->items[j], --j;
```

Strict `<` means equal elements never move past each other.

## Culling behind the camera

```c
bool sprites_in_front(const sprite_t *s, Vector3 eye, Vector3 forward) {
  Vector3 to = Vector3Subtract(s->pos, eye);
  return Vector3DotProduct(to, forward) > 0.0f;
}
```

The dot product with the unit view direction is positive only when the sprite is in front. Behind-camera sprites would be clipped by projection anyway, but skipping them early avoids sorting and drawing waste. Exactly perpendicular is excluded - it projects to a point.

## The demo

Twenty translucent red-orange discs scattered in a 3D box, with a fly camera. Each frame the distances are computed and a sorted copy drawn. Press `T`: the draw order reverts to insertion order and overlapping discs blend wrongly - nearer discs can appear *behind* farther ones, and the image changes as you move. With sorting on, the overlaps are consistent from every angle.

## New words

| Word | Meaning |
| --- | --- |
| billboard | camera-facing sprite in a 3D world |
| alpha blending | mixing by transparency |
| painter's algorithm | draw back to front |
| draw order | the sequence of draw calls |
| stable sort | equal keys keep their input order |
| depth write | whether a fragment updates the depth buffer |
| culling | skipping work for invisible things |
| order-independent transparency | blending that does not need sorting |
| batching | grouping draws to reduce state changes |

## The code

```
src/
  main.c      <- entry point
  game.c      <- sprites, camera and toggles
  game.h
  sprites.c   <- list, distances, stable sort, front test
  sprites.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  sprites_test.c <- init, capacity, distance, sort, stable, front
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
// src/sprites.h
#ifndef SPRITES_H
#define SPRITES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum sprites.
#define SPRITES_MAX 128

/**
 * @brief One billboard
 */
typedef struct {
  Vector3 pos; // World position.
  float size;  // Width and height in world units.
  Color color; // Tint.
  float dist2; // Squared distance, filled by sprites_update_dist.
} sprite_t;

/**
 * @brief A list of billboards
 */
typedef struct {
  sprite_t items[SPRITES_MAX]; // Sprites.
  int count;                   // Used.
} sprites_t;

/**
 * @brief Empty the list
 *
 * @param s sprites
 * @return none
 */
void sprites_init(sprites_t *s);

/**
 * @brief Append a sprite
 *
 * @param s sprites
 * @param item sprite
 * @return false when full
 */
bool sprites_add(sprites_t *s, sprite_t item);

/**
 * @brief Compute the squared distance of every sprite to an eye
 *
 * @param s sprites
 * @param eye camera position
 * @return none
 */
void sprites_update_dist(sprites_t *s, Vector3 eye);

/**
 * @brief Sort far to near, keeping ties in insertion order
 *
 * @param s sprites
 * @return none
 */
void sprites_sort(sprites_t *s);

/**
 * @brief Whether a sprite is in front of the camera
 *
 * @param s sprite
 * @param eye camera position
 * @param forward unit view direction
 * @return true when strictly in front
 */
bool sprites_in_front(const sprite_t *s, Vector3 eye, Vector3 forward);

#endif // SPRITES_H
```

```c
// src/sprites.c
#include "sprites.h"
#include "raymath.h"

void sprites_init(sprites_t *s) { s->count = 0; }

bool sprites_add(sprites_t *s, sprite_t item) {
  if (s->count >= SPRITES_MAX)
    return false;
  s->items[s->count++] = item;
  return true;
}

void sprites_update_dist(sprites_t *s, Vector3 eye) {
  for (int i = 0; i < s->count; ++i)
    s->items[i].dist2 = Vector3DistanceSqr(s->items[i].pos, eye);
}

/**
 * @brief Move one sprite into its sorted place
 *
 * @param s sprites
 * @param i index of the sprite to insert
 * @return none
 */
static void insert(sprites_t *s, int i) {
  sprite_t key = s->items[i];
  int j = i - 1;
  while (j >= 0 && s->items[j].dist2 < key.dist2)
    s->items[j + 1] = s->items[j], --j;
  s->items[j + 1] = key;
}

void sprites_sort(sprites_t *s) {
  for (int i = 1; i < s->count; ++i)
    insert(s, i);
}

bool sprites_in_front(const sprite_t *s, Vector3 eye, Vector3 forward) {
  Vector3 to = Vector3Subtract(s->pos, eye);
  return Vector3DotProduct(to, forward) > 0.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "sprites.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

// Number of billboards.
#define COUNT 20
// Sprite size in world units.
#define SIZE 1.0f
// Camera speed and turn speed.
#define SPEED 6.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Sprite colors.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// All sprites.
static sprites_t list;
// Sorted copy for drawing.
static sprites_t draw_list;
// The camera.
static cam_t cam;
// The billboard texture.
static Texture2D tex;
// Sorting on.
static bool sorted = true;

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
 * @brief Turn and move the camera
 *
 * @param none
 * @return none
 */
static void update_camera(void) {
  float dt = GetFrameTime();
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Add one random billboard
 *
 * @param i index, used for the color
 * @return none
 */
static void add_sprite(int i) {
  Vector3 p = {(float)GetRandomValue(-5, 5), (float)GetRandomValue(0, 4),
               (float)GetRandomValue(-15, 2)};
  sprites_add(&list, (sprite_t){p, SIZE, COLORS[i % 4], 0.0f});
}

/**
 * @brief Refill the list with random billboards
 *
 * @param none
 * @return none
 */
static void reset(void) {
  sprites_init(&list);
  for (int i = 0; i < COUNT; ++i)
    add_sprite(i);
}

/**
 * @brief Create a soft round sprite texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_sprite(void) {
  Image img = GenImageColor(64, 64, BLANK);
  ImageDrawCircle(&img, 32, 32, 28, (Color){200, 60, 60, 180});
  ImageDrawCircle(&img, 32, 32, 14, (Color){255, 200, 120, 220});
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Draw the billboards in list order
 *
 * @param view camera
 * @return none
 */
static void draw_sprites(Camera3D view) {
  for (int i = 0; i < draw_list.count; ++i)
    DrawBillboard(view, tex, draw_list.items[i].pos, draw_list.items[i].size,
                  draw_list.items[i].color);
}

/**
 * @brief Draw the billboards without writing depth
 *
 * @param view camera
 * @return none
 */
static void draw_transparent(Camera3D view) {
  rlDrawRenderBatchActive();
  rlDisableDepthMask();
  draw_sprites(view);
  rlDrawRenderBatchActive();
  rlEnableDepthMask();
}

/**
 * @brief Draw the grid and the billboards
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = cam_view(&cam, FOVY);
  BeginMode3D(view);
  DrawGrid(20, 1.0f);
  draw_transparent(view);
  EndMode3D();
}

/**
 * @brief Draw the sorting state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("sorted %s   sprites %d", sorted ? "on" : "off",
                      draw_list.count),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  T: sorting  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Copy the billboards in front of the camera into the draw list
 *
 * @param none
 * @return none
 */
static void gather(void) {
  Vector3 fwd = cam_forward(&cam);
  sprites_init(&draw_list);
  for (int i = 0; i < list.count; ++i)
    if (sprites_in_front(&list.items[i], cam.pos, fwd))
      sprites_add(&draw_list, list.items[i]);
}

/**
 * @brief Update the camera, distances and draw order
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_camera();
  sprites_update_dist(&list, cam.pos);
  gather();
  if (sorted)
    sprites_sort(&draw_list);
  sorted ^= IsKeyPressed(KEY_T);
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
 * @brief Set up the camera, sprites and texture
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  cam = (cam_t){{0, 2, 10}, 0.0f, 0.0f};
  reset();
  tex = make_sprite();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x45: Billboards");
  game_init();
  loop();
  UnloadTexture(tex);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x45-billboards-and-sorting
make run
```

Fly through the cloud of discs with `T` off and on: with sorting off, overlaps flip as you move; with sorting on, the nearest disc always paints last.

## Line by line

### `sprite_t`

World position, size, tint and a distance field filled each frame. The list is plain data - sorting reorders the array.

### `sprites_add`

Capacity check, copy, increment. Returns whether it fit.

### `sprites_update_dist`

Squared distance from the eye for each sprite. One pass, no square root.

### `insert` and `sprites_sort`

Insertion sort by descending `dist2`. The strict `<` comparison preserves the order of equal distances, making it stable. For 128 sprites, O(n²) is irrelevant.

### `sprites_in_front`

Dot of the vector to the sprite with the unit view direction. Positive means in front; zero (perpendicular) is excluded.

### `add_sprite` and `reset`

Random positions in a box in front of the camera, cycled colors. `reset` refills the list.

### `make_sprite`

An image with a transparent background and two soft circles at different alphas - overlaps make the draw order visible.

### `draw_sprites`

Each sprite in `draw_list` order, at its own `size`. `DrawBillboard` builds the facing quad.

### `draw_transparent`

Flush the batch, switch depth writes off, draw, flush, switch them on again. The discs are still *tested* against the depth of solid objects.

### `gather`

Empty `draw_list`, then copy every sprite in front of the camera. Behind-camera sprites are gone before the sort begins, so they cost neither sorting nor drawing. The HUD shows how many remain.

### `update`

Camera, distances, gather, optional sort, toggle. Sorting a copy each frame keeps the original order for the unsorted mode.

### `draw_world`, `draw_hud`, `draw`, `loop`, `game_run`

The standard frame: 3D world, HUD in screen space, loop.

## Under the hood

- **Painter's algorithm limits.** Per-object sorting is approximate: two interpenetrating sprites cannot be ordered correctly, and per-triangle sorting is the finer (and more expensive) version.
- **Depth testing without depth writes.** Transparent draws test against opaque depth but do not update it, so later transparent fragments still blend with what is behind.
- **Order-independent transparency.** Weighted blended OIT, depth peeling and per-pixel linked lists avoid sorting entirely; they need extra buffers and shaders.
- **Additive blending is order-independent.** Adding colors is commutative - sparks and glows can skip sorting. Alpha blending cannot.
- **Stable sorting matters.** Equal distances are common with a grid of sprites; an unstable sort flickers between frames.
- **Distance metric.** Squared distance is monotonic with distance, so it sorts identically and skips the root. For large scenes, distance to the eye beats distance along one axis.
- **Culling before sorting.** Behind-camera sprites cost sort time if included.
- **Batching versus sorting.** Sorting by depth breaks texture/state batching. Engines sort within batches, or use atlases so one texture covers all sprites.
- **Particles.** The same problem at higher counts - see `0x37`'s sorting note.
- **Determinism.** Stable order plus a fixed list gives reproducible frames, which matters for replays.

## Testing

`make test` runs `tests/sprites_test.c` against the real `sprites.c`:

- a new list is empty
- adding stops at capacity
- distances are squared lengths
- sorting puts the farthest first
- equal distances keep insertion order
- the front test accepts forward, rejects behind, and rejects perpendicular

The stability test is the important one: it fails if the sort comparison becomes `<=`.

## Common mistakes

- **Drawing transparent sprites in arbitrary order.** Overlaps look wrong.
- **Using an unstable sort.** Flicker between equal distances.
- **Sorting near to far.** The opposite of what blending needs.
- **Taking square roots.** Wasteful and unnecessary.
- **Forgetting the copy.** Toggling sorting off does nothing.
- **Sorting behind-camera sprites.** Wasted work.
- **Writing depth for transparent sprites.** They hide what is behind.
- **Assuming additive effects need sorting.** They do not.
- **Sorting across textures and killing batching.** Group by texture first.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With sorting on, the nearest disc of an overlapping pair is always painted on top.
- With `T` off, some far discs appear in front of near ones.
- Turn around at the start: the sprite count in the HUD drops, because `gather` leaves out what is behind you.
- `make test` passes, including the check that equal distances keep their order.

## Exercises

1. Draw with additive blending and confirm the order no longer matters.
2. Add per-sprite alpha and fade sprites by distance.
3. Sort by distance along the view axis instead of radial distance and compare.
4. Implement depth peeling in two passes.
5. Batch by color after sorting and count the state changes.
6. Add 1,000 sprites and profile the sort with `0x18`.
7. Cull sprites outside the view frustum, not only behind.
8. Animate the sprite texture with `0x38`'s player.

## Answers

1. Wrap the drawing in `BeginBlendMode(BLEND_ADDITIVE)`. The picture no longer changes with `T`, because `a + b` equals `b + a`.
2. Scale the alpha of the tint: `Fade(color, 1 - dist / 20)`. At 10 units the disc is half transparent.
3. Use `dot(pos - eye, forward)` as the key. The order differs near the screen edges, where a sprite can be farther away but less deep.
4. Pass 1 keeps the nearest layer, pass 2 keeps the nearest layer behind it, and then you blend the second under the first. Each pass needs its own depth texture.
5. Count how often the color differs from the previous sprite. Sorting by distance mixes the colors, so 20 sprites give many changes; grouping by color gives 3.
6. Raise `SPRITES_MAX` to 1000. Insertion sort needs up to about 1000 * 1000 / 2 = 500,000 moves on a badly ordered list, but only about 1000 checks on an almost sorted one, so keep last frame's order.
7. Test each sprite with `frustum_sphere` from Lesson `0x46` inside `gather`.
8. Load a sheet and use `DrawBillboardRec` with the source rectangle of the current frame.

## What you learned

- Transparent sprites must be drawn far to near for correct alpha blending.
- The depth buffer handles opaque geometry but not blending order.
- Squared distance sorts correctly without a square root.
- A stable sort keeps equal distances deterministic.
- Culling by the dot product with the view direction avoids work.
- Sorting a copy preserves the original order for toggling.
- Additive blending is order-independent; alpha is not.
- Batching and sorting pull against each other.

## Next

[Lesson 0x46 - Frustum Culling](chapter-0x46-frustum-culling.md): the view pyramid and throwing away what cannot be seen.
