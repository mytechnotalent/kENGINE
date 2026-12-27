# Lesson 0x21 - Asset Manager

> **Before you start:** [Lesson 0x20 - Engine Skeleton](chapter-0x20-engine-skeleton.md)
>
> **Goal:** load every asset once, share it by name, and unload it when the last user lets go. Reference counting, a generic cache driven by load/release callbacks, and a demo where actors share one texture.
>
> **Files:** [`lessons/0x21-asset-manager/`](../lessons/0x21-asset-manager/)

Controls: `Space` adds an actor, `Backspace` removes one, `Esc` exits. The HUD shows actors, cached assets and references.

By the end you will be able to explain what an asset is, why loading twice is a bug, how reference counting decides when to unload, what swap-removal does to order, and why handles with generations beat raw pointers.

## What you need

- Lesson `0x20` finished
- `clang-format` for the format check

## Why an asset manager

Loading is expensive: a PNG is decoded, uploaded to the GPU, mipmaps generated; a sound is decoded and mixed into the audio buffer. Doing that per actor would duplicate memory and cost. Doing it never means leaking.

The rules a game needs:

1. Load each asset **once**, no matter how many users ask.
2. Share the same data between them.
3. Unload when **nobody** uses it any more.
4. Find it by a stable **name**, not by a pointer that changes.

That is a cache keyed by name, with a **reference count** per entry - the number of users currently holding it.

```
acquire("sprite"): not cached -> load, refs = 1
acquire("sprite"): cached     -> refs = 2, return the same data
release("sprite"):           -> refs = 1
release("sprite"):           -> refs = 0 -> unload, remove
```

This is manual garbage collection: the last owner frees.

## The generic cache

The cache should not know whether an asset is a texture, a sound or a font. It stores `void *data` and delegates:

```c
typedef void *(*asset_load_fn)(const char *name);
typedef void (*asset_free_fn)(void *data);
```

The caller supplies the real loader and releaser; the cache only handles names, slots and counts. The same function-pointer idea as `0x20`'s systems, now for resources.

The cost is type erasure: the caller must know that `data` is a `Texture2D *` and cast. The game does that at the edge, and the cache stays generic.

## The slot table

```c
typedef struct {
  const char *name; // Borrowed name, must outlive the cache.
  void *data;       // Loaded data.
  int refs;         // Users.
} asset_t;

typedef struct {
  asset_t items[ASSETS_MAX];
  int count;
  asset_load_fn load;
  asset_free_fn unload;
} assets_t;
```

Names are **borrowed**: the cache stores the pointer, not a copy. String literals live forever, so the game is fine; a temporary name would dangle. Copying into `char name[32]` would avoid that at the cost of a length limit and a copy.

Linear search over at most 16 slots is O(n), and n is tiny.

Removal uses **swap-remove**:

```c
a->items[i] = a->items[--a->count];
```

The last slot moves into the hole and the count drops. O(1), but the order of entries changes - so never iterate the cache while removing, and never rely on index stability.

## Failure

If the loader fails, the cache must not keep a half-entry: no name, no data, no reference. `acquire_new` loads first and only then fills the slot:

```c
asset_t *s = &a->items[a->count];
if (a->count >= ASSETS_MAX || (s->data = a->load(name)) == NULL)
  return NULL;
s->name = name, s->refs = 1;
++a->count;
```

The `||` short-circuits: when the cache is full, the loader is not called at all. The address `&a->items[a->count]` is formed before the check, but it is only *dereferenced* when the count is valid - a one-past-the-end pointer may be formed, only not read.

## The demo

Actors are drawn with one shared 32x32 texture. Each actor holds one reference:

- `Space` acquires another reference and draws another sprite.
- `Backspace` releases one; at zero the texture is unloaded.
- The HUD shows the references, so you can watch 1 -> 2 -> 3 -> 2 -> 1 -> 0.

At shutdown every actor is released, so the texture is unloaded exactly once.

## New words

| Word | Meaning |
| --- | --- |
| asset | a loaded resource: texture, sound, font, data |
| cache | storage that avoids loading twice |
| reference count | number of users of one resource |
| acquire / release | add a user / remove one |
| swap-remove | move the last element into a removed slot |
| borrowed name | a pointer the cache does not own |
| type erasure | storing `void *` and casting later |
| handle | an identifier used instead of a raw pointer |
| generation | a counter that detects reused slots |

## The code

```
src/
  main.c      <- entry point
  game.c      <- actors sharing a texture
  game.h
  assets.c    <- the cache
  assets.h
tests/
  assets_test.c <- init, load once, release, two names, failure, capacity
```

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/assets.h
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
```

```c
// src/assets.c
#include "assets.h"
#include <string.h>

void assets_init(assets_t *a, asset_load_fn load, asset_free_fn unload) {
  a->count = 0;
  a->load = load;
  a->unload = unload;
}

/**
 * @brief Index of a cached asset
 *
 * @param a cache
 * @param name asset name
 * @return index, or -1
 */
static int assets_find(const assets_t *a, const char *name) {
  for (int i = 0; i < a->count; ++i)
    if (strcmp(a->items[i].name, name) == 0)
      return i;
  return -1;
}

/**
 * @brief Load a new asset into the next slot
 *
 * @param a cache
 * @param name asset name
 * @return data, or NULL
 */
static void *acquire_new(assets_t *a, const char *name) {
  asset_t *s = &a->items[a->count];
  if (a->count >= ASSETS_MAX || (s->data = a->load(name)) == NULL)
    return NULL;
  s->name = name, s->refs = 1;
  ++a->count;
  return s->data;
}

void *assets_acquire(assets_t *a, const char *name) {
  int i = assets_find(a, name);
  if (i >= 0)
    return ++a->items[i].refs, a->items[i].data;
  return acquire_new(a, name);
}

bool assets_release(assets_t *a, const char *name) {
  int i = assets_find(a, name);
  if (i < 0 || --a->items[i].refs > 0)
    return i >= 0;
  a->unload(a->items[i].data);
  a->items[i] = a->items[--a->count];
  return true;
}

int assets_refs(const assets_t *a, const char *name) {
  int i = assets_find(a, name);
  return i >= 0 ? a->items[i].refs : 0;
}

int assets_count(const assets_t *a) { return a->count; }
```

```c
// src/game.c
#include "game.h"
#include "assets.h"
#include "raylib.h"
#include <stddef.h>

// Actor texture size in pixels.
#define SPRITE 32
// Actor spacing on screen.
#define GAP 50
// Maximum actors.
#define ACTORS_MAX 16

// The one generated texture.
static Texture2D sprite;
// Number of actors holding a reference.
static int actors;

/**
 * @brief Load the shared texture
 *
 * @param name asset name, unused
 * @return the texture
 */
static void *load_texture(const char *name) {
  (void)name;
  Image img = GenImageColor(SPRITE, SPRITE, MAROON);
  sprite = LoadTextureFromImage(img);
  UnloadImage(img);
  return &sprite;
}

/**
 * @brief Release the shared texture
 *
 * @param data asset data, unused
 * @return none
 */
static void unload_texture(void *data) {
  (void)data;
  UnloadTexture(sprite);
}

/**
 * @brief Add one actor holding a reference
 *
 * @param a cache
 * @return none
 */
static void actors_add(assets_t *a) {
  if (actors < ACTORS_MAX && assets_acquire(a, "sprite") != NULL)
    ++actors;
}

/**
 * @brief Remove one actor, releasing its reference
 *
 * @param a cache
 * @return none
 */
static void actors_remove(assets_t *a) {
  if (actors > 0 && assets_release(a, "sprite"))
    --actors;
}

/**
 * @brief Read the add and remove keys
 *
 * @param a cache
 * @return none
 */
static void update(assets_t *a) {
  if (IsKeyPressed(KEY_SPACE))
    actors_add(a);
  if (IsKeyPressed(KEY_BACKSPACE))
    actors_remove(a);
}

/**
 * @brief Draw one sprite per actor
 *
 * @param none
 * @return none
 */
static void draw_actors(void) {
  for (int i = 0; i < actors; ++i)
    DrawTexture(sprite, 40 + (i % 10) * GAP, 100 + (i / 10) * GAP, WHITE);
}

/**
 * @brief Draw the statistics and the key hints
 *
 * @param a cache
 * @return none
 */
static void draw_hud(const assets_t *a) {
  DrawText(TextFormat("actors: %d   assets: %d   refs: %d", actors,
                      assets_count(a), assets_refs(a, "sprite")),
           10, 10, 16, DARKGRAY);
  DrawText("Space: add   Backspace: remove   Esc: quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param a cache
 * @return none
 */
static void draw(const assets_t *a) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_actors();
  draw_hud(a);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param a cache
 * @return none
 */
static void loop(assets_t *a) {
  while (!WindowShouldClose()) {
    update(a);
    draw(a);
  }
}

/**
 * @brief Set up the cache with one actor
 *
 * @param a cache
 * @return none
 */
static void game_init(assets_t *a) {
  assets_init(a, load_texture, unload_texture);
  actors_add(a);
  SetTargetFPS(60);
}

/**
 * @brief Release every actor and the window
 *
 * @param a cache
 * @return none
 */
static void game_close(assets_t *a) {
  while (actors > 0)
    actors_remove(a);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x21: Assets");
  assets_t assets;
  game_init(&assets);
  loop(&assets);
  game_close(&assets);
  return 0;
}
```

## Build and run

```sh
cd lessons/0x21-asset-manager
make run
```

Press `Space` a few times: the same texture is drawn more, but only one asset exists and the reference count rises.

## Line by line

### `assets_init`

Stores the callbacks and empties the list. Nothing is loaded yet.

### `assets_find`

Linear scan with `strcmp` over the borrowed names. Returns `-1` when absent.

### `acquire_new`

```c
asset_t *s = &a->items[a->count];
if (a->count >= ASSETS_MAX || (s->data = a->load(name)) == NULL)
  return NULL;
s->name = name, s->refs = 1;
++a->count;
return s->data;
```

The address is taken first, but the slot is written only when there is room. The `||` means the loader is skipped when full. On loader failure the slot stays untouched and `count` does not grow - no half-cached asset.

### `assets_acquire`

If cached, increment and return the same pointer. Otherwise create. Callers get identical data for identical names - that is the sharing guarantee.

### `assets_release`: the whole refcount in eight lines

```c
int i = assets_find(a, name);
if (i < 0 || --a->items[i].refs > 0)
  return i >= 0;
a->unload(a->items[i].data);
a->items[i] = a->items[--a->count];
return true;
```

Unknown name: `i < 0`, the short circuit avoids decrementing, returns false. Known with refs left: decrement, return true. Last reference: unload, swap-remove. Note the pre-decrement in the condition - it runs only when the name exists.

### `assets_refs`

For tests and the HUD: `0` for absent.

### `load_texture` and `unload_texture`

The real resource handlers. The loader generates a texture and returns its address; the releaser unloads it. The cache never knows they are textures.

`&sprite` is stable because `sprite` is static - returning the address of a local would dangle.

### The game

`actors` tracks how many references are outstanding. Add: acquire, then increment. Remove: release, then decrement. The invariant is `actors == assets_refs(cache, "sprite")`, shown in the HUD. `game_close` drains every actor so the texture unloads once at exit.

## Under the hood

- **Reference counting** is deterministic: the unload happens exactly at the last release, immediately. Garbage collectors defer and do not know about GPU resources; arenas bulk-free at reset. Each lifetime model has its niche.
- **Cycles** are the classic refcount weakness: if A holds B and B holds A, neither hits zero. Assets rarely cycle; objects sometimes do.
- **Stale pointers.** `assets_release` may unload the data, leaving any pointer to it dangling. A **handle** - an index plus a generation counter - lets the cache detect stale uses:
  ```
  handle { index, generation }
  slot reuse increments generation -> old handle rejected
  ```
  This is an exercise and the standard fix in real engines.
- **Swap-remove changes order.** Iterating while releasing is unsafe. Collect names first, then release.
- **Thread safety.** None here. Async loading needs a queue and a lock or a per-thread cache.
- **Borrowed names.** The cache stores the pointer. A name from a temporary buffer dangles. Copying trades memory and a length limit for safety.
- **Type erasure.** `void *` plus a cast at the boundary. A wrong cast is silent corruption - the same trade as `0x10`.
- **Memory.** `asset_t` is 24 bytes on arm64 (8 pointer + 8 pointer + 4 int + padding), so 16 slots is 384 bytes. The assets themselves dominate.
- **Loading policy.** This cache loads on demand and never evicts. A disk-backed cache might evict at zero refs or keep hot assets forever. Policy is a game decision.

## Testing

`make test` runs `tests/assets_test.c` with a fake loader and releaser:

- a new cache is empty and reports zero references
- two acquires load once and count two references
- the first release keeps the asset, the second unloads it
- releasing one asset leaves the others
- a failed load caches nothing
- the cache stops at capacity

The fake loader records calls, so "loaded once" is proven by a counter, not assumed. The release test proves the unload happens exactly at zero.

## Common mistakes

- **Loading per user.** Duplicated memory and load cost.
- **Never releasing.** The asset lives forever and the cache fills.
- **Releasing twice.** The second release finds nothing (returns false), but counting actors wrongly could still unload early.
- **Holding a pointer after release.** It may dangle.
- **Storing a temporary name.** The cache borrows it.
- **Iterating while removing.** Swap-remove reorders.
- **Ignoring load failure.** `NULL` data must not be stored.
- **Casting the erased data to the wrong type.** Nothing checks.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With 11 actors on the screen the HUD shows `actors: 11   assets: 1   refs: 11`.
- `Backspace` lowers `refs`. When it reaches 0, `assets` becomes 0 as well.
- `make test` passes, and its fake loader counts how often it was called: two acquires load once.
- You can say why the test needs no window: loading and unloading are function pointers, so the test passes its own.

## Exercises

1. Add handles with generation counters and reject stale ones.
2. Copy names into the cache so temporaries are safe.
3. Add `assets_release_all` for shutdown.
4. Cache sounds and fonts with separate instances of the same struct.
5. Add an eviction policy: unload at zero references after N frames.
6. Load asynchronously on a worker thread and test the queue.
7. Log every load and unload with `0x13`'s logger.
8. Add statistics: total bytes loaded and peak count.

## Answers

1. Return a handle with a slot index and a generation. Each slot keeps its own generation and adds one when its asset is unloaded. A handle whose generation differs from the slot's is stale, so `get` returns NULL. Slots must then stay in place, so the swap with the last entry has to go.
2. Replace `const char *name` by `char name[64]` and copy with `snprintf`. Refuse a name that does not fit. If you cut it off, two long names could turn into the same key.
3. Loop while `count > 0`, unload the last entry and lower `count`. Call it before `CloseWindow`, because textures need the window's graphics context to be freed.
4. Make a second `assets_t` with its own two functions, for example one that loads a `Sound`. The cache only stores a `void *`, so nothing in `assets.c` changes.
5. At zero references, store the frame number instead of unloading. Once per frame, unload entries with zero references that are older than N frames. An asset that is dropped and wanted again right away then costs nothing.
6. The worker thread reads and decodes the file; the main thread creates the texture, because the graphics context belongs to it. Test the queue without any files: push names, let the worker produce fake data, and check that each name comes out once.
7. Log inside the two function pointers, or around the calls in `acquire_new` and `assets_release`. Two log lines for the same name without an unload between them mean the cache is not working.
8. Let the loader report a size and store it in the entry. Add it on load and subtract it on unload. The peak is `if (count > peak) peak = count;`, checked after each load.

## What you learned

- Assets are expensive resources that must be loaded once and shared by name.
- Reference counting unloads exactly when the last user releases.
- A generic cache stores `void *` and delegates loading to callbacks, at the cost of type safety.
- Swap-remove keeps removal O(1) but reorders entries.
- A failed load must leave no partial entry.
- Borrowed names, stale pointers and thread safety are the sharp edges.

## Next

[Lesson 0x22 - Error Handling](chapter-0x22-error-handling.md): failing loudly,
failing safely, and never ignoring a return value.
