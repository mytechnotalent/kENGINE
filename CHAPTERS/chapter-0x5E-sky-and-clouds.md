# Lesson 0x5E - Sky and Clouds

> **Before you start:** [Lesson 0x5D - Sprite Lighting](chapter-0x5D-sprite-lighting.md)
>
> **Goal:** a sky with depth. All layers turn together with the view, but when you walk, near hills slide past far mountains, and the sun stays where it is. The layers wrap around, and the clouds also drift. The offsets are tested; the panorama is drawn from generated textures.
>
> **Files:** [`lessons/0x5E-sky-and-clouds/`](../lessons/0x5E-sky-and-clouds/)

Controls: move the mouse to look around, `A`/`D` walk sideways, `Esc` exits.

By the end you will be able to explain parallax, why turning moves all layers equally while walking does not, how a wrapping layer is offset and drawn, why textures must tile seamlessly, and how pitch shifts layers vertically.

## What you need

- Lesson `0x5D` finished
- `clang-format` for the format check

## Turning and walking

The view can change in two ways, and the sky answers them differently.

**Turning.** When you turn your head, everything in view slides sideways by the same amount: the tree next to you, the mountains and the clouds. Hold a finger in front of you, look past it and *turn* without moving your eye: finger and wall stay together.

```
shift = angle * pixels_per_radian
```

**Walking.** When you step sideways, near things slide a lot and far things barely. This is **parallax**. For small steps the angle changes by `step / distance`:

```
shift = step / distance * pixels_per_radian
```

The demo uses 4608 pixels for a full turn, so one radian is `4608 / 6.283 = 733` pixels. A step of 10 units moves

| Layer | Distance | Shift |
| --- | --- | --- |
| hills | 50 | `10 / 50 * 733 = 147` pixels |
| mountains | 400 | 18 pixels |
| clouds | 1500 | 5 pixels |
| sun | practically infinite | 0 |

The sun is so far away that no walk moves it. A 3D sky works the same way: it follows the turning of the camera and ignores its position.

Both shifts go into one function:

```c
return wrap(yaw * SKY_SCALE + walk / depth * SKY_SCALE, size);
```

Many 2D games also let layers move at different speeds when the view *turns*. That looks nice, but it is not what an eye sees, and the layers no longer fit together after a full turn.

## Wrapping

A layer is a texture of width `W`. The offset is wrapped into `0..W`:

```c
static float wrap(float v, float size) {
  float m = fmodf(v, size);
  return m < 0.0f ? m + size : m;
}
```

Negative angles (looking left) must wrap into range too - `fmodf` keeps the sign, so add `size` once. This is the same positive-modulo from `0x08` and `0x58`.

Drawing repeats the texture enough times to cover the screen:

```c
for (int i = 0; i < 3; ++i)
  DrawTexture(tex, (int)((float)i * (float)LAYER_W - offset), (int)y, WHITE);
```

Three copies of a 512-wide layer cover an 800-wide window for any offset.

## Seamless tiling

Wrapping only works if the layer's left and right edges match. Two techniques in the demo:

- **Clouds:** every circle is drawn three times, at `x`, `x - W` and `x + W`, so one crossing the seam appears on the other side.
- **Mountains:** the peaks are 64 pixels wide and their heights repeat every 4 peaks, so every 256 pixels. `W` is 2 times that, and the edges align.

A texture with a visible seam looks like a rotating door in the sky - a classic bug.

## Drift

Clouds move even when the viewer is still:

```c
float sky_drift(float base, float time, float speed, float size) {
  return wrap(base + time * speed, size);
}
```

`base` is the offset from `sky_layer`, plus `time * speed`, wrapped. Negative speeds wrap the same way.

## A full turn must fit

After a full turn the picture has to look exactly as before. The layer is 512 pixels wide and repeats, so the turn must be a whole number of layers: `9 * 512 = 4608`. With 4700 pixels per turn, every layer would jump by 92 pixels at the moment the angle goes from `2 pi` back to 0.

## Vertical: pitch

Looking up moves everything down, again by the same amount for every layer:

```
horizon = 330 + pitch * 733
```

Ground, hills, mountains, clouds and sun are all placed relative to the horizon, so no gap can open between them. Looking up by 0.1 radians (about 6 degrees) moves the horizon from row 330 to 403. The pitch is limited to 0.2, because flat layers cannot show the sky above your head.

## The demo

- A sky gradient, the sun and drifting clouds.
- Gray mountains and green hills at different distances.
- The mouse turns the view: a sweep over the whole window is a full turn.
- `A` and `D` walk sideways: the hills rush by, the mountains creep, the sun stays.

## New words

| Word | Meaning |
| --- | --- |
| parallax | nearer things shift more when you move |
| skybox | cube of textures around the world |
| skydome | sphere of sky geometry |
| panorama | wide wrapping sky image |
| layer | one depth of the sky |
| seamless | edges matching when tiled |
| drift | motion independent of the viewer |
| horizon | where sky meets ground |
| pitch | vertical view angle |
| yaw | horizontal view angle |

## The code

```
src/
  main.c      <- entry point
  game.c      <- layers, textures and drawing
  game.h
  sky.c       <- layer offsets, sun position and drift
  sky.h
tests/
  sky_test.c  <- full turn, rotation, walking, wrapping, sun, drift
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
// src/sky.h
#ifndef SKY_H
#define SKY_H

// Full turn in radians.
#define SKY_TAU 6.2831853f
// Pixels the picture moves per full turn: 9 layers of 512 pixels.
#define SKY_TURN 4608.0f
// Pixels per radian.
#define SKY_SCALE (SKY_TURN / SKY_TAU)

/**
 * @brief Offset into a horizontally wrapping layer
 *
 * @param yaw view angle in radians
 * @param walk steps to the right, in world units
 * @param depth distance of the layer, INFINITY for the farthest sky
 * @param size layer width in pixels
 * @return offset in 0..size
 */
float sky_layer(float yaw, float walk, float depth, float size);

/**
 * @brief Screen offset of a single far object such as the sun
 *
 * @param bearing direction of the object in radians
 * @param yaw view angle in radians
 * @return pixels right of the screen center, within half a turn
 */
float sky_object(float bearing, float yaw);

/**
 * @brief Offset with drift over time
 *
 * @param base starting offset
 * @param time seconds
 * @param speed pixels per second
 * @param size layer width
 * @return wrapped offset
 */
float sky_drift(float base, float time, float speed, float size);

#endif // SKY_H
```

```c
// src/sky.c
#include "sky.h"
#include <math.h>

/**
 * @brief Wrap a value into 0..size
 *
 * @param v value
 * @param size wrap length
 * @return wrapped value
 */
static float wrap(float v, float size) {
  float m = fmodf(v, size);
  return m < 0.0f ? m + size : m;
}

float sky_layer(float yaw, float walk, float depth, float size) {
  return wrap(yaw * SKY_SCALE + walk / depth * SKY_SCALE, size);
}

float sky_object(float bearing, float yaw) {
  float turn = wrap(bearing - yaw + SKY_TAU / 2.0f, SKY_TAU);
  return (turn - SKY_TAU / 2.0f) * SKY_SCALE;
}

float sky_drift(float base, float time, float speed, float size) {
  return wrap(base + time * speed, size);
}
```

```c
// src/game.c
#include "game.h"
#include "sky.h"
#include "raylib.h"

// Layer width in pixels.
#define LAYER_W 512
// Layer heights.
#define CLOUD_H 128
#define MOUNT_H 128
// Layer distances in world units.
#define CLOUD_D 1500.0f
#define MOUNT_D 400.0f
#define HILL_D 50.0f
// Walking speed in units per second and direction of the sun.
#define SPEED 20.0f
#define SUN 0.35f
// Screen row of the horizon when looking straight ahead.
#define HORIZON 330.0f
// Cloud drift in pixels per second.
#define DRIFT 18.0f
// Pitch limit in radians.
#define PITCH_MAX 0.2f

// Layer textures.
static Texture2D clouds;
static Texture2D mountains;
static Texture2D hills;
// View angles.
static float yaw;
static float pitch;
// Steps to the right in world units.
static float walk;
// Seconds since start.
static float t;

/**
 * @brief Draw one cloud circle, wrapped across the seam
 *
 * @param img image
 * @param x column
 * @param y row
 * @param r radius
 * @return none
 */
static void cloud_circle(Image *img, int x, int y, int r) {
  for (int k = -1; k <= 1; ++k)
    ImageDrawCircle(img, x + k * LAYER_W, y, r, WHITE);
}

/**
 * @brief Build the cloud layer
 *
 * @param none
 * @return image
 */
static Image cloud_image(void) {
  Image img = GenImageColor(LAYER_W, CLOUD_H, BLANK);
  for (int i = 0; i < 8; ++i)
    cloud_circle(&img, GetRandomValue(0, LAYER_W), GetRandomValue(30, 80),
                 GetRandomValue(18, 34));
  ImageColorReplace(&img, WHITE, (Color){255, 255, 255, 200});
  return img;
}

/**
 * @brief Draw one peak of a ridge, 64 pixels wide
 *
 * @param img layer image
 * @param k peak number from the left
 * @param y row of the peak
 * @param c color
 * @return none
 */
static void peak(Image *img, int k, float y, Color c) {
  float x = (float)k * 64;
  ImageDrawTriangle(img, (Vector2){x + 32, y}, (Vector2){x, MOUNT_H},
                    (Vector2){x + 64, MOUNT_H}, c);
}

/**
 * @brief Build one ridge layer, periodic across the seam
 *
 * @param c color
 * @param top row of the highest peak
 * @return image
 */
static Image ridge_image(Color c, float top) {
  Image img = GenImageColor(LAYER_W, MOUNT_H, BLANK);
  for (int k = 0; k < LAYER_W / 64; ++k)
    peak(&img, k, top + (float)((k & 3) * 10), c);
  return img;
}

/**
 * @brief Draw the sky gradient and the ground below the horizon
 *
 * @param horizon screen row
 * @return none
 */
static void draw_backdrop(int horizon) {
  DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, SKYBLUE, RAYWHITE);
  DrawRectangle(0, horizon, SCREEN_W, SCREEN_H, DARKGREEN);
  DrawRectangle(0, horizon, SCREEN_W, 8, LIME);
}

/**
 * @brief Draw the sun at its place in the sky
 *
 * @param horizon screen row
 * @return none
 */
static void draw_sun(int horizon) {
  float x = (float)SCREEN_W / 2.0f + sky_object(SUN, yaw);
  DrawCircle((int)x, horizon - 240, 36, GOLD);
}

/**
 * @brief Draw one wrapping layer three times
 *
 * @param tex layer texture
 * @param offset wrapped offset
 * @param y top in pixels
 * @return none
 */
static void draw_layer(Texture2D tex, float offset, float y) {
  for (int i = 0; i < 3; ++i)
    DrawTexture(tex, (int)((float)i * (float)LAYER_W - offset), (int)y, WHITE);
}

/**
 * @brief Offset of one layer for the current view
 *
 * @param depth layer distance in world units
 * @return offset in 0..LAYER_W
 */
static float offset(float depth) {
  return sky_layer(yaw, walk, depth, (float)LAYER_W);
}

/**
 * @brief Offset of the cloud layer, which also moves by itself
 *
 * @param none
 * @return offset in 0..LAYER_W
 */
static float cloud_offset(void) {
  return sky_drift(offset(CLOUD_D), t, DRIFT, (float)LAYER_W);
}

/**
 * @brief Draw the whole panorama, far to near
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  float h = HORIZON + pitch * SKY_SCALE;
  draw_backdrop((int)h);
  draw_sun((int)h);
  draw_layer(clouds, cloud_offset(), h - 270.0f);
  draw_layer(mountains, offset(MOUNT_D), h - (float)MOUNT_H);
  draw_layer(hills, offset(HILL_D), h - (float)MOUNT_H);
}

/**
 * @brief Read the mouse into yaw and pitch, and A and D into steps
 *
 * @param none
 * @return none
 */
static void update(void) {
  Vector2 m = GetMousePosition();
  t += GetFrameTime();
  walk += (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * GetFrameTime();
  yaw = (m.x / (float)SCREEN_W - 0.5f) * SKY_TAU;
  pitch = (0.5f - m.y / (float)SCREEN_H) * 2.0f * PITCH_MAX;
}

/**
 * @brief Draw the view readouts and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("yaw %.2f  pitch %.2f  walk %.0f", yaw, pitch, walk), 10,
           10, 16, DARKGRAY);
  DrawText("mouse look   A/D walk sideways   Esc quit", 10, 30, 16, GRAY);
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
  draw_scene();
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
 * @brief Upload an image and free the CPU copy
 *
 * @param img image, released here
 * @return texture
 */
static Texture2D to_texture(Image img) {
  Texture2D tex = LoadTextureFromImage(img);
  UnloadImage(img);
  return tex;
}

/**
 * @brief Load the layer textures
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  clouds = to_texture(cloud_image());
  mountains = to_texture(ridge_image(GRAY, 10.0f));
  hills = to_texture(ridge_image(DARKGREEN, 70.0f));
  SetTargetFPS(60);
}

/**
 * @brief Release the layer textures and the window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  UnloadTexture(clouds);
  UnloadTexture(mountains);
  UnloadTexture(hills);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5E: Sky");
  game_init();
  loop();
  game_close();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x5E-sky-and-clouds
make run
```

Sweep the mouse sideways: everything slides together, like a printed picture around you. Move up and down: the horizon moves with all layers. Now hold the mouse still and press `D`: the green hills run to the left, the gray mountains follow slowly, and the sun does not move.

## Line by line

### `wrap`

`fmodf` into `0..size`, adding `size` once for negatives - the wrapping primitive shared by every ring in the book.

### `sky_layer`

The shift from turning plus the shift from walking, wrapped into the layer. With `depth = INFINITY` the division gives 0, and only the turning is left.

### `sky_object`

For something that exists only once, such as the sun. The difference `bearing - yaw` is wrapped into minus half a turn to plus half a turn, then turned into pixels. Example: the sun at 0.35 and a view at 0.2 give `0.15 * 733 = 110` pixels right of the middle.

### `sky_drift`

The base offset plus time times speed, wrapped. The viewer-independent motion of the clouds.

### `cloud_circle` and `cloud_image`

One circle drawn at `x - W`, `x`, `x + W`, so it wraps across the seam. The circles are painted solid white first. `ImageColorReplace` then makes all of them slightly transparent in one go, so overlapping circles do not add up.

### `peak` and `ridge_image`

Triangles side by side. `(k & 3) * 10` gives the heights 0, 10, 20, 30, 0, 10 and so on.

### `draw_backdrop`

The sky gradient fills the window. The ground starts at the horizon.

### `draw_sun`

One circle at the position from `sky_object`, 240 rows above the horizon.

### `draw_layer`

Three copies of the texture at successive widths minus the offset - enough to cover the window for any offset.

### `offset`, `cloud_offset` and `draw_scene`

The horizon row and the offsets, then sky, sun, clouds, mountains, hills. The order is depth, far to near: the clouds cover the sun, and the mountains cover the clouds.

### `update`

Time for the drift, the mouse for yaw and pitch, `A` and `D` for the steps.

### `to_texture`

Uploads an image and frees it. The texture lives on the GPU, so the copy in main memory is no longer needed. Passing `cloud_image()` straight into `LoadTextureFromImage` would lose the pointer, and the memory could never be freed.

## Under the hood

- **Skyboxes and skydomes** in 3D: a cube or sphere of textures around the camera, sampled by view direction with no translation. The 2D layered panorama is the same idea unrolled.
- **Parallax layers** are everywhere in 2.5D games, from Sonic to scrolling shooters - several wrapping textures at different factors.
- **Seamless textures** must be authored that way; the wrapped drawing in the generator is the cheap procedural version.
- **Pitch handling** in a real skybox is the vertical angle mapping, not a layer shift; the layered approximation works for a limited range.
- **Atmospheric perspective** fades distant layers toward the horizon color - `0x47`'s fog in the sky.
- **Cloud animation** can also scroll, morph or use noise (`0x0E`).
- **Walking in all directions.** We store one number for the steps to the right, which is right for a player who walks along a line. In a full world the shift of a hill depends on where it stands around you, so near things become real 3D objects and only the far ones stay layers.
- **Performance** is a handful of texture draws - the cheapest effect in the book.

## Testing

`make test` runs `tests/sky_test.c` against the real `sky.c`:

- a full turn returns to the start for near and far layers
- turning by 0.1 moves both by 73.34 pixels
- 10 steps move the hills by 146.68 pixels, the mountains by 18.33, and an infinitely far layer not at all
- negative angles wrap into `0..size`
- the sun moves against the turn and takes the short way around
- drift advances and wraps, including negative speed

The negative-angle test is the one that catches a missing sign fix in `wrap`.

## Common mistakes

- **Moving layers at different speeds when the view turns.** The mountains slide against the hills although nobody moved.
- **Negative offsets without wrapping.** Blank margins appear.
- **Too few copies.** A gap at one end for large offsets.
- **A seam in the texture.** A visible rotating door.
- **All layers moving at the same speed when walking.** No depth.
- **A turn that is not a whole number of layers.** The sky jumps once per turn.
- **Different pitch shifts per layer.** Gaps open at the horizon.
- **Pitch not clamped.** The horizon leaves the screen.
- **Drift not wrapped.** The cloud layer runs out of texture.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Turning with the mouse never moves hills and mountains against each other.
- Holding `D` moves the hills about 8 times as fast as the mountains.
- No gap appears between the ground and the hills, whatever the pitch.
- `make test` passes.

## Exercises

1. Add a layer of birds at distance 150.
2. Generate seamless noise clouds with `0x0E`.
3. Tint layers by the time of day.
4. Add a horizon glow.
5. Implement a real cubemap skybox and compare.
6. Fade layers with atmospheric perspective (`0x47`).
7. Add stars that appear at night.
8. Drive yaw from keyboard input instead of the mouse.

## Answers

1. Draw a few short lines into a new layer image and draw it with `offset(150.0f)` between mountains and hills. Ten steps move it by 49 pixels.
2. Use value noise whose cells wrap around: `x % 8` for 8 cells across the layer. Values above 0.5 become cloud.
3. Pass a color instead of `WHITE` to `draw_layer`: orange in the evening, dark blue at night.
4. Draw a gradient of 40 rows above the horizon, from transparent to a pale yellow.
5. Draw a cube around the camera with depth writes off and use its position as the texture direction. The shader leaves out the camera position.
6. Mix the layer color with the sky color: 10% for the hills, 50% for the mountains. The far ridge looks paler.
7. Store random bearings and heights, and place each star with `sky_object`. Fade them in when the sun is down.
8. Add `(right - left) * 1.5 * dt` to `yaw`. The angle may grow without limit, because `wrap` takes care of it.

## What you learned

- Turning shifts all layers by the same number of pixels.
- Walking shifts a layer by `step / distance`, so near layers move more. That is parallax.
- A full turn must be a whole number of layer widths.
- Negative angles need the positive-modulo fix.
- Layers repeat enough times to cover the screen.
- Textures must tile seamlessly, and wrapped drawing helps generate them.
- Clouds drift with time independently of the viewer.
- Pitch moves the horizon, and all layers hang on it.

## Next

[Lesson 0x5F - 3D Milestone](chapter-0x5F-3d-milestone.md): the block's capstone, a small 3D scene assembled from the pipeline.
