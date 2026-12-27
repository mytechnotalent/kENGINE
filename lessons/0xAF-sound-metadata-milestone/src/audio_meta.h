/**
 * @file audio_meta.h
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

#ifndef AUDIO_META_H
#define AUDIO_META_H

#include "bank.h"
#include "loader.h"
#include "metadata.h"
#include "player.h"
#include "soundfx.h"

/**
 * @brief Sound and metadata state
 */
typedef struct {
  map_meta_t meta;     // Map metadata.
  bool map_loaded;     // Whether the metadata came from a map file.
  sfx_manifest_t sfx;  // Sound manifest.
  sfx_loader_t loader; // Load state.
  sfx_bank_t bank;     // Sound data.
  sfx_player_t player; // Playback state.
} audio_meta_t;

/**
 * @brief Name the sounds and start with nothing loaded
 *
 * @param a state
 * @return none
 */
void audio_meta_init(audio_meta_t *a);

/**
 * @brief Read the map metadata and decode every sound file
 *
 * @param a state
 * @param map_path Tiled JSON file
 * @return true when the map was read and every sound was decoded
 */
bool audio_meta_load_all(audio_meta_t *a, const char *map_path);

/**
 * @brief Play a sound by name
 *
 * @param a state
 * @param name slot name
 * @return true when accepted
 */
bool audio_meta_play(audio_meta_t *a, const char *name);

/**
 * @brief Whether the map was read, its metadata is valid and every sound is
 * loaded
 *
 * @param a state
 * @return true when ready
 */
bool audio_meta_ready(const audio_meta_t *a);

/**
 * @brief Release every sound
 *
 * @param a state
 * @return none
 */
void audio_meta_unload(audio_meta_t *a);

#endif // AUDIO_META_H
