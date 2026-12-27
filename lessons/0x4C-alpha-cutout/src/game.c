/**
 * @file game.c
 * @brief Blend, cutout and dithered transparency side by side
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "alpha.h"
#include "raylib.h"
#include <math.h>
#include <stddef.h>

// Sprite texture size.
#define TEX 64
// Radius of the disc.
#define DISC 30
// Sprite scale on screen.
#define SCALE 2.0f

// Fragment shader that discards translucent texels.
static const char *FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "void main() {\n"
    "  vec4 c = texture(texture0, fragTexCoord) * fragColor * colDiffuse;\n"
    "  if (c.a < 0.5) discard;\n"
    "  finalColor = vec4(c.rgb, 1.0);\n"
    "}\n";

// Smooth texture.
static Texture2D tex_blend;
// Dithered texture.
static Texture2D tex_dither;
// Cutout shader.
static Shader shader;

/**
 * @brief Paint one pixel of the soft disc
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void disc_pixel(Image *img, int x, int y) {
  float d = hypotf((float)x - TEX / 2.0f, (float)y - TEX / 2.0f);
  int a = d < DISC ? (int)(255.0f * (1.0f - d / DISC)) : 0;
  if (a > 0)
    ImageDrawPixel(img, x, y, (Color){200, 60, 60, (unsigned char)a});
}

/**
 * @brief Build the soft disc image
 *
 * @param none
 * @return image
 */
static Image disc(void) {
  Image img = GenImageColor(TEX, TEX, BLANK);
  for (int y = 0; y < TEX; ++y)
    for (int x = 0; x < TEX; ++x)
      disc_pixel(&img, x, y);
  return img;
}

/**
 * @brief Threshold one pixel's alpha with the Bayer matrix
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void dither_pixel(Image *img, int x, int y) {
  Color c = GetImageColor(*img, x, y);
  c.a = dither_keep(c.a, x, y) ? 255 : 0;
  ImageDrawPixel(img, x, y, c);
}

/**
 * @brief Make a binary-alpha copy of an image
 *
 * @param base image
 * @return dithered image
 */
static Image dither_image(Image base) {
  Image out = ImageCopy(base);
  for (int y = 0; y < out.height; ++y)
    for (int x = 0; x < out.width; ++x)
      dither_pixel(&out, x, y);
  return out;
}

/**
 * @brief Draw five copies of a texture in a row
 *
 * @param t texture
 * @param y row top
 * @return none
 */
static void strip(Texture2D t, int y) {
  for (int i = 0; i < 5; ++i)
    DrawTextureEx(t, (Vector2){(float)(80 + i * 60), (float)y}, 0.0f, SCALE,
                  WHITE);
}

/**
 * @brief Draw a row of overlapping discs
 *
 * @param y top of the row
 * @param t texture
 * @param cutout true to apply the discard shader
 * @return none
 */
static void row(int y, Texture2D t, bool cutout) {
  if (cutout)
    BeginShaderMode(shader);
  strip(t, y);
  if (cutout)
    EndShaderMode();
}

/**
 * @brief Draw the three rows with labels
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  row(70, tex_blend, false);
  row(190, tex_blend, true);
  row(310, tex_dither, false);
  DrawText("blend", 10, 130, 20, DARKGRAY);
  DrawText("cutout", 10, 250, 20, DARKGRAY);
  DrawText("dithered", 10, 370, 20, DARKGRAY);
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
  draw_rows();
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
    draw();
  }
}

/**
 * @brief Build the smooth and the dithered texture
 *
 * @param none
 * @return none
 */
static void load_textures(void) {
  Image base = disc();
  Image dots = dither_image(base);
  tex_blend = LoadTextureFromImage(base);
  tex_dither = LoadTextureFromImage(dots);
  UnloadImage(base), UnloadImage(dots);
}

/**
 * @brief Free the textures and the shader
 *
 * @param none
 * @return none
 */
static void unload(void) {
  UnloadShader(shader);
  UnloadTexture(tex_blend);
  UnloadTexture(tex_dither);
}

/**
 * @brief Open the window and load the textures and the shader
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4C: Alpha Cutout");
  load_textures();
  shader = LoadShaderFromMemory(NULL, FRAG);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  unload();
  CloseWindow();
  return 0;
}
