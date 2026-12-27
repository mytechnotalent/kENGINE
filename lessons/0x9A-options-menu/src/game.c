/**
 * @file game.c
 * @brief Lesson 0x9A: options menu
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
#include "options.h"
#include "raylib.h"
#include "raymath.h"

// Test tone: samples per second, length in samples and pitch in hertz.
#define RATE 22050
#define TONE_LEN 5512
#define PITCH 440.0f

// The options.
static options_t o;
// The dot that shows the sensitivity.
static Vector2 dot = {600, 225};
// A short tone that shows the volume.
static Sound tone;

/**
 * @brief One sample of the tone, fading out so it does not click
 *
 * @param i sample index
 * @return 16-bit sample
 */
static short tone_sample(int i) {
  float fade = 1.0f - (float)i / TONE_LEN;
  return (short)(9000.0f * fade * sinf(2.0f * PI * PITCH * i / RATE));
}

/**
 * @brief Build the test tone
 *
 * @param none
 * @return none
 */
static void load_tone(void) {
  static short pcm[TONE_LEN];
  for (int i = 0; i < TONE_LEN; ++i)
    pcm[i] = tone_sample(i);
  tone = LoadSoundFromWave((Wave){TONE_LEN, RATE, 16, 1, pcm});
}

/**
 * @brief Change the volume, apply it and play the tone
 *
 * @param step change, -0.1 or 0.1
 * @return none
 */
static void change_volume(float step) {
  options_set_volume(&o, options_volume(&o) + step);
  SetMasterVolume(options_volume(&o));
  PlaySound(tone);
}

/**
 * @brief Read the volume keys
 *
 * @param none
 * @return none
 */
static void read_volume(void) {
  if (IsKeyPressed(KEY_V))
    change_volume(0.1f);
  if (IsKeyPressed(KEY_B))
    change_volume(-0.1f);
}

/**
 * @brief Read the sensitivity keys
 *
 * @param none
 * @return none
 */
static void read_sensitivity(void) {
  if (IsKeyPressed(KEY_N))
    options_set_sensitivity(&o, options_sensitivity(&o) + 0.1f);
  if (IsKeyPressed(KEY_M))
    options_set_sensitivity(&o, options_sensitivity(&o) - 0.1f);
}

/**
 * @brief Read the difficulty and fullscreen keys
 *
 * @param none
 * @return none
 */
static void read_other(void) {
  if (IsKeyPressed(KEY_D))
    options_next_difficulty(&o);
  if (IsKeyPressed(KEY_F))
    options_toggle_fullscreen(&o);
  if (options_fullscreen(&o) != IsWindowFullscreen())
    ToggleFullscreen();
}

/**
 * @brief Move the dot by the mouse travel times the sensitivity
 *
 * @param none
 * @return none
 */
static void move_dot(void) {
  Vector2 step = Vector2Scale(GetMouseDelta(), options_sensitivity(&o));
  dot.x = Clamp(dot.x + step.x, 480.0f, 780.0f);
  dot.y = Clamp(dot.y + step.y, 130.0f, 340.0f);
}

/**
 * @brief Read every key and move the dot
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_volume();
  read_sensitivity();
  read_other();
  move_dot();
}

/**
 * @brief Draw one option line
 *
 * @param y top
 * @param label name and keys
 * @param value current value
 * @return none
 */
static void draw_line(int y, const char *label, const char *value) {
  DrawText(label, 60, y, 20, DARKGRAY);
  DrawText(value, 320, y, 20, MAROON);
}

/**
 * @brief Name of the chosen difficulty
 *
 * @param none
 * @return text for the menu
 */
static const char *level_name(void) {
  static const char *const NAMES[] = {"Easy", "Normal", "Hard"};
  return NAMES[options_difficulty(&o)];
}

/**
 * @brief Draw the four options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  draw_line(140, "Volume (V/B)", TextFormat("%.1f", options_volume(&o)));
  draw_line(180, "Sensitivity (N/M)",
            TextFormat("%.1f", options_sensitivity(&o)));
  draw_line(220, "Difficulty (D)", level_name());
  draw_line(260, "Fullscreen (F)", options_fullscreen(&o) ? "on" : "off");
}

/**
 * @brief Draw the title and the pad with the dot
 *
 * @param none
 * @return none
 */
static void draw_pad(void) {
  DrawText("Options", 300, 60, 36, MAROON);
  DrawRectangleLines(470, 120, 320, 230, GRAY);
  DrawCircleV(dot, 6.0f, DARKBLUE);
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
  draw_options();
  draw_pad();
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
 * @brief Open the sound device, build the tone and set the defaults
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitAudioDevice();
  load_tone();
  options_init(&o);
  SetMasterVolume(options_volume(&o));
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9A: Options");
  setup();
  loop();
  UnloadSound(tone), CloseAudioDevice();
  CloseWindow();
  return 0;
}
