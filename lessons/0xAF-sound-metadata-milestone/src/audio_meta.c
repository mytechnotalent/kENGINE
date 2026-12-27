/**
 * @file audio_meta.c
 * @brief Map metadata and real sounds behind one owner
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

#include "audio_meta.h"
#include "meta_load.h"

/**
 * @brief Build the sound manifest
 *
 * @param m manifest
 * @return none
 */
static void init_sfx(sfx_manifest_t *m) {
  sfx_init(m);
  sfx_add(m, "shot", "assets/sfx/shot.ogg");
  sfx_add(m, "hit", "assets/sfx/hit.ogg");
  sfx_add(m, "pickup", "assets/sfx/pickup.ogg");
  sfx_add(m, "door", "assets/sfx/door.ogg");
}

void audio_meta_init(audio_meta_t *a) {
  *a = (audio_meta_t){0};
  meta_init(&a->meta);
  init_sfx(&a->sfx);
  loader_init(&a->loader, &a->sfx);
  player_init(&a->player, &a->sfx);
}

bool audio_meta_load_all(audio_meta_t *a, const char *map_path) {
  a->map_loaded = meta_load(&a->meta, map_path);
  bank_unload(&a->bank);
  bank_decode(&a->bank, &a->sfx, &a->loader);
  return a->map_loaded && loader_ready(&a->loader);
}

bool audio_meta_play(audio_meta_t *a, const char *name) {
  if (!player_play(&a->player, &a->sfx, &a->loader, name))
    return false;
  bank_play(&a->bank, sfx_find(&a->sfx, name));
  return true;
}

bool audio_meta_ready(const audio_meta_t *a) {
  return a->map_loaded && loader_ready(&a->loader) && meta_valid(&a->meta);
}

void audio_meta_unload(audio_meta_t *a) { bank_unload(&a->bank); }
