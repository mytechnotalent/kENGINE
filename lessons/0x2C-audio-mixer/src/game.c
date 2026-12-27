/**
 * @file game.c
 * @brief Watching a three-voice mix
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
#include "mixer.h"
#include "raylib.h"
#include <math.h>

// Display block in samples.
#define BLOCK 512
// Voices.
#define VOICES 3
// Sample rate.
#define RATE 44100
// Waveform display area.
#define DISP_X 50
#define DISP_W 700
#define DISP_MID 260
#define DISP_H 160
// Frequencies of the three sources.
static const float FREQS[VOICES] = {220.0f, 330.0f, 440.0f};
// Initial pan of each channel.
static const float PANS[VOICES] = {-0.6f, 0.0f, 0.6f};

// Mono sources for the display block.
static float src[VOICES][BLOCK];
// Mixed stereo output.
static float mixed[BLOCK * 2];
// The mixer.
static mixer_t mixer;
// Phase in samples, starting over every second.
static float phase;

/**
 * @brief Fill the three sources with sine waves
 *
 * @param none
 * @return none
 */
static void fill_sources(void) {
  for (int v = 0; v < VOICES; ++v)
    for (int i = 0; i < BLOCK; ++i) {
      float t = (phase + (float)i) / (float)RATE;
      src[v][i] = sinf(2.0f * PI * FREQS[v] * t);
    }
  phase = fmodf(phase + (float)BLOCK, (float)RATE);
}

/**
 * @brief Mix the sources into the display buffer
 *
 * @param none
 * @return none
 */
static void mix_display(void) {
  const float *sources[VOICES] = {src[0], src[1], src[2]};
  mixer_mix(&mixer, sources, VOICES, BLOCK, mixed);
}

/**
 * @brief Toggle channel mutes with 1, 2 and 3
 *
 * @param none
 * @return none
 */
static void update_mutes(void) {
  static const int KEYS[VOICES] = {KEY_ONE, KEY_TWO, KEY_THREE};
  for (int i = 0; i < VOICES; ++i)
    if (IsKeyPressed(KEYS[i]))
      mixer.channels[i].muted = !mixer.channels[i].muted;
}

/**
 * @brief Raise and lower the master gain
 *
 * @param none
 * @return none
 */
static void update_master(void) {
  if (IsKeyPressed(KEY_UP))
    mixer.master = fminf(mixer.master + 0.1f, 1.0f);
  if (IsKeyPressed(KEY_DOWN))
    mixer.master = fmaxf(mixer.master - 0.1f, 0.0f);
}

/**
 * @brief Read the keys and refill the display
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_mutes();
  update_master();
  fill_sources();
  mix_display();
}

/**
 * @brief Draw the mixed waveform
 *
 * @param none
 * @return none
 */
static void draw_wave(void) {
  for (int x = 0; x < DISP_W; ++x) {
    int i = x * BLOCK / DISP_W;
    int y = DISP_MID - (int)(mixed[i * 2] * (float)DISP_H);
    DrawLine(DISP_X + x, DISP_MID, DISP_X + x, y, MAROON);
  }
}

/**
 * @brief Draw one channel row
 *
 * @param i channel index
 * @return none
 */
static void draw_channel(int i) {
  const channel_t *c = &mixer.channels[i];
  int y = 60 + i * 30;
  DrawText(TextFormat("%d gain %.2f pan %.1f %s", i + 1, c->gain, c->pan,
                      c->muted ? "muted" : "on"),
           50, y, 16, c->muted ? GRAY : DARKGRAY);
  DrawRectangle(400, y + 4, (int)(c->gain * 100.0f), 10, MAROON);
}

/**
 * @brief Draw every channel
 *
 * @param none
 * @return none
 */
static void draw_channels(void) {
  for (int i = 0; i < VOICES; ++i)
    draw_channel(i);
}

/**
 * @brief Draw the master and peak meters
 *
 * @param none
 * @return none
 */
static void draw_peak(void) {
  DrawText(TextFormat("master %.2f   peak %.2f", mixer.master, mixer.peak), 50,
           160, 16, DARKGRAY);
  DrawRectangle(50, 180, (int)(fminf(mixer.peak, 1.5f) * 200.0f), 8,
                mixer.peak > 1.0f ? RED : GREEN);
  DrawLine(250, 176, 250, 192, DARKGRAY);
}

/**
 * @brief Draw the channel rows and the meters
 *
 * @param none
 * @return none
 */
static void draw_panels(void) {
  draw_channels();
  draw_peak();
}

/**
 * @brief Draw the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("1/2/3: mute  up/down: master  Esc: quit", 50, 320, 16, GRAY);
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
  draw_wave();
  draw_panels();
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
 * @brief Open the window and fill the voices
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2C: Mixer");
  mixer_init(&mixer);
  for (int i = 0; i < VOICES; ++i)
    mixer_add(&mixer), mixer.channels[i].pan = PANS[i];
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
