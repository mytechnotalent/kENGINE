/**
 * @file bank.c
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

#include "bank.h"

/**
 * @brief Decode one file and record the result
 *
 * @param b bank
 * @param m manifest
 * @param l loader
 * @param i slot index
 * @return none
 */
static void decode_slot(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l,
                        int i) {
  b->waves[i] = LoadWave(m->slots[i].path);
  if (IsWaveValid(b->waves[i]))
    loader_mark_loaded(l, i);
  else
    loader_mark_failed(l, i);
}

void bank_decode(sfx_bank_t *b, const sfx_manifest_t *m, sfx_loader_t *l) {
  *b = (sfx_bank_t){.count = m->count};
  loader_init(l, m);
  for (int i = 0; i < m->count; ++i)
    decode_slot(b, m, l, i);
}

/**
 * @brief Upload one decoded slot
 *
 * @param b bank
 * @param l loader
 * @param i slot index
 * @return none
 */
static void upload_slot(sfx_bank_t *b, sfx_loader_t *l, int i) {
  if (loader_status(l, i) != SFX_LOADED)
    return;
  b->sounds[i] = LoadSoundFromWave(b->waves[i]);
  if (!IsSoundValid(b->sounds[i]))
    loader_mark_failed(l, i);
}

void bank_upload(sfx_bank_t *b, sfx_loader_t *l) {
  for (int i = 0; i < b->count; ++i)
    upload_slot(b, l, i);
}

bool bank_play(const sfx_bank_t *b, int index) {
  if (index < 0 || index >= b->count || !IsSoundValid(b->sounds[index]))
    return false;
  PlaySound(b->sounds[index]);
  return true;
}

float bank_seconds(const sfx_bank_t *b, int index) {
  if (index < 0 || index >= b->count || b->waves[index].sampleRate == 0)
    return 0.0f;
  return (float)b->waves[index].frameCount / (float)b->waves[index].sampleRate;
}

void bank_unload(sfx_bank_t *b) {
  for (int i = 0; i < b->count; ++i) {
    if (IsSoundValid(b->sounds[i]))
      UnloadSound(b->sounds[i]);
    UnloadWave(b->waves[i]);
  }
  *b = (sfx_bank_t){0};
}
