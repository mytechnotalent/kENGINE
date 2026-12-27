/**
 * @file loader.h
 * @brief Header for sound loading state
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

#ifndef LOADER_H
#define LOADER_H

#include "soundfx.h"
#include <stdbool.h>

/**
 * @brief Load status for one slot
 */
typedef enum {
  SFX_UNLOADED, // Not loaded.
  SFX_LOADED,   // Loaded.
  SFX_FAILED,   // Load failed.
} sfx_status_t;

/**
 * @brief Sound loader state
 */
typedef struct {
  sfx_status_t status[SFX_MAX]; // Status per slot.
  int count;                    // Number of slots tracked.
} sfx_loader_t;

/**
 * @brief Start a loader for a manifest
 *
 * @param l loader
 * @param m manifest
 * @return none
 */
void loader_init(sfx_loader_t *l, const sfx_manifest_t *m);

/**
 * @brief Mark a slot as loaded
 *
 * @param l loader
 * @param index slot index
 * @return none
 */
void loader_mark_loaded(sfx_loader_t *l, int index);

/**
 * @brief Mark a slot as failed
 *
 * @param l loader
 * @param index slot index
 * @return none
 */
void loader_mark_failed(sfx_loader_t *l, int index);

/**
 * @brief Status for a slot
 *
 * @param l loader
 * @param index slot index
 * @return status
 */
sfx_status_t loader_status(const sfx_loader_t *l, int index);

/**
 * @brief Number of loaded slots
 *
 * @param l loader
 * @return count
 */
int loader_loaded_count(const sfx_loader_t *l);

/**
 * @brief Number of failed slots
 *
 * @param l loader
 * @return count
 */
int loader_failed_count(const sfx_loader_t *l);

/**
 * @brief Whether all slots loaded
 *
 * @param l loader
 * @return true when all loaded
 */
bool loader_ready(const sfx_loader_t *l);

#endif // LOADER_H
