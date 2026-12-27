# Lesson 0x9C - Save Game

> **Before you start:** [Lesson 0x9B - High Score](chapter-0x9B-high-score.md)
>
> **Goal:** write a run to disk so that it survives closing the program. The file uses the KENG format from `0x17`: a header, a tagged chunk and a checksum. The reader refuses every file that is not complete, and a crash while saving never destroys the old save.
>
> **Files:** [`lessons/0x9C-save-game/`](../lessons/0x9C-save-game/)

Controls: `Up`/`Down` score, `S` save, `L` load, `R` reset, `Esc` quit.

By the end you will be able to explain what each of the 36 bytes in the file is for, why a save is written under another name first, how a reader steps over chunks it does not know, and why loading works on a copy.

## What you need

- Lesson `0x17` (save and load) finished; its format is used here again
- Lesson `0x9B` (high score) finished
- `clang-format` for the format check

## What to save

A run in `0x97` has many values. A save needs only those that cannot be computed again:

```c
typedef struct {
  int score; // Points.
  int level; // Level number, from 1.
  int lives; // Lives left.
} save_t;
```

It is tempting to write this struct with one `fwrite`. `0x17` showed why not: the order of bytes and the gaps between members belong to your computer, not to the file. And a file made of 12 naked numbers cannot say what it is. Any 12-byte file would load as a "save".

## The file, byte by byte

This is a real save of score 1250, level 3 and 2 lives, shown by `xxd`:

```
00000000: 4b45 4e47 0100 0000 0100 0000 5354 4154  KENG........STAT
00000010: 0c00 0000 e204 0000 0300 0000 0200 0000  ................
00000020: 36df 10e7                                6...
```

| Offset | Size | Bytes | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `4b 45 4e 47` | the magic word "KENG": this is one of our files |
| 4 | 2 | `01 00` | format version 1 |
| 6 | 2 | `00 00` | flags, unused |
| 8 | 4 | `01 00 00 00` | one chunk follows |
| 12 | 4 | `53 54 41 54` | chunk tag "STAT" |
| 16 | 4 | `0c 00 00 00` | the payload has 12 bytes |
| 20 | 4 | `e2 04 00 00` | score 1250 |
| 24 | 4 | `03 00 00 00` | level 3 |
| 28 | 4 | `02 00 00 00` | 2 lives |
| 32 | 4 | `36 df 10 e7` | CRC32 of the 32 bytes before |

Numbers are stored **little-endian**, the small end first. 1250 is 0x04E2 in hexadecimal, so the file holds `e2`, then `04`. Check: `0xE2 = 226` and `4 * 256 = 1024`; together 1250.

## Chunks

A **chunk** is a labeled box: a tag, a size, and the contents. `0x17` stored the player in a `PLYR` chunk; this lesson stores a `STAT` chunk. The plan of the finished game adds `WRLD`, `SECT` and `ENTS`.

The size makes the format grow. Suppose a later version writes a `WRLD` box in front of ours. Today's reader does not know that tag, but it knows the size, steps over the box and finds `STAT`. The test does exactly that with a 3-byte `WRLD` chunk.

## The checksum

A CRC32 is a fingerprint of the bytes. Change one single bit, and the fingerprint is different. The test flips each of the `36 * 8 = 288` bits of a good file, one after the other, and all 288 damaged files are refused.

## Never write over the only copy

`fopen(path, "wb")` empties the file at once. If the disk is full or the computer stops in that moment, the old save is gone and the new one is not there yet. So we write to a second file and swap:

| step | `kengine.sav` | `kengine.sav.tmp` |
| --- | --- | --- |
| before | old save | - |
| writing | old save | part of the new save |
| closed without an error | old save | complete new save |
| `rename` | new save | - |

At every moment `kengine.sav` is a complete file. It is like building the new bridge next to the old one.

## New words

| Word | Meaning |
| --- | --- |
| magic | fixed first bytes that name the file type |
| chunk | a tag, a size and that many bytes |
| payload | the contents of a chunk |
| little-endian | the low byte comes first |
| CRC32 | a 32-bit checksum that finds damaged bytes |
| temporary file | a file that exists only while the work is going on |
| atomic | happens completely or not at all |

## The code

```
src/
  main.c      <- entry point
  game.c      <- change, save and load a run
  game.h
  save.c      <- writer, reader, checksum
  save.h
tests/
  save_test.c <- exact bytes, every damaged bit, every cut, unknown chunk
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

#include <stdbool.h>

// Save format version.
#define SAVE_VERSION 1
// Largest file the reader accepts, in bytes.
#define SAVE_MAX 256
// Bytes in the payload of the STAT chunk: three 32-bit values.
#define SAVE_STAT_SIZE 12
// Bytes in a whole save: 12 header, 8 chunk header, 12 payload, 4 CRC.
#define SAVE_SIZE 36

/**
 * @brief The part of a run that survives a restart
 */
typedef struct {
  int score; // Points.
  int level; // Level number, from 1.
  int lives; // Lives left.
} save_t;

/**
 * @brief Write a save file, replacing the old one only when the new one is
 * complete
 *
 * @param path file path
 * @param s data
 * @return true when the whole file reached the disk
 */
bool save_write(const char *path, const save_t *s);

/**
 * @brief Read and check a save file
 *
 * @param path file path
 * @param s receives the data, unchanged on failure
 * @return true when the file is a complete KENG save
 */
bool save_read(const char *path, save_t *s);

#endif // SAVE_H
```

```c
// src/save.c
#include "save.h"
#include <stdint.h>
#include <stdio.h>

// "KENG" and "STAT" read as little-endian 32-bit values.
#define TAG_KENG 0x474E454Bu
#define TAG_STAT 0x54415453u
// CRC32 polynomial, reflected.
#define CRC_POLY 0xEDB88320u
// Longest path of the temporary file, with its ending.
#define PATH_SIZE 512

/**
 * @brief Byte writer over a fixed buffer
 */
typedef struct {
  unsigned char bytes[SAVE_SIZE]; // Encoded bytes.
  size_t used;                    // Bytes written.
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
 * @brief Write a value low byte first
 *
 * @param w writer
 * @param v value
 * @param count bytes to write, 2 or 4
 * @return none
 */
static void put(writer_t *w, uint32_t v, int count) {
  for (int i = 0; i < count; ++i)
    w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
}

/**
 * @brief Read a value low byte first
 *
 * @param r reader
 * @param count bytes to read, 2 or 4
 * @return value, 0 after a short read
 */
static uint32_t get(reader_t *r, size_t count) {
  uint32_t v = 0;
  if (count > r->size - r->used)
    return r->ok = false, 0;
  for (size_t i = 0; i < count; ++i)
    v |= (uint32_t)r->bytes[r->used++] << (8 * i);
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
 * @brief Write the header: magic, version, flags and one chunk
 *
 * @param w writer
 * @return none
 */
static void put_header(writer_t *w) {
  put(w, TAG_KENG, 4);
  put(w, SAVE_VERSION, 2);
  put(w, 0, 2);
  put(w, 1, 4);
}

/**
 * @brief Write the STAT chunk
 *
 * @param w writer
 * @param s data
 * @return none
 */
static void put_stat(writer_t *w, const save_t *s) {
  put(w, TAG_STAT, 4);
  put(w, SAVE_STAT_SIZE, 4);
  put(w, (uint32_t)s->score, 4);
  put(w, (uint32_t)s->level, 4);
  put(w, (uint32_t)s->lives, 4);
}

/**
 * @brief Write every byte to a file and close it
 *
 * @param path file path
 * @param w encoded save
 * @return true when the write and the close both worked
 */
static bool write_all(const char *path, const writer_t *w) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  bool written = fwrite(w->bytes, 1, w->used, f) == w->used;
  return fclose(f) == 0 && written;
}

/**
 * @brief Move a finished file over the old one
 *
 * @param from finished file
 * @param to save path
 * @return true when it is in place
 */
static bool replace_file(const char *from, const char *to) {
#ifdef _WIN32
  remove(to);
#endif
  return rename(from, to) == 0;
}

/**
 * @brief Write to a temporary name, then rename
 *
 * @param path save path
 * @param w encoded save
 * @return true when the save is in place
 */
static bool write_safely(const char *path, const writer_t *w) {
  char tmp[PATH_SIZE];
  int n = snprintf(tmp, sizeof(tmp), "%s.tmp", path);
  if (n < 0 || n >= (int)sizeof(tmp))
    return false;
  return write_all(tmp, w) && replace_file(tmp, path);
}

bool save_write(const char *path, const save_t *s) {
  writer_t w = {0};
  put_header(&w);
  put_stat(&w, s);
  put(&w, crc32(w.bytes, w.used), 4);
  return write_safely(path, &w);
}

/**
 * @brief Read a whole file into a buffer
 *
 * @param path file path
 * @param buf destination of SAVE_MAX bytes
 * @return bytes read, 0 when the file cannot be opened
 */
static size_t read_all(const char *path, unsigned char *buf) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return 0;
  size_t n = fread(buf, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Whether the last four bytes are the CRC of the rest
 *
 * @param buf file bytes
 * @param n file size, at least 4
 * @return true when they match
 */
static bool crc_ok(const unsigned char *buf, size_t n) {
  reader_t r = {buf, n, n - 4, true};
  return get(&r, 4) == crc32(buf, n - 4);
}

/**
 * @brief Read the payload of the STAT chunk
 *
 * @param r reader
 * @param size size field of the chunk
 * @param s receives the data
 * @return true when it is complete
 */
static bool read_stat(reader_t *r, uint32_t size, save_t *s) {
  if (size != SAVE_STAT_SIZE)
    return false;
  s->score = (int)get(r, 4);
  s->level = (int)get(r, 4);
  s->lives = (int)get(r, 4);
  return r->ok;
}

/**
 * @brief Step over a chunk this version does not know
 *
 * @param r reader
 * @param size size field of the chunk
 * @return true when the chunk fits in the file
 */
static bool skip(reader_t *r, uint32_t size) {
  if (size > r->size - r->used)
    return false;
  r->used += size;
  return true;
}

/**
 * @brief Read one chunk
 *
 * @param r reader
 * @param s receives the data
 * @param found set when it was STAT
 * @return false when the chunk is damaged
 */
static bool read_chunk(reader_t *r, save_t *s, bool *found) {
  uint32_t tag = get(r, 4);
  uint32_t size = get(r, 4);
  if (!r->ok || tag != TAG_STAT)
    return r->ok && skip(r, size);
  *found = read_stat(r, size, s);
  return *found;
}

/**
 * @brief Read every chunk
 *
 * @param r reader
 * @param count chunk count from the header
 * @param s receives the data
 * @return true when STAT was found and nothing is left over
 */
static bool read_chunks(reader_t *r, uint32_t count, save_t *s) {
  bool found = false;
  for (uint32_t i = 0; i < count; ++i)
    if (!read_chunk(r, s, &found))
      return false;
  return found && r->used == r->size;
}

/**
 * @brief Check the header and read the chunks
 *
 * @param r reader
 * @param s receives the data
 * @return true when the file is valid
 */
static bool parse(reader_t *r, save_t *s) {
  if (get(r, 4) != TAG_KENG || get(r, 2) != SAVE_VERSION)
    return false;
  get(r, 2);
  return read_chunks(r, get(r, 4), s);
}

/**
 * @brief Decode the bytes of a save file
 *
 * @param buf file bytes
 * @param n file size
 * @param s receives the data
 * @return true when the file is valid
 */
static bool decode(const unsigned char *buf, size_t n, save_t *s) {
  if (n < 4 || !crc_ok(buf, n))
    return false;
  reader_t r = {buf, n - 4, 0, true};
  return parse(&r, s);
}

bool save_read(const char *path, save_t *s) {
  unsigned char buf[SAVE_MAX];
  save_t tmp = {0};
  if (!decode(buf, read_all(path, buf), &tmp))
    return false;
  *s = tmp;
  return true;
}
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include "save.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"

// The run as it would be saved.
static save_t s;
// Result of the last key.
static const char *msg = "Ready";

/**
 * @brief Go back to a fresh run
 *
 * @param none
 * @return none
 */
static void reset_run(void) { s = (save_t){0, 1, 3}; }

/**
 * @brief Save and load on S and L
 *
 * @param none
 * @return none
 */
static void read_file_keys(void) {
  if (IsKeyPressed(KEY_S))
    msg = save_write(SAVE_PATH, &s) ? "Saved" : "Save failed";
  if (IsKeyPressed(KEY_L))
    msg = save_read(SAVE_PATH, &s) ? "Loaded" : "No valid save";
}

/**
 * @brief Change the run, keeping the score at zero or above
 *
 * @param none
 * @return none
 */
static void read_run_keys(void) {
  if (IsKeyPressed(KEY_UP))
    s.score += 10;
  if (IsKeyPressed(KEY_DOWN) && s.score >= 10)
    s.score -= 10;
  if (IsKeyPressed(KEY_R))
    reset_run();
}

/**
 * @brief Read every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_file_keys();
  read_run_keys();
}

/**
 * @brief Draw the run and the last result
 *
 * @param none
 * @return none
 */
static void draw_run(void) {
  DrawText("Save Game", 280, 80, 36, MAROON);
  DrawText(
      TextFormat("score %d   level %d   lives %d", s.score, s.level, s.lives),
      100, 170, 20, DARKGRAY);
  DrawText(msg, 100, 210, 20, MAROON);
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
  draw_run();
  DrawText("Up/Down score   S save   L load   R reset   Esc quit", 100, 300, 16,
           GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9C: Save");
  reset_run();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x9C-save-game
make run
```

Raise the score with `Up`, press `S`, close the window, start again and press `L`: the score is back. The file `kengine.sav` lies in the lesson folder; `xxd kengine.sav` shows its bytes. The finished game will use a folder of the user instead.

## Line by line

### `put`

```c
for (int i = 0; i < count; ++i)
  w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
```

`v >> 0` keeps the lowest byte in place, `v >> 8` moves the second one down, and the cast cuts off everything above. One function writes 2-byte and 4-byte numbers.

### `get`

The way back. First it asks whether enough bytes are left. If not, it sets `ok` to false and returns 0. The comparison is `count > size - used`; `used` is never larger than `size`, so the subtraction cannot go below zero.

### `crc_byte` and `crc32`

The same checksum as in `0x17`: XOR a byte in, then eight shifts, and the polynomial whenever a 1 falls out.

### `put_header` and `put_stat`

One line per row of the table above. `(uint32_t)s->score` keeps the bits of a negative number, and reading turns them back.

### `write_all`

Two things can fail: `fwrite` may write fewer bytes, and `fclose` may fail when the last bytes leave the program's buffer. On a full disk it is often `fclose` that reports it. The file is closed in every case; only then are both answers joined.

### `replace_file` and `write_safely`

`snprintf` builds the name with `.tmp` and tells how long it would be; a path that does not fit is refused. `rename` puts the finished file in place. On Windows `rename` refuses to replace a file, so the old one is removed first; there the swap is not atomic. If writing fails, a `.tmp` file may stay behind. It is never read, and the next save replaces it.

### `save_write`

Header, chunk, checksum, then the disk. The whole file is built in memory first.

### `read_all` and `crc_ok`

At most 256 bytes are read. A longer file is cut there, and its checksum no longer fits.

### `read_stat`, `skip` and `read_chunk`

`read_chunk` reads tag and size. `STAT` must have exactly 12 bytes. Any other tag is skipped, but only if its size stays inside the file: a damaged size of four billion must not move the reader out of the buffer.

### `read_chunks` and `parse`

Read as many chunks as the header promises. At the end `STAT` must have been there, and no byte may be left over.

### `decode` and `save_read`

`save_read` fills `tmp`, a copy on the side. Only when everything is right does it run `*s = tmp`. If the file is damaged, your running game is exactly as it was.

### The demo

`msg` shows the answer of the last key, "Save failed" and "No valid save" included. An error that is not shown did not help anyone.

## Under the hood

- **Magic or checksum first?** The checksum. It covers the magic too, and after it every byte is the byte that was written.
- **A checksum is not a lock.** A player can change the score and compute a new CRC. It protects against accidents, not against cheating.
- **`rename` on macOS and Linux** replaces the target in one step, as long as both names are on the same disk. That is why the temporary file lies next to the save.
- **Power cuts.** `fclose` hands the bytes to the system, which may write them seconds later. Programs that must survive a power cut also call `fsync`.
- **The size of the reader.** The largest valid file today has 36 bytes. 256 leaves room for new chunks and still bounds the memory.
- **Same input, same bytes.** Nothing in the file depends on time or memory. That is why the test can compare all 36 bytes.

## Testing

`make test` runs `tests/save_test.c`:

- the file for 1250, 3 and 2 has exactly the 36 bytes shown above
- negative numbers come back
- all 36 shorter versions of the file, from 0 to 35 bytes, are refused
- all 288 files with one flipped bit are refused
- 12 bytes written directly from a struct are refused, and so is a missing file
- a file with an unknown chunk in front loads
- a save into a folder that does not exist reports the failure

Each refusal is also checked for the other promise: the caller's values are untouched.

## Common mistakes

- **Writing the struct as raw memory.** No magic, no version, no protection.
- **Opening the old save with `"wb"`.** It is empty before the first new byte is written.
- **Ignoring the result of `fclose`.** On a full disk everything looked fine until then.
- **Trusting the size field.** It comes from the file, and the file may be damaged.
- **Reading straight into the game.** Half a load is worse than none.
- **Refusing unknown chunks.** Then no old version can read a newer file.
- **Forgetting `"b"` in `fopen`.** Windows then changes some bytes.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `xxd kengine.sav` starts with `KENG`, and at offset 0x14 you find your score, low byte first.
- Change one byte of the file with a hex editor: `L` says "No valid save", and the score on the screen does not change.
- After saving, there is no `kengine.sav.tmp`.
- `make test` prints no assertion message.

## Exercises

1. Save the difficulty too.
2. Read a file by hand.
3. Offer three save slots.
4. Keep the previous save.
5. Store the high scores.
6. Feed the reader with random files.
7. Repair the checksum on purpose.
8. Save every minute.

## Answers

1. Do not add it to `STAT`: its size of 12 is checked. Write a second chunk `DIFF` with 4 bytes, set the chunk count to 2 and `SAVE_SIZE` to 48. Old readers skip it.
2. Take the hex dump of your own save and find score, level and lives with the table. `f4 01 00 00` is `0xF4 + 256 = 500`.
3. Build the path with `snprintf(path, sizeof(path), "slot%d.sav", n)`. The module takes any path.
4. Before the final `rename`, rename `kengine.sav` to `kengine.bak`. If `save_read` fails, try the `.bak` file.
5. A chunk `HIGH` with a count and 8 bytes for each row. Its size depends on the count, so check that `size == 4 + 8 * count` and that the count is at most 5.
6. Write 10,000 files of random length and content with the generator from `0x0E`, and build with `-fsanitize=address`. Every one must be refused without an error.
7. Change the score in the file, compute `crc32` of the first 32 bytes, write it at offset 32. The file loads: a CRC does not stop cheaters.
8. Add `dt` to a timer and call `save_write` at 60 seconds. Because of the temporary file, a crash during an automatic save costs one minute at most.

## What you learned

- A save has a name, a version, labeled chunks and a checksum.
- Every number is written byte by byte in a fixed order.
- A new file is finished first and then takes the place of the old one.
- Unknown chunks are skipped, sizes are never trusted.
- Loading works on a copy until everything is checked.
- Tests can damage every single bit.

## Next

[Lesson 0x9D - Load Game](chapter-0x9D-load-game.md): a file can be undamaged and still be nonsense.
