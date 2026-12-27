/**
 * @file assets.h
 * @brief Header for the reference-counted asset cache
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

#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>

// Maximum number of cached assets.
#define ASSETS_MAX 16

/**
 * @brief Load an asset by name
 */
typedef void *(*asset_load_fn)(const char *name);

/**
 * @brief Release an asset
 */
typedef void (*asset_free_fn)(void *data);

/**
 * @brief One cached asset
 */
typedef struct {
  const char *name; // Borrowed name, must outlive the cache.
  void *data;       // Loaded data.
  int refs;         // Users.
} asset_t;

/**
 * @brief A cache of named assets
 */
typedef struct {
  asset_t items[ASSETS_MAX]; // Slots.
  int count;                 // Used slots.
  asset_load_fn load;        // Loader.
  asset_free_fn unload;      // Releaser.
} assets_t;

/**
 * @brief Start an empty cache
 *
 * @param a cache
 * @param load loader, called once per name
 * @param unload releaser, called when the last reference goes
 * @return none
 */
void assets_init(assets_t *a, asset_load_fn load, asset_free_fn unload);

/**
 * @brief Get an asset, loading it on first use
 *
 * @param a cache
 * @param name asset name, must outlive the cache
 * @return data, or NULL when loading failed or the cache is full
 */
void *assets_acquire(assets_t *a, const char *name);

/**
 * @brief Drop one reference, unloading at zero
 *
 * @param a cache
 * @param name asset name
 * @return true when the asset existed
 */
bool assets_release(assets_t *a, const char *name);

/**
 * @brief Number of references to an asset
 *
 * @param a cache
 * @param name asset name
 * @return references, 0 when absent
 */
int assets_refs(const assets_t *a, const char *name);

/**
 * @brief Number of cached assets
 *
 * @param a cache
 * @return count
 */
int assets_count(const assets_t *a);

#endif // ASSETS_H
