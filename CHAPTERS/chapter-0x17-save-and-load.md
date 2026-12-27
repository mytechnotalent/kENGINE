# Lesson 0x17 - Save and Load

> **Before you start:** [Lesson 0x16 - Scene Management](chapter-0x16-scene-management.md)
>
> **Goal:** turn the game's state into bytes on disk and back again, with a format that can be validated, versioned and extended. Magic number, version, tagged chunks, CRC32 and explicit little-endian encoding.
>
> **Files:** [`lessons/0x17-save-and-load/`](../lessons/0x17-save-and-load/)

Controls: `WASD` move, `F5` saves, `F9` loads, `R` resets, `Esc` exits.

By the end you will be able to explain why dumping a struct to disk is a trap, what each field of a save header is for, what endianness means, how a checksum detects corruption, and why a reader must never trust a size field.

## What you need

- Lesson `0x16` finished
- `clang-format` for the format check

## What a save file is

A save file is a snapshot of the parts of the game that matter, written as bytes:

```
game state in memory            save file on disk
+---------------------+         +------------------------------+
| pos = (123, 456)    |  ---->  | 4B magic  "KENG"             |
| score = 7           |         | 2B version 1                 |
| level = 2           |         | 2B flags 0                   |
+---------------------+         | 4B chunk count 1             |
                                | 4B tag "PLYR"                |
                                | 4B size 16                   |
                                | 16B payload                  |
                                | 4B CRC32                     |
                                +------------------------------+
```

Loading is the reverse: bytes on disk become a state in memory.

## Why not `fwrite(&state, sizeof state, 1, f)`?

It writes the struct's raw memory, and that memory is full of implementation details:

- **Padding.** The compiler may insert unused bytes between members. They contain garbage and differ per platform.
- **Endianness.** `int 1` is `01 00 00 00` on x86 and arm64 (little-endian) but `00 00 00 01` on big-endian machines. Raw bytes are not portable.
- **Versions.** Add one field and old saves no longer match the struct's size or layout; reading them interprets garbage.
- **Pointers.** A struct containing a pointer saves an address - meaningless after the process exits, and dangerous to trust on load.
- **Security.** A crafted file can set any field to any value. Validating after a blind `fread` is too late.
- **ABI drift.** Changing the compiler, flags or struct order silently changes the format.

A real format writes each value explicitly, in a defined order, with a defined byte order.

## The format

| Offset | Size | Field | Purpose |
| --- | --- | --- | --- |
| 0 | 4 | magic `"KENG"` | "this is our file" |
| 4 | 2 | version | "this is which format" |
| 6 | 2 | flags | reserved |
| 8 | 4 | chunk count | how many chunks follow |
| 12 | 4 | chunk tag `"PLYR"` | what this chunk contains |
| 16 | 4 | chunk size | payload bytes |
| 20 | 16 | payload | pos.x, pos.y, score, level |
| 36 | 4 | CRC32 | checksum of bytes 0-35 |

Total: 40 bytes.

A real save with `pos = (123, 456)`, `score = 7`, `level = 2`, written in hex:

```
0000  4b 45 4e 47 01 00 00 00  KENG....
0008  01 00 00 00 50 4c 59 52  ....PLYR
0010  10 00 00 00 00 00 f6 42  .......B
0018  00 00 e4 43 07 00 00 00  ...C....
0020  02 00 00 00 b9 69 df e2  .....i..
```

Reading it:

- `4b 45 4e 47` is `K E N G` - the magic.
- `01 00` is version 1 as a little-endian 16-bit value.
- `00 00` flags, `01 00 00 00` one chunk.
- `50 4c 59 52` is `P L Y R`.
- `10 00 00 00` is 16, the payload size.
- `00 00 f6 42`: `0x42F60000` read little-endian is the float 123.0 (`00 00 e4 43` is 456.0).
- `07 00 00 00`, `02 00 00 00`: score 7, level 2.
- `b9 69 df e2`: the CRC, `0xe2df69b9` little-endian.

Each field earns its place:

- **Magic** detects "this is a PNG, not a save".
- **Version** detects an old or future format so it can be rejected or migrated.
- **Chunk tag and size** let a reader skip a chunk it does not recognize - forward compatibility. Version 1 has exactly one chunk, so our reader refuses any other count; skipping is exercise 1.
- **CRC** detects a flipped bit, a truncated write or a corrupted disk.

## Endianness

A multi-byte integer has to choose an order for its bytes:

```
value 0x12345678
little-endian: 78 56 34 12   (low byte first - x86, arm64)
big-endian:    12 34 56 78   (high byte first)
```

The save format writes the low byte first on every machine, by shifting:

```c
w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
```

That makes the file identical everywhere, and the reader reverses it. Do not cast a pointer to `uint32_t *` and read - that follows the machine's order and alignment, not the format's.

Floats are trickier: their bytes are the IEEE 754 bit pattern. Copy the float into a `uint32_t` with `memcpy` (the portable type-punning trick), then write that integer.

## CRC32

A **checksum** is a small number computed from the data so corruption can be detected. CRC32 treats the data as a polynomial over GF(2) and computes the remainder:

```c
crc = 0xFFFFFFFF;
for each byte b:
  crc ^= b;
  repeat 8 times:
    crc = (crc >> 1) ^ (POLY & (0 - (crc & 1)));
return ~crc;
```

`POLY` is `0xEDB88320`, the reflected CRC-32 polynomial used by PNG and ZIP. The `0 - (crc & 1)` is a branchless way to choose the polynomial or zero.

It catches every single-bit flip, every burst of up to 32 bits, and most larger damage - good for accidental corruption. It is not a signature or a defense against a deliberate forger; anyone can recompute a CRC.

## Reading safely

The reader never trusts the file:

```c
if (r->used + 4 > r->size)
  return r->ok = false, 0;
```

Every read checks the remaining size first. A truncated file returns zeros and sets `ok = false`; parsing continues harmlessly and fails at the end. A size field in the file is compared against what the reader expects (16), never used to read that many bytes blindly.

Validate before you use anything: checksum, magic, version, chunk structure, then the values themselves. A checksum only says the bytes are the ones that were written. It does not say they make sense: a position of NaN ("not a number") or level 0 can carry a perfect CRC. And nothing is handed to the game until *every* check has passed.

## The code

```
src/
  main.c      <- entry point
  game.c      <- save/load keys and display
  game.h
  save.c      <- the file format
  save.h
tests/
  save_test.c <- roundtrip, damage, forged fields and values, failed write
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
// src/save.h
#ifndef SAVE_H
#define SAVE_H

#include "raylib.h"
#include <stdbool.h>

// Save format version.
#define SAVE_VERSION 1
// Maximum encoded size in bytes.
#define SAVE_MAX 256

/**
 * @brief Everything a save file holds
 */
typedef struct {
  Vector2 pos; // Player center in screen pixels.
  int score;   // Points.
  int level;   // Level number.
} save_data_t;

/**
 * @brief Write a save file, keeping the old one if anything fails
 *
 * @param path file path
 * @param d data
 * @return true on success
 */
bool save_write(const char *path, const save_data_t *d);

/**
 * @brief Read and validate a save file
 *
 * @param path file path
 * @param d receives the data, untouched when the file is not valid
 * @return true when the file is valid
 */
bool save_read(const char *path, save_data_t *d);

#endif // SAVE_H
```

```c
// src/save.c
#include "save.h"
#include "raylib.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// "KENG" and "PLYR" read as little-endian 32-bit values.
#define TAG_KENG 0x474E454Bu
#define TAG_PLYR 0x52594C50u
// Longest path of the temporary file, terminator included.
#define SAVE_TMP 512
// CRC32 polynomial, reflected.
#define CRC_POLY 0xEDB88320u

/**
 * @brief Byte writer over a fixed buffer
 */
typedef struct {
  unsigned char bytes[SAVE_MAX]; // Encoded bytes.
  size_t used;                   // Bytes written.
} writer_t;

/**
 * @brief Bounds-checked byte reader
 */
typedef struct {
  const unsigned char *bytes; // Input.
  size_t size;                // Bytes available.
  size_t used;                // Bytes read.
  bool ok;                    // False after a short read.
} reader_t;

/**
 * @brief Write a 16-bit value, low byte first
 *
 * @param w writer
 * @param v value
 * @return none
 */
static void put_u16(writer_t *w, uint16_t v) {
  for (int i = 0; i < 2; ++i)
    w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
}

/**
 * @brief Write a 32-bit value, low byte first
 *
 * @param w writer
 * @param v value
 * @return none
 */
static void put_u32(writer_t *w, uint32_t v) {
  for (int i = 0; i < 4; ++i)
    w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
}

/**
 * @brief Write a float as its 32-bit pattern
 *
 * @param w writer
 * @param v value
 * @return none
 */
static void put_f32(writer_t *w, float v) {
  uint32_t bits;
  memcpy(&bits, &v, sizeof(bits));
  put_u32(w, bits);
}

/**
 * @brief Write a four-character tag
 *
 * @param w writer
 * @param id tag
 * @return none
 */
static void put_tag(writer_t *w, const char *id) {
  for (int i = 0; i < 4; ++i)
    w->bytes[w->used++] = (unsigned char)id[i];
}

/**
 * @brief Write the file header
 *
 * @param w writer
 * @return none
 */
static void put_header(writer_t *w) {
  put_tag(w, "KENG");
  put_u16(w, SAVE_VERSION);
  put_u16(w, 0);
  put_u32(w, 1);
}

/**
 * @brief Write the player chunk
 *
 * @param w writer
 * @param d data
 * @return none
 */
static void put_player(writer_t *w, const save_data_t *d) {
  put_tag(w, "PLYR");
  put_u32(w, 16);
  put_f32(w, d->pos.x), put_f32(w, d->pos.y);
  put_u32(w, (uint32_t)d->score);
  put_u32(w, (uint32_t)d->level);
}

/**
 * @brief Read a 16-bit value
 *
 * @param r reader
 * @return value, 0 after a short read
 */
static uint16_t get_u16(reader_t *r) {
  if (r->used + 2 > r->size)
    return r->ok = false, 0;
  uint16_t v = 0;
  for (int i = 0; i < 2; ++i)
    v |= (uint16_t)r->bytes[r->used++] << (8 * i);
  return v;
}

/**
 * @brief Read a 32-bit value
 *
 * @param r reader
 * @return value, 0 after a short read
 */
static uint32_t get_u32(reader_t *r) {
  if (r->used + 4 > r->size)
    return r->ok = false, 0;
  uint32_t v = 0;
  for (int i = 0; i < 4; ++i)
    v |= (uint32_t)r->bytes[r->used++] << (8 * i);
  return v;
}

/**
 * @brief Read a float from its 32-bit pattern
 *
 * @param r reader
 * @return value
 */
static float get_f32(reader_t *r) {
  uint32_t bits = get_u32(r);
  float v;
  memcpy(&v, &bits, sizeof(v));
  return v;
}

/**
 * @brief Fold one byte into a CRC32
 *
 * @param crc running value
 * @param b byte
 * @return new value
 */
static uint32_t crc_byte(uint32_t crc, unsigned char b) {
  crc ^= b;
  for (int k = 0; k < 8; ++k)
    crc = (crc >> 1) ^ (CRC_POLY & (0u - (crc & 1u)));
  return crc;
}

/**
 * @brief CRC32 of a buffer
 *
 * @param p bytes
 * @param n count
 * @return checksum
 */
static uint32_t crc32(const unsigned char *p, size_t n) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; ++i)
    crc = crc_byte(crc, p[i]);
  return ~crc;
}

/**
 * @brief Whether the trailing checksum matches the data
 *
 * @param buf file bytes
 * @param n file size
 * @return true when valid
 */
static bool crc_ok(const unsigned char *buf, size_t n) {
  reader_t r = {buf, n, n - 4, true};
  uint32_t stored = get_u32(&r);
  return stored == crc32(buf, n - 4);
}

/**
 * @brief Read a whole file into a buffer
 *
 * @param path file path
 * @param buf destination
 * @param cap buffer capacity
 * @return bytes read, or -1
 */
static int file_read_all(const char *path, unsigned char *buf, size_t cap) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return -1;
  size_t n = fread(buf, 1, cap, f);
  fclose(f);
  return (int)n;
}

/**
 * @brief Write bytes to a file
 *
 * @param path file path
 * @param p bytes
 * @param n count
 * @return true on success
 */
static bool file_write_all(const char *path, const unsigned char *p, size_t n) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  bool ok = fwrite(p, 1, n, f) == n;
  return fclose(f) == 0 && ok;
}

/**
 * @brief Write a temporary file, then put it in the place of the old one
 *
 * @param path file path
 * @param p bytes
 * @param n count
 * @return true on success, false with the old file untouched
 */
static bool file_replace(const char *path, const unsigned char *p, size_t n) {
  char tmp[SAVE_TMP];
  if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= SAVE_TMP)
    return false;
  if (!file_write_all(tmp, p, n))
    return remove(tmp), false;
  return rename(tmp, path) == 0;
}

/**
 * @brief Read and check the file header
 *
 * @param r reader
 * @return true when magic, version and chunk count match
 */
static bool read_header(reader_t *r) {
  if (get_u32(r) != TAG_KENG || get_u16(r) != SAVE_VERSION)
    return false;
  get_u16(r);
  return get_u32(r) == 1;
}

/**
 * @brief Read the player chunk
 *
 * @param r reader
 * @param d receives the data
 * @return true when the chunk is complete
 */
static bool read_player(reader_t *r, save_data_t *d) {
  if (get_u32(r) != TAG_PLYR || get_u32(r) != 16)
    return false;
  d->pos.x = get_f32(r), d->pos.y = get_f32(r);
  d->score = (int)get_u32(r);
  d->level = (int)get_u32(r);
  return r->ok;
}

/**
 * @brief Whether loaded values make sense for the game
 *
 * @param d data
 * @return true when the position is finite and the counters are in range
 */
static bool data_ok(const save_data_t *d) {
  return isfinite(d->pos.x) && isfinite(d->pos.y) && d->score >= 0 &&
         d->level >= 1;
}

/**
 * @brief Decode a whole save, storing it only when every check passes
 *
 * @param r reader over the bytes before the checksum
 * @param d receives the data, untouched on failure
 * @return true when valid
 */
static bool parse(reader_t *r, save_data_t *d) {
  save_data_t got;
  bool ok = read_header(r) && read_player(r, &got);
  if (!ok || r->used != r->size || !data_ok(&got))
    return false;
  *d = got;
  return true;
}

bool save_write(const char *path, const save_data_t *d) {
  writer_t w = {0};
  put_header(&w);
  put_player(&w, d);
  put_u32(&w, crc32(w.bytes, w.used));
  return file_replace(path, w.bytes, w.used);
}

bool save_read(const char *path, save_data_t *d) {
  unsigned char buf[SAVE_MAX];
  int n = file_read_all(path, buf, sizeof(buf));
  if (n < 4 || !crc_ok(buf, (size_t)n))
    return false;
  reader_t r = {buf, (size_t)n - 4, 0, true};
  return parse(&r, d);
}
```

```c
// src/game.c
#include "game.h"
#include "save.h"
#include "raylib.h"
#include "raymath.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"
// Player square size in pixels.
#define PLAYER_SIZE 24.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 240.0f

// Player state, saved and loaded as one struct.
static save_data_t state;
// Last save or load result.
static const char *status = "press F5 to save, F9 to load";

/**
 * @brief Reset the state to a fresh game
 *
 * @param none
 * @return none
 */
static void reset_state(void) {
  state.pos = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  state.score = 0;
  state.level = 1;
  status = "reset";
}

/**
 * @brief Move the player inside the window
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  state.pos.x = Clamp(state.pos.x + dx * SPEED * dt, HALF, SCREEN_W - HALF);
  state.pos.y = Clamp(state.pos.y + dy * SPEED * dt, HALF, SCREEN_H - HALF);
}

/**
 * @brief Read the save, load and reset keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_F5))
    status = save_write(SAVE_PATH, &state) ? "saved" : "save failed";
  if (IsKeyPressed(KEY_F9))
    status = save_read(SAVE_PATH, &state) ? "loaded" : "no valid save";
  if (IsKeyPressed(KEY_R))
    reset_state();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  state.score += 1;
  update_keys();
}

/**
 * @brief Draw the state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.0f,%.0f  score %d  level %d", state.pos.x,
                      state.pos.y, state.score, state.level),
           10, 10, 16, DARKGRAY);
  DrawText(status, 10, 30, 16, GRAY);
  DrawText("WASD move   F5 save   F9 load   R reset", 10, 50, 16, GRAY);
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
  DrawRectangle((int)(state.pos.x - HALF), (int)(state.pos.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x17: Save and Load");
  SetTargetFPS(60);
  reset_state();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x17-save-and-load
make run
```

Move the square, press `F5`, move again, press `F9`: it jumps back. (On most Mac laptops hold `fn` as well.) `S` cannot be the save key here, because `S` already means "move down". `R` resets. The save file is `kengine.sav` in the lesson folder.

## Line by line

### `writer_t` and `reader_t`

The writer is a fixed byte buffer and a count. The reader is a byte pointer, a size, a position and an `ok` flag. The `ok` flag turns "a read went past the end" into a value the final result can check, instead of a crash.

### `put_u16` / `put_u32`

Shift and mask one byte at a time, low byte first. This is the entire endianness story: the format is defined by these loops, not by the machine.

### `put_f32`

```c
uint32_t bits;
memcpy(&bits, &v, sizeof(bits));
put_u32(w, bits);
```

`memcpy` between a float and a `uint32_t` is the portable way to reinterpret bits. Casting pointers (`*(uint32_t *)&v`) would violate strict aliasing and may fail.

### `put_header` and `put_player`

The header writes magic, version, flags and chunk count. The player chunk writes its tag, its size in bytes, then the fields in a fixed order. The size is known because the fields are fixed: 4 + 4 + 4 + 4 = 16.

### `get_u16` / `get_u32`

```c
if (r->used + 4 > r->size)
  return r->ok = false, 0;
```

Bounds first. Then rebuild the value from bytes, shifting each into place. If the file ended early, the caller gets 0 and `r->ok` is false.

### `crc_byte` / `crc32`

Eight shifts per byte, each optionally XORing the polynomial. The expression `0u - (crc & 1u)` is 0 when the bit is 0 and all-ones when it is 1, so the XOR applies only on odd values. Start with all ones and invert at the end - the standard CRC-32 initialization.

### `crc_ok`

Reads the last 4 bytes as the stored checksum and compares it with the CRC of everything before. If the file was truncated, the CRC of the shorter data will not match.

### `file_read_all` / `file_write_all`

`fopen` with `"rb"`/`"wb"`, `fread`/`fwrite`, `fclose`. Errors return `-1`/`false`, and as in `0x12` a failed `fclose` counts as a failed write. Reading caps at the buffer size, so a huge file is truncated rather than overflowing.

### `file_replace`: all or nothing

```c
if (!file_write_all(tmp, p, n))
  return remove(tmp), false;
return rename(tmp, path) == 0;
```

Opening `kengine.sav` with `"wb"` empties it at once. If the disk is full or the power fails a moment later, the old save is gone and the new one is incomplete. So the bytes go into `kengine.sav.tmp` first. Only when that file is complete does `rename` give it the real name, in one step:

| moment | `kengine.sav` | `kengine.sav.tmp` |
| --- | --- | --- |
| before | old save | - |
| while writing | old save | part of the new save |
| after `rename` | new save | - |

Whenever the program stops, `kengine.sav` is a whole file: the old one or the new one.

### `read_header`

Magic first, then version. `get_u16(r)` for flags is read and discarded - reserved. The chunk count must be 1 for this version.

### `read_player`

Tag and size are validated before the payload is read. The size is checked against 16, the exact expected value; a file claiming 1000 bytes cannot make us read 1000 bytes.

### `data_ok` and `parse`

```c
save_data_t got;
bool ok = read_header(r) && read_player(r, &got);
if (!ok || r->used != r->size || !data_ok(&got))
  return false;
*d = got;
return true;
```

`got` is a scratch copy. If the file ends in the middle of the score, `got` holds half a player, `parse` returns `false`, and the caller's `*d` was never touched: the game keeps running with the state it had. Reading straight into `*d` would leave a half-loaded player behind.

`r->used != r->size` refuses extra bytes after the chunk. `data_ok` asks for a finite position, a score of at least 0 and a level of at least 1.

### `save_write`

Build all 40 bytes in memory, then hand them to `file_replace`. The save on disk is always complete, because the real name is only given to a finished file.

### `save_read`

Read the file, check the checksum, then `parse` with a reader that stops before the CRC. `n < 4` protects the `n - 4` arithmetic. Every later step can fail without crashing.

### The game

`state` is the whole saved object: position, score, level. `status` records the last result. `update_player` moves and clamps; `update` bumps the score every frame so save/load visibly changes it; `update_keys` writes the file on `F5` and reads it on `F9`. `draw_hud` shows the live values.

## Under the hood

- **Struct layout is not a format.** `save_data_t` happens to be 16 bytes here (8 + 4 + 4), but a new field, a different compiler or padding could change it. The file format is defined field by field.
- **Alignment.** The reader never casts the byte buffer to `save_data_t *`; it builds values field by field. That avoids alignment faults (the buffer is bytes, not an aligned struct).
- **Endianness.** Explicit shifts make the file portable. `memcpy` for floats preserves the IEEE 754 bit pattern.
- **CRC is not a signature.** It detects accidents, not tampering. A player can edit a save and recompute the CRC. If that matters, add a keyed MAC or server-side storage.
- **Atomic writes.** `file_replace` relies on `rename` replacing an existing file in one step, which macOS and Linux promise. On Windows `rename` refuses when the target exists, and you would call `MoveFileEx` instead. To survive a power cut, a real engine also asks the system to push the bytes to the disk with `fsync` before renaming.
- **Versioning.** When the format changes, either bump the version and migrate old files, or add a new chunk that older readers skip (exercise 1). Both are why the header exists.
- **Multiple slots.** The format is per file; slots are different paths.
- **Determinism.** Saving, loading and saving again should produce identical bytes. That property is testable and catches uninitialized padding in the writer.
- **What to save.** Player position, inventory, world changes, RNG seed, play time. What not to save: derived values, cached pointers, anything rebuildable from the rest.

## Testing

`make test` runs `tests/save_test.c` against the real `save.c`:

- a written save reads back with the same position, score and level
- flipping the magic byte makes the read fail
- flipping the CRC byte makes the read fail
- truncating the file makes the read fail
- a missing file fails cleanly
- a wrong magic, version, chunk count, tag or size is refused even when the checksum is correct
- a file that ends anywhere before byte 36 is refused, and the caller's data is untouched
- a NaN position, a negative score and a level of 0 are refused
- bytes after the chunk are refused
- when the temporary file cannot be written, the old save still loads

The forged files are the point. Changing a byte always breaks the checksum, so a plain corruption test never reaches the checks behind it. `forge` repairs the checksum after the change, which proves that each later check does its own work.

## Common Mistakes

- **Trusting a size field.** Validate it against what you expect before reading.
- **Reading past the buffer.** Every read checks the remaining size.
- **Casting bytes to a struct.** Alignment and padding make that undefined.
- **Assuming endianness.** Write bytes explicitly.
- **Skipping the checksum.** A truncated file otherwise parses into nonsense.
- **No version field.** The first format change breaks every old save.
- **Saving pointers.** They are meaningless across runs.
- **Half-written saves.** Build in memory, write a temporary file, then rename it.
- **Loading into the live state.** A file that fails halfway leaves half a player. Load into a copy first.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Save with `F5`, move, load with `F9`: the square jumps back.
- Quit, start again and press `F9`: the position is still there.
- Change one byte in the middle of `kengine.sav` with a hex editor, press `F9`, and the load is refused.
- `make test` finishes without an assertion message.

## Exercises

1. Add a second chunk (`STAT`) with play time and a kill count, and skip unknown chunks on read.
2. Keep the previous save as `kengine.sav.bak` before the rename, and load it when the main file is damaged.
3. Bump `SAVE_VERSION` to 2 and migrate version-1 files on load.
4. Add a `--verify` command-line mode that checks a save without applying it.
5. Save the RNG seed from `0x0E` and restore the world from it.
6. Encrypt or obfuscate the payload and explain why it is not security.
7. Fuzz the reader: run it on 10,000 random byte files under ASan and confirm it never crashes.
8. Save and load the scene id from `0x16`.

## Answers

1. Write tag, size, payload and checksum like the first chunk. A reader that does not know a tag skips `size` bytes, after checking that so many are left.
2. Rename the old file to `.bak`, then the temporary one to the real name. On load, try the main file first and the backup if it is refused.
3. Read the version first. For version 1 read the old fields and give the new ones default values; always write version 2.
4. `save_read` into a temporary struct and return 0 or 1 from `main`. No window is needed.
5. Save the seed as 4 little-endian bytes. To continue in the middle of a sequence, save the generator's current state instead.
6. The key is inside the program, so anyone with a debugger can find it. It stops curious players, not determined ones.
7. Write random bytes to a file and call `save_read`. Nearly all fail at the magic number, so also start from a valid file and change one byte.
8. Save it as an integer and check that it is below `SCENE_COUNT` before using it as an index.

## What you learned

- Serialization writes fields explicitly; raw struct dumps depend on padding, endianness, version and ABI.
- A save header carries magic, version, flags and chunk count for identification and evolution.
- Tagged, sized chunks allow skipping unknown data.
- Endianness is handled by explicit byte shifts; floats are written as their IEEE 754 bits via `memcpy`.
- CRC32 detects accidental corruption and is not a signature.
- A bounds-checked reader turns malformed files into `false`, not crashes.
- Build the whole file in memory, write it under a temporary name, then rename it.

## Next

[Lesson 0x18 - Profiling Basics](chapter-0x18-profiling-basics.md): measuring where
the time actually goes.
