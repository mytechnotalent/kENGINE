# Lesson 0x25 - Render Targets

> **Before you start:** [Lesson 0x24 - Math Extensions](chapter-0x24-math-extensions.md)
>
> **Goal:** draw into a texture instead of the screen, then draw that texture wherever and however you like. A low-resolution off-screen target upscaled to the window gives a pixelated retro look, and a tested layout module fits it without distortion.
>
> **Files:** [`lessons/0x25-render-targets/`](../lessons/0x25-render-targets/)

Controls: `T` toggles point/bilinear filtering, `Esc` exits.

By the end you will be able to explain what a framebuffer is, how raylib's render texture works, why the image comes out vertically flipped, what letterboxing and integer scaling do, and why drawing the HUD inside the target would blur it.

## What you need

- Lesson `0x24` finished
- `clang-format` for the format check

## What a render target is

Normally you draw into the window's framebuffer, and the window server shows it. A **render target** is a framebuffer you own: a texture (plus a depth buffer) that you draw into, then use as a texture in later drawing.

```
pass 1: draw the scene      -> target texture (320x180)
pass 2: draw the target     -> window, scaled and filtered
        draw the HUD        -> window, native resolution
```

Why bother:

- **Post-processing:** draw the scene, then apply a shader to the whole image (bloom, CRT, color grading).
- **Pixelation:** render at 320x180 and upscale - every pixel becomes a chunky block.
- **Split screen:** two targets, two halves of the window.
- **Minimaps and portals:** render a second view into a texture and draw it small.
- **UI panels:** a scrolling view clipped to a rectangle.
- **Feedback effects:** ping-pong between two targets.

## raylib's render texture

```c
RenderTexture2D target = LoadRenderTexture(320, 180);
BeginTextureMode(target);
  // draw here instead of the screen
EndTextureMode();
DrawTexturePro(target.texture, src, dst, origin, 0.0f, WHITE);
UnloadRenderTexture(target);
```

`RenderTexture2D` bundles the color `texture`, a `depth` texture and an framebuffer `id`. `BeginTextureMode` binds it; `EndTextureMode` unbinds. Everything drawn in between lands in the texture.

### The vertical flip

OpenGL textures have their origin at the **bottom-left**, while raylib's screen drawing has the origin at the **top-left**. The render target is stored the OpenGL way, so drawing it normally shows it upside down.

The idiomatic fix is a negative source height:

```c
Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
```

A negative height flips the sampling vertically while drawing. Forget it and the world is upside down - the first bug everyone meets with render targets.

## Fitting without distortion

The target is 320x180 (16:9). The window is 800x450 (16:9), so it scales exactly by 2.5. Change the window shape and the aspect ratios differ: stretching to fill would squash the picture.

**Letterboxing** keeps the source aspect and fills the rest with black:

```
scale = min(dst_w / src_w, dst_h / src_h)
w = src_w * scale
h = src_h * scale
x = (dst_w - w) / 2
y = (dst_h - h) / 2
```

When the destination is wider than the source you get bars on the left and right (**pillarbox**); when taller, bars top and bottom (**letterbox**).

**Integer scaling** rounds the scale down to a whole number:

```
scale = floor(fit.width / src_w)
```

For pixel art this matters: at 2.5x some source pixels cover 2 screen pixels and others 3, so blocks look uneven and shimmer as things move. At 2x every block is exactly two pixels wide. The trade is unused space around the image.

The layout module implements both and is tested without a window.

## Filtering

When the target (320x180) is drawn at 800x450, each texel covers 2.5 screen pixels. The choice is how to sample between texels:

- **Point (nearest):** each screen pixel takes the closest texel - crisp, blocky, the pixel-art look.
- **Bilinear:** blends the four closest - smooth, softer, blurs the pixel art.

Press `T` and compare. For a low-resolution pixel look, point. For a smooth photograph or UI, bilinear.

## The code

```
src/
  main.c      <- entry point
  game.c      <- the target, the scene and the HUD
  game.h
  layout.c    <- fit and integer fit
  layout.h
tests/
  layout_test.c <- exact, pillarbox, letterbox, empty, integer, too small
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
// src/layout.h
#ifndef LAYOUT_H
#define LAYOUT_H

#include "raylib.h"

/**
 * @brief Largest centered rectangle with the source aspect ratio
 *
 * @param sw source width
 * @param sh source height
 * @param dw destination width
 * @param dh destination height
 * @return fitted rectangle, zero when any size is not positive
 */
Rectangle layout_fit(int sw, int sh, int dw, int dh);

/**
 * @brief Same as fit but shrunk to a whole-number scale
 *
 * @param sw source width
 * @param sh source height
 * @param dw destination width
 * @param dh destination height
 * @return integer-scaled rectangle, zero when nothing fits
 */
Rectangle layout_integer(int sw, int sh, int dw, int dh);

#endif // LAYOUT_H
```

```c
// src/layout.c
#include "layout.h"
#include "raylib.h"
#include <math.h>

Rectangle layout_fit(int sw, int sh, int dw, int dh) {
  if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
    return (Rectangle){0, 0, 0, 0};
  float scale = fminf((float)dw / (float)sw, (float)dh / (float)sh);
  float w = (float)sw * scale, h = (float)sh * scale;
  return (Rectangle){((float)dw - w) / 2.0f, ((float)dh - h) / 2.0f, w, h};
}

Rectangle layout_integer(int sw, int sh, int dw, int dh) {
  Rectangle fit = layout_fit(sw, sh, dw, dh);
  float scale = sw > 0 ? floorf(fit.width / (float)sw) : 0.0f;
  float w = (float)sw * scale, h = (float)sh * scale;
  return (Rectangle){((float)dw - w) / 2.0f, ((float)dh - h) / 2.0f, w, h};
}
```

```c
// src/game.c
#include "game.h"
#include "layout.h"
#include "raylib.h"
#include <math.h>

// Off-screen target size in pixels.
#define RT_W 320
#define RT_H 180

// The off-screen target.
static RenderTexture2D target;
// Seconds since start.
static float t;
// Bilinear scaling on.
static bool smooth;

/**
 * @brief Draw six moving boxes
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < 6; ++i) {
    int x = 20 + i * 48;
    int y = 40 + (int)(sinf(t + (float)i) * 12.0f);
    DrawRectangle(x, y, 24, 24, (Color){(unsigned char)(40 * i), 80, 160, 255});
  }
}

/**
 * @brief Draw the moving orb
 *
 * @param none
 * @return none
 */
static void draw_orb(void) {
  float x = 160.0f + 80.0f * cosf(t);
  float y = 90.0f + 40.0f * sinf(t);
  DrawCircle((int)x, (int)y, 20.0f, BLUE);
  DrawCircleLines((int)x, (int)y, 20.0f, DARKBLUE);
}

/**
 * @brief Draw the whole low-resolution scene
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawText("low res", 8, 8, 10, MAROON);
  draw_boxes();
  draw_orb();
}

/**
 * @brief Render the scene into the target texture
 *
 * @param none
 * @return none
 */
static void draw_target(void) {
  BeginTextureMode(target);
  ClearBackground(RAYWHITE);
  draw_scene();
  EndTextureMode();
}

/**
 * @brief Draw the target scaled to the window
 *
 * @param none
 * @return none
 */
static void draw_view(void) {
  Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
  Rectangle dst = layout_fit(RT_W, RT_H, GetScreenWidth(), GetScreenHeight());
  DrawTexturePro(target.texture, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
}

/**
 * @brief Draw the target size and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("target %dx%d -> %dx%d (%.1fx)", RT_W, RT_H,
                      GetScreenWidth(), GetScreenHeight(),
                      (float)GetScreenWidth() / (float)RT_W),
           10, 10, 16, DARKGRAY);
  DrawText("T: filter   Esc: quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  draw_target();
  BeginDrawing();
  ClearBackground(BLACK);
  draw_view();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Toggle the texture filter on T
 *
 * @param none
 * @return none
 */
static void update_filter(void) {
  if (!IsKeyPressed(KEY_T))
    return;
  smooth = !smooth;
  SetTextureFilter(target.texture,
                   smooth ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
}

/**
 * @brief Advance time and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  update_filter();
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
 * @brief Open the window and create the render target
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x25: Targets");
  target = LoadRenderTexture(RT_W, RT_H);
  SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadRenderTexture(target);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x25-render-targets
make run
```

The low-resolution scene fills the window. Press `T`: the blocks soften.

## Line by line

### `layout_fit`

Guard against zero or negative sizes, compute the smaller of the two scales, size the rectangle, center it. The result always has the source aspect ratio and fits inside the destination.

For `320x180` into `800x450`: `scale = min(2.5, 2.5) = 2.5`, so `800x450` at `(0,0)`.
For `320x240` into `800x450`: `scale = min(2.5, 1.875) = 1.875`, so `600x450` at `(100,0)` - pillarboxed.

### `layout_integer`

Compute the fractional fit, then round the scale down with `floorf`. `800/320 = 2.5` becomes `2`, giving `640x360` centered at `(80, 45)`. When the source is larger than the window, the scale is 0 and the rectangle is empty - nothing is drawn. The `sw > 0` check covers a source with no width: `0 / 0` in floating point is NaN, "not a number", and a rectangle full of NaN would draw nothing and explain nothing.

### `draw_boxes` and `draw_orb`

Simple animated shapes inside the target. Their coordinates are in target space (`0..319`, `0..179`), not window space - a distinction that matters for the mouse later.

### `draw_target`

`BeginTextureMode` switches rendering to the target, `ClearBackground` fills it, the scene draws, `EndTextureMode` returns to the window. Everything in between is in the 320x180 coordinate system.

### `draw_view`

The negative source height flips the texture. The destination comes from the layout module, so the aspect is preserved at any window size.

### `draw_hud`

Drawn **after** `draw_view`, in window space, so it stays sharp at native resolution. Drawing it inside the target would rasterize the 16-pixel text at the low resolution and then blow it up into a blurry blocky mess - visible and instructive to try.

### `update`

Time for the animation and the filter toggle. `smooth` shadows the texture's filter because raylib has no getter for it.

### `game_run`

Create the target before the loop, unload it after. Every `LoadRenderTexture` needs its `UnloadRenderTexture`, like every `InitWindow` needs `CloseWindow`.

## Under the hood

- **What an FBO is.** A framebuffer object binds attachments: a color texture and a depth buffer. `LoadRenderTexture` creates the texture, the depth renderbuffer and the FBO. Drawing into it is the same GL pipeline as the window, different attachment.
- **The Y flip** comes from texture coordinate convention (origin bottom-left) versus screen coordinates (origin top-left). Negative-height source rectangles are raylib's idiom for flipping.
- **Point vs bilinear at non-integer scale.** At 2.5x, nearest sampling makes some source pixels 2 wide and some 3, which shimmers when the scene moves. Integer scaling or bilinear each trade that off differently.
- **Texel centers.** Sampling exactly at texel corners can bleed a neighbor. The `+0.5` texel offset is why texture mapping usually samples at pixel centers; raylib handles it in its quad UVs.
- **Fill rate.** The target pass fills 320x180, the present pass fills the window. Two passes cost roughly the sum of their pixels, which is still cheap at these sizes.
- **Post-processing** is the next step: draw the target to the screen through a shader that reads it as `texture0` and computes per-pixel effects. Ping-pong two targets for effects that read their own output (blur, feedback).
- **Resizing.** The target is fixed here. If the window size changes, for example in fullscreen, you may want to recreate it - and never while drawing into it.
- **Depth.** The target has a depth buffer, so 3D scenes render into it exactly as they do to the screen.
- **Mouse coordinates** remain in window space; converting to target space means undoing the fit (`(mouse - dst.xy) / scale`), an exercise.

## Testing

`make test` runs `tests/layout_test.c` against the real `layout.c`:

- a matching aspect fills the window exactly
- a taller source is pillarboxed (600x450 at x=100)
- a wider source is letterboxed (200x50 at y=75)
- zero or negative sizes return an empty rectangle
- integer scaling gives 640x360 at (80,45) for 320x180 into 800x450
- a source larger than the window gives an empty rectangle
- integer scaling of a source with no width or height is empty, not NaN

The pillarbox and integer cases are the ones that catch swapped width/height or a missing `floor`.

## Common mistakes

- **Forgetting the negative source height.** The image is upside down.
- **Forgetting `EndTextureMode`.** Everything after draws into the target.
- **Drawing the HUD inside the target.** It gets pixelated along with the scene.
- **Stretching instead of fitting.** The aspect ratio distorts.
- **Non-integer scaling for pixel art.** Uneven pixels and shimmer.
- **Not unloading the target.** Leaks GPU memory.
- **Using window mouse coordinates in the target.** Convert through the destination rectangle.
- **Creating the target at size zero.** Nothing draws.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The scene fills the window, and `T` switches between hard blocks and soft edges.
- `make test` passes, including a source with no width and a source larger than the window.
- You can work out by hand why 320x180 in 800x450 with whole-number scaling gives 640x360 at (80, 45).
- You can say why the source height is negative when the target is drawn: its rows are stored bottom to top.

## Exercises

1. Draw the HUD at native resolution over the pixelated scene (already done) and then inside the target - compare.
2. Add a key that toggles between the fitted view and 1:1.
3. Apply a vignette or scanline shader when presenting the target.
4. Render two targets and split the window for a two-player view.
5. Ping-pong a blur between two targets.
6. Draw a minimap into a second target in the corner.
7. Add a key that switches between a target of 320x180 and one of 400x225 while the program runs.
8. Render the 3D room from `0x1E` into the target and walk it at 320x180.

## Answers

1. Inside the target the text gets the same blocks as the scene, and small letters become hard to read. Over the target it stays sharp. Pixel-art games often choose the first look on purpose.
2. Keep a `bool`, and draw into a rectangle of the target's own size in the middle: `x = (800 - width) / 2`. At 1:1 one target pixel is one window pixel.
3. Wrap the `DrawTexturePro` call in `BeginShaderMode` and `EndShaderMode`. The shader runs once per window pixel, so it can draw scanlines finer than the blocks. Lesson `0x2D` does exactly this.
4. Render each player's view into its own target, then draw them at x 0 and x 400, each 400 wide. Use targets with the same shape as half the window, or the picture is stretched.
5. Draw A into B with a horizontal blur, then B into A with a vertical blur, and repeat. Never read from the target you are drawing into; that is why two are needed.
6. Render the world a second time with a camera far away into a small target, for example 160x90, and draw it in the corner after the main picture. Drawing it only every fifth frame saves time and is hard to notice.
7. When the key is pressed, unload the old target and load one of the other size. Do it outside `BeginTextureMode`. Forgetting the unload leaks graphics memory with every press. 400x225 fits exactly twice into 800x450.
8. Put `BeginMode3D` and `EndMode3D` between `BeginTextureMode` and `EndTextureMode`. 320x180 has 57,600 pixels, the window has 360,000, so the graphics chip fills about a sixth of the pixels.

## What you learned

- A render target is your own framebuffer: a color texture plus depth.
- Draw into it with `BeginTextureMode`, then draw its texture to the screen.
- The texture is vertically flipped, fixed with a negative source height.
- Preserve aspect ratio by fitting: `scale = min(dw/sw, dh/sh)` and center.
- Integer scaling keeps pixel-art blocks uniform.
- Filtering decides crisp versus smooth when upscaling.
- Native-resolution UI is drawn after presenting the target, not inside it.

## Next

[Lesson 0x26 - 2D Renderer](chapter-0x26-2d-renderer.md): batching sprites, layers and a
camera for 2D worlds.
