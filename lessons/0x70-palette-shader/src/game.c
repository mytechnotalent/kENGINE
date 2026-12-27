/**
 * @file game.c
 * @brief Indexed color drawn through a palette lookup shader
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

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
