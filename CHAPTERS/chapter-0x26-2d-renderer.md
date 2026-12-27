# Lesson 0x26 - 2D Renderer

> **Before you start:** [Lesson 0x25 - Render Targets](chapter-0x25-render-targets.md)
>
> **Goal:** collect sprites for a frame, sort them by layer with a stable order, and draw them through a 2D camera that can pan and zoom. The renderer becomes data-driven: gameplay pushes sprites, the renderer decides when and where they appear.
>
> **Files:** [`lessons/0x26-2d-renderer/`](../lessons/0x26-2d-renderer/)

Controls: `WASD` pan the camera, the mouse wheel zooms, `Esc` exits.

By the end you will be able to explain what a draw list is, why painter's algorithm needs sorting, why the sort must be stable, how a 2D camera maps world units to screen pixels and back, and why UI is drawn outside the camera transform.

## What you need

- Lesson `0x25` finished
- `clang-format` for the format check

## What a renderer does

Every frame, the game produces a pile of things to draw: sprites, text, effects. The renderer's job is to turn that pile into draw calls in the right order.

Two classic shapes:

- **Immediate mode:** gameplay calls `DrawRectangle` directly, in whatever order the code runs. Simple, but the order depends on code order, and layering is tangled with logic.
- **Retained list:** gameplay *pushes* draw requests into a list; the renderer sorts and submits them. Decoupled, testable, reorderable.

This lesson builds the second: a fixed list of sprites, a stable sort by layer, and a camera.

```
gameplay                renderer
push(sprite)  ---->  [ ... list ... ]  ---->  sort by layer  ---->  draw
                        (data)                                  (screen)
```

## Painter's algorithm

2D has no depth buffer unless you make one. Instead you draw from back to front, each sprite painting over the previous - like a painter layering a canvas. That only works if the order is right.

A `layer` number encodes the order: 0 background, 1 world, 2 entities, 3 effects. Lower layers draw first. Within a layer, push order decides.

## Why the sort must be stable

A **stable** sort keeps equal elements in their original relative order. With sprites:

```
push A (layer 1), push B (layer 1), push C (layer 0)
stable sort ->  C, A, B
unstable    ->  C, B, A   (A and B swapped)
```

Both are "sorted by layer", but the unstable one changes which of two overlapping same-layer sprites is on top - and it can do so differently each frame, causing flicker. Stability makes the frame deterministic.

Insertion sort is stable: it shifts elements only while strictly greater, so equal layers never cross. For at most 256 sprites its O(n²) worst case is irrelevant, and it has no allocation.

## The 2D camera

The camera answers "where is this world point on screen?". With a center point `target`, a zoom, and the screen center:

```
screen.x = center.x + (world.x - target.x) * zoom
screen.y = center.y + (world.y - target.y) * zoom
```

- `world - target` is the offset from what you are looking at.
- Multiplying by `zoom` converts world units to pixels.
- Adding the screen center places the target in the middle.

The inverse is needed for mouse picking - turning a click into a world position:

```
world.x = target.x + (screen.x - center.x) / zoom
```

Divide instead of multiply, subtract instead of add. Zoom must be positive or the inverse divides by zero, which is why the game clamps it.

```
zoom 1: one world unit = one pixel
zoom 2: one world unit = two pixels  (zoomed in)
zoom 0.5: one world unit = half a pixel (zoomed out)
```

## Screen-space UI

The UI layer is drawn *after* the world and *without* the camera: a fixed box in the corner stays in the corner no matter where the camera looks. That is the same separation as `0x25`'s HUD - world content is transformed, interface content is not.

## The code

```
src/
  main.c      <- entry point
  game.c      <- sprites, camera and drawing
  game.h
  rlist.c     <- push, stable sort and access
  rlist.h
  view2d.c    <- world/screen transforms and zoom clamp
  view2d.h
tests/
  render_test.c <- list order, stability, capacity, transforms, zoom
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
// src/rlist.h
#ifndef RLIST_H
#define RLIST_H

#include "raylib.h"
#include <stdbool.h>

// Maximum sprites per frame.
#define RLIST_MAX 256

/**
 * @brief One drawable rectangle
 */
typedef struct {
  Rectangle rect; // Destination in world units.
  Color color;    // Fill color.
  int layer;      // Draw order, lower first.
} sprite_t;

/**
 * @brief Sprites collected for one frame
 */
typedef struct {
  sprite_t items[RLIST_MAX]; // Sprites in push order.
  int count;                 // Number pushed.
} rlist_t;

/**
 * @brief Empty the list
 *
 * @param l list
 * @return none
 */
void rlist_init(rlist_t *l);

/**
 * @brief Append a sprite
 *
 * @param l list
 * @param s sprite
 * @return false when full
 */
bool rlist_push(rlist_t *l, sprite_t s);

/**
 * @brief Sort by layer, keeping push order inside a layer
 *
 * @param l list
 * @return none
 */
void rlist_sort(rlist_t *l);

/**
 * @brief Sprite at an index
 *
 * @param l list
 * @param i index
 * @return sprite, or NULL when out of range
 */
const sprite_t *rlist_at(const rlist_t *l, int i);

/**
 * @brief Number of sprites
 *
 * @param l list
 * @return count
 */
int rlist_count(const rlist_t *l);

#endif // RLIST_H
```

```c
// src/rlist.c
#include "rlist.h"
#include <stddef.h>

void rlist_init(rlist_t *l) { l->count = 0; }

bool rlist_push(rlist_t *l, sprite_t s) {
  if (l->count >= RLIST_MAX)
    return false;
  l->items[l->count++] = s;
  return true;
}

/**
 * @brief Move one sprite into its sorted place
 *
 * @param l list
 * @param i index of the sprite to insert
 * @return none
 */
static void insert(rlist_t *l, int i) {
  sprite_t key = l->items[i];
  int j = i - 1;
  while (j >= 0 && l->items[j].layer > key.layer)
    l->items[j + 1] = l->items[j], --j;
  l->items[j + 1] = key;
}

void rlist_sort(rlist_t *l) {
  for (int i = 1; i < l->count; ++i)
    insert(l, i);
}

const sprite_t *rlist_at(const rlist_t *l, int i) {
  if (i < 0 || i >= l->count)
    return NULL;
  return &l->items[i];
}

int rlist_count(const rlist_t *l) { return l->count; }
```

```c
// src/view2d.h
#ifndef VIEW2D_H
#define VIEW2D_H

#include "raylib.h"

/**
 * @brief A 2D camera: a center point and a zoom
 */
typedef struct {
  Vector2 target; // World point shown at the screen center.
  float zoom;     // Screen pixels per world unit.
} view2d_t;

/**
 * @brief Convert a world point to screen pixels
 *
 * @param v camera
 * @param world world point
 * @param center screen center in pixels
 * @return screen point
 */
Vector2 view2d_to_screen(const view2d_t *v, Vector2 world, Vector2 center);

/**
 * @brief Convert screen pixels back to world units
 *
 * @param v camera, zoom must be positive
 * @param screen screen point
 * @param center screen center in pixels
 * @return world point
 */
Vector2 view2d_to_world(const view2d_t *v, Vector2 screen, Vector2 center);

/**
 * @brief Clamp a zoom to a range
 *
 * @param zoom wanted zoom
 * @param min lowest allowed
 * @param max highest allowed
 * @return clamped zoom
 */
float view2d_clamp_zoom(float zoom, float min, float max);

#endif // VIEW2D_H
```

```c
// src/view2d.c
#include "view2d.h"

Vector2 view2d_to_screen(const view2d_t *v, Vector2 world, Vector2 center) {
  return (Vector2){center.x + (world.x - v->target.x) * v->zoom,
                   center.y + (world.y - v->target.y) * v->zoom};
}

Vector2 view2d_to_world(const view2d_t *v, Vector2 screen, Vector2 center) {
  return (Vector2){v->target.x + (screen.x - center.x) / v->zoom,
                   v->target.y + (screen.y - center.y) / v->zoom};
}

float view2d_clamp_zoom(float zoom, float min, float max) {
  return zoom < min ? min : (zoom > max ? max : zoom);
}
```

```c
// src/game.c
#include "game.h"
#include "rlist.h"
#include "view2d.h"
#include "raylib.h"
#include <math.h>

// Number of world sprites.
#define SPRITES 60
// Sprite size in world units.
#define SPRITE_SIZE 40.0f
// Camera speed in world units per second.
#define CAM_SPEED 400.0f
// Zoom limits.
#define ZOOM_MIN 0.25f
#define ZOOM_MAX 4.0f

// Colors by layer, from background to foreground.
static const Color LAYER_COLORS[] = {LIGHTGRAY, GREEN, ORANGE, RED};
// Number of layers.
#define LAYERS (int)(sizeof(LAYER_COLORS) / sizeof(LAYER_COLORS[0]))

// Sprites collected this frame.
static rlist_t list;
// The camera.
static view2d_t view;

/**
 * @brief Add one random sprite
 *
 * @param i index, used for position and layer
 * @return none
 */
static void add_sprite(int i) {
  sprite_t s = {{(float)GetRandomValue(-500, 500),
                 (float)GetRandomValue(-400, 400), SPRITE_SIZE, SPRITE_SIZE},
                LAYER_COLORS[i % LAYERS],
                i % LAYERS};
  rlist_push(&list, s);
}

/**
 * @brief Fill the list with random sprites and sort it
 *
 * @param none
 * @return none
 */
static void fill_world(void) {
  rlist_init(&list);
  for (int i = 0; i < SPRITES; ++i)
    add_sprite(i);
  rlist_sort(&list);
}

/**
 * @brief Draw one sprite through the camera
 *
 * @param s sprite
 * @return none
 */
static void draw_one(const sprite_t *s) {
  Vector2 center = {(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  Vector2 p = view2d_to_screen(&view, (Vector2){s->rect.x, s->rect.y}, center);
  Rectangle r = {p.x, p.y, s->rect.width * view.zoom,
                 s->rect.height * view.zoom};
  DrawRectangleRec(r, s->color);
}

/**
 * @brief Draw every sprite in sorted order
 *
 * @param none
 * @return none
 */
static void draw_sprites(void) {
  for (int i = 0; i < rlist_count(&list); ++i)
    draw_one(rlist_at(&list, i));
}

/**
 * @brief Draw the fixed UI layer
 *
 * @param none
 * @return none
 */
static void draw_ui(void) {
  DrawRectangle(SCREEN_W - 110, 10, 100, 30, (Color){0, 0, 0, 40});
  DrawText("UI layer", SCREEN_W - 100, 18, 16, DARKGRAY);
}

/**
 * @brief Draw the statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("sprites %d  zoom %.2f  target %.0f,%.0f",
                      rlist_count(&list), view.zoom, view.target.x,
                      view.target.y),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move   wheel zoom   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Pan the camera with the keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_move(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  view.target.x += dx * CAM_SPEED * dt;
  view.target.y += dy * CAM_SPEED * dt;
}

/**
 * @brief Zoom with the wheel
 *
 * @param none
 * @return none
 */
static void update_zoom(void) {
  float wheel = GetMouseWheelMove();
  view.zoom =
      view2d_clamp_zoom(view.zoom * powf(1.1f, wheel), ZOOM_MIN, ZOOM_MAX);
}

/**
 * @brief Advance the camera
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_move(dt);
  update_zoom();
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
  draw_sprites();
  draw_ui();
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
 * @brief Open the window and fill the world
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x26: 2D Renderer");
  view = (view2d_t){{0, 0}, 1.0f};
  fill_world();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x26-2d-renderer
make run
```

Pan with `WASD`, zoom with the wheel: the grid of colored sprites scales around the camera center.

## Line by line

### `rlist_t`

A fixed array and a count - the same shape as every bounded list in this book. 256 sprites x 28 bytes is 7 KB, and no allocation happens per frame.

### `rlist_push`

Capacity check, store, increment. Returns `false` instead of overflowing.

### `insert` and `rlist_sort`

```c
sprite_t key = l->items[i];
int j = i - 1;
while (j >= 0 && l->items[j].layer > key.layer)
  l->items[j + 1] = l->items[j], --j;
l->items[j + 1] = key;
```

The classic insertion: take one element, shift larger neighbours right, drop it into the gap. The comparison is strict (`>`), so equal layers are never shifted - that is exactly what makes the sort stable. The outer loop starts at 1 because a single element is already sorted.

### `rlist_at`

Bounds-checked accessor returning a pointer. Callers never index the array directly, so the count invariant stays in one place.

### `view2d_t`

Two fields: where the camera looks, and how much. That is a full 2D camera without rotation; adding an angle would mean rotating around the target.

### `view2d_to_screen`

Offset from the target, scale by zoom, add the screen center. Every term has a job.

### `view2d_to_world`

The exact inverse: subtract the center, divide by zoom, add the target. It is what you call with `GetMousePosition()` to know what the player clicked.

### `view2d_clamp_zoom`

Nested ternary clamp. Zoom must stay positive for the inverse and for sane drawing.

### `add_sprite` and `fill_world`

Random world positions in `[-500, 500] x [-400, 400]`, one of four colors, and a layer equal to the color index. The list is sorted once, because the sprites do not move. In a real game you would clear, push and sort every frame.

### `draw_one`

World position to screen, size scaled by zoom, then one `DrawRectangleRec`. The camera is applied by hand instead of using raylib's `Camera2D`, so the math is visible - `0x1D` did the same for 3D.

### `draw_sprites`

Iterates in sorted order - the painter's order.

### `draw_ui`

Drawn after the world and not transformed: fixed screen coordinates. The UI does not zoom.

### `draw_hud`

Statistics in screen space, also untransformed.

### `update_move` and `update_zoom`

`dx` and `dy` from the keys, scaled by `dt`; the wheel changes zoom by 10% per notch through `powf`.

### `game_run`

Sets the camera, fills the world once, then loops.

## Under the hood

- **Draw order versus batching.** raylib batches shapes, but the order you submit still determines what covers what. A renderer that reorders by texture would need a separate z for correctness.
- **Layers versus z.** An integer layer is a coarse sort key; a float z allows finer ordering but invites precision ties. Many 2D engines use both: layer first, then y.
- **Stable sorting.** Insertion sort is stable and cheap for small n. `qsort` is not stable; to use it you would sort by `(layer, push_index)`.
- **Camera as a matrix.** The transform is a translation and a scale: `screen = S * (world - target) + center`. A `Camera2D` in raylib builds exactly this matrix and can also rotate.
- **World units.** Positions here are world units, and zoom decides how many pixels each is. The same world renders at any window size.
- **UI separation.** Screen-space UI avoids zooming text into illegibility and simplifies hit testing.
- **Culling.** With 60 sprites everything draws. A real renderer skips sprites outside the view rectangle - a cheap check using the camera bounds.
- **Sorting cost.** O(n²) worst case for insertion; with n bounded at 256 it is at most 32k comparisons, negligible. A frame of 100k sprites would need a better sort.
- **Determinism.** Sprites are generated once with raylib's random, and the stable sort means the same list draws the same way every frame.

## Testing

`make test` runs `tests/render_test.c` against the real `rlist.c` and `view2d.c`:

- a new list is empty and `rlist_at` rejects out-of-range
- pushed sprites keep their order
- sorting orders by layer and keeps same-layer push order
- the list stops at capacity
- a world point maps to the expected screen point through center and zoom
- screen/world conversion round-trips
- zoom clamps at both ends

The stability test is the important one: it fails if the sort ever swaps equal layers.

## Common mistakes

- **Drawing in push order without sorting.** Later layers can end up behind earlier ones.
- **An unstable sort.** Same-layer sprites flicker.
- **Forgetting the camera offset.** Everything piles at the top-left.
- **Using the camera transform for UI.** The interface moves and zooms with the world.
- **Dividing by a zero zoom.** Clamp before inverting.
- **Mixing world units and pixels.** Pick one per variable and name it.
- **Keeping pointers into the list across pushes.** They can be invalidated by sorting.
- **Sorting every frame for static content.** Sort once.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` shows 60 squares; red ones are always on top and light gray ones at the back.
- The wheel zooms around the middle of the window, and the zoom stops at 0.25 and 4.00 in the HUD.
- The "UI layer" box stays in its corner while you pan and zoom.
- `make test` passes, including the check that sprites in the same layer keep their order.

## Exercises

1. Add a `y` tie-break inside a layer (higher y on top).
2. Draw only sprites inside the camera view.
3. Add rotation to the camera and the inverse transform.
4. Move sprites every frame and re-sort.
5. Draw a minimap with a second camera.
6. Batch sprites by texture once textures exist.
7. Add a text sprite kind and draw strings through the list.
8. Compare insertion sort with `qsort` plus a `(layer, index)` key.

## Answers

1. Extend the comparison: an entry must move when its layer is larger, or when the layers are equal and its `rect.y` is larger. Sprites lower on the screen are then drawn later and cover those behind them.
2. Turn the window's two corners into world points with `view2d_to_world` and skip sprites whose rectangle does not overlap that area. Show the number drawn in the HUD. At zoom 4 the view covers only 200x112 world units.
3. Subtract the target, rotate by the angle with sine and cosine, then scale and add the center. The inverse does the opposite in reverse order: subtract the center, divide by the zoom, rotate back, add the target.
4. Change the rectangles and call `rlist_sort` each frame. Insertion sort is quick on a list that is already almost in order: with nothing out of place it makes only 59 comparisons for 60 sprites.
5. Use a second `view2d_t` with zoom 0.1 and a small rectangle's middle as the center. The same draw function works, because it takes everything from the view. `BeginScissorMode` keeps the sprites inside the corner.
6. Sort by layer first and by texture second. Every change of texture ends a batch, so neighbors with the same texture are drawn together. The layer must stay first, or the order on the screen breaks.
7. Add a kind and a `const char *` to `sprite_t`, and let `draw_one` choose between `DrawRectangleRec` and `DrawText`. The text must live until the list has been drawn; `TextFormat` reuses its buffers, so copy it.
8. `qsort` does not promise to keep equal elements in order, so the index in the key is needed to break ties. For 60 sprites the difference is hard to measure. In random order, insertion sort needs about n²/4 moves, about 16,000 for 256 sprites.

## What you learned

- A renderer collects draw requests, orders them, and submits them.
- 2D uses the painter's algorithm, so layer order is correctness.
- A stable sort keeps same-layer sprites in push order and the frame deterministic.
- A 2D camera is a target, a zoom and a screen center, with an inverse for picking.
- UI is drawn in screen space, outside the camera transform.
- World units and screen pixels are different spaces with explicit conversions.

## Next

[Lesson 0x27 - UI Widgets](chapter-0x27-ui-widgets.md): buttons, panels and immediate-mode
widgets on top of the renderer.
