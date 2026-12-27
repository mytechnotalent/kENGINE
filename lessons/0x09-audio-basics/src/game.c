/**
 * @file game.c
 * @brief Eight generated notes played from the keyboard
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
#include "synth.h"
#include "shape.h"
#include "raylib.h"
#include <math.h>

// Tone length in samples (half a second).
#define TONE_SAMPLES (SAMPLE_RATE / 2)
// Decay time in seconds.
#define DECAY 0.1f
// Master volume step per key press.
#define VOLUME_STEP 0.1f

// Keys that play each note, in order.
static const int keys[NOTES] = {KEY_A, KEY_S, KEY_D, KEY_F,
                                KEY_G, KEY_H, KEY_J, KEY_K};
// Semitones of the A major scale, one octave.
static const int scale[NOTES] = {0, 2, 4, 5, 7, 9, 11, 12};
// One generated sound per key.
static Sound notes[NOTES];

/**
 * @brief Generate one decaying note
 *
 * @param freq frequency in Hz
 * @return playable sound
 */
static Sound make_note(float freq) {
  short samples[TONE_SAMPLES];
  synth_tone(samples, TONE_SAMPLES, freq, DECAY);
  Wave w = {TONE_SAMPLES, SAMPLE_RATE, 16, 1, samples};
  return LoadSoundFromWave(w);
}

/**
 * @brief Raise and lower the master volume
 *
 * @param none
 * @return none
 */
static void update_volume(void) {
  float v = GetMasterVolume();
  if (IsKeyPressed(KEY_UP))
    SetMasterVolume(fminf(v + VOLUME_STEP, 1.0f));
  if (IsKeyPressed(KEY_DOWN))
    SetMasterVolume(fmaxf(v - VOLUME_STEP, 0.0f));
}

/**
 * @brief Play a note when its key is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_volume();
  for (int i = 0; i < NOTES; ++i)
    if (IsKeyPressed(keys[i]))
      PlaySound(notes[i]);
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
  shape_keys();
  shape_hud(GetMasterVolume());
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
 * @brief Start the audio device and generate the notes
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  InitAudioDevice();
  SetTargetFPS(60);
  for (int i = 0; i < NOTES; ++i)
    notes[i] = make_note(synth_note(scale[i]));
}

/**
 * @brief Release the sounds, the audio device and the window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  for (int i = 0; i < NOTES; ++i)
    UnloadSound(notes[i]);
  CloseAudioDevice();
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x09: Audio");
  game_init();
  loop();
  game_close();
  return 0;
}
