# Lesson 0x10 - Dynamic Arrays

> **Before you start:** [Lesson 0x0F - Memory Arenas](chapter-0x0F-memory-arenas.md)
>
> **Goal:** build a container that grows at run time. Track count and capacity, double when full, and learn why the average cost per push stays constant even though some pushes copy everything.
>
> **Files:** [`lessons/0x10-dynamic-arrays/`](../lessons/0x10-dynamic-arrays/)

Controls: hold left mouse to spawn bodies, `R` clears them, `Esc` exits. The HUD shows count, capacity and the current data address.

By the end you will be able to explain the count/capacity split, amortized cost, what `realloc` does to pointers, why generic C containers use `void *` and element sizes, and how pointer arithmetic on byte pointers works.

## What you need

- Lesson `0x0F` finished
- `clang-format` for the format check

## The problem with fixed arrays

`0x03` used a fixed array:

```c
static entity_t entities[MAX_ENTITIES];
static int count;
```

Capacity is a compile-time constant. If a level spawns one more enemy than `MAX_ENTITIES`, the check silently refuses it. Pick a huge number and you waste memory; pick a small one and content breaks.

A game needs arrays that grow while it runs: bullets, particles, entities, path nodes. The answer is a **dynamic array**: same contiguous storage and index, but the storage can be replaced with a bigger one.

## Count, capacity, data

```
darray_t
+--------+-------+----------+------+
| data   | count | capacity | elem |
+--------+-------+----------+------+
    |
    v
  +----+----+----+----+----+----+----+----+
  | e0 | e1 | e2 |    |    |    |    |    |
  +----+----+----+----+----+----+----+----+
    ^              ^
    |              count = 3 (live)
    |              capacity = 8 (allocated)
    element size = elem bytes
```

- `count` is how many elements are alive.
- `capacity` is how many fit in the current allocation.
- The invariant is `count <= capacity`.

Pushing:

1. If `count == capacity`, grow first.
2. Copy the new element to slot `count`.
3. `count++`.

## Doubling and amortized cost

Growing by one would copy the whole array on every push: `n` pushes cost
`1 + 2 + ... + n = O(n^2)`. Instead **double**:

| push number | capacity | copied |
| --- | --- | --- |
| 1-8 | 8 | 0 |
| 9 | 16 | 8 |
| 17 | 32 | 16 |
| 33 | 64 | 32 |
| 65 | 128 | 64 |

For 128 pushes the total copies are `8 + 16 + 32 + 64 = 120`, less than 128.
The geometric sum `1 + 2 + 4 + ... + n/2` is always below `n`. Total work is
below `2n`, so the **average** cost per push is a constant - O(1) **amortized**,
even though the worst single push is O(n). That is the standard trick behind
`std::vector` and every growable buffer.

The trade is memory: capacity can be up to twice the count.

## `realloc` and pointer invalidation

`realloc(ptr, size)` asks for a new size for an existing allocation:

- It may return the same address if the block can grow in place.
- It may move everything to a new address and free the old block.
- On failure it returns `NULL` **and leaves the old block untouched**.

That last point is why you never write:

```c
a->data = realloc(a->data, n);   // leaks if realloc fails
```

The old pointer is lost before you know whether the new one exists. Keep it in a temporary, check, then assign.

The visible consequence: any pointer into the array - from `darray_at`, from `darray_push` - becomes **invalid** after a growth. The HUD prints the data address so you can watch it change when capacity doubles.

## Generic containers in C

C has no templates. The classic solution is `void *` plus an element size:

- `void *data` points at raw bytes.
- `elem` records how many bytes one element is.
- `memcpy` copies an element without knowing its type.
- Slot `i` is `data + i * elem` - byte arithmetic.

A `void *` cannot be dereferenced or have arithmetic done on it in standard C. Cast it to `unsigned char *` first: a pointer to one byte, where `+1` means one byte.

This loses type checking. Passing the wrong element size, or casting a slot to the wrong type, corrupts data silently. Alternatives are macros that generate a typed array per type, `_Generic`, or switching to C++ templates. The `void *` version teaches the memory model at the cost of safety.

**Alignment note:** slot `i` sits at `i * elem` bytes. That is properly aligned for the element type only when `elem` is a multiple of the type's alignment. `sizeof(T)` always is, so the normal use is safe; an arbitrary `elem` may not be.

## The demo

Hold the mouse button: every frame pushes one `body_t` into the array, about 60 per second. Watch the HUD:

- `count` rises by one per frame while the button is down.
- `capacity` jumps 8, 16, 32, 64... on growth.
- `data` changes when `realloc` moves the block - and old pointers would now be invalid.

`R` calls `darray_clear`: count becomes zero, capacity stays, so the next pushes reuse the storage without copying.

## New words

| Word | Meaning |
| --- | --- |
| dynamic array | array whose storage can be replaced at run time |
| count / size | number of live elements |
| capacity | number of elements the allocation holds |
| grow | allocate a larger block and copy the elements |
| amortized | average cost over many operations |
| `realloc` | resize an allocation, possibly moving it |
| invalidation | old pointers stop being safe after a move |
| generic container | works for any element type |
| element size | bytes per element |
| memcpy | copy raw bytes |

## The code

```
src/
  main.c      <- entry point
  game.c      <- growing swarm of bodies
  game.h
  darray.c    <- the growable array
  darray.h
tests/
  darray_test.c <- init, push, growth, bounds, clear, struct elements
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
// src/darray.h
#ifndef DARRAY_H
#define DARRAY_H

#include <stddef.h>

// Capacity of a new array once it first grows.
#define DARRAY_FIRST 8

/**
 * @brief A growable array of fixed-size elements
 */
typedef struct {
  void *data;   // Element storage.
  int count;    // Live elements.
  int capacity; // Allocated elements.
  size_t elem;  // Size of one element in bytes.
} darray_t;

/**
 * @brief Start an empty array
 *
 * @param a array
 * @param elem size of one element in bytes
 * @return none
 */
void darray_init(darray_t *a, size_t elem);

/**
 * @brief Release the storage
 *
 * @param a array
 * @return none
 */
void darray_free(darray_t *a);

/**
 * @brief Drop every element but keep the storage
 *
 * @param a array
 * @return none
 */
void darray_clear(darray_t *a);

/**
 * @brief Copy one element to the end, growing when full
 *
 * @param a array
 * @param value address of the element to copy, may be inside this array
 * @return pointer to the stored copy, or NULL when out of memory
 */
void *darray_push(darray_t *a, const void *value);

/**
 * @brief Address of one element
 *
 * @param a array
 * @param i index
 * @return element address, or NULL when out of range
 */
void *darray_at(darray_t *a, int i);

#endif // DARRAY_H
```

```c
// src/darray.c
#include "darray.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Offset of a value that is not stored in the array.
#define OUTSIDE SIZE_MAX

/**
 * @brief Address of slot i, live or not
 *
 * @param a array
 * @param i index
 * @return byte address
 */
static unsigned char *darray_slot(const darray_t *a, int i) {
  return (unsigned char *)a->data + (size_t)i * a->elem;
}

/**
 * @brief Capacity after one growth
 *
 * @param a array
 * @return doubled capacity, or DARRAY_FIRST
 */
static int next_capacity(const darray_t *a) {
  return a->capacity ? a->capacity * 2 : DARRAY_FIRST;
}

/**
 * @brief Reallocate storage for a new capacity
 *
 * @param a array
 * @param cap new capacity in elements
 * @return new storage, or NULL on overflow or out of memory
 */
static void *grow_data(const darray_t *a, int cap) {
  if ((size_t)cap > SIZE_MAX / a->elem)
    return NULL;
  return realloc(a->data, (size_t)cap * a->elem);
}

/**
 * @brief Double the capacity, keeping the elements
 *
 * @param a array
 * @return true on success
 */
static bool darray_grow(darray_t *a) {
  int cap = next_capacity(a);
  void *data;
  if ((data = grow_data(a, cap)) == NULL)
    return false;
  a->data = data, a->capacity = cap;
  return true;
}

/**
 * @brief Byte offset of an address inside the live elements
 *
 * @param a array
 * @param value address to look for
 * @return offset in bytes, or OUTSIDE when the address is elsewhere
 */
static size_t offset_of(const darray_t *a, const void *value) {
  uintptr_t base = (uintptr_t)a->data, v = (uintptr_t)value;
  bool inside = v >= base && v - base < (size_t)a->count * a->elem;
  return inside ? (size_t)(v - base) : OUTSIDE;
}

/**
 * @brief Where a value lives now that the storage may have moved
 *
 * @param a array
 * @param value address before growing
 * @param off offset from offset_of
 * @return address to copy from
 */
static const void *value_now(const darray_t *a, const void *value, size_t off) {
  return off == OUTSIDE ? value : (const unsigned char *)a->data + off;
}

void darray_init(darray_t *a, size_t elem) {
  a->data = NULL;
  a->count = 0;
  a->capacity = 0;
  a->elem = elem;
}

void darray_free(darray_t *a) {
  free(a->data);
  a->data = NULL;
  a->count = 0;
  a->capacity = 0;
}

void darray_clear(darray_t *a) { a->count = 0; }

void *darray_push(darray_t *a, const void *value) {
  size_t off = offset_of(a, value);
  if (a->count == a->capacity && !darray_grow(a))
    return NULL;
  const void *from = value_now(a, value, off);
  return memcpy(darray_slot(a, a->count++), from, a->elem);
}

void *darray_at(darray_t *a, int i) {
  if (i < 0 || i >= a->count)
    return NULL;
  return darray_slot(a, i);
}
```

```c
// src/game.c
#include "game.h"
#include "darray.h"
#include "raylib.h"
#include "raymath.h"

// Body radius in pixels.
#define RADIUS 8.0f
// Speed range in pixels per second.
#define SPEED 160

/**
 * @brief One moving circle
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  Color color; // Fill color.
} body_t;

// Every body in the world.
static darray_t bodies;

/**
 * @brief Build a random opaque color
 *
 * @param none
 * @return color with full alpha
 */
static Color random_color(void) {
  return (Color){(unsigned char)GetRandomValue(0, 255),
                 (unsigned char)GetRandomValue(0, 255),
                 (unsigned char)GetRandomValue(0, 255), 255};
}

/**
 * @brief Build one body at a position
 *
 * @param pos center in screen pixels
 * @return new body
 */
static body_t make_body(Vector2 pos) {
  body_t b;
  b.pos = pos;
  b.vel = (Vector2){(float)GetRandomValue(-SPEED, SPEED),
                    (float)GetRandomValue(-SPEED, SPEED)};
  b.color = random_color();
  return b;
}

/**
 * @brief Reverse a velocity and pull a coordinate back inside
 *
 * @param pos coordinate
 * @param vel velocity on that axis
 * @param min smallest allowed value
 * @param max largest allowed value
 * @return none
 */
static void bounce(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max)
    *vel = -*vel, *pos = Clamp(*pos, min, max);
}

/**
 * @brief Move one body and bounce it off the window
 *
 * @param b body
 * @param dt seconds since the last frame
 * @param area window rectangle
 * @return none
 */
static void update_body(body_t *b, float dt, Rectangle area) {
  b->pos.x += b->vel.x * dt;
  b->pos.y += b->vel.y * dt;
  bounce(&b->pos.x, &b->vel.x, area.x, area.x + area.width);
  bounce(&b->pos.y, &b->vel.y, area.y, area.y + area.height);
}

/**
 * @brief Move every body
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_bodies(float dt) {
  Rectangle area = {0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H};
  for (int i = 0; i < bodies.count; ++i)
    update_body(darray_at(&bodies, i), dt, area);
}

/**
 * @brief Add one body at a position
 *
 * @param pos center in screen pixels
 * @return none
 */
static void spawn(Vector2 pos) {
  body_t b = make_body(pos);
  darray_push(&bodies, &b);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    spawn(GetMousePosition());
  if (IsKeyPressed(KEY_R))
    darray_clear(&bodies);
  update_bodies(dt);
}

/**
 * @brief Draw every body
 *
 * @param none
 * @return none
 */
static void draw_bodies(void) {
  for (int i = 0; i < bodies.count; ++i) {
    body_t *b = darray_at(&bodies, i);
    DrawCircleV(b->pos, RADIUS, b->color);
  }
}

/**
 * @brief Draw the array statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("count: %d   capacity: %d   data: %p", bodies.count,
                      bodies.capacity, bodies.data),
           10, 10, 16, DARKGRAY);
  DrawText("hold click: spawn   R: clear   Esc: quit", 10, 30, 16, GRAY);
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
  draw_bodies();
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
 * @brief Set up the array and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  darray_init(&bodies, sizeof(body_t));
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x10: Dynamic Arrays");
  game_init();
  loop();
  darray_free(&bodies);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x10-dynamic-arrays
make run
```

Hold the mouse button and watch capacity double in the HUD.

## Line by line

### `darray_t`

Four fields: the storage pointer, the live count, the allocated capacity, and the size of one element. The element size is what makes the container generic - it knows how many bytes to copy without knowing the type.

On arm64 the struct is 24 bytes: 8 for the pointer, 4 + 4 for the two ints, 8 for `size_t`. It is passed by pointer, never by value.

### `darray_slot`: byte arithmetic

```c
return (unsigned char *)a->data + (size_t)i * a->elem;
```

`a->data` is `void *`: it has no element type, so C forbids arithmetic on it. Cast to `unsigned char *` - a pointer to one byte - and `+ n` moves `n` bytes. Element `i` begins `i * elem` bytes from the start. This is the address formula behind every array index.

### `next_capacity`

```c
return a->capacity ? a->capacity * 2 : DARRAY_FIRST;
```

Double if there is a capacity, otherwise start at 8. The ternary handles the first growth without a separate branch.

### `grow_data`: overflow before allocation

```c
if ((size_t)cap > SIZE_MAX / a->elem)
  return NULL;
return realloc(a->data, (size_t)cap * a->elem);
```

`cap * elem` can overflow `size_t` for enormous capacities, wrapping to a small number and allocating far too little. Checking `cap > SIZE_MAX / elem` is the standard division test: if it passes, the multiplication is safe.

Note that `realloc`'s result goes back to the caller, never straight into `a->data`.

### `darray_grow`

```c
int cap = next_capacity(a);
void *data;
if ((data = grow_data(a, cap)) == NULL)
    return false;
a->data = data, a->capacity = cap;
```

Assign inside the `if` to keep both the call and the check on one line. Only after success are the fields updated, so a failed grow leaves the array exactly as it was.

### `darray_push`

```c
size_t off = offset_of(a, value);
if (a->count == a->capacity && !darray_grow(a))
  return NULL;
const void *from = value_now(a, value, off);
return memcpy(darray_slot(a, a->count++), from, a->elem);
```

Grow only when full, and fail if growth fails. `memcpy` copies `elem` bytes from the caller's value - the type never needs to be known. The new element goes to index `count`, which becomes live after the increment. `memcpy` returns its destination, so the caller gets the address of the stored copy and can modify it.

### `offset_of` and `value_now`: pushing an element of the same array

What if the value to copy already lives in the array, as in `darray_push(&a, darray_at(&a, 0))`? When the array is full, growing may move the storage and free the old block, and `value` points into that old block. Copying from it would be a use after free.

So `darray_push` first notes *where in the array* the value was. Suppose the storage starts at address 1000, elements are 4 bytes and 8 are live, so the live bytes are 1000 to 1031:

- `value` = 1012: inside, offset 12. If the storage moves to 5000, `value_now` answers 5012, the same element in its new home.
- `value` = 2000: not in the array, so `offset_of` answers `OUTSIDE` and the address is used as it is.

The addresses are compared as `uintptr_t` integers, because C only allows comparing pointers with `<` when both point into the same block.

### `darray_at`

Bounds check first, then address arithmetic. Indices `0..count-1` are live; anything else is `NULL`, the same sentinel discipline as `0x03`.

### `bounce` in the game

```c
if (*pos < min || *pos > max)
  *vel = -*vel, *pos = Clamp(*pos, min, max);
```

Flip the direction **and** pull the coordinate back inside. Flipping alone leaves a body outside, oscillating forever - the jitter bug from `0x03`.

### `update_bodies` and the demo

`darray_at(&bodies, i)` returns `void *`, implicitly converted to `body_t *` by the assignment. That implicit conversion is one of the few safe uses of `void *` in C; casting to the wrong type would not be caught.

`spawn` builds a body on the stack and pushes a copy. `darray_clear` keeps capacity, so `R` makes the next spawns cheap.

## Under the hood

- **`realloc` semantics.** It may extend in place, move to a new block, or fail. On success the old block is gone - do not free it again. On failure the old block survives.
- **Pointer invalidation in practice.** `darray_push` returns a pointer into the storage. Push again, the array may grow, and that pointer may now point to freed memory. Never hold element pointers across pushes.
- **Memory layout.** `data` is one heap block of `capacity * elem` bytes. `count` elements are initialized, the rest contain whatever was there before - uninitialized bytes.
- **Alignment.** `malloc` returns memory aligned for any type. Slot `i` is aligned only if `elem` is a multiple of the element's alignment, which `sizeof(T)` always is.
- **Amortized cost, precisely.** With doubling, `n` pushes do fewer than `2n` element copies, so the average is under 2 copies per push. With growth by a constant, it would be O(n) per push.
- **Memory trade.** Capacity can be nearly double the count. `darray_clear` deliberately keeps it; a shrink would need another `realloc`.
- **Generic containers and type safety.** The `void *` approach defers type checking to the programmer. Typed macro-generated arrays or `_Generic` wrappers recover safety at the cost of code generation.
- **Arena-backed growth.** In `0x0F` the old blocks could be handed back only in bulk. A growable array on an arena allocates a new block on each growth and abandons the old one until the arena resets - fine for a level, wasteful for a frame.

## Testing

`make test` runs `tests/darray_test.c` against the real `darray.c`:

- a new array is empty (`count`, `capacity`, `data`)
- pushed values are copied and readable by index
- 100 pushes keep every one of the 100 values, and capacity is at least 100
- pushing an element of a full array onto itself copies the right value
- out-of-range indices return `NULL`
- clear drops the count but keeps capacity
- multi-field struct elements keep both fields

The growth test is the important one: it proves `realloc` did not lose the old elements.

## Common mistakes

- **Assigning `realloc` directly to the field.** A failure overwrites the old pointer with `NULL` and leaks.
- **Holding element pointers across pushes.** Growth can move the storage.
- **Using `count` as capacity.** Pushing past capacity without growing writes out of bounds.
- **Multiplying without an overflow check.** `cap * elem` can wrap.
- **Wrong element size.** `darray_init(&a, sizeof(int *))` for ints copies 8 bytes into 4-byte slots.
- **Casting a slot to the wrong type.** The compiler cannot help.
- **Forgetting `darray_free`.** The storage leaks.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The capacity in the HUD goes 8, 16, 32, 64.
- The count never exceeds the capacity.
- `R` sets the count to 0.
- `make test` finishes without an assertion message.

## Exercises

1. Add `darray_pop` that removes the last element and returns a pointer to it.
2. Add `darray_reserve` so a caller can preallocate an exact capacity.
3. Add `darray_shrink` that reallocates to the count.
4. Add `darray_insert` and `darray_remove` with `memmove`.
5. Write a typed wrapper with a macro: `DECLARE_ARRAY(int, IntArray)`.
6. Store the bodies in an arena-backed array instead and compare lifetimes.
7. Watch the data address in the HUD: predict when it changes and verify.
8. Add a test that pushes a struct with a `double` and checks alignment.

## Answers

1. Decrease `count` and return the address of the old last element; return `NULL` if the array is empty. The pointer is valid only until the next push.
2. Grow with `realloc` only if the wanted capacity is larger. Reserving first avoids all copies while filling.
3. `realloc` to `count * elem`. Handle a count of 0 separately, because `realloc` with size 0 is not reliable.
4. Insert moves the tail up by one, remove moves it down. The ranges overlap, so `memcpy` is not allowed. Both cost O(n).
5. The macro defines small functions such as `static inline int *IntArray_at(...)` that call the generic ones. The compiler then checks the type.
6. The arena cannot give a single block back, so every growth leaves the old one behind. It suits data that lives exactly as long as the level.
7. It can change when a push finds the array full: at the 9th, 17th and 33rd body. `realloc` may also extend in place, and then it stays.
8. Check `(uintptr_t)darray_at(&a, i) % _Alignof(double) == 0`. It holds, because `realloc` returns memory aligned for any normal type and `sizeof` the struct is a multiple of its alignment.

## What you learned

- A dynamic array is a pointer, a count, a capacity and an element size.
- Doubling gives O(1) amortized push, though single pushes can copy everything.
- `realloc` may move the block; on failure the old memory survives.
- `void *` plus element size is C's classic generic container, at the cost of type safety.
- Byte-pointer arithmetic is how generic element access works.
- Growth invalidates element pointers.

## Next

[Lesson 0x11 - Hash Maps](chapter-0x11-hash-maps.md): turning keys into
indices, resolving collisions, and looking up in O(1).
