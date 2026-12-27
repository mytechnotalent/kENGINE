/**
 * @file game.c
 * @brief Applying a CRT fragment shader to a render target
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
