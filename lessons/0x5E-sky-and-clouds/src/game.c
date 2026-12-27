/**
 * @file game.c
 * @brief A parallax sky panorama driven by the mouse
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
