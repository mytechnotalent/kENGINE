/**
 * @file game.c
 * @brief Generating, saving, loading, playing and drawing a tone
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
#include "wav.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Sample rate in Hz.
#define RATE 44100
// Clip length in seconds.
#define SECONDS 1
// Samples in the clip.
#define TONE_SAMPLES (RATE * SECONDS)
// Waveform area on screen.
#define WAVE_X 50
#define WAVE_Y 150
#define WAVE_W 700
#define WAVE_H 200
// File the clip is written to, relative to the lesson folder.
#define WAV_PATH "loop.wav"

// PCM of the current note.
static short pcm[TONE_SAMPLES];
// Loaded clip.
static wav_t clip;
// Current note in Hz.
static float note = 220.0f;

/**
 * @brief Fill pcm with a decaying sine at the current note
 *
 * @param none
 * @return none
 */
static void fill_pcm(void) {
  for (int i = 0; i < TONE_SAMPLES; ++i) {
    float t = (float)i / (float)RATE;
    float env = expf(-t * 3.0f);
    pcm[i] = (short)(sinf(2.0f * PI * note * t) * env * 12000.0f);
  }
}

/**
 * @brief Build a raylib sound from the loaded clip
 *
 * @param none
 * @return sound
 */
static Sound make_sound(void) {
  Wave wave = {(unsigned int)clip.frames, (unsigned int)clip.rate,
               (unsigned int)clip.bits, (unsigned int)clip.channels, clip.data};
  return LoadSoundFromWave(wave);
}

/**
 * @brief Play the loaded clip once
 *
 * @param none
 * @return none
 */
static void play_clip(void) {
  static Sound snd;
  static bool loaded;
  if (loaded)
    StopSound(snd), UnloadSound(snd);
  snd = make_sound(), loaded = true;
  PlaySound(snd);
}

/**
 * @brief Regenerate the file, reload it and play it
 *
 * @param none
 * @return none
 */
static void regenerate(void) {
  wav_free(&clip);
  fill_pcm();
  wav_write(WAV_PATH, pcm, TONE_SAMPLES, RATE);
  wav_load(&clip, WAV_PATH);
  play_clip();
}

/**
 * @brief Move to the next note and regenerate
 *
 * @param none
 * @return none
 */
static void next_note(void) {
  note = note >= 880.0f ? 220.0f : note * 2.0f;
  regenerate();
}

/**
 * @brief Handle the note and play keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    next_note();
  if (IsKeyPressed(KEY_SPACE))
    play_clip();
}

/**
 * @brief Draw the waveform of the loaded clip
 *
 * @param none
 * @return none
 */
static void draw_wave(void) {
  int mid = WAVE_Y + WAVE_H / 2;
  for (int x = 0; x < WAVE_W; ++x) {
    int i = x * clip.frames / WAVE_W;
    int y = mid - (int)(wav_sample(&clip, i) * (float)(WAVE_H / 2));
    DrawLine(WAVE_X + x, mid, WAVE_X + x, y, MAROON);
  }
}

/**
 * @brief Draw the clip statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("note: %.0f Hz   frames: %d   rate: %d", note,
                      clip.frames, clip.rate),
           10, 10, 16, DARKGRAY);
  DrawText("R: next note   Space: play   Esc: quit", 10, 30, 16, GRAY);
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
 * @brief Start audio, load the first clip and cap the frame rate
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  InitAudioDevice();
  SetTargetFPS(60);
  regenerate();
}

/**
 * @brief Release the clip, the audio device and the window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  wav_free(&clip);
  CloseAudioDevice();
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1C: LMMS");
  game_init();
  loop();
  game_close();
  return 0;
}
