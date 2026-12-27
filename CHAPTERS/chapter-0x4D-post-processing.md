# Lesson 0x4D - Post-processing

> **Before you start:** [Lesson 0x4C - Alpha Cutout](chapter-0x4C-alpha-cutout.md)
>
> **Goal:** treat the finished frame as an image and process it. Render the scene into a target, blur it with two separable passes, then present it through a grade shader with grayscale and vignette controls. The kernel and color math are in a tested module.
>
> **Files:** [`lessons/0x4D-post-processing/`](../lessons/0x4D-post-processing/)

Controls: `B` toggles blur, `G` toggles grayscale, `Up`/`Down` adjust the vignette, `Esc` exits.

By the end you will be able to explain the post-processing chain, why a Gaussian blur is separable, how kernel weights are normalized, what luma weighting does, and how ping-pong targets let passes feed each other.

## What you need

- Lesson `0x4C` finished
- `clang-format` for the format check

## What post-processing is

Normally you draw objects to the screen. Post-processing instead finishes the image:

```
draw scene -> render target -> pass 1 -> target -> pass 2 -> screen
```

- The scene is rendered once into a texture (`0x25`).
- One or more fullscreen passes read that texture and write another.
- The final pass draws to the screen.

It is the raster equivalent of a filter: the shader runs once per pixel of the whole image, so it can do things no object shader can - blur across objects, grade colors globally, add vignette.

## Separable blur

A 2D Gaussian blur with radius `r` needs `(2r+1)²` taps per pixel. But a Gaussian is separable:

```
G(x, y) = G(x) * G(y)
```

So the 2D blur equals a horizontal 1D blur followed by a vertical one:

```
(2r+1) + (2r+1)  taps instead of (2r+1)²
```

For radius 4 that is 9 + 9 = 18 instead of 81 - a big win, and it grows linearly instead of quadratically.

The 1D weights:

```
w[i] = exp(-i² / (2σ²)),  normalized so the sum is 1
```

Normalization keeps the image's brightness: a constant image stays the same. Symmetric weights keep the blur centered. The demo uses `σ = 2`, radius 4.

At the edges the sample index is clamped, so the edge pixel repeats - a cheap extension that avoids darkening the border. On the GPU we must ask for this. A raylib texture repeats by default, so near the left edge the blur would read pixels from the right edge. `SetTextureWrap(..., TEXTURE_WRAP_CLAMP)` on both targets turns that off.

The two passes write into different targets:

```
scene -> (blur horizontal) -> blur -> (blur vertical) -> scene
```

The second pass must read from the first's output, which is why two targets are needed - the ping-pong pattern. Writing back into `scene` is safe because the two are distinct at each pass.

## The grade

The final pass runs the image shader with two uniforms:

- **Grayscale:** mix each channel toward the luma `0.299r + 0.587g + 0.114b`. The weights follow human brightness perception - green counts most, blue least - which is why a naive `(r+g+b)/3` gray looks wrong.
- **Vignette:** darken toward the corners by the squared distance from the center:

```
v = max(0, 1 - dot(uv - 0.5, uv - 0.5) * strength * 2)
```

Squared distance avoids a square root and gives a soft circular falloff.

The order matters: blurring a vignette smears the dark edge inward; vignetting a blurred image keeps the edge crisp. The demo blurs first, then grades.

## The shaders

The blur fragment shader takes a `direction` uniform - a texel step - and samples nine texels along it:

```glsl
for (int i = -4; i <= 4; ++i) {
  float w = exp(-float(i * i) / 8.0);
  sum += texture(texture0, fragTexCoord + direction * float(i)) * w;
  total += w;
}
finalColor = sum / total * fragColor * colDiffuse;
```

The weights are computed in the shader and normalized by the running total - the same Gaussian, radius 4, `σ = 2`, so `2σ² = 8`. Calling the shader twice with `(1/width, 0)` and `(0, 1/height)` performs the separable blur.

The grade shader samples once, computes luma, mixes by the `gray` uniform, multiplies by the vignette, and outputs.

## New words

| Word | Meaning |
| --- | --- |
| post-processing | effects applied to the finished image |
| fullscreen pass | a draw covering the whole target |
| ping-pong | alternating two targets between passes |
| separable | a 2D filter expressible as two 1D filters |
| kernel | the weights of a filter |
| sigma | standard deviation of the Gaussian |
| normalization | scaling weights to sum to one |
| edge clamping | repeating the border sample outside the image |
| luma | perceived brightness of a color |
| vignette | edge darkening |
| grade | global color adjustment |
| bloom | bright areas blurred and added back |

## The code

```
src/
  main.c      <- entry point
  game.c      <- targets, shaders and scene
  game.h
  postfx.c    <- weights, 1D blur, luma, grade, vignette
  postfx.h
tests/
  postfx_test.c <- weights, constant row, energy, luma, grade, vignette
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
// src/postfx.h
#ifndef POSTFX_H
#define POSTFX_H

#include "raylib.h"

/**
 * @brief Fill a normalized Gaussian kernel
 *
 * @param out weights, 2 * radius + 1 entries
 * @param radius kernel radius
 * @param sigma standard deviation in samples
 * @return number of weights written
 */
int blur_weights(float *out, int radius, float sigma);

/**
 * @brief Blur one row of bytes, clamping at the edges
 *
 * @param in source, n bytes
 * @param out destination, n bytes
 * @param n length
 * @param w kernel weights
 * @param radius kernel radius
 * @return none
 */
void blur_1d(const unsigned char *in, unsigned char *out, int n, const float *w,
             int radius);

/**
 * @brief Perceptual brightness of a color
 *
 * @param c color
 * @return 0..255
 */
float luma(Color c);

/**
 * @brief Mix a color toward its grayscale
 *
 * @param c color
 * @param gray 0 keeps the color, 1 is fully gray
 * @return graded color, alpha unchanged
 */
Color grade(Color c, float gray);

/**
 * @brief Vignette multiplier at a normalized position
 *
 * @param uv position, 0..1
 * @param strength 0 disables the effect
 * @return 0..1 multiplier
 */
float vignette_at(Vector2 uv, float strength);

#endif // POSTFX_H
```

```c
// src/postfx.c
#include "postfx.h"
#include <math.h>

int blur_weights(float *out, int radius, float sigma) {
  float sum = 0.0f;
  for (int i = -radius; i <= radius; ++i)
    sum += (out[i + radius] = expf(-(float)(i * i) / (2.0f * sigma * sigma)));
  for (int i = 0; i <= 2 * radius; ++i)
    out[i] /= sum;
  return 2 * radius + 1;
}

/**
 * @brief Clamp an index to a range
 *
 * @param i index
 * @param n length
 * @return valid index
 */
static int clamp_index(int i, int n) {
  return i < 0 ? 0 : (i >= n ? n - 1 : i);
}

/**
 * @brief Weighted sum around one sample
 *
 * @param in source
 * @param n length
 * @param i position
 * @param w weights
 * @param radius kernel radius
 * @return blurred byte
 */
static unsigned char sample(const unsigned char *in, int n, int i,
                            const float *w, int radius) {
  float sum = 0.0f;
  for (int k = -radius; k <= radius; ++k)
    sum += (float)in[clamp_index(i + k, n)] * w[k + radius];
  return (unsigned char)(sum < 0.0f ? 0.0f : (sum > 255.0f ? 255.0f : sum));
}

void blur_1d(const unsigned char *in, unsigned char *out, int n, const float *w,
             int radius) {
  for (int i = 0; i < n; ++i)
    out[i] = sample(in, n, i, w, radius);
}

float luma(Color c) {
  return 0.299f * (float)c.r + 0.587f * (float)c.g + 0.114f * (float)c.b;
}

/**
 * @brief Mix one channel toward a float value
 *
 * @param v channel
 * @param g target
 * @param t amount
 * @return clamped channel
 */
static unsigned char mixc(unsigned char v, float g, float t) {
  float f = (float)v + (g - (float)v) * t;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color grade(Color c, float gray) {
  float g = luma(c);
  return (Color){mixc(c.r, g, gray), mixc(c.g, g, gray), mixc(c.b, g, gray),
                 c.a};
}

float vignette_at(Vector2 uv, float strength) {
  float dx = uv.x - 0.5f, dy = uv.y - 0.5f;
  float v = 1.0f - (dx * dx + dy * dy) * strength * 2.0f;
  return v < 0.0f ? 0.0f : v;
}
```

```c
// src/game.c
#include "game.h"
#include "postfx.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

// Render target size.
#define RT_W 400
#define RT_H 225
// Vignette step per key press.
#define VIGNETTE_STEP 0.2f

// Separable blur shader.
static const char *BLUR_FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec2 direction;\n"
    "void main() {\n"
    "  vec4 sum = vec4(0.0);\n"
    "  float total = 0.0;\n"
    "  for (int i = -4; i <= 4; ++i) {\n"
    "    float w = exp(-float(i * i) / 8.0);\n"
    "    sum += texture(texture0, fragTexCoord + direction * float(i)) * w;\n"
    "    total += w;\n"
    "  }\n"
    "  finalColor = sum / total * fragColor * colDiffuse;\n"
    "}\n";

// Grayscale and vignette shader.
static const char *GRADE_FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform float gray;\n"
    "uniform float vignette;\n"
    "void main() {\n"
    "  vec4 c = texture(texture0, fragTexCoord);\n"
    "  float l = dot(c.rgb, vec3(0.299, 0.587, 0.114));\n"
    "  vec2 d = fragTexCoord - 0.5;\n"
    "  float v = max(0.0, 1.0 - dot(d, d) * vignette * 2.0);\n"
    "  finalColor = vec4(mix(c.rgb, vec3(l), gray) * v, 1.0) * colDiffuse;\n"
    "}\n";

// Scene and blur targets.
static RenderTexture2D scene;
static RenderTexture2D blur;
// Blur and grade shaders.
static Shader blur_shader;
static Shader grade_shader;
// Uniform locations.
static int loc_dir, loc_gray, loc_vig;
// Toggles and parameters.
static bool blur_on = true;
static float gray, vignette = 1.0f;
// Seconds since start.
static float t;

/**
 * @brief Draw a render target at 1:1, flipped
 *
 * @param from target
 * @return none
 */
static void draw_target(RenderTexture2D from) {
  DrawTexturePro(from.texture, (Rectangle){0, 0, (float)RT_W, -(float)RT_H},
                 (Rectangle){0, 0, (float)RT_W, (float)RT_H}, (Vector2){0},
                 0.0f, WHITE);
}

/**
 * @brief Draw the animated scene into its target
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  BeginTextureMode(scene);
  ClearBackground(RAYWHITE);
  DrawCircle((int)(200 + 80 * cosf(t)), (int)(112 + 60 * sinf(t)), 50, MAROON);
  DrawRectangle(40, 40, 120, 80, SKYBLUE);
  DrawText("post fx", 20, 190, 20, DARKGRAY);
  EndTextureMode();
}

/**
 * @brief One separable blur pass
 *
 * @param from source target
 * @param to destination target
 * @param dir texel step along the blur axis
 * @return none
 */
static void blur_pass(RenderTexture2D from, RenderTexture2D to, Vector2 dir) {
  SetShaderValue(blur_shader, loc_dir, &dir, SHADER_UNIFORM_VEC2);
  BeginTextureMode(to);
  BeginShaderMode(blur_shader);
  draw_target(from);
  EndShaderMode();
  EndTextureMode();
}

/**
 * @brief Horizontal then vertical blur
 *
 * @param none
 * @return none
 */
static void blur_all(void) {
  blur_pass(scene, blur, (Vector2){1.0f / RT_W, 0});
  blur_pass(blur, scene, (Vector2){0, 1.0f / RT_H});
}

/**
 * @brief Draw the final target through the grade shader
 *
 * @param none
 * @return none
 */
static void present(void) {
  SetShaderValue(grade_shader, loc_gray, &gray, SHADER_UNIFORM_FLOAT);
  SetShaderValue(grade_shader, loc_vig, &vignette, SHADER_UNIFORM_FLOAT);
  BeginShaderMode(grade_shader);
  draw_target(scene);
  EndShaderMode();
}

/**
 * @brief Adjust the vignette with the up and down keys
 *
 * @param none
 * @return none
 */
static void update_vignette(void) {
  float d =
      (float)(IsKeyPressed(KEY_UP) - IsKeyPressed(KEY_DOWN)) * VIGNETTE_STEP;
  vignette = Clamp(vignette + d, 0.0f, 2.0f);
}

/**
 * @brief Handle the toggle and parameter keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_B))
    blur_on = !blur_on;
  if (IsKeyPressed(KEY_G))
    gray = gray > 0.0f ? 0.0f : 1.0f;
  update_vignette();
}

/**
 * @brief Advance the animation and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  update_keys();
}

/**
 * @brief Draw the HUD over the final image
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("blur %s  gray %.1f  vignette %.1f",
                      blur_on ? "on" : "off", gray, vignette),
           10, RT_H + 15, 16, RAYWHITE);
  DrawText("B blur  G gray  up/down vignette  Esc quit", 10, RT_H + 35, 16,
           LIGHTGRAY);
}

/**
 * @brief Render the scene and optional blur passes
 *
 * @param none
 * @return none
 */
static void render_effects(void) {
  draw_scene();
  if (blur_on)
    blur_all();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  render_effects();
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
 * @brief Find the uniform locations of both shaders
 *
 * @param none
 * @return none
 */
static void find_locations(void) {
  loc_dir = GetShaderLocation(blur_shader, "direction");
  loc_gray = GetShaderLocation(grade_shader, "gray");
  loc_vig = GetShaderLocation(grade_shader, "vignette");
}

/**
 * @brief Compile both shaders and find their uniforms
 *
 * @param none
 * @return none
 */
static void load_shaders(void) {
  blur_shader = LoadShaderFromMemory(NULL, BLUR_FRAG);
  grade_shader = LoadShaderFromMemory(NULL, GRADE_FRAG);
  find_locations();
}

/**
 * @brief Create the targets and shaders
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  scene = LoadRenderTexture(RT_W, RT_H);
  blur = LoadRenderTexture(RT_W, RT_H);
  SetTextureWrap(scene.texture, TEXTURE_WRAP_CLAMP);
  SetTextureWrap(blur.texture, TEXTURE_WRAP_CLAMP);
  load_shaders();
  SetTargetFPS(60);
}

/**
 * @brief Release the shaders, targets and window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  UnloadShader(blur_shader);
  UnloadShader(grade_shader);
  UnloadRenderTexture(scene);
  UnloadRenderTexture(blur);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4D: Post-processing");
  game_init();
  loop();
  game_close();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x4D-post-processing
make run
```

Press `B` to compare sharp and blurred, `G` for grayscale, and the arrows for the vignette.

## Line by line

### `blur_weights`

Fill the Gaussian values for `i = -radius..radius`, then divide by the sum. The assignment inside the sum expression stores and accumulates in one pass. The return is the count so callers can size loops.

### `clamp_index`

Edge extension: indices outside the row repeat the first or last sample.

### `sample`

Nine multiply-adds around one position, clamped, then cast with a clamp. Weights are floats, the result is a byte.

### `blur_1d`

Apply the kernel to every position. One pass, O(n * radius).

### `luma`

The perceptual weights. Green dominates because the eye is most sensitive to it.

### `mixc` and `grade`

Per channel lerp toward the luma, clamped. `gray = 0` is identity, `1` is grayscale, and the alpha is untouched.

### `vignette_at`

Squared distance from the center scaled by strength; clamped at zero so corners are black rather than negative.

### `draw_target`

The render-target draw with the negative source height flip from `0x25`.

### `draw_scene`

The animated scene rendered into the target: a moving circle, a rectangle, some text.

### `blur_pass`

Set the direction uniform, bind the destination, bind the shader, draw the source, unbind. The whole pass is seven lines.

### `blur_all`

Horizontal then vertical, reading the previous output each time.

### `present`

Upload the grade uniforms, then draw the final target to the screen through the grade shader.

### `update_keys`, `update`, `draw_hud`

Toggles, the vignette clamp, the HUD.

### `render_effects` and `draw`

Render into targets first, then open the screen frame. The order matters: `BeginTextureMode` and `BeginDrawing` are different render contexts.

### `find_locations` and `game_init`

Query uniform locations once and keep them - the `-1` check from `0x2D` would go here - then create targets and shaders. `load_shaders` compiles both programs, and `SetTextureWrap` clamps both targets for the blur.

### `game_close`

Release everything in reverse order of creation.

## Under the hood

- **Effect ordering.** Blur then grade differs from grade then blur. A chain is ordered by intent: geometry effects (bloom, DOF) before tone mapping and color grading, UI after everything.
- **Bloom.** Bright-pass the image, blur it heavily, add it back - the same separable blur with a different input and combine.
- **Depth of field.** Blur by circle of confusion from the depth buffer; needs depth as a second input.
- **FXAA / SMAA.** Edge-detecting post-processes that need the full image, same target machinery.
- **Tone mapping and HDR.** Render into a floating-point target, then map to display range in the final pass.
- **Multisample and post.** MSAA happens before post-processing; effects read resolved targets.
- **Resolution scaling.** Post passes at half resolution save fill rate at some quality cost.
- **Ping-pong.** Two targets alternate so each pass reads one and writes the other - never the same texture simultaneously.
- **Fullscreen quad.** A triangle covering the screen with UVs; here raylib's texture draw provides it.
- **Shader source in the binary.** Strings embedded in C (as in `0x2D`) or files with hot reload (`0x39`).
- **Cost.** Two 400x225 passes with 9 taps is trivial; at 4K with 31 taps it is the frame's main cost.

## Testing

`make test` runs `tests/postfx_test.c` against the real `postfx.c`:

- weights are symmetric, normalized and peaked
- a constant row stays constant under blur
- an impulse spreads with its energy preserved (checked away from the edges, where clamping changes the total)
- luma is 255 for white, 0 for black and larger for green than red
- grading at 0 is identity and at 1 is gray
- the vignette is 1 at the center, darker at a corner, and 1 at strength 0

The energy test first failed at the edge - clamping duplicates border samples - so it now uses a centered impulse on a longer row, where the kernel stays inside and the sum is conserved.

## Common mistakes

- **Unnormalized weights.** The image darkens or brightens.
- **Blurring in one pass with all taps.** Correct but `(2r+1)²` work.
- **Reading and writing the same target in one pass.** Undefined; ping-pong.
- **Forgetting the source flip.** Upside-down image.
- **Wrong uniform type for `direction`.** `VEC2`, not `FLOAT`.
- **Locations fetched every frame.** Cache them.
- **Not releasing shaders and targets.**
- **Grading before blurring when you wanted the opposite.** Order matters.
- **Averaging RGB for grayscale.** Perceptual luma looks better.
- **Kernel bigger than the target.** Mostly clamping, smeared.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `B` switches the blur; with it on, the left and right edges show no color from the opposite side.
- `G` turns the picture gray and the red circle becomes a darker gray than the light blue box.
- `Up` darkens the corners step by step, `Down` brightens them.
- You can compute the luma of pure green: `0.587 * 255 = 150`.

## Exercises

1. Add a bloom pass: bright threshold, blur, additive combine.
2. Add FXAA or a simple edge blur.
3. Scale the blur radius with a key and show the cost.
4. Add chromatic aberration: sample RGB with slight offsets.
5. Grade with brightness, contrast and saturation uniforms.
6. Render the post chain at half resolution and compare quality.
7. Add a hot-reloaded shader file with `0x39`.
8. Measure each pass with `0x18` and draw the bars.

## Answers

1. Keep pixels with luma above about 180 in a separate target, blur them, and draw them over the scene with `BLEND_ADDITIVE`.
2. Compare the luma of a pixel with its four neighbors. Where the difference is large, average along the edge.
3. Send the radius as a uniform and use it as the loop limit. Radius 4 costs 18 samples per pixel for both passes, radius 8 costs 34.
4. Sample red at `uv + d`, green at `uv` and blue at `uv - d`, with `d = (uv - 0.5) * 0.01`.
5. Brightness adds, contrast scales around 0.5, and saturation mixes with the luma: `mix(vec3(l), c.rgb, saturation)`.
6. Create both blur targets at 200x113. A quarter of the pixels are processed, and after blurring the difference is hard to see.
7. Store the shader text in a file, watch its modification time as in `0x39`, and compile again when it changes. Keep the old shader if the new one fails.
8. The CPU timer from `0x18` measures only how long it takes to submit the passes. Compare the frame time with the blur on and off, with the frame cap removed.

## What you learned

- Post-processing treats the rendered image as a texture and applies fullscreen passes.
- A Gaussian blur is separable, turning a 2D kernel into two 1D passes.
- Kernel weights must be normalized to preserve brightness, and edges are clamped.
- Luma weighting follows perception, and vignettes use squared distance.
- Ping-pong targets let consecutive passes feed each other.
- Shader uniforms carry the per-pass direction and grade parameters.
- Effect order is part of the design, and the same target machinery powers bloom, FXAA, DOF and grading.

## Next

[Lesson 0x4E - Depth Buffer](chapter-0x4E-depth-buffer.md): reading and using depth for occlusion and effects.
