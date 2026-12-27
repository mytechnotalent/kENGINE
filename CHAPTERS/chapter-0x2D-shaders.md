# Lesson 0x2D - Shaders

> **Before you start:** [Lesson 0x2C - Audio Mixer](chapter-0x2C-audio-mixer.md)
>
> **Goal:** write a fragment shader that runs on the GPU for every pixel, feed it uniforms from the game, and apply it to a render target. Mirror the effect in a CPU function so the math is testable without a GPU.
>
> **Files:** [`lessons/0x2D-shaders/`](../lessons/0x2D-shaders/)

Controls: `T` toggles the shader, `Up`/`Down` change its strength, `Esc` exits.

By the end you will be able to explain what a shader is, the difference between vertex and fragment stages, what attributes, varyings, uniforms and samplers are, how raylib loads and configures a shader, and why the CPU mirror exists.

## What you need

- Lessons `0x25` (render targets) and `0x2C` finished
- `clang-format` for the format check

## What a shader is

A shader is a small program that runs **on the GPU**, massively in parallel, as part of the graphics pipeline:

```
vertices -> [vertex shader] -> rasterizer -> [fragment shader] -> pixels
              per vertex                     per covered pixel
```

- The **vertex shader** runs once per vertex. It transforms positions into clip space and passes data along.
- The **fragment shader** runs once per pixel (fragment) of each triangle. It decides the color.

A GPU has thousands of lanes running the same program on different data - the same "many pixels, one instruction stream" model from `0x07`. That is why effects that would be slow on the CPU (per-pixel math over a million pixels) are cheap on the GPU.

## The language: GLSL

GLSL looks like C. Key pieces:

```glsl
#version 330
in vec2 fragTexCoord;     // varying from the vertex shader
uniform sampler2D texture0; // a texture bound by the CPU
uniform float time;       // a value the CPU sets each frame
out vec4 finalColor;      // what this fragment outputs

void main() {
  vec4 texel = texture(texture0, fragTexCoord);
  finalColor = texel * vec4(1.0, 0.0, 0.0, 1.0);
}
```

| Kind | Changes | Example |
| --- | --- | --- |
| attribute | per vertex, from a buffer | position |
| varying (`in`/`out`) | per vertex, interpolated across the triangle | texcoord |
| uniform | constant for the whole draw, set by the CPU | time, resolution |
| sampler | a bound texture | `texture0` |

`vec4` is four floats (RGBA), `vec2` two. `.rgb` takes components 0-2. `dot(a, b)` is the dot product from `0x0C`; `max`, `min`, `sin`, `texture` are built-ins.

## raylib and shaders

```c
Shader crt = LoadShaderFromMemory(NULL, FRAG);
int loc_time = GetShaderLocation(crt, "time");
SetShaderValue(crt, loc_time, &time, SHADER_UNIFORM_FLOAT);
BeginShaderMode(crt);
  DrawTexturePro(target.texture, src, dst, ...);
EndShaderMode();
```

- `LoadShaderFromMemory(vs, fs)`: `NULL` for the vertex shader means raylib's default, which already declares `fragTexCoord`, `fragColor` and `mvp`.
- `GetShaderLocation` returns the slot of a uniform by name, or `-1` if it is missing (misspelled or optimized away) - always check.
- `SetShaderValue` copies a C value into that uniform, with a type telling it how many components: `FLOAT`, `VEC2`, `VEC3`, `VEC4`, `INT`.
- `BeginShaderMode`/`EndShaderMode` bracket the draw calls that use it.

The default vertex shader passes the interpolated texture coordinate and vertex color, and clips the position. A custom *fragment* shader slots into it.

## The effect

A CRT-style post-process with two parts:

```
vignette  = max(0, 1 - dot(uv - 0.5, uv - 0.5) * strength * 2)
scanline  = 1 - 0.15 * strength * (0.5 + 0.5 * sin(uv.y * 180 + time * 6))
color     = texture(uv).rgb * vignette * scanline
```

- The **vignette** darkens toward the edges: the distance from the center, squared via dot, reduces brightness. The center stays 1.
- The **scanline** is a sine wave along y - alternating bright and dark rows, drifting with time.
- **strength** scales both, so 0 is identity.

This runs per pixel on the GPU. The CPU function `grade_pixel` computes the same math for one pixel so the tests can check it: identity at zero strength, center brighter than corner, time changes the phase, channels clamp.

## The demo

A scene of animated circles and text is rendered into a 400x225 render target (`0x25`). The target is then drawn to the full window through the CRT shader, so the whole image gets the effect. `T` bypasses the shader for comparison; `Up`/`Down` change the strength uniform.

The target is small and the window is large - the effect and the upscaling both apply, exactly like a real post-process pass.

## New words

| Word | Meaning |
| --- | --- |
| shader | program run on the GPU |
| vertex shader | runs per vertex |
| fragment shader | runs per pixel of a triangle |
| GLSL | the shading language |
| pipeline | the fixed stages plus your shaders |
| attribute | per-vertex input |
| varying | interpolated value between stages |
| uniform | constant input set by the CPU |
| sampler | a bound texture |
| fragment | a candidate pixel covered by a triangle |
| rasterizer | turns triangles into fragments |
| post-processing | effect applied to the rendered image |
| vignette | edge darkening |
| scanline | alternating row brightness |

## The code

```
src/
  main.c      <- entry point
  game.c      <- target, shader and uniforms
  game.h
  grade.c     <- the CPU mirror of the effect
  grade.h
tests/
  grade_test.c <- identity, vignette, time, clamp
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
// src/grade.h
#ifndef GRADE_H
#define GRADE_H

#include "raylib.h"

/**
 * @brief Apply the CRT vignette and scanline to one pixel
 *
 * Mirrors the fragment shader in the lesson.
 *
 * @param in source color
 * @param uv normalized position, 0..1
 * @param time seconds
 * @param strength effect amount, 0 leaves the color unchanged
 * @return graded color
 */
Color grade_pixel(Color in, Vector2 uv, float time, float strength);

#endif // GRADE_H
```

```c
// src/grade.c
#include "grade.h"
#include <math.h>

/**
 * @brief Darken toward the edges
 *
 * @param uv normalized position
 * @param strength effect amount
 * @return multiplier in 0..1
 */
static float vignette(Vector2 uv, float strength) {
  float dx = uv.x - 0.5f, dy = uv.y - 0.5f;
  float v = 1.0f - (dx * dx + dy * dy) * strength * 2.0f;
  return v < 0.0f ? 0.0f : v;
}

/**
 * @brief Horizontal scanline multiplier
 *
 * @param y normalized row
 * @param time seconds
 * @param strength effect amount
 * @return multiplier in 0..1
 */
static float scanline(float y, float time, float strength) {
  float wave = 0.5f + 0.5f * sinf(y * 180.0f + time * 6.0f);
  return 1.0f - 0.15f * strength * wave;
}

/**
 * @brief Scale one channel and clamp it
 *
 * @param v channel 0..255
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char channel(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color grade_pixel(Color in, Vector2 uv, float time, float strength) {
  float k = vignette(uv, strength) * scanline(uv.y, time, strength);
  return (Color){channel(in.r, k), channel(in.g, k), channel(in.b, k), in.a};
}
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include <math.h>
#include <stddef.h>

// Off-screen target size.
#define RT_W 400
#define RT_H 225
// Strength step per key press.
#define STRENGTH_STEP 0.2f

// Embedded fragment shader, mirroring grade_pixel.
static const char *FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec2 resolution;\n"
    "uniform float time;\n"
    "uniform float strength;\n"
    "void main() {\n"
    "  vec2 uv = fragTexCoord;\n"
    "  vec2 c = uv - 0.5;\n"
    "  float vig = max(0.0, 1.0 - dot(c, c) * strength * 2.0);\n"
    "  float scan = 1.0 - 0.15 * strength *\n"
    "      (0.5 + 0.5 * sin(uv.y * 180.0 + time * 6.0));\n"
    "  vec3 col = texture(texture0, uv).rgb * vig * scan;\n"
    "  finalColor = vec4(col, 1.0) * colDiffuse;\n"
    "}\n";

// Render target.
static RenderTexture2D target;
// CRT shader.
static Shader crt;
// Uniform locations.
static int loc_time, loc_res, loc_strength;
// Seconds since start.
static float time;
// Effect strength.
static float strength = 1.0f;
// Shader on.
static bool enabled = true;

/**
 * @brief Draw the animated scene
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  for (int i = 0; i < 5; ++i)
    DrawCircle(80 + i * 60, 110 + (int)(sinf(time + (float)i) * 40.0f), 24.0f,
               (Color){(unsigned char)(40 * i), 80, 200, 255});
  DrawText("kENGINE", 140, 90, 40, MAROON);
}

/**
 * @brief Render the scene into the target
 *
 * @param none
 * @return none
 */
static void render_target(void) {
  BeginTextureMode(target);
  ClearBackground(RAYWHITE);
  draw_scene();
  EndTextureMode();
}

/**
 * @brief Upload the uniforms
 *
 * @param none
 * @return none
 */
static void set_uniforms(void) {
  Vector2 res = {(float)RT_W, (float)RT_H};
  SetShaderValue(crt, loc_res, &res, SHADER_UNIFORM_VEC2);
  SetShaderValue(crt, loc_time, &time, SHADER_UNIFORM_FLOAT);
  SetShaderValue(crt, loc_strength, &strength, SHADER_UNIFORM_FLOAT);
}

/**
 * @brief Draw the target, through the shader when enabled
 *
 * @param src source rectangle
 * @param dst destination rectangle
 * @return none
 */
static void draw_target(Rectangle src, Rectangle dst) {
  if (enabled)
    BeginShaderMode(crt);
  DrawTexturePro(target.texture, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
  if (enabled)
    EndShaderMode();
}

/**
 * @brief Draw the target to the window through the shader
 *
 * @param none
 * @return none
 */
static void present(void) {
  Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
  Rectangle dst = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
  draw_target(src, dst);
}

/**
 * @brief Change the strength with the up and down keys
 *
 * @param none
 * @return none
 */
static void update_strength(void) {
  if (IsKeyPressed(KEY_UP))
    strength = fminf(strength + STRENGTH_STEP, 2.0f);
  if (IsKeyPressed(KEY_DOWN))
    strength = fmaxf(strength - STRENGTH_STEP, 0.0f);
}

/**
 * @brief Advance time, read keys and rebuild the target
 *
 * @param none
 * @return none
 */
static void update(void) {
  time += GetFrameTime();
  if (IsKeyPressed(KEY_T))
    enabled = !enabled;
  update_strength();
  render_target();
  set_uniforms();
}

/**
 * @brief Draw the status and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *on = enabled ? "on" : "off";
  DrawText(TextFormat("shader %s   strength %.1f", on, strength), 10, 10, 16,
           DARKGRAY);
  DrawText("T: toggle  up/down: strength  Esc: quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw the target and the hints
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  present();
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
 * @brief Create the target and load the shader
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  target = LoadRenderTexture(RT_W, RT_H);
  crt = LoadShaderFromMemory(NULL, FRAG);
  loc_time = GetShaderLocation(crt, "time");
  loc_res = GetShaderLocation(crt, "resolution");
  loc_strength = GetShaderLocation(crt, "strength");
  SetTargetFPS(60);
}

/**
 * @brief Release the shader, the target and the window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  UnloadShader(crt);
  UnloadRenderTexture(target);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2D: Shaders");
  game_init();
  loop();
  game_close();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x2D-shaders
make run
```

Press `T` to compare with and without the effect; `Up`/`Down` to change its strength.

## Line by line

### `vignette`

`uv - 0.5` is the offset from the center; `dot` of it with itself is the squared distance. Subtracting `distance² * strength * 2` from 1 darkens with distance, clamped at 0. In GLSL the same expression uses `dot(c, c)` and `max(0.0, ...)`.

### `scanline`

A sine along `y` (180 radians per unit row) plus a time term, scaled to `0.5..1` and subtracted from 1 with the strength. At strength 0 it is exactly 1, so the effect is identity.

### `channel`

Multiply and clamp to a byte. The cast happens after clamping, because out-of-range float-to-unsigned conversion is undefined.

### `grade_pixel`

Both multipliers times the input, alpha untouched. This is the reference: if the GLSL and this function disagree, one of them is wrong.

### `FRAG`

The GLSL source is a C string, one line per string literal. `#version 330` must be the first line. raylib supplies `fragTexCoord`, `fragColor`, `texture0` and `colDiffuse`; our uniforms are declared on top. `finalColor` is the output.

### `target`, `crt`, `loc_*`

The render target, the compiled program and the uniform slots. The locations are integers; `-1` means "not found" and `SetShaderValue` on `-1` does nothing, so a typo silently disables an effect - check them.

### `draw_scene`

Animated circles and text, drawn into the target. Anything drawable can be a post-process input.

### `render_target` and `set_uniforms`

Draw into the target, then upload this frame's `time`, `resolution` and `strength`. Uniforms are the only channel from game state into the shader.

### `present`

The flipped source rectangle (`0x25`) draws the target; the shader mode brackets it. When `enabled` is false the same draw runs unshaded, which makes the toggle an honest comparison.

### `update` and `draw`

Update: time, toggle, strength, rebuild the target, upload uniforms. Draw: clear black, present the target, print hints. The HUD is drawn *after* the shader, so it stays crisp.

## Under the hood

- **The GPU execution model.** The fragment shader runs for every covered pixel, thousands at once in lockstep groups. Divergence (different branches) costs, so effect shaders avoid heavy branching.
- **Rasterization and interpolation.** The rasterizer turns each triangle into fragments and interpolates `fragTexCoord` across them - that is how the texture coordinate varies per pixel without per-pixel setup.
- **Uniform vs varying.** Uniforms are the same for every pixel of a draw (time, strength); varyings differ per pixel (texcoord). Attributes are the per-vertex inputs that feed the vertex shader.
- **Texture sampling.** `texture(texture0, uv)` reads with the configured filter (`0x07`): point for pixel art, bilinear for smooth.
- **Post-processing pipeline.** Scene -> target -> shader -> screen. Ping-pong two targets for effects that read their own output (blur, feedback).
- **Precision.** GLSL `float` is 32-bit; mobile GPUs may use lower precision unless `highp` is requested. Time in seconds grows large - wrap it to avoid precision artifacts after hours.
- **Shader compilation is at run time.** Errors appear in the log, not the C compiler. raylib prints the GLSL error with line numbers; check the log when a shader "does nothing".
- **Hot reload.** Watch the file, reload the shader on change - a huge productivity win, and raylib supports it through reloading the program.
- **Platform backends.** macOS runs OpenGL 4.1 over Metal; raylib translates. GLSL 330 works, but some mobile/WebGL targets need GLSL ES with different precision qualifiers.
- **CPU mirror.** Testing GPU output headlessly is hard; testing the math on the CPU is easy. Keeping a mirror function is a real technique for shader-heavy code, with the risk that the two drift apart.

## Testing

`make test` runs `tests/grade_test.c` against the real `grade.c`:

- strength 0 leaves the color unchanged
- the center is brighter than a corner
- time changes the scanline phase
- extreme multipliers clamp to 255 instead of wrapping

The identity test pins the strength-0 case, and the clamp test pins the cast-after-clamp rule.

## Common mistakes

- **Not checking `GetShaderLocation`.** A `-1` location makes the uniform silently ignored.
- **Wrong `SetShaderValue` type.** `VEC2` for two floats, `FLOAT` for one; a mismatch reads garbage.
- **Forgetting `BeginShaderMode`.** The draw is unshaded.
- **Redeclaring raylib's varyings with different names.** The default vertex shader provides `fragTexCoord` and `fragColor`.
- **Missing `#version` or putting it after other lines.**
- **Drawing the HUD through the shader.** Text gets scanned and vignetted; draw it after.
- **Forgetting the render-target flip.** Upside-down source.
- **Uniform values that grow unbounded.** Time precision decays - wrap it.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `T` turns the dark corners and the moving lines off and on.
- At strength 0.0 the picture with the shader looks the same as without it.
- `make test` passes without a window, because `grade_pixel` is the same math in C.
- You can say why the scene is drawn into a texture first: the shader needs the finished picture as its input.

## Exercises

1. Add a grayscale or saturation uniform.
2. Add chromatic aberration: sample red and blue at slightly offset coordinates.
3. Blur the target with a 3x3 kernel in a second pass.
4. Hot-reload the shader from `shader.glsl` when the file changes.
5. Pass the mouse position as a uniform and draw a light around it.
6. Write a palette-lookup shader that quantizes to `0x23`'s 64 colors.
7. Compare the CPU mirror and the GPU output by screenshotting the center pixel.
8. Toggle between the shader and the unshaded target with a cross-fade.

## Answers

1. Compute the brightness with `dot(col, vec3(0.299, 0.587, 0.114))` and use `mix(vec3(gray), col, saturation)`. At 0 the picture is gray, at 1 unchanged, above 1 more colorful.
2. Sample three times: red at `uv + offset`, green at `uv`, blue at `uv - offset`. With an offset of `1.0 / resolution.x` the colors separate by one pixel. Multiply by the distance from the center to keep the middle clean.
3. Add up the 9 texels around the point, each step `1.0 / resolution` wide, and divide by 9. The second pass needs a second target: you cannot read a texture while you draw into it.
4. Use the watcher from `0x39` with `LoadShader(NULL, "shader.glsl")`. Check the new one with `IsShaderValid`, keep the old one when it fails, and fetch all uniform locations again, because they may have changed.
5. Send the position divided by the window size, so it matches the 0 to 1 of `fragTexCoord`. The light is `1.0 - smoothstep(0.0, 0.3, distance)`. Correct for the window's shape, or the circle becomes an ellipse.
6. Send the 64 colors as a texture of 64x1. Loop over them, keep the one with the smallest squared distance and output it. That is 64 samples per pixel; a precomputed lookup texture is the faster version.
7. Take the screen with `LoadImageFromScreen`, read the middle pixel and compare it with `grade_pixel` for the same input. Allow a difference of 1 or 2 per channel, because the graphics chip rounds in its own way.
8. Send a `mixAmount` uniform and end with `mix(original, graded, mixAmount)`. Move the amount towards 0 or 1 a little each frame instead of switching at once.

## What you learned

- Shaders are small GPU programs: a vertex stage per vertex and a fragment stage per pixel.
- GLSL looks like C and has attributes, varyings, uniforms and samplers.
- raylib loads shader source, exposes uniform locations, and brackets shader draws.
- Uniforms are the CPU-to-GPU channel for time, resolution and strength.
- A post-process applies a shader to a render target's texture.
- Per-pixel math that is slow on the CPU is cheap on the GPU because it runs in parallel.
- A CPU mirror of the effect makes the math testable without a GPU.

## Next

[Lesson 0x2E - Font Packing](chapter-0x2E-font-packing.md): packing the pictures of 95 characters into one glyph atlas, and drawing text from it.
