# Lesson 0x4E - Depth Buffer

> **Before you start:** [Lesson 0x4D - Post-processing](chapter-0x4D-post-processing.md)
>
> **Goal:** understand the depth buffer - one depth per pixel that decides which fragment is visible - by drawing boxes in a deliberately bad order and toggling the depth test. Also compute how perspective depth is distributed, to see why near-plane choice causes z-fighting.
>
> **Files:** [`lessons/0x4E-depth-buffer/`](../lessons/0x4E-depth-buffer/)

Controls: `T` toggles the depth test, `WASD` move, arrows look, `Esc` exits.

By the end you will be able to explain the depth test, the comparison functions, why opaque geometry can draw in any order with it, why depth precision is concentrated near the camera, and what to do about z-fighting.

## What you need

- Lesson `0x4D` finished
- `clang-format` for the format check

## What the depth buffer is

Alongside the color buffer (one color per pixel), the GPU keeps a **depth buffer**: one depth value per pixel, initialized to the far distance.

Each fragment, before it can write color, runs the **depth test**:

```
if (test(incoming_depth, stored_depth)):
  stored_depth = incoming_depth   // if depth writes are on
  color = fragment
```

Closer fragments pass the default test (`LESS`), so the pixel keeps the nearest surface. That is why opaque geometry can be drawn in any order - the buffer remembers what is in front. It is also why the bad draw order in the demo only fails when the test is off.

## The comparison functions

The classic set, from OpenGL:

| Function | Passes when incoming is |
| --- | --- |
| NEVER | never |
| LESS | `<` stored |
| EQUAL | `==` stored |
| LEQUAL | `<=` stored |
| GREATER | `>` stored |
| GEQUAL | `>=` stored |
| ALWAYS | always |

With default window depth, smaller is closer. The implementation encodes each function as the *range* of comparison results it accepts:

```c
static const int RANGE[][2] = {{1, 0}, {-1, -1}, {0, 0}, {-1, 0},
                               {1, 1}, {0, 1},  {-9, 9}};
int cmp = incoming < stored ? -1 : (incoming > stored ? 1 : 0);
return cmp >= RANGE[fn][0] && cmp <= RANGE[fn][1];
```

`cmp` is -1, 0 or 1. NEVER is the empty range `{1, 0}`, LESS is `{-1, -1}`, EQUAL `{0, 0}`, LEQUAL `{-1, 0}`, and ALWAYS a range wide enough for everything. One array replaces a seven-case switch.

## Depth writes

The test decides whether a fragment is visible; the **depth write** decides whether it updates the stored value. They are separate switches:

- Opaque: test on, write on.
- Transparent: test on, write **off** - otherwise a translucent pixel blocks everything behind it (`0x45`).
- Overlays/debug: test off, write off - draw on top regardless.

The demo switches the test off and restores it after drawing. In OpenGL a disabled test also stops depth writes, so the boxes leave no trace in the depth buffer.

## Precision and z-fighting

The perspective projection maps view distance nonlinearly into `[0, 1]`:

```
d = (1 - near/z) * far/(far - near)     window depth
z = near*far / (far - d*(far - near))   view distance (linearize)
```

Near the camera, `z` changes fast with `d`; far away, a huge range of `z` shares a tiny slice of `d`. With `near = 0.1` and `far = 1000`:

```
d = 0.5  -> z = 0.2 units
d = 0.9  -> z = 1.0 units
d = 0.99 -> z = 9.9 units
```

Half the depth buffer's precision is spent within 20 centimeters of the camera. That is why:

- the **near plane dominates precision** - pushing it out from 0.1 to 1 multiplies far-field precision by 10,
- two nearly coplanar surfaces can quantize to the same depth and **z-fight** (flickering stripes as the camera moves),
- **reversed-Z** (store `1 - d`, use `GREATER`) concentrates precision where it is needed and is nearly free.

Fixes for z-fighting: move the surfaces apart, push the near plane out, use reversed-Z, use a logarithmic depth buffer, or apply polygon offset for decals.

## Reading depth

The depth buffer is not only for hidden-surface removal. As a texture it enables:

- **depth-based fog** (`0x47`),
- **depth of field** - blur by distance,
- **outlines** - edge-detect the depth,
- **SSAO** - compare depth with neighbors,
- **soft particles** - fade where a particle approaches geometry,
- **reconstruction** - recover world position from depth and the camera.

The demo displays the precision table live, which makes the nonlinearity concrete.

## New words

| Word | Meaning |
| --- | --- |
| depth buffer | per-pixel depth of the nearest fragment |
| depth test | comparison deciding visibility |
| depth write | updating the stored depth |
| z-buffer | another name for the depth buffer |
| window depth | the normalized `0..1` value stored |
| linearize | convert window depth back to view distance |
| z-fighting | two surfaces alternating at equal depth |
| near plane | closest visible distance, dominates precision |
| reversed-Z | storing inverted depth with `GREATER` |
| early-Z | hardware depth test before shading |
| depth pre-pass | drawing depth first, then shading visible fragments |
| polygon offset | bias depth to settle coplanar decals |
| soft particles | fading sprites near geometry using depth |

## The code

```
src/
  main.c      <- entry point
  game.c      <- boxes, camera and the toggle
  game.h
  depth.c     <- comparison functions and linearization
  depth.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  depth_test.c <- every function, both ends, nonlinearity, roundtrip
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
// src/depth.h
#ifndef DEPTH_H
#define DEPTH_H

#include <stdbool.h>

/**
 * @brief Depth comparison functions, as in OpenGL
 */
typedef enum {
  DEPTH_NEVER,   // Never passes.
  DEPTH_LESS,    // Incoming closer than stored.
  DEPTH_EQUAL,   // Incoming equal to stored.
  DEPTH_LEQUAL,  // Incoming closer or equal.
  DEPTH_GREATER, // Incoming farther than stored.
  DEPTH_GEQUAL,  // Incoming farther or equal.
  DEPTH_ALWAYS,  // Always passes.
  DEPTH_FUNCS,   // Number of functions.
} depth_func_t;

/**
 * @brief Whether a fragment passes the depth test
 *
 * Smaller depth means closer in the default window depth.
 *
 * @param fn comparison
 * @param incoming fragment depth
 * @param stored depth already in the buffer
 * @return true when the fragment passes
 */
bool depth_test(depth_func_t fn, float incoming, float stored);

/**
 * @brief View distance from a window depth value
 *
 * The perspective depth buffer is nonlinear: most of 0..1 covers distances
 * near the camera.
 *
 * @param d window depth, 0..1
 * @param near near plane distance
 * @param far far plane distance
 * @return view-space distance
 */
float depth_linearize(float d, float near, float far);

/**
 * @brief Window depth for a view distance, the inverse of linearize
 *
 * @param z view distance
 * @param near near plane distance
 * @param far far plane distance
 * @return window depth, 0..1
 */
float depth_from_view(float z, float near, float far);

#endif // DEPTH_H
```

```c
// src/depth.c
#include "depth.h"

bool depth_test(depth_func_t fn, float incoming, float stored) {
  static const int RANGE[][2] = {{1, 0}, {-1, -1}, {0, 0}, {-1, 0},
                                 {1, 1}, {0, 1},   {-9, 9}};
  if (fn < 0 || fn >= DEPTH_FUNCS)
    return false;
  int cmp = incoming < stored ? -1 : (incoming > stored ? 1 : 0);
  return cmp >= RANGE[fn][0] && cmp <= RANGE[fn][1];
}

float depth_linearize(float d, float near, float far) {
  return near * far / (far - d * (far - near));
}

float depth_from_view(float z, float near, float far) {
  return (1.0f - near / z) * far / (far - near);
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "depth.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

// Boxes drawn.
#define COUNT 8
// Box size in world units.
#define SIZE 3.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f
// Near and far used for the precision display.
#define NEAR_Z 0.1f
#define FAR_Z 1000.0f

// Box centers, near to far.
static Vector3 boxes[COUNT];
// Colors by box.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};
// The camera.
static cam_t cam;
// Depth test on.
static bool depth_on = true;

/**
 * @brief Place the boxes from the camera outward
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < COUNT; ++i)
    boxes[i] = (Vector3){(float)(i % 2 ? 2 : -2), 1.0f, -(float)i * 3.0f};
}

/**
 * @brief Draw the boxes nearest first, the wrong order without depth
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < COUNT; ++i) {
    DrawCube(boxes[i], SIZE, SIZE, SIZE, COLORS[i % 4]);
    DrawCubeWires(boxes[i], SIZE, SIZE, SIZE, DARKGRAY);
  }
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
 * @brief Turn and move the camera
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Read the depth key
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_T))
    depth_on = !depth_on;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  update_keys();
}

/**
 * @brief Draw the boxes, bypassing the depth test when off
 *
 * @param none
 * @return none
 */
static void draw_boxes_maybe(void) {
  rlDrawRenderBatchActive();
  if (!depth_on)
    rlDisableDepthTest();
  draw_boxes();
  rlDrawRenderBatchActive();
  rlEnableDepthTest();
}

/**
 * @brief Draw the scene with or without the depth test
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(30, 1.0f);
  draw_boxes_maybe();
  EndMode3D();
}

/**
 * @brief Draw the precision table line
 *
 * @param none
 * @return none
 */
static void draw_table(void) {
  DrawText(TextFormat("window depth 0.5/0.9/0.99 -> %.1f/%.1f/%.1f units",
                      depth_linearize(0.5f, NEAR_Z, FAR_Z),
                      depth_linearize(0.9f, NEAR_Z, FAR_Z),
                      depth_linearize(0.99f, NEAR_Z, FAR_Z)),
           10, 30, 16, GRAY);
}

/**
 * @brief Draw the depth state and the precision table
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("depth test %s", depth_on ? "on" : "off"), 10, 10, 16,
           DARKGRAY);
  draw_table();
  DrawText("T: depth test   WASD move   arrows look   Esc quit", 10, 50, 16,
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
 * @brief Open the window and spawn the boxes
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4E: Depth Buffer");
  cam = (cam_t){{0, 4, 12}, 0.0f, -0.2f};
  spawn();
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
cd lessons/0x4E-depth-buffer
make run
```

Press `T`: the far boxes paint over the near ones even though they are behind - the depth test was the only thing preventing it.

## Line by line

### `depth_test`

`cmp` classifies the fragment as closer, equal or farther. The range table says which results each function accepts: NEVER accepts nothing (`{1, 0}` is empty), LESS only -1, EQUAL only 0, LEQUAL -1 or 0, and ALWAYS accepts every possible value. An out-of-range function returns false.

The range encoding is the whole 7-case switch compressed into data - and it makes the semantics of each function explicit.

### `depth_linearize`

The inverse of the perspective divide. At window depth 0 it returns `near`, at 1 it returns `far`, and in between it is wildly nonlinear - the point of the test.

### `depth_from_view`

The forward direction. Together they round-trip, which the test checks.

### `spawn` and `draw_boxes`

Boxes from the camera outward, drawn nearest first. Without the depth test, later (farther) boxes overwrite earlier ones - visibly wrong. With it, the nearest fragment wins regardless of order.

### `draw_world`

Opens the 3D block, draws the grid, then the boxes.

### `draw_boxes_maybe`

`rlDisableDepthTest` before the draws, `rlEnableDepthTest` after - always restore the global GPU state. The two `rlDrawRenderBatchActive` calls are essential. raylib collects cubes in a batch and sends them later, but the switch acts at once. Without the second call the test would be back on by the time the boxes reach the GPU, and `T` would change nothing.

### `draw_hud`

The toggle state plus a live table of what window depth 0.5, 0.9 and 0.99 mean in world units at `near = 0.1`, `far = 1000`. The numbers make the precision concentration undeniable.

### The rest

Camera movement, the toggle, the frame, the loop - the standard skeleton.

## Under the hood

- **Format.** Hardware depth is typically 24-bit (often `D24S8` with stencil). 16-bit depth is visibly worse.
- **Early-Z.** The GPU can run the depth test before the fragment shader, skipping shaded work for hidden fragments - unless the shader writes depth or discards (`0x4C`).
- **Hierarchical-Z.** Coarse depth tiles let whole regions be rejected before per-pixel tests.
- **Depth pre-pass.** Render depth only, then shade with `EQUAL` - avoids overdraw on expensive shaders.
- **Reversed-Z.** With floating-point depth, storing `1 - d` and testing `GREATER` puts precision where the eye needs it. Common on modern engines.
- **Z-fighting.** Equal quantized depth for coplanar surfaces. Polygon offset biases one surface; separating geometry is the real fix.
- **Logarithmic depth.** An alternative projection that distributes precision evenly over a huge range.
- **Depth reads.** Depth textures feed fog, DOF, SSAO, outlines and soft particles (`0x4D`).
- **Transparency.** Blended geometry tests depth but does not write it, and sorts back to front (`0x45`).

## Testing

`make test` runs `tests/depth_test.c` against the real `depth.c`:

- every comparison function agrees with its definition
- window depth 0 and 1 map to the near and far distances
- the midpoint is much closer than the arithmetic middle (nonlinearity)
- linearize and project round-trip

The nonlinearity test is what documents the z-fighting discussion with numbers.

## Common mistakes

- **Drawing transparent objects with depth writes on.** They hide what is behind.
- **Forgetting to re-enable the depth test.** Later panels vanish.
- **Changing GPU state without sending the batch first.** The change then applies to the wrong draws.
- **A tiny near plane.** Precision collapses far away.
- **Assuming depth is linear.**
- **Comparing window depth with world distance.** Linearize first.
- **Coplanar decals without offset.** Z-fighting.
- **Clearing depth incorrectly between passes.** Old surfaces survive.
- **Using `EQUAL` with floating-point depth.** Rarely equal.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With the test on, near boxes hide far ones. After `T`, the last (farthest) box is painted over the nearer ones.
- The HUD reads 0.2/1.0/9.9 units.
- You can check the middle value: `0.1 * 1000 / (1000 - 0.9 * 999.9) = 1.0`.
- `make test` passes.

## Exercises

1. Draw a wireframe overlay twice - with and without the depth test - and compare.
2. Implement reversed-Z by flipping the projection and the comparison.
3. Adjust the near plane at run time and watch z-fighting appear and vanish.
4. Add a decal quad on a wall with and without polygon offset.
5. Visualize the depth buffer as a grayscale image.
6. Implement a depth pre-pass and measure overdraw.
7. Reconstruct world position from depth and the camera.
8. Add soft particles that fade near geometry using depth.

## Answers

1. Draw the wires inside `rlDisableDepthTest`, with a batch flush on both sides. Hidden edges then shine through the solid boxes.
2. Store `1 - d`, clear the buffer to 0, and use `GREATER`. It helps only with a floating-point depth format.
3. Call `rlSetClipPlanes(near, far)` before `BeginMode3D`. With near at 0.001, two surfaces 0.01 apart begin to flicker about 13 units away on a 24-bit depth buffer; with near at 0.1 that point moves out to about 130 units.
4. Without an offset the decal flickers in stripes. Moving it 0.01 along the wall normal has the same effect as a polygon offset.
5. Draw the depth texture of a render target through a shader that outputs `linear / far`. Without linearizing, almost everything looks white.
6. Draw everything once with `rlColorMask(false, false, false, false)`, then again with the depth function set to `EQUAL`. Each pixel is shaded once.
7. Linearize the depth, then multiply the unnormalized view ray of the pixel (forward part 1) by it and add the camera position.
8. Fade by `clamp((scene_depth - particle_depth) / 0.5, 0, 1)`. The smoke then has no hard line where it meets the floor.

## What you learned

- The depth buffer stores the nearest depth per pixel, making opaque order irrelevant.
- The comparison functions form a family expressible as accepted result ranges.
- Depth tests and depth writes are separate controls, and transparency needs writes off.
- Perspective depth is nonlinear, concentrating precision near the camera, which is why the near plane matters and z-fighting happens.
- Reversed-Z and near-plane tuning are the practical precision fixes.
- Depth as a texture powers fog, DOF, SSAO, outlines and soft particles.

## Next

[Lesson 0x4F - Color Space](chapter-0x4F-color-space.md): sRGB, linear light and why gradients look wrong when you skip the conversion.
