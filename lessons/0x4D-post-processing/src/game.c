/**
 * @file game.c
 * @brief A blur-and-grade post-processing chain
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
