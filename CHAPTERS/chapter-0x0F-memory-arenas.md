# Lesson 0x0F - Memory Arenas

> **Before you start:** [Lesson 0x0E - Random and Noise](chapter-0x0E-random-and-noise.md)
>
> **Goal:** learn the allocator game engines use instead of calling `malloc` every frame. One big block, a moving offset, and a reset that frees everything in constant time - with alignment, capacity checks and a particle demo that fills a 1 MiB arena.
>
> **Files:** [`lessons/0x0F-memory-arenas/`](../lessons/0x0F-memory-arenas/)

Controls: `R` clears the arena, `Esc` exits.

By the end you will be able to explain why per-object allocation is expensive, what a bump allocator is, why alignment matters, how a reset invalidates every pointer, and when an arena is the wrong tool.

## What you need

- Lesson `0x0E` finished
- `clang-format` for the format check

## Why not `malloc` everywhere

`malloc` is a general allocator. It must handle any size, any order, any lifetime, from any thread. That generality costs:

- **Time:** each call searches free lists, splits blocks and updates bookkeeping. In a frame budget of 16.7 ms, thousands of calls add up.
- **Fragmentation:** allocate and free different sizes for a while and memory becomes a checkerboard of holes. The total free space may be large, yet no single hole fits the next request.
- **Unpredictable latency:** one call may be fast, the next may ask the OS for more pages. Frame times spike.
- **Leaks and ownership:** every `malloc` needs exactly one `free`, and forgetting one leaks. Arenas make ownership obvious because there is one owner.
- **Metadata:** each block carries hidden headers, often 16 bytes or more for a 4-byte allocation.

Games know their lifetimes in advance: "everything allocated for this frame", "this level", "this loading screen". That knowledge is what an arena exploits.

## The arena idea

An **arena** is one large block of memory plus how much of it has been handed out:

```
data                                   data + used          data + size
+----------------------+-----------------------------------+
| handed out           | free                              |
+----------------------+-----------------------------------+
^                      ^
|                      next allocation starts here
start
```

Two operations:

- **alloc(n):** return the current offset, move the offset forward by `n`. Nothing else.
- **reset:** set the offset back to zero. Everything is free again.

Allocating is a pointer bump - a few instructions, no search. Resetting is one assignment, no matter how many allocations happened. There is no individual `free`: objects live and die together.

The trade is rigid lifetime. If one object must outlive the reset, it belongs in a different arena.

## Alignment

CPUs read memory most efficiently at aligned addresses - multiples of the size of the type. An `int` wants a multiple of 4, a pointer a multiple of 8. The compiler assumes this when generating instructions.

If an allocation of 1 byte handed out the next block at offset 1, a `float` placed there would be misaligned. So each request is rounded up:

```c
(size + (ALIGN - 1)) & ~(ALIGN - 1)
```

With `ALIGN = 8`: add 7, then clear the low 3 bits. `1 -> 8`, `8 -> 8`, `9 -> 16`, `16 -> 16`. The `& ~7` works because 8 is a power of two - the same trick as `% 8` for non-negative numbers, without division.

The wasted bytes are called **internal fragmentation**, and here it is deliberate: a few bytes in exchange for alignment.

Rounding sizes keeps every *offset* a multiple of 8, but an address is base plus offset. If the block itself starts at an odd address, every result is odd too. So `arena_init` skips up to 7 bytes at the front until the base is aligned:

```
block given at address 1001, size 255
skip 7 bytes  -> data = 1008, size = 248
```

## Capacity and the invariant

After every operation:

```
used <= size
```

When checking whether a request fits, never write `used + need > size` - `used + need` can overflow. Write:

```c
if (need > a->size - a->used)
  return NULL;
```

Subtraction cannot overflow because `used <= size`. Rounding up can, though: the largest `size_t` plus 7 wraps around to 6, which rounds to 0, and a request for 0 bytes always fits. If `need` came out smaller than `size`, it wrapped, so the request is refused. This is the same "check the capacity before writing" discipline as `0x03`, applied to bytes.

## Where arenas live in a game

- **Frame arena:** reset at the top of every frame. Render queues, temporary strings, collision pairs, pathfinding scratch.
- **Level arena:** reset when a level loads. Geometry, textures metadata, entities.
- **Permanent arena:** process lifetime. Settings, fonts, save data.
- **Loading arena:** reset after a load, holding file contents and intermediate structures.

Multiple arenas, one per lifetime, is the whole design. A frame arena makes `malloc` disappear from the hot loop.

## New words

| Word | Meaning |
| --- | --- |
| arena | one memory block with a moving offset |
| bump allocator | allocation by moving the offset forward |
| offset | how many bytes are handed out |
| reset | set the offset to zero, freeing everything |
| alignment | addresses that are multiples of a size |
| internal fragmentation | bytes wasted inside an allocation for alignment |
| dangling pointer | a pointer to memory that was reclaimed |
| use after free | reading or writing through a dangling pointer |
| high-water mark | the largest offset ever reached |
| pool | an arena of fixed-size slots |

## The code

```
src/
  main.c      <- entry point
  game.c      <- particles in an arena
  game.h
  arena.c     <- the bump allocator
  arena.h
tests/
  arena_test.c <- init, align, overlap, exhaustion, reset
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
// src/arena.h
#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

// Alignment of every allocation in bytes.
#define ARENA_ALIGN 8

/**
 * @brief A bump allocator over one block of memory
 */
typedef struct {
  unsigned char *data; // Backing memory.
  size_t size;         // Capacity in bytes.
  size_t used;         // Bytes handed out.
} arena_t;

/**
 * @brief Start an arena over existing memory
 *
 * A block that does not start on an aligned address loses its first bytes.
 *
 * @param a arena
 * @param data backing memory
 * @param size capacity in bytes
 * @return none
 */
void arena_init(arena_t *a, void *data, size_t size);

/**
 * @brief Hand out an aligned block
 *
 * @param a arena
 * @param size bytes wanted
 * @return pointer, or NULL when the request does not fit
 */
void *arena_alloc(arena_t *a, size_t size);

/**
 * @brief Reclaim everything at once
 *
 * @param a arena
 * @return none
 */
void arena_reset(arena_t *a);

/**
 * @brief Bytes handed out
 *
 * @param a arena
 * @return used bytes
 */
size_t arena_used(const arena_t *a);

/**
 * @brief Bytes still available
 *
 * @param a arena
 * @return free bytes
 */
size_t arena_left(const arena_t *a);

#endif // ARENA_H
```

```c
// src/arena.c
#include "arena.h"
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Round a size up to the arena alignment
 *
 * @param size bytes
 * @return aligned bytes
 */
static size_t align_up(size_t size) {
  return (size + (ARENA_ALIGN - 1)) & ~(size_t)(ARENA_ALIGN - 1);
}

/**
 * @brief Bytes to skip so an address becomes aligned
 *
 * @param data address
 * @return 0 to ARENA_ALIGN - 1
 */
static size_t align_skip(const void *data) {
  return (size_t)(-(uintptr_t)data & (ARENA_ALIGN - 1));
}

void arena_init(arena_t *a, void *data, size_t size) {
  size_t skip = align_skip(data);
  skip = skip < size ? skip : size;
  a->data = (unsigned char *)data + skip;
  a->size = size - skip;
  a->used = 0;
}

void *arena_alloc(arena_t *a, size_t size) {
  size_t need = align_up(size);
  if (need < size || need > a->size - a->used)
    return NULL;
  void *p = a->data + a->used;
  a->used += need;
  return p;
}

void arena_reset(arena_t *a) { a->used = 0; }

size_t arena_used(const arena_t *a) { return a->used; }

size_t arena_left(const arena_t *a) { return a->size - a->used; }
```

```c
// src/game.c
#include "game.h"
#include "arena.h"
#include "raylib.h"

// Arena size in bytes (1 MiB).
#define ARENA_BYTES (1024 * 1024)
// Particles spawned per frame.
#define SPAWN 8
// Particle lifetime in seconds.
#define LIFE 2.5f
// Particle radius in pixels.
#define RADIUS 3.0f

/**
 * @brief One short-lived particle
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  float life;  // Seconds left.
  Color color; // Fill color.
} particle_t;

// Colors cycled by the particles.
static const Color palette[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};
// Backing memory for the arena.
static unsigned char storage[ARENA_BYTES];
// Arena holding the live particles.
static arena_t arena;
// First particle in the arena.
static particle_t *particles;
// Number of particles in the arena.
static int count;

/**
 * @brief Build one particle at the bottom edge
 *
 * @param none
 * @return new particle
 */
static particle_t make_particle(void) {
  int x = GetRandomValue(0, SCREEN_W);
  return (particle_t){
      {(float)x, (float)SCREEN_H},
      {(float)GetRandomValue(-40, 40), (float)GetRandomValue(-140, -60)},
      LIFE,
      palette[GetRandomValue(0, 3)]};
}

/**
 * @brief Clear the arena and every particle
 *
 * @param none
 * @return none
 */
static void reset(void) {
  arena_reset(&arena);
  particles = (particle_t *)arena.data;
  count = 0;
}

/**
 * @brief Allocate and start one particle
 *
 * @param none
 * @return none
 */
static void spawn_one(void) {
  particle_t *p = arena_alloc(&arena, sizeof(particle_t));
  if (p == NULL)
    return;
  *p = make_particle();
  ++count;
}

/**
 * @brief Spawn a batch of particles
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < SPAWN; ++i)
    spawn_one();
}

/**
 * @brief Move and age every particle
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_particles(float dt) {
  for (int i = 0; i < count; ++i) {
    particles[i].pos.x += particles[i].vel.x * dt;
    particles[i].pos.y += particles[i].vel.y * dt;
    particles[i].life -= dt;
  }
}

/**
 * @brief Draw every living particle, faded by its life
 *
 * @param none
 * @return none
 */
static void draw_particles(void) {
  for (int i = 0; i < count; ++i) {
    float a = particles[i].life / LIFE;
    if (a > 0.0f)
      DrawCircleV(particles[i].pos, RADIUS, Fade(particles[i].color, a));
  }
}

/**
 * @brief Draw the arena usage and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("arena: %d / %d bytes   particles: %d",
                      (int)arena_used(&arena), (int)arena.size, count),
           10, 10, 16, DARKGRAY);
  DrawText("R: clear   Esc: quit", 10, 30, 16, GRAY);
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
  draw_particles();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (IsKeyPressed(KEY_R) || arena_left(&arena) < sizeof(particle_t))
    reset();
  update_particles(dt);
  spawn();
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
 * @brief Create the arena over its storage
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  arena_init(&arena, storage, sizeof(storage));
  reset();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0F: Arenas");
  SetTargetFPS(60);
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x0F-memory-arenas
make run
```

Particles stream upward and fade. The HUD shows the arena filling with bytes and particle count. When it is full it resets, and `R` does the same by hand.

## Line by line

### `align_up`

```c
return (size + (ARENA_ALIGN - 1)) & ~(size_t)(ARENA_ALIGN - 1);
```

Add 7 and clear the low 3 bits. For `ALIGN = 8`: `1 -> 8`, `8 -> 8`, `9 -> 16`. The cast to `size_t` keeps the bitwise not unsigned.

### `align_skip` and `arena_init`

```c
return (size_t)(-(uintptr_t)data & (ARENA_ALIGN - 1));
```

`uintptr_t` is an integer wide enough to hold an address. The minus sign asks "how far to zero, wrapping around", and `& 7` keeps the last three bits: how far to the next multiple of 8. For 1001 that is 7, because 1001 + 7 = 1008; for 1008 it is 0. `arena_init` moves the base forward by that amount and shrinks the size to match. If the block is smaller than the skip, the arena ends up with 0 bytes.

### `arena_alloc`: the whole allocator

```c
size_t need = align_up(size);
if (need < size || need > a->size - a->used)
  return NULL;
void *p = a->data + a->used;
a->used += need;
return p;
```

A numeric walk with a 256-byte arena:

| call | `need` | `used` before | fits? | `used` after | returned |
| --- | --- | --- | --- | --- | --- |
| alloc(1) | 8 | 0 | yes | 8 | base |
| alloc(8) | 8 | 8 | yes | 16 | base + 8 |
| alloc(9) | 16 | 16 | yes | 32 | base + 16 |
| alloc(225) | 232 | 32 | no | 32 | NULL |
| alloc(224) | 224 | 32 | yes | 256 | base + 32 |
| alloc(1) | 8 | 256 | no | 256 | NULL |

`need < size` catches the wrap-around described above: `alloc(SIZE_MAX)` gives `need = 0` and is refused. Notice that a failed allocation changes nothing.

### `arena_reset`

```c
void arena_reset(arena_t *a) { a->used = 0; }
```

One assignment frees everything. That is the entire point - and the entire danger: every pointer into the arena becomes **dangling** at that moment. Reading or writing through one is *use after free*, and unlike `free`, the allocator does not know the old pointers exist, so nothing warns you.

### The game's use of the arena

```c
particles = (particle_t *)arena.data;
```

Every allocation in this arena has the same type and size, so the base pointer can be read as an array of particles: allocation `i` lands exactly at `particles[i]`. That is a deliberate assumption of this demo. A general arena does not know types; the code that owns it does.

`spawn_one` reserves space, checks for `NULL`, writes the particle and bumps the count. `update_particles` walks `0..count-1`. `draw_particles` fades by remaining life (`Fade` multiplies the alpha). When the arena runs low, `update` resets it - dropping both dead and living particles, which is acceptable for a fountain demo and exactly the lifetime trade an arena makes.

## Under the hood

- **No per-allocation metadata.** The arena stores nothing per block: no size, no header. `reset` does not walk anything. Compare with `malloc`, which keeps headers and free lists for every block.
- **Alignment.** `malloc` guarantees alignment for any type (`max_align_t`, 8 on arm64 macOS). The arena guarantees 8, enough for `int`, `float`, pointers, `Vector2` and `Rectangle` - but not 16-byte SIMD types. Raise `ARENA_ALIGN` if you need them.
- **Stack, heap, arena.** Locals live on the stack with automatic lifetime. `malloc` lives on the heap with manual lifetime. An arena is a region of either with *bulk* lifetime.
- **Where the storage lives here.** `static unsigned char storage[1 MiB]` sits in `__DATA,__bss`: zero-initialized, reserved by the binary, no `malloc` involved at all.
- **Poisoning.** In debug builds, filling the freed region with a pattern on reset (`memset(data, 0xDD, used)`) turns some use-after-free bugs into visible garbage instead of plausible old data.
- **Thread safety.** This arena has none. Sharing one across threads needs a lock or one arena per thread.
- **Growing.** An arena cannot `realloc` in place safely - the next block may be in use. Growth means allocating a bigger block and copying, wasting the old one. Plan capacity, or chain arenas into a list.
- **Overflow when allocating arrays.** `count * sizeof(T)` can overflow `size_t` for huge counts. Check `count > SIZE_MAX / sizeof(T)` before multiplying.
- **Pools.** An arena of fixed-size slots with a free list gives O(1) allocate *and* individual free, while keeping the locality of one block. That is the next step after bump allocation.

## Testing

`make test` runs `tests/arena_test.c` against the real `arena.c`:

- a fresh arena reports 0 used and full capacity left
- a 1-byte allocation is rounded to 8, aligned, and starts at the base
- two allocations do not overlap (`q == p + 8`)
- exhausting the arena succeeds, the next allocation returns `NULL`, and `used` is unchanged
- reset empties it and the next allocation returns the base again
- a block that starts at an odd address still hands out aligned pointers
- sizes so large that rounding up wraps around are refused

The exhaustion test protects the capacity invariant; the alignment test protects the pointer arithmetic that every later allocation depends on.

## Common mistakes

- **Holding pointers across a reset.** They are dangling. Copy the data out or keep it in another arena.
- **Forgetting to align.** A `float` at an odd address can fault on some CPUs and is slow on all.
- **Checking `used + need > size`.** It can overflow; subtract instead.
- **Using one arena for unrelated lifetimes.** One long-lived object forces the whole arena to live long.
- **Resetting while a pointer is still in use elsewhere.** Bulk free moves the responsibility to you.
- **Assuming thread safety.** It is not there.
- **Treating the arena base as a typed array when allocations mix types.** Only valid when every allocation has the same size and type.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The HUD shows the used bytes growing while particles appear.
- When the arena is full it starts again from zero, and the program continues.
- `R` empties it at once.
- `make test` finishes without an assertion message.

## Exercises

1. Add a checkpoint: save `used`, then roll the arena back to it.
2. Add `arena_calloc` that zeroes the returned block.
3. Poison the freed region with `0xDD` on reset and watch a use-after-free become visible.
4. Use two arenas: a frame arena reset every frame for temporary text, and a level arena for particles.
5. Add a high-water mark: the largest `used` ever reached, reported in the HUD.
6. Add `arena_alloc_array(a, count, size)` with the multiplication overflow check.
7. Time 100,000 `malloc`/`free` pairs against 100,000 arena allocations and resets.
8. Store a sprite sheet's decoded frames in the arena when a level loads.

## Answers

1. Return `a->used` as the mark, and set `a->used = mark` to go back. Everything allocated after the mark is gone; everything before it stays valid.
2. Call `arena_alloc`, check for `NULL`, then `memset(p, 0, size)`. Arena memory still holds old bytes after a reset.
3. `memset(a->data, 0xDD, a->used)` before setting `used` to 0. A stale pointer then reads `0xDDDDDDDD`, which is easy to recognize.
4. They need separate memory blocks. Resetting the frame arena every frame does not touch the level data.
5. After each allocation: `if (a->used > a->peak) a->peak = a->used;`. Do not clear it on reset.
6. Refuse when `size != 0 && count > SIZE_MAX / size`. Otherwise the product can wrap to a small number and the block is too short.
7. The arena is normally much faster, because an allocation is one check and one addition. Use the results, or an optimizing compiler may remove the `malloc` pairs.
8. Allocate `width * height * 4` bytes per frame from the level arena, and reset it when the level ends.

## What you learned

- General allocators pay for generality in time, fragmentation and unpredictable latency.
- An arena trades individual free for O(1) allocation and O(1) bulk reset.
- Requests are aligned to keep pointers valid for the types placed there.
- Capacity checks must avoid overflow by subtracting.
- Reset invalidates every pointer into the arena; ownership is by lifetime, not by object.
- Multiple arenas, one per lifetime, are how games keep allocation out of the loop.

## Next

[Lesson 0x10 - Dynamic Arrays](chapter-0x10-dynamic-arrays.md): a growable
array built on the arena - capacity, doubling, and amortized cost.
