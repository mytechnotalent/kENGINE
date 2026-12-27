# Lesson 0x52 - Render Scale

> **Before you start:** [Lesson 0x51 - Camera Collision](chapter-0x51-camera-collision.md)
>
> **Goal:** trade pixels for frame time. Render the scene into a target sized by a scale factor, present it stretched to the window, and let a controller adjust the scale from the measured frame time. The controller - steps, hysteresis, clamping, sizing - is tested.
>
> **Files:** [`lessons/0x52-render-scale/`](../lessons/0x52-render-scale/)

Controls: `H` toggles simulated heavy load, `R` resets the scale, `Esc` exits.

By the end you will be able to explain fixed versus dynamic resolution, how a scale controller decides, why it steps down faster than up, why the UI stays at native resolution, and what upscaling costs visually.

## What you need

- Lessons `0x25` (render targets) and `0x51` finished
- `clang-format` for the format check

## Why render scale

Fill rate - pixels shaded - is often the biggest GPU cost. Halving each dimension quarters the pixels, which can turn 20 ms into 8 ms. The image gets softer, so there are two ways to use it:

- **Fixed scale:** an art choice. Pixel-art games render at a low resolution deliberately (the "high-end look" spec in this book keeps native, but a chunky style could choose 0.5).
- **Dynamic scale:** an automatic trade. Measure the frame time and lower the resolution only when the frame budget is missed, raising it when there is headroom.

The second is what consoles and demanding PC titles do: hold the target frame rate by bending resolution instead of dropping frames.

```
measure frame time -> adjust scale -> resize target -> render -> upscale -> present
```

## The controller

```c
typedef struct {
  float scale;     // Current scale, min..max.
  float target_ms; // Frame budget.
  float min, max;  // Limits.
} dyn_t;
```

Each frame:

```c
float step = frame_ms > d->target_ms ? -DOWN
             : frame_ms < d->target_ms * SLACK ? UP
                                              : 0.0f;
d->scale = Clamp(d->scale + step, d->min, d->max);
return d->scale;
```

- **Over budget:** step down by 0.04.
- **Well under budget** (below 80%): step up by 0.02.
- **Between:** hold.

**What to measure.** Not `GetFrameTime()`. With `SetTargetFPS(60)` raylib waits at the end of a fast frame, so even an empty frame measures 16.67 ms. That is above 80% of 16.7 (13.4 ms), so the controller would see "at budget" forever and never raise the scale again. We time the *work* instead: start a clock at the top of the frame and stop it before `EndDrawing`, where the wait happens. An idle frame then measures well under 1 ms.

This clock runs on the CPU. The GPU finishes later, so a real engine also reads GPU timer queries.

Three design choices matter:

1. **Asymmetric steps.** Going down fast protects the frame rate; going up slowly prevents oscillation between two scales every frame.
2. **Hysteresis.** The `SLACK` band means the scale is only raised when there is real headroom, not when the frame is exactly at budget - otherwise it would bounce up, miss, drop, repeat.
3. **Clamping.** Below `min` the image is too blurry; above `max` you are wasting performance. 0.5 to 1.0 is a typical range.

The controller is a tiny feedback loop, and like every feedback loop it can oscillate. The hysteresis and asymmetric rates are its damping.

## Sizing

```c
int dyn_size(int full, float scale) {
  int n = (int)((float)full * scale + 0.5f);
  return n < 16 ? 16 : n;
}
```

Round to the nearest pixel and keep a usable minimum. A zero-size render target is an error.

Resizing a render texture is expensive - it allocates a framebuffer and texture - so the game recreates the target only when the integer size actually changes:

```c
if (w == tw && h == th)
  return;
UnloadRenderTexture(target);
target = LoadRenderTexture(w, h);
```

Small scale steps and a threshold keep resizes rare.

## Presenting

The scene renders into `w x h`, then one stretched draw fills the window:

```c
Rectangle src = {0, 0, (float)tw, -(float)th};
Rectangle dst = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
DrawTexturePro(target.texture, src, dst, (Vector2){0}, 0.0f, WHITE);
```

Aspect is preserved because the scale is uniform, and the y flip is the render-target convention from `0x25`.

The HUD is drawn **after** the upscale, at native resolution - so text stays sharp while the 3D scene softens. That split is standard: UI is resolution-independent, the world is scalable.

## The demo

An animated ring of circles renders into the scaled target with `TEXTURE_FILTER_POINT` (chunky pixels at low scale). `H` switches on a simulated slow renderer. It waits 24 ms at full scale and less at lower ones, in proportion to the pixels: at scale 0.8 it is `24 * 0.8 * 0.8 = 15.4` ms. The work time rises above 16.7 ms, the controller lowers the scale, and it settles at 80%, where the work fits the budget again. The circles become blocky. Press `H` again and the scale climbs back to 100% in under half a second, 2% per frame. The HUD prints the scale, the smoothed work time and the target size.

On the way down the scale dips a little too low first, because the smoothed time lags behind the real one. That is called **overshoot**.

## New words

| Word | Meaning |
| --- | --- |
| render scale | fraction of window resolution used for 3D |
| dynamic resolution | scale adjusted from frame time |
| frame budget | milliseconds per frame |
| hysteresis | holding a range to prevent oscillation |
| step size | how much the scale changes per adjustment |
| upscale | stretching the low-res image to the window |
| fill rate | pixels shaded per frame |
| GPU bound | the GPU, not the CPU, is the bottleneck |
| temporal upscale | using previous frames to reconstruct detail |
| UI scale | keeping interface elements at native resolution |

## The code

```
src/
  main.c      <- entry point
  game.c      <- target, heavy load and presentation
  game.h
  dyn.c       <- the controller and sizing
  dyn.h
tests/
  dyn_test.c  <- init, decide, clamp, size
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
// src/dyn.h
#ifndef DYN_H
#define DYN_H

// Smallest default scale.
#define DYN_MIN 0.5f
// Largest default scale.
#define DYN_MAX 1.0f

/**
 * @brief Dynamic resolution state
 */
typedef struct {
  float scale;     // Current scale, min..max.
  float target_ms; // Frame budget in milliseconds.
  float min, max;  // Scale limits.
} dyn_t;

/**
 * @brief Start at full scale
 *
 * @param d state
 * @param target_ms frame budget
 * @param min smallest scale
 * @param max largest scale
 * @return none
 */
void dyn_init(dyn_t *d, float target_ms, float min, float max);

/**
 * @brief Adjust the scale from a measured frame time
 *
 * Shrinks when over budget, grows when well under it, and holds in between.
 *
 * @param d state
 * @param frame_ms measured frame time
 * @return the new scale
 */
float dyn_update(dyn_t *d, float frame_ms);

/**
 * @brief Scale a dimension, rounding and keeping it usable
 *
 * @param full full-resolution size
 * @param scale 0..1
 * @return scaled size, at least 16
 */
int dyn_size(int full, float scale);

#endif // DYN_H
```

```c
// src/dyn.c
#include "dyn.h"
#include "raymath.h"

// Scale lost per over-budget frame.
#define DOWN 0.04f
// Scale gained per under-budget frame.
#define UP 0.02f
// Fraction of the budget below which we speed up.
#define SLACK 0.8f

void dyn_init(dyn_t *d, float target_ms, float min, float max) {
  d->target_ms = target_ms;
  d->min = min;
  d->max = max;
  d->scale = max;
}

float dyn_update(dyn_t *d, float frame_ms) {
  float step = frame_ms > d->target_ms           ? -DOWN
               : frame_ms < d->target_ms * SLACK ? UP
                                                 : 0.0f;
  d->scale = Clamp(d->scale + step, d->min, d->max);
  return d->scale;
}

int dyn_size(int full, float scale) {
  int n = (int)((float)full * scale + 0.5f);
  return n < 16 ? 16 : n;
}
```

```c
// src/game.c
#include "game.h"
#include "dyn.h"
#include "raylib.h"
#include <math.h>

// Frame budget in milliseconds (60 FPS).
#define BUDGET 16.7f
// Milliseconds the simulated load costs at full scale.
#define HEAVY_MS 24.0
// Rotation speed in radians per second.
#define SPIN 1.0f

// Render target, resized with the scale.
static RenderTexture2D target;
// Current target size.
static int tw, th;
// Dynamic resolution state.
static dyn_t dyn;
// Heavy load on.
static bool heavy;
// Time the current frame started, in seconds.
static double started;
// Rotation angle.
static float angle;
// Work of the last frame and its smoothed value, in milliseconds.
static float work, ms;

/**
 * @brief Recreate the target at a size
 *
 * @param w width
 * @param h height
 * @return none
 */
static void make_target(int w, int h) {
  UnloadRenderTexture(target);
  target = LoadRenderTexture(w, h);
  SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
  tw = w, th = h;
}

/**
 * @brief Recreate the target when its size changes
 *
 * @param none
 * @return none
 */
static void resize_target(void) {
  int w = dyn_size(SCREEN_W, dyn.scale), h = dyn_size(SCREEN_H, dyn.scale);
  if (w != tw || h != th)
    make_target(w, h);
}

/**
 * @brief Busy-wait as long as a slow renderer would need for this many pixels
 *
 * @param none
 * @return none
 */
static void heavy_work(void) {
  double seconds = HEAVY_MS * dyn.scale * dyn.scale / 1000.0;
  double end = GetTime() + (heavy ? seconds : 0.0);
  while (GetTime() < end)
    ;
}

/**
 * @brief Draw a ring of orbiting circles
 *
 * @param none
 * @return none
 */
static void draw_circles(void) {
  for (int i = 0; i < 12; ++i)
    DrawCircle((int)(tw / 2.0f + cosf(angle + (float)i) * tw * 0.3f),
               (int)(th / 2.0f + sinf(angle + (float)i) * th * 0.3f),
               tw * 0.06f, (Color){(unsigned char)(20 * i), 80, 180, 255});
}

/**
 * @brief Draw the animated scene into the target
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  BeginTextureMode(target);
  ClearBackground(RAYWHITE);
  draw_circles();
  EndTextureMode();
}

/**
 * @brief Draw the target stretched to the window
 *
 * @param none
 * @return none
 */
static void present(void) {
  Rectangle src = {0, 0, (float)tw, -(float)th};
  Rectangle dst = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
  DrawTexturePro(target.texture, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Read the load and reset keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_H))
    heavy = !heavy;
  if (IsKeyPressed(KEY_R))
    dyn.scale = dyn.max, resize_target();
}

/**
 * @brief Start the clock, advance the animation and smooth the work time
 *
 * @param none
 * @return none
 */
static void measure(void) {
  started = GetTime();
  angle += SPIN * GetFrameTime();
  ms += (work - ms) * 0.3f;
}

/**
 * @brief Measure, simulate and adjust the scale
 *
 * @param none
 * @return none
 */
static void update(void) {
  measure();
  heavy_work();
  dyn_update(&dyn, ms);
  resize_target();
  update_keys();
}

/**
 * @brief Draw the scale, the times and the size
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("scale %.0f%%   work %.1f / %.1f ms   %dx%d",
                      dyn.scale * 100.0f, ms, dyn.target_ms, tw, th),
           10, 10, 16, DARKGRAY);
  DrawText("H: heavy load   R: reset scale   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame and time the work before the frame cap waits
 *
 * @param none
 * @return none
 */
static void draw(void) {
  draw_scene();
  BeginDrawing();
  present();
  draw_hud();
  work = (float)(GetTime() - started) * 1000.0f;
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
 * @brief Set up the scale, target and frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  dyn_init(&dyn, BUDGET, DYN_MIN, DYN_MAX);
  resize_target();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x52: Render Scale");
  game_init();
  loop();
  UnloadRenderTexture(target);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x52-render-scale
make run
```

Press `H`: the target shrinks to 640x360, 80% of the window, and the circles get blocky. Press `H` again: the scale recovers.

## Line by line

### `dyn_t`

The scale, the budget and the limits. The budget comes from the frame rate you want; the limits from how blurry you are willing to go.

### `dyn_init`

Start at maximum - assume performance is fine until measured otherwise.

### `dyn_update`

The step decision is a nested ternary: over budget steps down, well under steps up, otherwise zero. The clamp enforces the limits, and the new scale is returned for convenience.

The asymmetry is in the constants: 0.04 down versus 0.02 up. A frame that misses its budget is corrected twice as fast as one that has headroom is exploited.

### `dyn_size`

Rounded product with a floor of 16 pixels. The rounding prevents flicker between two sizes from tiny scale changes; the resize check in the game prevents the expensive rebuild unless the integer size changes.

### `resize_target`

The expensive part: unload the old framebuffer and texture, create a new one, set the filter. Guarded by the size comparison so it runs rarely.

### `heavy_work`

Waits in a loop until the clock passes `end`. The time follows `scale * scale`, because halving both sides of an image leaves a quarter of the pixels. Using a clock instead of a fixed number of calculations makes the demo behave the same on every computer.

### `draw_scene`

Render into the target: the animated circles. Everything here is at reduced resolution.

### `present`

One stretched texture draw from the target to the window, with the y flip.

### `update_keys` and `update`

`measure` starts the clock and smooths the work time of the last frame. Then come the simulated load, the controller step, the resize and the keys.

The smoothing matters: a single frame can spike from an OS hiccup, and reacting to every spike would make the scale jitter. `ms += (work - ms) * 0.3` is the same exponential smoother as `0x29` with a fixed factor.

### `draw`

Reads the clock after the last draw call and before `EndDrawing`. Moving that line below `EndDrawing` would include the wait and stop the scale from ever recovering.

### `draw_hud`

Drawn after the upscale, so it stays crisp - the UI/render split.

## Under the hood

- **CPU versus GPU bound.** Shrinking the render target only helps if the GPU is the bottleneck. If the CPU is late, resolution does nothing - a profiler tells you which (`0x18`).
- **Temporal upscaling.** Simple stretching loses detail. TAA upscaling, DLSS and FSR reconstruct from previous frames and motion vectors, making 0.5 scale look far better than a plain stretch - at the cost of complexity and (for DLSS) hardware.
- **Checkerboard and variable rate shading.** Other ways to spend fewer pixels where they matter less.
- **Fixed vs adaptive.** Pixel-art games often fix the scale for a consistent look; action games adapt. Mixing (fixed minimum, adaptive above) is common.
- **Oscillation.** The classic failure: scale up, miss, scale down, overshoot, repeat. Hysteresis, asymmetric rates and smoothing are the damping.
- **Vsync interaction.** With vsync, frame time quantizes to refresh intervals; a controller can flip between levels. Targeting slightly below the refresh budget helps.
- **UI resolution.** The HUD, text and menus are drawn at native resolution after the upscale. Vector UI could also scale, but native keeps text sharp.
- **Aspect ratio.** Uniform scaling preserves it; separate x/y scales would distort.
- **Quality metrics.** Sharpness, shimmer, and readability at small text are the visual costs - worth toggling to see.
- **Platform APIs.** Consoles expose dynamic resolution hints; desktop engines implement their own controller like this.

## Testing

`make test` runs `tests/dyn_test.c` against the real `dyn.c`:

- init starts at full scale with the given budget and limits
- an over-budget frame shrinks, an under-budget frame grows, and a frame at budget holds
- repeated over-budget frames clamp at the minimum, repeated under-budget ones at the maximum
- a frame time stuck at the 16.67 ms cap never raises the scale, while a work time of 2 ms does
- a load that follows the pixel count settles at 0.80 and stays there
- sizes round (266.8 becomes 267), and a tiny size is floored to 16

The clamp test pins the feedback loop's stability; the decide test pins the hysteresis.

## Common mistakes

- **Reacting to one raw frame.** Spikes make the scale jitter; smooth first.
- **Measuring the frame cap.** `GetFrameTime()` includes the wait, so there never seems to be headroom.
- **Symmetric up/down steps.** Oscillation.
- **No hysteresis.** The scale hunts around the budget.
- **Resizing every frame.** Rebuild only when the size changes.
- **Scaling the UI with the world.** Text becomes unreadable.
- **Forgetting the y flip.**
- **Assuming the GPU is the bottleneck.**
- **No minimum scale.** Unplayable blur.
- **Ignoring vsync quantization.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- Without load the HUD shows a work time far below 16.7 ms and a scale of 100%.
- `H` brings the scale to about 80%, and a second `H` brings it back to 100%.
- The text in the corner stays sharp while the circles get blocky.
- `make test` passes, including the settling test.

## Exercises

1. Average the frame time over 30 frames instead of an exponential average.
2. Show a graph of scale over time to expose oscillation.
3. Add a dead band and compare stability.
4. Implement a fixed artistic scale mode with a key.
5. Add bilinear upscaling and compare visual quality.
6. Scale only the 3D view while keeping a separate UI target.
7. Simulate CPU-bound load and observe that resolution does not help.
8. Implement a simple temporal upscale by blending the current and previous upscaled frames.

## Answers

1. Keep the last 30 values in a ring buffer and divide their sum by 30. It reacts later than the exponential average, so the overshoot grows.
2. Store the last 200 scales and draw one short line per value. The dip and the climb after `H` are easy to see.
3. The hold band from 13.4 to 16.7 ms is a dead band already. Change `SLACK` to 0.95 and the scale starts to hunt around the budget.
4. Skip `dyn_update` and set `dyn.scale = 0.5f`. Every picture is then 400x225, whatever the load.
5. Use `TEXTURE_FILTER_BILINEAR` in `make_target`. The blocks turn into a soft blur.
6. Draw the interface into a second target of 800x450 and present it on top with alpha blending.
7. Leave `dyn.scale` out of `heavy_work`. The wait stays at 24 ms, the scale sinks to 50% and the budget is still missed.
8. Keep the last output in a target and mix 10% of the new picture into it. Still parts get sharper if you shift the camera by a fraction of a pixel each frame; moving parts smear.

## What you learned

- Render scale trades resolution for frame time; dynamic scale does it automatically.
- A controller steps the scale from smoothed frame time with a budget, hysteresis and clamps.
- Asymmetric steps and smoothing damp the feedback loop.
- Resizing is expensive, so react only to integer size changes.
- Presenting is one stretched draw; the UI is drawn after at native resolution.
- The approach only helps when the GPU is the bottleneck.

## Next

[Lesson 0x53 - Post FX Chain](chapter-0x53-post-fx-chain.md): several effects in sequence with ping-pong targets and a chain description.
