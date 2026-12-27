/**
 * @file bank.h
 * @brief Real sound data for every manifest slot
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

#ifndef BANK_H
#define BANK_H

#include "loader.h"
#include "raylib.h"
#include "soundfx.h"
#include <stdbool.h>

/**
 * @brief Decoded and uploaded sounds, one per manifest slot
 */
typedef struct {
  Wave waves[SFX_MAX];   // Decoded samples in our memory.
  Sound sounds[SFX_MAX]; // Copies owned by the audio device.
  int count;             // Slots used.
} sfx_bank_t;

/**
 * @brief Decode every manifest file and mark each slot loaded or failed
 *
 * @param b bank
 * @param m manifest
 * @param l loader, started again
 * @return none
 */
void bank_decode(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l);

/**
 * @brief Hand the decoded sounds to the audio device, which must be open
 *
 * @param b bank
 * @param l loader, a slot that cannot be uploaded becomes failed
 * @return none
 */
void bank_upload(sfx_bank_t *b, sfx_loader_t *l);

/**
 * @brief Play one slot, doing nothing when it was never uploaded
 *
 * @param b bank
 * @param index slot index
 * @return true when a sound was started
 */
bool bank_play(const sfx_bank_t *b, int index);

/**
 * @brief Length of a decoded slot
 *
 * @param b bank
 * @param index slot index
 * @return seconds, or 0 when there is no sound data
 */
float bank_seconds(const sfx_bank_t *b, int index);

/**
 * @brief Release every wave and sound
 *
 * @param b bank
 * @return none
 */
void bank_unload(sfx_bank_t *b);

#endif // BANK_H
