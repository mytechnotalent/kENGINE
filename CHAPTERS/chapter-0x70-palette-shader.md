# Lesson 0x70 - Palette Shader

> **Before you start:** [Lesson 0x6F - Secret Areas](chapter-0x6F-secret-areas.md)
>
> **Goal:** indexed color on the GPU. Store an image as indices, build a 256-entry shaded palette, and let a fragment shader look up the palette for each index. Changing the palette recolors the whole image with no texture re-upload. The palette data operations are tested.
>
> **Files:** [`lessons/0x70-palette-shader/`](../lessons/0x70-palette-shader/)

Controls: `Left`/`Right` rotate shades, `S` swaps two entries, `R` resets, `Esc` exits.

By the end you will be able to explain indexed color, how a palette lookup shader works, why rotating a palette animates colors, and the trade-offs against true-color textures.

## What you need

- Lessons `0x23` (palette) and `0x2D` (shaders) finished
- `clang-format` for the format check

## Indexed color

A true-color pixel is four bytes (RGBA). An **indexed** pixel is one byte: an index into a palette.

```
index image:   [3][3][7][7]...
palette:       0 -> dark blue   3 -> red   7 -> green ...
```

Two wins:

- **Memory:** a quarter of the size, and the palette itself is tiny.
- **Recoloring is free:** change the palette, and every pixel using an index changes at once.

DOOM's textures, sprites and colormap were all indexed. Modern pixel-art games still use it for exactly these reasons.

## The lookup shader

The GPU side is a one-line lookup:

```glsl
float idx = texture(texture0, fragTexCoord).r;
vec3 c = palette[int(idx * 255.0 + 0.5)];
finalColor = vec4(c, 1.0) * fragColor * colDiffuse;
```

- The index image is stored as grayscale: index `i` becomes red `i`. The sampler returns `i / 255` as a float, so multiply by 255 and round to recover `i`.
- The palette is `uniform vec3 palette[256]` and the recovered index selects one entry.
- The rest is raylib's usual tint multiply.

The palette is a uniform array rather than a second texture. A second sampler would be slightly more flexible (bigger palettes), but binding a second texture unit through the fixed-function wrapper is fragile; a 256-entry uniform array is 3 KB and always works. The texture version is an exercise once you control the bindings yourself.

## Building the palette

```c
int pal_build(unsigned char *rgba, const Color *base, int n) {
  int count = n < PAL_BASE ? n : PAL_BASE;
  for (int i = 0; i < count; ++i)
    for (int k = 0; k < PAL_SHADES; ++k)
      write_shade(rgba, i * PAL_SHADES + k, base[i],
                  1.0f - (float)k / (float)(PAL_SHADES - 1));
  return count;
}
```

16 base colors, each with 16 shades from full brightness to black - 256 entries. This is the shape of DOOM's PLAYPAL and the colormap: base hues plus shade ramps for lighting.

`write_shade` scales each channel and forces alpha opaque.

## Palette animation

```c
void pal_rotate(unsigned char *rgba, int shift);
```

Rotating the shades within each base color's row cycles colors through the image. Many 2D games of the time animated waterfalls and lava this way. One call recolors everything using those entries.

`pal_swap` exchanges two entries - a remap, like a colorblind palette or a costume swap. Both operate on the same RGBA byte data the shader consumes.

## Uploading

```c
for (int i = 0; i < PAL_SIZE; ++i)
  for (int c = 0; c < 3; ++c)
    pal_f[i * 3 + c] = (float)rgba[i * 4 + c] / 255.0f;
SetShaderValueV(shader, loc_pal, pal_f, SHADER_UNIFORM_VEC3, PAL_SIZE);
```

Bytes to normalized floats, then one uniform upload. The palette is the only thing that changes - the index texture is uploaded once.

## The demo

A 64x64 index image: each 4x4 block is one palette entry, so the display *is* the 16x16 palette grid. Drawn at 4x through the lookup shader.

- `Right`/`Left`: rotate shades - each row shifts, showing palette animation.
- `S`: swap entries 0 and 5 - two cells change color.
- `R`: rebuild from the base colors.

The HUD text is drawn outside the shader, in normal colors.

## New words

| Word | Meaning |
| --- | --- |
| indexed color | pixels storing palette indices |
| palette lookup | shader mapping index to color |
| shade ramp | a color's brightness steps |
| palette animation | cycling entries to animate colors |
| remap | changing which color an index shows |
| uniform array | an array uniform set from the CPU |
| PLAYPAL | DOOM's palette table |
| colormap | DOOM's light-to-color lookup |
| true color | direct RGBA per pixel |

## The code

```
src/
  main.c      <- entry point
  game.c      <- index image, palette and shader
  game.h
  pal.c       <- build, rotate and swap
  pal.h
tests/
  pal_test.c  <- build, cap, rotate, swap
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
// src/pal.h
#ifndef PAL_H
#define PAL_H

#include "raylib.h"

// Base colors and shades per color.
#define PAL_BASE 16
#define PAL_SHADES 16
// Total palette entries.
#define PAL_SIZE (PAL_BASE * PAL_SHADES)

/**
 * @brief Build an RGBA palette of shaded base colors
 *
 * Entry i * PAL_SHADES + k is base color i at shade k, k = 0 brightest.
 *
 * @param rgba output, PAL_SIZE * 4 bytes
 * @param base base colors
 * @param n number of base colors, at most PAL_BASE
 * @return entries written
 */
int pal_build(unsigned char *rgba, const Color *base, int n);

/**
 * @brief Rotate the shades within each base color
 *
 * @param rgba palette data
 * @param shift shade offset, any integer
 * @return none
 */
void pal_rotate(unsigned char *rgba, int shift);

/**
 * @brief Swap two palette entries
 *
 * @param rgba palette data
 * @param a first entry
 * @param b second entry
 * @return none
 */
void pal_swap(unsigned char *rgba, int a, int b);

#endif // PAL_H
```

```c
// src/pal.c
#include "pal.h"
#include <string.h>

/**
 * @brief Write one shaded entry
 *
 * @param rgba palette data
 * @param index entry index
 * @param c base color
 * @param k shade, 1 bright to 0 dark
 * @return none
 */
static void write_shade(unsigned char *rgba, int index, Color c, float k) {
  rgba[index * 4] = (unsigned char)((float)c.r * k);
  rgba[index * 4 + 1] = (unsigned char)((float)c.g * k);
  rgba[index * 4 + 2] = (unsigned char)((float)c.b * k);
  rgba[index * 4 + 3] = 255;
}

int pal_build(unsigned char *rgba, const Color *base, int n) {
  int count = n < PAL_BASE ? n : PAL_BASE;
  for (int i = 0; i < count; ++i)
    for (int k = 0; k < PAL_SHADES; ++k)
      write_shade(rgba, i * PAL_SHADES + k, base[i],
                  1.0f - (float)k / (float)(PAL_SHADES - 1));
  return count;
}

/**
 * @brief Shade offset wrapped into a row
 *
 * @param k shade
 * @param shift offset
 * @return 0..PAL_SHADES-1
 */
static int rot_index(int k, int shift) {
  return ((k + shift) % PAL_SHADES + PAL_SHADES) % PAL_SHADES;
}

/**
 * @brief Source entry for a rotated shade
 *
 * @param copy original palette data
 * @param i destination entry
 * @param shift shade offset
 * @return pointer to four source bytes
 */
static const unsigned char *source(const unsigned char *copy, int i,
                                   int shift) {
  int base = (i / PAL_SHADES) * PAL_SHADES;
  return copy + (base + rot_index(i % PAL_SHADES, shift)) * 4;
}

void pal_rotate(unsigned char *rgba, int shift) {
  unsigned char copy[PAL_SIZE * 4];
  memcpy(copy, rgba, sizeof(copy));
  for (int i = 0; i < PAL_SIZE; ++i)
    memcpy(rgba + i * 4, source(copy, i, shift), 4);
}

void pal_swap(unsigned char *rgba, int a, int b) {
  unsigned char t[4];
  if (a < 0 || b < 0 || a >= PAL_SIZE || b >= PAL_SIZE)
    return;
  memcpy(t, rgba + a * 4, 4);
  memcpy(rgba + a * 4, rgba + b * 4, 4);
  memcpy(rgba + b * 4, t, 4);
}
```

```c
// src/game.c
#include "game.h"
#include "pal.h"
#include "raylib.h"
#include <stddef.h>

// Index image size in pixels.
#define TEX 64
// Palette entries.
#define COLORS 16

// Base colors of the palette.
static const Color BASE[COLORS] = {
    {220, 60, 60, 255},   {240, 140, 40, 255}, {240, 220, 70, 255},
    {80, 200, 80, 255},   {60, 180, 200, 255}, {70, 100, 230, 255},
    {160, 80, 220, 255},  {220, 80, 180, 255}, {200, 200, 200, 255},
    {140, 140, 140, 255}, {90, 90, 90, 255},   {180, 100, 60, 255},
    {40, 90, 60, 255},    {90, 40, 90, 255},   {200, 170, 120, 255},
    {20, 20, 30, 255}};

// Palette RGBA data.
static unsigned char rgba[PAL_SIZE * 4];
// Index texture.
static Texture2D index_tex;
// Palette as floats for the shader.
static float pal_f[PAL_SIZE * 3];
// Palette uniform location.
static int loc_pal;
// Lookup shader.
static Shader shader;

// Fragment shader: sample the palette at the index from the image.
static const char *FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec3 palette[256];\n"
    "uniform vec4 colDiffuse;\n"
    "void main() {\n"
    "  float idx = texture(texture0, fragTexCoord).r;\n"
    "  vec3 c = palette[int(idx * 255.0 + 0.5)];\n"
    "  finalColor = vec4(c, 1.0) * fragColor * colDiffuse;\n"
    "}\n";

/**
 * @brief Fill one pixel with its palette index
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void block(Image *img, int x, int y) {
  unsigned char i = (unsigned char)((y / 4) * 16 + x / 4);
  ImageDrawPixel(img, x, y, (Color){i, i, i, 255});
}

/**
 * @brief Build the index image: one block per palette entry
 *
 * @param none
 * @return image
 */
static Image index_image(void) {
  Image img = GenImageColor(TEX, TEX, BLACK);
  for (int y = 0; y < TEX; ++y)
    for (int x = 0; x < TEX; ++x)
      block(&img, x, y);
  return img;
}

/**
 * @brief Upload the current palette to the shader
 *
 * @param none
 * @return none
 */
static void upload_palette(void) {
  for (int i = 0; i < PAL_SIZE; ++i)
    for (int c = 0; c < 3; ++c)
      pal_f[i * 3 + c] = (float)rgba[i * 4 + c] / 255.0f;
  SetShaderValueV(shader, loc_pal, pal_f, SHADER_UNIFORM_VEC3, PAL_SIZE);
}

/**
 * @brief Rebuild the palette from the base colors
 *
 * @param none
 * @return none
 */
static void reset_palette(void) {
  pal_build(rgba, BASE, COLORS);
  upload_palette();
}

/**
 * @brief Rotate shades with the left and right keys
 *
 * @param none
 * @return none
 */
static void rotate_keys(void) {
  int d = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  if (d != 0) {
    pal_rotate(rgba, d);
    upload_palette();
  }
}

/**
 * @brief Swap and reset with the S and R keys
 *
 * @param none
 * @return none
 */
static void edit_keys(void) {
  if (IsKeyPressed(KEY_S)) {
    pal_swap(rgba, 0, 5);
    upload_palette();
  }
  if (IsKeyPressed(KEY_R))
    reset_palette();
}

/**
 * @brief Read every palette key
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  rotate_keys();
  edit_keys();
}

/**
 * @brief Draw the indexed image through the shader
 *
 * @param none
 * @return none
 */
static void draw_index(void) {
  BeginShaderMode(shader);
  DrawTextureEx(index_tex, (Vector2){40, 60}, 0.0f, 4.0f, WHITE);
  EndShaderMode();
}

/**
 * @brief Draw the indexed image through the lookup shader
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_index();
  DrawText("left/right rotate  S swap  R reset  Esc quit", 10, 10, 16, GRAY);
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
    draw();
  }
}

/**
 * @brief Load the indexed texture
 *
 * @param none
 * @return none
 */
static void load_index(void) {
  Image idx = index_image();
  index_tex = LoadTextureFromImage(idx);
  UnloadImage(idx);
}

/**
 * @brief Load the shader and the palette
 *
 * @param none
 * @return none
 */
static void load_shader(void) {
  shader = LoadShaderFromMemory(NULL, FRAG);
  loc_pal = GetShaderLocation(shader, "palette");
  reset_palette();
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return none
 */
static void load(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x70: Palette Shader");
  load_index();
  load_shader();
  SetTargetFPS(60);
}

/**
 * @brief Free the shader, texture and window
 *
 * @param none
 * @return none
 */
static void unload(void) {
  UnloadShader(shader);
  UnloadTexture(index_tex);
  CloseWindow();
}

int game_run(void) {
  load();
  loop();
  unload();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x70-palette-shader
make run
```

Press `Right` a few times: every row of the palette grid shifts its shades. Press `S`: two cells swap colors.

## Line by line

### `pal.h` constants

16 base colors by 16 shades - the sizes are part of the format, so they live in the header.

### `write_shade`

Channel times shade, alpha forced opaque. The shade `1.0` is the base color, `0.0` is black.

### `pal_build`

Rows of shades for each base color, capped, returning the count. Row-major by base then shade is the indexing contract the shader's flat array follows.

### `rot_index`

Positive modulo of the shade offset - the wrapping rule from every ring in the book.

### `source`

Which original entry a destination entry copies from: same base row, rotated shade.

### `pal_rotate`

Copy, then rewrite every entry from the rotated source. The copy makes the rotation simultaneous instead of cascading.

### `pal_swap`

Byte-copy exchange with range checks.

### `index_image`

One 4x4 block per entry: index `i` drawn as gray `(i, i, i)`. The image doubles as a palette display.

### `upload_palette`

Bytes to floats, one `SetShaderValueV`. The index texture never changes.

### `reset_palette`, `rotate_keys`, `edit_keys`

The three palette operations behind keys, each followed by an upload.

### `draw`

The index image drawn at 4x under the shader; the HUD outside it.

### `game_run`

Create the index texture and shader, find the palette uniform, upload the initial palette, loop, unload.

## Under the hood

- **Indexed textures as assets.** 8-bit textures are a quarter of the memory and a classic pixel-art format; the GPU expands them through the shader.
- **Uniform limits.** 256 vec3 is 768 floats, and GL 3.3 guarantees room for 1024. Drivers may give each vec3 the space of four floats, which makes 1024, so this array is about as large as you can rely on. A 1024-entry palette may not fit; a palette texture scales better (the exercise).
- **Palette animation in DOOM.** DOOM did not cycle colors for its lava, nukage and water. It swaps the whole floor picture between a few drawn frames. For damage and pickups it does use the palette: `PLAYPAL` holds 14 complete palettes, and the engine switches to a redder one when you are hurt and a yellower one when you pick something up. That is a palette change without any rotation.
- **Colorblind palettes and skins.** A palette is a remap table: swap entries and every indexed sprite changes - the reason indexed pipelines are loved.
- **The colormap.** DOOM's light levels are a second lookup on top of the palette; our shading ramps are the first half of it.
- **True color versus indexed.** Modern GPUs sample RGBA directly; indexed survives for art style, memory and instant recolors.
- **Alpha.** The palette carries alpha in byte 3, ignored by the shader's `vec3` lookup; an alpha channel would need a `vec4` array.
- **sRGB.** The palette bytes are sRGB-encoded; the shader mixes nothing, so no color-space issue appears until blending (`0x4F`).

## Testing

`make test` runs `tests/pal_test.c` against the real `pal.c`:

- building writes shaded rows: first entry is the base color, last shade is black, alpha is opaque, and the next base color starts at its row
- more base colors than fit are capped at `PAL_BASE`
- rotating by 1 changes entry 0, rotating back restores it, and rotating by a full row changes nothing
- swapping exchanges two entries and rejects out-of-range indices

The rotate round-trip is the important one: it proves the copy-then-rewrite is a true rotation.

## Common Mistakes

- **Rotating in place without a copy.** Entries cascade and the result is wrong.
- **Negative modulo uncorrected.**
- **Wrong row indexing.** Shades leaking between base colors.
- **Forgetting to upload after a change.** The image does not update.
- **Re-uploading the index texture.** Only the palette changed.
- **Palette size over the uniform limit.**
- **Ignoring alpha.** The shader discards it with `vec3`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The window shows 16 rows, each going from a bright color to black.
- `Right` shifts all rows at once, and 16 presses bring the first picture back.
- `S` swaps the first cell of row 0 with the sixth.
- `make test` passes.

## Exercises

1. Use a palette texture instead of a uniform array.
2. Add an animated lava range that cycles.
3. Add a colorblind palette and a key to toggle it.
4. Load a real indexed PNG and palette.
5. Add a flash (all-white palette) for damage.
6. Darken the palette by shade for sector lighting (`0x44`).
7. Draw sprites with the same shader.
8. Compare the indexed shader with a true-color equivalent.

## Answers

1. Upload `rgba` as a 256x1 texture with a point filter and read it with `texelFetch(palette, ivec2(index, 0), 0)`. Set the second sampler with `SetShaderValueTexture` inside `BeginShaderMode`.
2. Rotate only the 16 entries of one row on a timer, for example ten times per second, and upload.
3. Build a second base color table whose colors differ in brightness as well as hue, and call `pal_build` with the table the key selects.
4. raylib expands an indexed PNG to RGBA when it loads one, so the indices are lost. Store the indices as a gray PNG and the palette as a 256x1 PNG.
5. Fill `rgba` with 255, upload, and after 0.1 seconds call `reset_palette`.
6. Add a uniform `int light` and look up `palette[index + light]`, limited so it stays in the same row of 16.
7. Reserve one index as transparent and `discard` it in the shader. Everything else stays the same.
8. Draw the image once through the shader and once from a normal RGBA texture. They look the same; the index image needs 4,096 bytes instead of 16,384 when stored with one byte per pixel.

## What you learned

- Indexed color stores one byte per pixel and a separate palette.
- A lookup shader samples the index and selects a palette entry.
- A uniform array is a reliable palette carrier; a texture scales further.
- Shaded palettes are base colors times brightness ramps.
- Rotating entries animates colors, swapping remaps them, and both cost one tiny upload.
- The index texture never changes, which is the point of the technique.

## Next

[Lesson 0x71 - Dither Patterns](chapter-0x71-dither-patterns.md): ordered and error-diffused dithering for limited palettes.
