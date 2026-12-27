# Lesson 0x11 - Hash Maps

> **Before you start:** [Lesson 0x10 - Dynamic Arrays](chapter-0x10-dynamic-arrays.md)
>
> **Goal:** build a container that finds a value by key in O(1) average time. Hash a string into a slot index, handle collisions with linear probing, grow and rehash when the table fills, and count typed characters with it.
>
> **Files:** [`lessons/0x11-hash-maps/`](../lessons/0x11-hash-maps/)

Controls: type letters to count them, `Backspace` or `Delete` clears, `Esc` exits.

By the end you will be able to explain what a hash function is, why collisions are unavoidable, how open addressing resolves them, what the load factor does, why a rehash is needed, and why deleting from an open-addressed table is tricky.

## What you need

- Lesson `0x10` finished
- `clang-format` for the format check

## The problem: searching by key

An array finds an element by index in O(1), but by *content* it must scan:

```c
for (int i = 0; i < count; ++i)
  if (strcmp(entries[i].name, wanted) == 0)
    return entries[i].value;
```

That is O(n). For a few items it is fine; for thousands of lookups per frame it is not. Games look things up constantly: asset name to texture, entity id to data, string to count.

What we want: a function that turns the key directly into an index, so lookup is one step.

## The idea: hash the key

A **hash function** takes a key and returns a number:

```
hash("gold") -> 0xec66d793
hash("gold") -> 0xec66d793   (same key, same number, always)
hash("hp")   -> 0x513ad265   (different key, different-looking number)
```

The number is reduced to a slot: `index = hash % capacity`. For a table of 16 slots, `hash % 16` keeps only the low 4 bits, which is the last hex digit: `"gold"` goes in slot 3 and `"hp"` in slot 5.

Three properties matter:

- **Deterministic:** the same key always hashes the same.
- **Uniform:** different keys spread across the whole range, so slots fill evenly.
- **Fast:** it runs on every lookup, so it must be cheap.

This lesson uses **FNV-1a**, a tiny classic:

```
h = 2166136261
for each byte b of the key:
    h = (h XOR b) * 16777619
```

XOR mixes the byte in, and multiplication by an odd prime spreads the bits across the whole word. Hashing `"ab"`:

```
start:          0x811c9dc5
xor 'a' (0x61): 0x811c9da4
mul:            0xe40c292c
xor 'b' (0x62): 0xe40c294e
mul:            0x4d2505ca
```

`0x4d2505ca % 16 = 10`, so `"ab"` goes in slot 10.

## Collisions are unavoidable

A 32-bit hash has four billion values; a table has 16 slots. Many keys share a slot - the pigeonhole principle: more keys than slots means at least two keys share one.

Two standard ways to handle it:

- **Chaining:** each slot holds a list of entries. Simple, needs more memory.
- **Open addressing:** each slot holds one entry; if it is taken, probe the next slot. This lesson uses open addressing with **linear probing** (`i, i+1, i+2...`).

```
insert "ab" (hash -> 10):   slot 10 empty -> store there
insert "xy" (hash -> 10):   slot 10 taken -> try 11 -> store there
lookup "xy":               start at 10, "ab" != "xy", try 11 -> found
```

Lookup follows the same probe sequence, stopping at the matching key or at an empty slot (which means the key was never inserted).

The weakness is **clustering**: colliding keys form runs of occupied slots, and a run grows faster than random chance because any key hitting anywhere in it lengthens it. Probe lengths creep up as the table fills.

## Load factor and rehashing

The **load factor** is `count / capacity`. At 0.5, half the slots are full. As it approaches 1, probes get long and lookups degrade toward O(n).

The fix: when the load passes a threshold (70% here), allocate a table twice as large and reinsert every entry. The hash is recomputed, and `% capacity` changes, so entries move - this is a **rehash**.

```
capacity 16, count 12 -> grow to 32, reinsert 12 entries
```

Each entry is rehashed once per doubling, so the amortized cost stays constant - the same doubling argument as `0x10`.

## Deletion and tombstones

Removing an entry by clearing its slot breaks probe chains: a key inserted after a collision sits *past* the cleared slot, and lookup would stop at the hole and report "missing".

The standard fix is a **tombstone**: mark the slot as deleted instead of empty. Lookup skips over tombstones, insertion may reuse them, and a later rehash purges them. This lesson does not implement removal; `hmap_clear` wipes everything, and tombstones are an exercise.

## Keys and ownership

Each entry stores the key in a fixed `char key[32]` and copies it with `snprintf`. Copying means the caller's string may disappear - no ownership puzzle.

The cost: keys longer than 31 characters do not fit. `snprintf` would truncate silently, and then lookup with the full key would hash differently and fail. Instead `hmap_set` **rejects** keys that are too long. Storing a pointer instead would avoid the limit but require deciding who frees the string and when.

## New words

| Word | Meaning |
| --- | --- |
| hash map | container mapping keys to values |
| hash function | turns a key into a number |
| bucket / slot | one cell of the table |
| collision | two keys mapping to the same slot |
| probing | searching neighboring slots |
| linear probing | trying the next slot each time |
| clustering | runs of occupied slots that grow |
| load factor | count divided by capacity |
| rehash | move every entry after resizing |
| tombstone | "deleted" marker that keeps probe chains intact |
| FNV-1a | a simple, fast string hash |

## The code

```
src/
  main.c      <- entry point
  game.c      <- typing counter and display
  game.h
  hmap.c      <- the string-to-int map
  hmap.h
tests/
  hmap_test.c <- init, set/get, overwrite, growth, long key, clear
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
// src/hmap.h
#ifndef HMAP_H
#define HMAP_H

#include <stdbool.h>

// Maximum key length including the terminator.
#define HMAP_KEY 32
// Capacity of a new map once it first grows.
#define HMAP_FIRST 16
// Grow when count reaches this percentage of capacity.
#define HMAP_LOAD 70

/**
 * @brief One key and its value
 */
typedef struct {
  char key[HMAP_KEY]; // Key, empty for a free slot.
  int value;          // Stored value.
} hmap_entry_t;

/**
 * @brief A string-to-int hash map with linear probing
 */
typedef struct {
  hmap_entry_t *entries; // Slots.
  int capacity;          // Number of slots.
  int count;             // Used slots.
} hmap_t;

/**
 * @brief Start an empty map
 *
 * @param m map
 * @return none
 */
void hmap_init(hmap_t *m);

/**
 * @brief Release the slots
 *
 * @param m map
 * @return none
 */
void hmap_free(hmap_t *m);

/**
 * @brief Drop every key but keep the slots
 *
 * @param m map
 * @return none
 */
void hmap_clear(hmap_t *m);

/**
 * @brief Store a value, replacing an existing key
 *
 * @param m map
 * @param key key, not empty and shorter than HMAP_KEY
 * @param value value
 * @return false for an empty key, a long key or out of memory
 */
bool hmap_set(hmap_t *m, const char *key, int value);

/**
 * @brief Look up a key
 *
 * @param m map
 * @param key key
 * @return stored value, or 0 when missing
 */
int hmap_get(const hmap_t *m, const char *key);

/**
 * @brief Whether a key exists
 *
 * @param m map
 * @param key key
 * @return true when present
 */
bool hmap_has(const hmap_t *m, const char *key);

#endif // HMAP_H
```

```c
// src/hmap.c
#include "hmap.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// FNV-1a 32-bit offset basis and prime.
#define FNV_OFFSET 2166136261u
#define FNV_PRIME 16777619u

/**
 * @brief FNV-1a hash of a string
 *
 * @param key key
 * @return 32-bit hash
 */
static uint32_t hash_key(const char *key) {
  uint32_t h = FNV_OFFSET;
  for (const unsigned char *p = (const unsigned char *)key; *p; ++p)
    h = (h ^ *p) * FNV_PRIME;
  return h;
}

/**
 * @brief Slot holding a key, or the first free slot on its probe path
 *
 * @param m map
 * @param key key
 * @return slot index
 */
static int find_slot(const hmap_t *m, const char *key) {
  int i = (int)(hash_key(key) % (uint32_t)m->capacity);
  while (m->entries[i].key[0] != '\0' && strcmp(m->entries[i].key, key) != 0)
    i = (i + 1) % m->capacity;
  return i;
}

/**
 * @brief Write a key and value into a slot, counting a new key
 *
 * @param m map
 * @param i slot index
 * @param key key
 * @param value value
 * @return none
 */
static void entry_put(hmap_t *m, int i, const char *key, int value) {
  if (m->entries[i].key[0] == '\0')
    ++m->count;
  snprintf(m->entries[i].key, HMAP_KEY, "%s", key);
  m->entries[i].value = value;
}

/**
 * @brief Reinsert every old entry into the resized map
 *
 * @param m map
 * @param old old slots
 * @param old_cap old capacity
 * @return none
 */
static void rebucket(hmap_t *m, hmap_entry_t *old, int old_cap) {
  for (int i = 0; i < old_cap; ++i)
    if (old[i].key[0] != '\0')
      hmap_set(m, old[i].key, old[i].value);
}

/**
 * @brief Allocate a new slot array and rehash into it
 *
 * @param m map
 * @param old old slots
 * @param old_cap old capacity
 * @param cap new capacity
 * @return true on success
 */
static bool hmap_rebuild(hmap_t *m, hmap_entry_t *old, int old_cap, int cap) {
  hmap_entry_t *fresh = calloc((size_t)cap, sizeof(hmap_entry_t));
  if (fresh == NULL)
    return false;
  m->entries = fresh, m->capacity = cap, m->count = 0;
  rebucket(m, old, old_cap);
  return true;
}

/**
 * @brief Double the capacity or make the first allocation
 *
 * @param m map
 * @return true on success
 */
static bool hmap_grow(hmap_t *m) {
  int cap = m->capacity ? m->capacity * 2 : HMAP_FIRST;
  hmap_entry_t *old = m->entries;
  if (!hmap_rebuild(m, old, m->capacity, cap))
    return false;
  free(old);
  return true;
}

/**
 * @brief Whether a key may be stored, growing when needed
 *
 * @param m map
 * @param key key
 * @return true when there is room
 */
static bool hmap_can_set(hmap_t *m, const char *key) {
  if (key[0] == '\0' || strlen(key) >= HMAP_KEY)
    return false;
  if (m->capacity == 0 || m->count * 100 >= m->capacity * HMAP_LOAD)
    return hmap_grow(m);
  return true;
}

void hmap_init(hmap_t *m) {
  m->entries = NULL;
  m->capacity = 0;
  m->count = 0;
}

void hmap_free(hmap_t *m) {
  free(m->entries);
  hmap_init(m);
}

void hmap_clear(hmap_t *m) {
  if (m->entries)
    memset(m->entries, 0, (size_t)m->capacity * sizeof(*m->entries));
  m->count = 0;
}

bool hmap_set(hmap_t *m, const char *key, int value) {
  if (!hmap_can_set(m, key))
    return false;
  int i = find_slot(m, key);
  entry_put(m, i, key, value);
  return true;
}

int hmap_get(const hmap_t *m, const char *key) {
  if (m->capacity == 0)
    return 0;
  int i = find_slot(m, key);
  if (strcmp(m->entries[i].key, key) != 0)
    return 0;
  return m->entries[i].value;
}

bool hmap_has(const hmap_t *m, const char *key) {
  if (m->capacity == 0 || key[0] == '\0')
    return false;
  int i = find_slot(m, key);
  return strcmp(m->entries[i].key, key) == 0;
}
```

```c
// src/game.c
#include "game.h"
#include "hmap.h"
#include "raylib.h"

// Entries per row in the display.
#define COLS 8

// Character counts.
static hmap_t counts;

/**
 * @brief Count one typed character
 *
 * @param c printable character
 * @return none
 */
static void key_count(char c) {
  char key[2] = {c, '\0'};
  hmap_set(&counts, key, hmap_get(&counts, key) + 1);
}

/**
 * @brief Read typing and the clear key
 *
 * @param none
 * @return none
 */
static void update(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    if (c > 32 && c < 127)
      key_count((char)c);
  if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE))
    hmap_clear(&counts);
}

/**
 * @brief Draw one map entry
 *
 * @param i slot index
 * @param shown position in the display order
 * @return none
 */
static void draw_entry(int i, int shown) {
  int x = 20 + (shown % COLS) * 90;
  int y = 100 + (shown / COLS) * 24;
  DrawText(TextFormat("%s: %d", counts.entries[i].key, counts.entries[i].value),
           x, y, 20, DARKGRAY);
}

/**
 * @brief Draw every live entry
 *
 * @param none
 * @return none
 */
static void draw_counts(void) {
  int shown = 0;
  for (int i = 0; i < counts.capacity; ++i)
    if (counts.entries[i].key[0] != '\0')
      draw_entry(i, shown++);
}

/**
 * @brief Draw the map statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("keys: %d   capacity: %d", counts.count, counts.capacity),
           10, 10, 16, DARKGRAY);
  DrawText("type letters to count   Backspace: clear   Esc: quit", 10, 30, 16,
           GRAY);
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
  draw_counts();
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
 * @brief Set up the map and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  hmap_init(&counts);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x11: Hash Maps");
  game_init();
  loop();
  hmap_free(&counts);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x11-hash-maps
make run
```

Type the same letter several times and watch its count rise.

## Line by line

### `hmap_entry_t` and `hmap_t`

An entry is a fixed key buffer and an int. The map is a pointer to an array of entries, how many slots, and how many are used. `key[0] == '\0'` is the "empty slot" marker - an empty key means free.

On arm64 an entry is 36 bytes (32 + 4), and a 16-slot map is 576 bytes.

### `hash_key`

```c
uint32_t h = FNV_OFFSET;
for (const unsigned char *p = (const unsigned char *)key; *p; ++p)
  h = (h ^ *p) * FNV_PRIME;
```

`const unsigned char *p` walks the string byte by byte, stopping at the terminator. `unsigned` matters: `char` may be signed, and hashing negative values would be inconsistent across platforms. The XOR folds the byte in; the multiply spreads it.

`uint32_t` arithmetic wraps modulo 2^32, which is part of the algorithm.

### `find_slot`: probing

```c
int i = (int)(hash_key(key) % (uint32_t)m->capacity);
while (m->entries[i].key[0] != '\0' && strcmp(m->entries[i].key, key) != 0)
  i = (i + 1) % m->capacity;
return i;
```

Start at the hashed slot. While the slot is occupied *and* holds a different key, move to the next slot, wrapping with `%`. The loop stops at either the matching key or an empty slot. Both cases are useful: lookup checks which one it got, and insertion writes into the empty one.

The loop terminates because the load limit keeps some slots empty. If the table were full, a missing key would probe forever - a reason the load threshold is not optional.

### `entry_put`

```c
if (m->entries[i].key[0] == '\0')
  ++m->count;
snprintf(m->entries[i].key, HMAP_KEY, "%s", key);
m->entries[i].value = value;
```

The count grows only when the slot was empty. Overwriting an existing key changes the value and leaves the count alone. `snprintf` copies at most `HMAP_KEY - 1` characters and always terminates; the length check in `hmap_can_set` guarantees nothing is truncated.

### `rebucket`

Walks the old slots and reinserts every live entry through the public `hmap_set`, which rehashes it for the new capacity. Empty slots are skipped.

### `hmap_rebuild`

Allocates a zeroed array with `calloc` (zero means "empty slot"), installs it, resets the count, and rehashes. Only after the allocation succeeds does it touch the map - a failed grow leaves the old table intact.

### `hmap_grow`

```c
int cap = m->capacity ? m->capacity * 2 : HMAP_FIRST;
hmap_entry_t *old = m->entries;
if (!hmap_rebuild(m, old, m->capacity, cap))
  return false;
free(old);
return true;
```

Double, or start at 16. `old` and `m->capacity` are read before the call changes them. On success the old array is freed; on failure nothing changed.

One bug worth remembering from building this: an earlier version returned the old pointer from rebuild and treated `NULL` as failure - but the first grow has no old pointer at all, so the first insert always failed. A sentinel that means both "nothing" and "error" is a trap.

### `hmap_can_set`

Two refusals and one growth:

- an empty key is rejected, because an empty key is how the map marks a free slot,
- a key too long for the buffer is rejected (no silent truncation),
- an empty table or one at the load threshold grows first,
- otherwise there is room.

`m->count * 100 >= m->capacity * HMAP_LOAD` compares percentages without floats. With capacity 16, 70% is 11.2 entries, so the table doubles when a key arrives and 12 are already stored. It is never more than three-quarters full.

### `hmap_set`

Check room, find the slot, store. Seven lines, because each step is named.

### `hmap_get` and `hmap_has`

Both start with the empty-table guard (capacity 0 would divide by zero in `find_slot`), then probe and compare. `get` returns the value or 0; `has` distinguishes "stored 0" from "missing". That is why both exist.

### The game

`key_count` builds a one-character string and does read-modify-write: `hmap_get` then `hmap_set` with the count plus one. `update` drains typed characters, filters to printable ASCII, and clears on `Backspace` or `Delete`. `R` would be a poor choice here: it is a letter you may want to count.

`draw_counts` walks every slot and draws the live ones. Iteration order is slot order, not insertion order - a property of hash tables worth noticing. `draw_entry` lays them in a grid.

## Under the hood

- **Average versus worst case.** With a good hash and a bounded load factor, the expected probe count is a small constant - O(1). In the worst case (every key colliding) it is O(n). An attacker who knows the hash can force collisions: *hash flooding*. Randomizing the hash per process defeats it, which is why some languages do.
- **Probe length grows with load.** For linear probing the expected probes rise sharply near a full table; keeping the load under ~0.7 keeps them modest. Clustering is the reason linear probing degrades earlier than ideal random probing.
- **Memory trade.** A 16-slot map holds at most 12 entries, using 576 bytes for at most 432 bytes of keys and values. The empty space buys speed.
- **Alternatives.** Separate chaining (lists per bucket) handles high load and deletion more gracefully. Robin Hood hashing evens probe lengths. Cuckoo hashing guarantees O(1) worst-case lookups. Quadratic probing reduces primary clustering. All solve the same two problems: collisions and deletion.
- **Key ownership.** Copying into a fixed buffer is simple and bounded. Pointers need an owner and a lifetime. Interning strings is the usual middle ground.
- **Endianness and bytes.** The hash consumes bytes in order, so it is identical on every platform - unlike hashing an int by its in-memory representation.
- **Determinism.** The same keys inserted in the same order produce the same layout, which helps replays and tests.

## Testing

`make test` runs `tests/hmap_test.c` against the real `hmap.c`:

- a new map is empty
- a stored key can be read back, and `has` agrees
- overwriting a key updates the value without growing the count
- 200 keys force several rehashes and every one is still reachable
- missing keys are safe on an empty map
- an over-long key and an empty key are refused
- clear empties the map but keeps the slots

The 200-key growth test is the one that catches a broken rehash: after several resizes, every key from `k0` to `k199` must still give its value.

## Common mistakes

- **Forgetting the load threshold.** Probes grow without bound and the table fills, making lookups loop forever.
- **Clearing a slot on delete.** It cuts probe chains; use tombstones.
- **Not rehashing after resize.** Entries stay at indices computed for the old capacity, and lookups fail.
- **Using a signed `char` in the hash.** Negative bytes differ across platforms.
- **Truncating long keys silently.** The stored key no longer matches the lookup key.
- **Treating `NULL` as both "empty" and "error".** The first-insert bug from this lesson.
- **Comparing `get` with 0 to detect missing.** A stored 0 is indistinguishable; use `has`.
- **Assuming iteration order.** It is hash order, not insertion order.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Typing the same letter raises its count.
- Typing many different characters makes the table grow, and no count is lost.
- `Backspace` clears everything.
- `make test` finishes without an assertion message.

## Exercises

1. Implement `hmap_remove` with tombstones, and purge tombstones on rehash.
2. Replace linear probing with quadratic probing and compare clusters.
3. Implement separate chaining with `darray` per bucket.
4. Add a `void *` value variant, or a struct value type.
5. Count probes during lookup and display the average in the HUD.
6. Randomize the hash seed per run and explain what attack it stops.
7. Store keys as interned pointers and measure the memory difference.
8. Load a text file and print the ten most frequent words.

## Answers

1. Mark the slot as deleted instead of empty, so a search continues past it. Leave the marks out when rehashing, and count them in the load until then.
2. The step sizes grow, so long runs break up. Choose the sequence so that it reaches every slot: triangular steps 1, 3, 6, 10 do for a power-of-two capacity.
3. Each bucket is a `darray_t` of entries. Removing gets easy, but every bucket needs its own memory block.
4. Store a `void *` in the entry. The map does not own it, so the caller must free the object.
5. Count the slots visited in the lookup and divide by the number of lookups. The average should stay small below a load of 70%.
6. An attacker who knows the hash can send keys that all land in one slot, so every lookup becomes a linear search. A secret seed makes those keys unpredictable.
7. An entry shrinks from 36 bytes to 16: an 8-byte pointer, a 4-byte value and 4 bytes of padding. The texts are stored once elsewhere.
8. Read the file, cut it at spaces, and raise the count of each word. Then copy the entries to an array and sort it by count.

## What you learned

- A hash function turns a key into a number, and `% capacity` into a slot.
- Collisions are unavoidable; linear probing resolves them by scanning forward.
- The load factor measures fullness; growing and rehashing keeps probes short.
- Lookup stops at the matching key or an empty slot.
- Deletion in open addressing needs tombstones.
- Copying keys into fixed buffers trades length for ownership simplicity.
- Average O(1) hides a worst case of O(n), which is why load limits and good hashes matter.

## Next

[Lesson 0x12 - Files and Strings](chapter-0x12-files-and-strings.md): reading and
writing files, and handling text safely.
