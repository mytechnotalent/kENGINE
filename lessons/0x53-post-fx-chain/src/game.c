/**
 * @file game.c
 * @brief Three chained effects over an animated scene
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
#include "chain.h"
#include "raylib.h"
#include <math.h>
#include <stddef.h>

// Render target size.
#define RT_W 400
#define RT_H 225
// Rotation speed in radians per second.
#define SPIN 1.0f

// Effect, invert, gray and vignette in one shader.
static const char *FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform int effect;\n"
    "void main() {\n"
    "  vec4 c = texture(texture0, fragTexCoord);\n"
    "  vec3 col = c.rgb;\n"
    "  if (effect == 0) col = 1.0 - col;\n"
    "  else if (effect == 1) col = vec3(dot(col, vec3(0.299, 0.587, 0.114)));\n"
    "  else { vec2 d = fragTexCoord - 0.5;\n"
    "         col *= max(0.0, 1.0 - dot(d, d) * 2.0); }\n"
    "  finalColor = vec4(col, 1.0) * colDiffuse;\n"
    "}\n";

// The two ping-pong targets.
static RenderTexture2D target_a;
static RenderTexture2D target_b;
// Effect shader.
static Shader shader;
// Effect uniform location.
static int loc_effect;
// The chain.
static chain_t chain;
// Seconds since start.
static float t;

/**
 * @brief Target for a ping-pong index
 *
 * @param i 0 or 1
 * @return render target
 */
static RenderTexture2D target_of(int i) { return i == 0 ? target_a : target_b; }

/**
 * @brief Draw a target at 1:1, flipped
 *
 * @param from target
 * @return none
 */
static void draw_target(RenderTexture2D from) {
  Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
  Rectangle dst = {0, 0, (float)RT_W, (float)RT_H};
  DrawTexturePro(from.texture, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Draw the animated scene into target 0
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  BeginTextureMode(target_a);
  ClearBackground(RAYWHITE);
  DrawRectangle(40, 40, 120, 80, SKYBLUE);
  DrawCircle((int)(200 + 80 * cosf(t)), (int)(112 + 60 * sinf(t)), 50, MAROON);
  DrawText("post fx chain", 20, 190, 20, DARKGRAY);
  EndTextureMode();
}

/**
 * @brief Draw a target through the effect shader
 *
 * @param from source target
 * @param to destination target
 * @return none
 */
static void shaded_draw(int from, int to) {
  BeginTextureMode(target_of(to));
  BeginShaderMode(shader);
  draw_target(target_of(from));
  EndShaderMode();
  EndTextureMode();
}

/**
 * @brief Run one effect pass, the chain's callback
 *
 * @param effect effect id
 * @param from source target
 * @param to destination target
 * @param user unused
 * @return none
 */
static void apply_pass(int effect, int from, int to, void *user) {
  (void)user;
  SetShaderValue(shader, loc_effect, &effect, SHADER_UNIFORM_INT);
  shaded_draw(from, to);
}

/**
 * @brief Draw the scene and run the chain
 *
 * @param none
 * @return none
 */
static void render(void) {
  draw_scene();
  chain_run(&chain, apply_pass, NULL);
}

/**
 * @brief Draw the final image stretched to the window
 *
 * @param none
 * @return none
 */
static void present(void) {
  Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
  Rectangle dst = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
  DrawTexturePro(target_of(chain.src).texture, src, dst, (Vector2){0}, 0.0f,
                 WHITE);
}

/**
 * @brief Toggle effects with 1, 2 and 3
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_ONE))
    chain_toggle(&chain, 0);
  if (IsKeyPressed(KEY_TWO))
    chain_toggle(&chain, 1);
  if (IsKeyPressed(KEY_THREE))
    chain_toggle(&chain, 2);
}

/**
 * @brief List the enabled passes and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("1 invert %s  2 gray %s  3 vignette %s",
                      chain.steps[0].on ? "on" : "off",
                      chain.steps[1].on ? "on" : "off",
                      chain.steps[2].on ? "on" : "off"),
           10, 10, 16, WHITE);
  DrawText(TextFormat("image in target %d", chain.src), 10, 30, 16, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  render();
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
    t += GetFrameTime();
    update_keys();
    draw();
  }
}

/**
 * @brief Load the targets and the shader
 *
 * @param none
 * @return none
 */
static void load_resources(void) {
  target_a = LoadRenderTexture(RT_W, RT_H);
  target_b = LoadRenderTexture(RT_W, RT_H);
  shader = LoadShaderFromMemory(NULL, FRAG);
  loc_effect = GetShaderLocation(shader, "effect");
}

/**
 * @brief Build the effect chain
 *
 * @param none
 * @return none
 */
static void build_chain(void) {
  chain_init(&chain);
  chain_add(&chain, (chain_step_t){0, true});
  chain_add(&chain, (chain_step_t){1, false});
  chain_add(&chain, (chain_step_t){2, false});
}

/**
 * @brief Create the targets, shader and chain
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  load_resources();
  build_chain();
  SetTargetFPS(60);
}

/**
 * @brief Release the shader, targets and window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  UnloadShader(shader);
  UnloadRenderTexture(target_a);
  UnloadRenderTexture(target_b);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x53: Post FX Chain");
  game_init();
  loop();
  game_close();
  return 0;
}
