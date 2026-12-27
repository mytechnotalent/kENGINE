# Lesson 0x54 - Vignette and Grain

> **Before you start:** [Lesson 0x53 - Post FX Chain](chapter-0x53-post-fx-chain.md)
>
> **Goal:** add two cheap filmic touches on the CPU: a radial vignette and animated per-pixel grain from an integer hash. The hash, the signed grain and the color application are tested; the demo applies them to a 400x225 image every frame.
>
> **Files:** [`lessons/0x54-vignette-and-grain/`](../lessons/0x54-vignette-and-grain/)

Controls: `G` toggles grain, `V` toggles the vignette, `Esc` exits.

By the end you will be able to explain what a vignette does, how hash-based noise is generated without state, why grain is applied in level space, and how CPU and shader versions of the same effect differ.

## What you need

- Lesson `0x53` finished
- `clang-format` for the format check

## Filmic touches

Cheap effects that make a rendered image feel like a camera:

- **Vignette:** darken toward the corners, like a lens.
- **Grain:** per-pixel noise, changing each frame, like film.
- **Chromatic aberration:** offset the color channels slightly.
- **Scanlines / letterbox:** display character.

This lesson does the first two and leaves the rest as exercises.

## Vignette

```
v = max(0, 1 - distance²(uv, center) * strength * 2)
color *= v
```

Squared distance avoids a square root and gives a soft circular falloff. At the center `v = 1` (unchanged); toward the corners it falls to 0. `strength` tunes it, and 0 disables it exactly.

It focuses attention on the middle and sells the "through a lens" feeling - the same math as the grade pass of `0x4D` and the vignette step of `0x53`.

## Grain from a hash

Film grain is random per pixel per frame. You could keep a random generator and draw a sequence, but the result would depend on how many pixels were drawn before - awkward to parallelize and to reproduce.

A **hash** gives a value from the coordinates directly:

```c
unsigned grain_hash(int x, int y, int frame) {
  unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^
               (unsigned)frame * 83492791u;
  h ^= h >> 13;
  h *= 1274126177u;
  return h ^ (h >> 16);
}
```

Mix the three inputs with large odd primes, then avalanche the bits with xor-shifts and a multiply (`0x0E` used the same idea for noise). Same inputs, same output, every time - and any pixel can be computed independently, in any order, on any thread.

Converting to a float in `-1..1`:

```c
return (float)(grain_hash(x, y, frame) & 0xFFFFu) / 32767.5f - 1.0f;
```

Take 16 bits (`0..65535`), map to `0..2` by dividing by 32767.5, shift to `-1..1`. Using the low bits after the avalanche is fine - the mixing made them good.

## Applying grain

Grain is additive in level space, not multiplicative:

```c
float f = (float)v * k + g * 255.0f;
return (unsigned char)(f < 0 ? 0 : (f > 255 ? 255 : f));
```

`k` is the vignette multiplier, `g` the signed grain. Multiplying by grain would scale black to black (no grain in shadows); adding shifts all levels, like film emulsion. The `* 255` converts a `-1..1` amount to byte levels, and the clamp is required before the cast.

The frame counter changes every frame, so the grain animates. Alpha is untouched.

Real film grain is stronger in the midtones than in blacks and whites; weighting `g` by `1 - |2l - 1|` is an exercise.

## CPU here, shader there

This demo runs the whole 400x225 image through the effect on the CPU every frame - about 90,000 pixels - then uploads it with `UpdateTexture`. That is fine at this size and keeps the effect in testable C.

A production renderer does it in a fragment shader: the same hash in GLSL, evaluated per pixel on the GPU, no upload. The CPU version is the reference you can unit-test; the shader is the fast copy.

One correctness note: the first version of the demo cast the image buffer to `Color *` and indexed it. That is fast but relies on the buffer's effective type being `Color`, which is not guaranteed - strict aliasing can bite under optimization. The final code uses `GetImageColor` and `ImageDrawPixel`, which are bounds-checked and type-correct. For speed you would instead work through `unsigned char *`, which the standard always permits.

## The demo

A gradient image with an orange disc, copied into a working image each frame and processed by `film_apply`. `G` and `V` compare the effects; the grain visibly dances because the frame number changes.

## New words

| Word | Meaning |
| --- | --- |
| vignette | radial darkening toward the corners |
| grain | per-pixel random variation |
| hash | a function scrambling inputs into a value |
| avalanche | mixing so one input bit flips many output bits |
| signed noise | values around zero, here -1..1 |
| additive grain | grain added to the level |
| midtone weighting | stronger grain in mid brightness |
| blue noise | noise with a high-frequency spectrum |
| temporal noise | noise that changes per frame |
| update texture | uploading CPU pixels to the GPU |

## The code

```
src/
  main.c      <- entry point
  game.c      <- base image, per-frame effect and upload
  game.h
  film.c      <- hash, grain, vignette and apply
  film.h
tests/
  film_test.c <- hash stability, range, distinctness, vignette,
                   identity, effects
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
// src/film.h
#ifndef FILM_H
#define FILM_H

#include "raylib.h"

/**
 * @brief Hash a pixel coordinate and frame to a 32-bit value
 *
 * @param x column
 * @param y row
 * @param frame frame number
 * @return hash
 */
unsigned grain_hash(int x, int y, int frame);

/**
 * @brief Signed grain at a pixel and frame
 *
 * @param x column
 * @param y row
 * @param frame frame number
 * @return value in -1..1
 */
float grain_value(int x, int y, int frame);

/**
 * @brief Vignette multiplier at a normalized position
 *
 * @param uv position, 0..1
 * @param strength 0 disables the effect
 * @return 0..1 multiplier
 */
float vignette_at(Vector2 uv, float strength);

/**
 * @brief Apply vignette and grain to one color
 *
 * @param c color
 * @param uv normalized position
 * @param frame frame number
 * @param grain grain amount, 0 leaves the color clean
 * @param vignette vignette strength
 * @return adjusted color, alpha unchanged
 */
Color film_apply(Color c, Vector2 uv, int frame, float grain, float vignette);

#endif // FILM_H
```

```c
// src/film.c
#include "film.h"

unsigned grain_hash(int x, int y, int frame) {
  unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^
               (unsigned)frame * 83492791u;
  h ^= h >> 13;
  h *= 1274126177u;
  return h ^ (h >> 16);
}

float grain_value(int x, int y, int frame) {
  return (float)(grain_hash(x, y, frame) & 0xFFFFu) / 32767.5f - 1.0f;
}

float vignette_at(Vector2 uv, float strength) {
  float dx = uv.x - 0.5f, dy = uv.y - 0.5f;
  float v = 1.0f - (dx * dx + dy * dy) * strength * 2.0f;
  return v < 0.0f ? 0.0f : v;
}

/**
 * @brief Darken and grain one channel
 *
 * @param v channel
 * @param k vignette multiplier
 * @param g signed grain
 * @return clamped channel
 */
static unsigned char channel(unsigned char v, float k, float g) {
  float f = (float)v * k + g * 255.0f;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color film_apply(Color c, Vector2 uv, int frame, float grain, float vignette) {
  float v = vignette_at(uv, vignette);
  float g =
      grain * grain_value((int)(uv.x * 800.0f), (int)(uv.y * 450.0f), frame);
  return (Color){channel(c.r, v, g), channel(c.g, v, g), channel(c.b, v, g),
                 c.a};
}
```

```c
// src/game.c
#include "game.h"
#include "film.h"
#include "raylib.h"
#include <math.h>

// Image size in pixels, half the window.
#define W 400
#define H 225

// Base image.
static Image base;
// Working copy with the effect applied.
static Image work;
// GPU copy.
static Texture2D tex;
// Grain and vignette amounts.
static float grain = 0.25f;
static float vignette = 1.2f;
// Frame counter, drives the grain.
static int frame;

/**
 * @brief Paint one pixel of the base image
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void base_pixel(Image *img, int x, int y) {
  float d = hypotf((float)x - 200.0f, (float)y - 112.0f);
  Color c = {(unsigned char)(x % 256), (unsigned char)(y % 256),
             (unsigned char)(255 - x / 2), 255};
  if (d < 80.0f)
    c = ORANGE;
  ImageDrawPixel(img, x, y, c);
}

/**
 * @brief Build the base image
 *
 * @param none
 * @return image
 */
static Image make_base(void) {
  Image img = GenImageColor(W, H, BLANK);
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x)
      base_pixel(&img, x, y);
  return img;
}

/**
 * @brief Apply the effect to one pixel
 *
 * @param src source image
 * @param dst destination image
 * @param x column
 * @param y row
 * @return none
 */
static void apply_pixel(const Image *src, Image *dst, int x, int y) {
  Vector2 uv = {(float)x / (float)W, (float)y / (float)H};
  Color c = GetImageColor(*src, x, y);
  ImageDrawPixel(dst, x, y, film_apply(c, uv, frame, grain, vignette));
}

/**
 * @brief Fill the working image for this frame and advance
 *
 * @param none
 * @return none
 */
static void apply_frame(void) {
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x)
      apply_pixel(&base, &work, x, y);
  ++frame;
}

/**
 * @brief Push the working image to the GPU
 *
 * @param none
 * @return none
 */
static void upload_frame(void) { UpdateTexture(tex, work.data); }

/**
 * @brief Read the toggle keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_G))
    grain = grain > 0.0f ? 0.0f : 0.25f;
  if (IsKeyPressed(KEY_V))
    vignette = vignette > 0.0f ? 0.0f : 1.2f;
}

/**
 * @brief Draw the grain and vignette readouts
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("grain %.2f  vignette %.1f", grain, vignette), 10, 10, 16,
           DARKGRAY);
  DrawText("G: grain  V: vignette  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw the image and the HUD
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawTextureEx(tex, (Vector2){0, 0}, 0.0f, 2.0f, WHITE);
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
    update_keys();
    apply_frame();
    upload_frame();
    draw();
  }
}

/**
 * @brief Load the base image and its texture
 *
 * @param none
 * @return none
 */
static void load(void) {
  base = make_base();
  work = ImageCopy(base);
  tex = LoadTextureFromImage(work);
  SetTargetFPS(60);
}

/**
 * @brief Free the texture and the images
 *
 * @param none
 * @return none
 */
static void unload(void) {
  UnloadTexture(tex);
  UnloadImage(work);
  UnloadImage(base);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x54: Film");
  load();
  loop();
  unload();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x54-vignette-and-grain
make run
```

Press `G` and `V` to isolate each effect; the grain changes every frame.

## Line by line

### `grain_hash`

Three inputs folded with large odd primes (XOR mixes them without carries), then two avalanche steps: shift-xor, multiply, shift-xor. One input bit now affects many output bits.

### `grain_value`

Low 16 bits to `-1..1` with the `32767.5` midpoint. The mask keeps the expression in float-exact integer range.

### `vignette_at`

Squared distance from the center, scaled, clamped at zero.

### `channel`

Vignette multiplies, grain adds in level space, clamp before the cast.

### `film_apply`

Vignette factor, signed grain from the scaled UV (the hash grid is tied to the 800x450 display space), then per channel. Alpha preserved.

### `base_pixel` and `make_base`

A gradient plus a disc - smooth areas where grain and darkening are easy to see.

### `apply_pixel` and `apply_frame`

Read the base, apply, write the working image, and advance the frame. The nested loop is 90,000 calls per frame; `GetImageColor` and `ImageDrawPixel` keep it correct at the cost of bounds checks.

### `upload_frame`

One `UpdateTexture` per frame - the CPU-to-GPU copy that a shader version avoids entirely.

### `update_keys`, `draw`, `loop`, `game_run`

The toggles, the scaled 2x draw (400x225 becomes 800x450), and the loop.

## Under the hood

- **Film grain in compositing.** Grain is usually weighted by luminance (stronger in midtones), applied at display resolution, and often blended as overlay rather than pure addition.
- **White vs blue noise:** white noise (our hash) is grain-like but clumps; blue noise has a high-frequency spectrum and looks finer. Generating blue noise is its own topic (void-and-cluster, or precomputed textures).
- **Temporal aspects.** Grain changing every frame is film-like at 24 fps but can shimmer at 144. Many engines update the grain at a fixed rate or blur it.
- **Dithering connection.** `0x4C` used Bayer patterns to break up banding; grain is the random counterpart, and adding a little noise before quantizing is a standard anti-banding trick.
- **Chromatic aberration** offsets the R and B samples radially - another few lines in the same shader.
- **Resolution independence.** Grain at UV-scaled coordinates stays the same physical size on any window size; at pixel coordinates it changes. Choose deliberately.
- **Shader version.** The identical hash in GLSL runs per fragment with no upload; the CPU version is for testing and small images.
- **Privacy of the hash.** It is not cryptographic - fine for noise, not for anything security-related.
- **Determinism.** Hash noise is perfectly reproducible for tests and replays, unlike a stateful RNG whose sequence depends on draw order.

## Testing

`make test` runs `tests/film_test.c` against the real `film.c`:

- the hash is stable for equal inputs and differs when any input changes
- grain values lie in `-1..1`, with many distinct neighbours
- the vignette is 1 at the center, darker at a corner, and 1 at strength 0
- zero amounts leave a color unchanged
- vignette darkens the corner, and alpha survives both effects

The neighbour-distinctness test guards against a hash that ignores an input.

## Common mistakes

- **Multiplying by grain instead of adding.** Shadows never get grain.
- **A hash without avalanche.** Neighboring pixels correlate and the grain looks like noise blobs.
- **Not clamping before the cast.**
- **Forgetting alpha.**
- **Tying grain to pixel coordinates at varying resolutions.** It changes size.
- **A stateful RNG.** Order-dependent and hard to reproduce.
- **Aliasing the image buffer through a struct pointer.** Use `unsigned char *` or the API.
- **Uploading every frame at high resolution.** The copy dominates the effect.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `G` freezes and unfreezes the dancing noise, `V` brightens and darkens the corners.
- With both off, the picture is a clean gradient with an orange disc.
- You can compute the vignette in a corner at strength 1: `1 - (0.25 + 0.25) * 2 = 0`.
- `make test` passes.

## Exercises

1. Weight grain by brightness (`1 - |2l - 1|`) and compare.
2. Add chromatic aberration: offset R and B radially.
3. Add scanlines and a letterbox.
4. Move the effect into a fragment shader and compare speed.
5. Use an 8x8 blue-noise texture instead of the hash.
6. Make the grain update at 12, 24 or 60 Hz and compare.
7. Apply the effect to a render target from `0x25` instead of a CPU image.
8. Add a slider for grain and vignette with the arrow keys.

## Answers

1. Compute `l = luma / 255` and multiply `g` by `1 - fabsf(2 * l - 1)`. Pure black and white keep no grain, middle gray keeps all of it.
2. Read red from `uv + d` and blue from `uv - d`, with `d` proportional to the distance from the center. The corners get colored edges, the middle none.
3. Multiply every second row by 0.8, and fill the top and bottom 28 of 225 rows with black for a wide-screen look.
4. GLSL 330 has `uint` with the same overflow rules, so the hash can be copied line by line. The upload disappears, and the loop runs on the GPU.
5. Repeat the texture over the screen and shift it by a different amount each frame. The grain looks finer, because blue noise has no clumps.
6. Advance the frame number only when an accumulator reaches 1/24 of a second. At 12 Hz the grain looks like an old film.
7. Read the target with `LoadImageFromTexture`, or better, move the effect into a shader, because reading back from the GPU is slow.
8. Keep both amounts in variables, change them with the arrows and clamp to 0..1.

## What you learned

- A vignette is squared-distance darkening scaled by a strength.
- Grain is per-pixel noise; a hash gives it from coordinates with no state.
- Avalanching mixes inputs so neighboring pixels differ.
- Grain is added in level space and clamped; alpha is untouched.
- The same hash ports to a shader, where the GPU runs it per fragment.
- CPU-side effects are easy to test but cost a texture upload per frame.

## Next

[Lesson 0x55 - Debug 3D](chapter-0x55-debug-3d.md): drawing lines, boxes, spheres and labels in a live 3D scene.
