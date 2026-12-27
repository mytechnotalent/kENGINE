# Lesson 0xCC - Save Slots

> **Before you start:** [Lesson 0xCB - Key Binds](chapter-0xCB-key-binds.md)
>
> **Goal:** the player saves at any moment of a level into one of three slots and goes on from exactly there, even after switching the computer off. By the end you will be able to turn a whole game into bytes and back, notice every damaged file, and test that a loaded game has the same future as the original.
>
> **Files:** [`lessons/0xCC-save-slots/`](../lessons/0xCC-save-slots/)

Controls: `Escape` in a level opens the title menu, which now has "Load game" and "Save game". `Enter` on a slot loads or saves. The slots are the files `slot1.sav` to `slot3.sav`.

## What you need

- Lesson `0xCB` finished: the menu screens
- Lesson `0x9C`: a first save file with score, level and lives
- Hexadecimal numbers: `0x1F` is 1 x 16 + 15 = 31
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| byte | a number from 0 to 255, the smallest piece of a file; written with two hexadecimal digits |
| little-endian | the lowest byte of a number comes first |
| codec | code that turns values into bytes and bytes into values; short for coder and decoder |
| chunk | a named part of a file: name, size, content |
| checksum | a number calculated from all bytes, stored to notice damage |
| CRC-32 | a well-known checksum of 32 bits, used by PNG and ZIP |
| XOR | compares two bits: 1 when they differ, 0 when they are equal; written `^` in C |
| atomic | done completely or not at all, never half |
| to forge | to change a file on purpose and make it look correct |

## Numbers become bytes

A file is a row of bytes. An `int` has four. The number 305,419,896 is `0x12345678` in hexadecimal, and its four bytes are `12`, `34`, `56` and `78`. Which one goes first? We choose the lowest:

```text
0x12345678  ->  78 56 34 12
        -2  ->  FE FF FF FF
       1.0  ->  00 00 80 3F
```

This order is called little-endian. Most computers use it in memory, but not all. So we calculate each byte: `v >> 8` moves the number 8 bits to the right, and the next byte becomes the lowest. The file is then the same on every machine.

Why not write the whole `sim_t` with one `fwrite`? Three reasons: a struct may contain unused gaps between its fields, a later version of the program may order the fields differently, and most of it, 79,724 of 114,584 bytes, is the map, which we can load from its own file.

## One function for both directions

A save needs a writer and a reader. If they are two functions, they must name the same long list of fields in the same order.
The codec idea removes that danger. One function describes a record:

```c
codec_float(c, &p->z), codec_float(c, &p->vz);
```

When `c->writing` is true, the values go into the buffer. When it is false, they come out of it. There is one list of fields, so writer and reader cannot disagree.

The codec also knows the end of the buffer. A number that does not fit sets `ok` to false, and from then on nothing is transferred. We ask for `ok` once, at the end.

## The file

These are the parts of a real file from the test, made in level two:

| Place | Part | Content | Bytes |
| --- | --- | --- | --- |
| 0 | header | `KENG`, version 1, flags 0, 5 chunks | 12 |
| 12 | `PLYR` | the player now, and as they entered the level | 8 + 127 |
| 147 | `WRLD` | level, difficulty, time, random state, secrets, walking field | 8 + 8,336 |
| 8,491 | `SECT` | heights and movement of 64 sectors | 8 + 1,344 |
| 9,843 | `ENTS` | 320 things with 50 bytes each | 8 + 16,000 |
| 25,851 | `STAT` | counters of the level and the run | 8 + 60 |
| 25,919 | checksum | CRC-32 of everything before | 4 |

That makes 25,923 bytes. Each chunk starts with a name and its size, 8 bytes together. It begins like this:

```text
4b45 4e47 0100 0000 0500 0000 504c 5952  KENG........PLYR
7f00 0000 37c2 8541 2100 9441 0000 0000  ....7..A!..A....
```

`7f 00 00 00` is the size of `PLYR`: `0x7F` is 127. Names and sizes help the reader notice at once when it is in the wrong place.

## A checksum notices damage

A disk can flip a bit. CRC-32 mixes all bits of the file into one number of 32 bits. Here is the calculation for the single letter "A", which is `0x41`. Start with all bits set, mix in the letter with XOR, then do eight steps, one per bit. Each step moves the number one bit to the right. If the bit that falls out is 1, XOR the result with `EDB88320`:

```text
FFFFFFFF ^ 41      = FFFFFFBE
1  bit 0 falls out -> 7FFFFFDF
2  bit 1 falls out -> D2477CCF
3  bit 1 falls out -> 849B3D47
4  bit 1 falls out -> AFF51D83
5  bit 1 falls out -> BA420DE1
6  bit 1 falls out -> B09985D0
7  bit 0 falls out -> 584CC2E8
8  bit 0 falls out -> 2C266174
all bits turned    =  D3D99E8B
```

Step 2 in detail: `7FFFFFDF` ends in a 1. Moved right it is `3FFFFFEF`, and `3FFFFFEF ^ EDB88320` is `D2477CCF`. For more letters, the next one is mixed in and the eight steps repeat.

One changed bit gives a very different number. In one of our files we changed the lowest bit of the weapon, and the checksum went from `20A35154` to `24EB95D7`. CRC-32 notices every single wrong bit. For heavier damage the chance to miss it is about 1 in 4 billion.

A checksum protects against accidents, not against people. Whoever changes the file on purpose can calculate a new one. That is why sanity checks follow.

## The code

```text
src/
  codec.h, codec.c        <- new: numbers to bytes, CRC-32
  savegame.h, savegame.c  <- new: the KENG file
  game.c                  <- changed: load and save screens
tests/
  codec_test.c            <- new
  savegame_test.c         <- new
```

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

```c
// src/codec.h
#ifndef CODEC_H
#define CODEC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief A buffer that is either being filled or being read
 *
 * The same function describes a record for both directions, so the reader
 * can never disagree with the writer about the order of the fields.
 */
typedef struct {
  uint8_t *data; // Bytes.
  size_t size;   // Bytes that may be used.
  size_t pos;    // Next byte.
  bool writing;  // True stores values, false loads them.
  bool ok;       // False after the first step past the end.
} codec_t;

/**
 * @brief Transfer a 32-bit unsigned number
 *
 * @param c codec
 * @param v number, stored or replaced
 * @return none
 */
void codec_u32(codec_t *c, uint32_t *v);

/**
 * @brief Transfer a 16-bit unsigned number
 *
 * @param c codec
 * @param v number, stored or replaced
 * @return none
 */
void codec_u16(codec_t *c, uint16_t *v);

/**
 * @brief Transfer a signed number
 *
 * @param c codec
 * @param v number, stored or replaced
 * @return none
 */
void codec_int(codec_t *c, int *v);

/**
 * @brief Transfer a float, bit for bit, refusing infinite and undefined ones
 *
 * @param c codec
 * @param v number, stored or replaced
 * @return none
 */
void codec_float(codec_t *c, float *v);

/**
 * @brief Transfer a flag as one byte, 0 or 1
 *
 * @param c codec
 * @param v flag, stored or replaced
 * @return none
 */
void codec_bool(codec_t *c, bool *v);

/**
 * @brief Checksum used by PNG and ZIP
 *
 * @param data bytes
 * @param size number of bytes
 * @return CRC-32
 */
uint32_t codec_crc(const uint8_t *data, size_t size);

#endif // CODEC_H
```

```c
// src/codec.c
#include "codec.h"
#include <math.h>
#include <string.h>

/**
 * @brief Store or load the byte at the current position
 *
 * @param c codec with space left
 * @param out byte to store when writing
 * @return byte in the buffer afterwards
 */
static uint32_t one_byte(codec_t *c, uint8_t out) {
  if (c->writing)
    c->data[c->pos] = out;
  return c->data[c->pos];
}

/**
 * @brief Transfer a number of 1 to 4 bytes, lowest byte first
 *
 * @param c codec
 * @param v number, stored or replaced
 * @param bytes size in the file
 * @return none
 */
static void transfer(codec_t *c, uint32_t *v, size_t bytes) {
  uint32_t in = 0;
  c->ok = c->ok && bytes <= c->size - c->pos;
  for (size_t i = 0; c->ok && i < bytes; ++i, ++c->pos)
    in |= one_byte(c, (uint8_t)(*v >> (8 * i))) << (8 * i);
  *v = c->writing ? *v : in;
}

void codec_u32(codec_t *c, uint32_t *v) { transfer(c, v, 4); }

void codec_u16(codec_t *c, uint16_t *v) {
  uint32_t wide = *v;
  transfer(c, &wide, 2);
  *v = (uint16_t)wide;
}

void codec_int(codec_t *c, int *v) {
  uint32_t bits;
  memcpy(&bits, v, sizeof(bits));
  transfer(c, &bits, 4);
  memcpy(v, &bits, sizeof(bits));
}

void codec_float(codec_t *c, float *v) {
  uint32_t bits;
  memcpy(&bits, v, sizeof(bits));
  transfer(c, &bits, 4);
  memcpy(v, &bits, sizeof(bits));
  c->ok = c->ok && isfinite(*v);
}

void codec_bool(codec_t *c, bool *v) {
  uint32_t byte = *v;
  transfer(c, &byte, 1);
  *v = byte == 1;
  c->ok = c->ok && byte <= 1;
}

uint32_t codec_crc(const uint8_t *data, size_t size) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < size * 8; ++i) {
    crc ^= i % 8 == 0 ? data[i / 8] : 0u;
    crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}
```

```c
// src/savegame.h
#ifndef SAVEGAME_H
#define SAVEGAME_H

#include "flow.h"

// Version of the file format.
#define SAVE_VERSION 1
// Number of slots.
#define SAVE_SLOTS 3
// Largest file in bytes.
#define SAVE_MAX 65536

/**
 * @brief Write the whole game, keeping the old file if anything fails
 *
 * @param path file
 * @param f run
 * @param s simulation
 * @return true on success
 */
bool save_write(const char *path, const flow_t *f, const sim_t *s);

/**
 * @brief Read a game
 *
 * The level comes from its map file. Everything that moves comes from the
 * save. A missing, damaged or impossible file changes nothing.
 *
 * @param path file
 * @param f run, untouched on failure
 * @param s simulation, untouched on failure
 * @return true on success
 */
bool save_read(const char *path, flow_t *f, sim_t *s);

/**
 * @brief File name of a slot
 *
 * @param slot 0 to SAVE_SLOTS - 1
 * @return path, valid until the next call
 */
const char *save_path(int slot);

#endif // SAVEGAME_H
```

```c
// src/savegame.c
#include "savegame.h"
#include "codec.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Number of chunks in a file.
#define CHUNKS 5
// Fastest believable projectile in units per second.
#define SPEED_MAX 100.0f

/**
 * @brief Everything one file describes
 */
typedef struct {
  flow_t flow; // Run.
  sim_t sim;   // Level in play.
} game_t;

// Function that transfers the content of one chunk.
typedef void (*chunk_fn)(codec_t *c, game_t *g);

// Game while it is written or read.
static game_t work;
// File content.
static uint8_t bytes[SAVE_MAX];

/**
 * @brief Transfer weapons, ammunition and keys
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_belongings(codec_t *c, player_t *p) {
  codec_int(c, &p->weapon);
  for (int i = 0; i < WEAPON_COUNT; ++i)
    codec_bool(c, &p->owned[i]);
  for (int i = 0; i < 3; ++i)
    codec_int(c, &p->ammo[i]), codec_bool(c, &p->keys[i]);
}

/**
 * @brief Transfer a player
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_player(codec_t *c, player_t *p) {
  codec_float(c, &p->pos.x), codec_float(c, &p->pos.y), codec_float(c, &p->z);
  codec_float(c, &p->vz), codec_float(c, &p->yaw), codec_float(c, &p->pitch);
  codec_float(c, &p->health.hp), codec_float(c, &p->health.armor);
  codec_float(c, &p->health.absorb), codec_float(c, &p->cooldown);
  io_belongings(c, p);
}

/**
 * @brief Transfer counters
 *
 * @param c codec
 * @param t counters
 * @return none
 */
static void io_tally(codec_t *c, tally_t *t) {
  codec_int(c, &t->kills), codec_int(c, &t->enemies);
  codec_int(c, &t->items), codec_int(c, &t->item_total);
  codec_int(c, &t->secrets), codec_int(c, &t->secret_total);
  codec_int(c, &t->score);
}

/**
 * @brief PLYR: the player now and the player carried into the level
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_plyr(codec_t *c, game_t *g) {
  io_player(c, &g->sim.player);
  codec_bool(c, &g->flow.carrying);
  io_player(c, &g->flow.carry);
}

/**
 * @brief Transfer the walking field, so enemies keep their way
 *
 * Steps are stored plus one, which turns "no way" from -1 into 0.
 *
 * @param c codec
 * @param f field
 * @return none
 */
static void io_nav(codec_t *c, field_t *f) {
  for (int i = 0; i < PATH_MAX; ++i) {
    uint16_t steps = (uint16_t)(f->dist[i] + 1);
    codec_u16(c, &steps);
    f->dist[i] = (int)steps - 1;
  }
}

/**
 * @brief WRLD: level, difficulty, time, chance and found secrets
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_wrld(codec_t *c, game_t *g) {
  codec_int(c, &g->flow.level), codec_int(c, &g->flow.skill);
  codec_int(c, &g->sim.tick);
  codec_u32(c, &g->sim.rng.state);
  for (int i = 0; i < LINEDEF_MAX; ++i)
    codec_bool(c, &g->sim.found[i]);
  io_nav(c, &g->sim.nav);
}

/**
 * @brief Transfer the movement of one sector
 *
 * @param c codec
 * @param m mover
 * @return none
 */
static void io_mover(codec_t *c, mover_t *m) {
  int state = (int)m->state;
  codec_int(c, &state), m->state = (move_t)state;
  codec_bool(c, &m->lift);
  codec_float(c, &m->goal), codec_float(c, &m->wait);
}

/**
 * @brief SECT: heights and movement of every sector
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_sect(codec_t *c, game_t *g) {
  for (int i = 0; i < DEF_MAX; ++i) {
    codec_float(c, &g->sim.level.live[i].floor);
    codec_float(c, &g->sim.level.live[i].ceil);
    io_mover(c, &g->sim.level.movers[i]);
  }
}

/**
 * @brief Transfer a direction or speed
 *
 * @param c codec
 * @param v vector
 * @return none
 */
static void io_vector(codec_t *c, Vector3 *v) {
  codec_float(c, &v->x), codec_float(c, &v->y), codec_float(c, &v->z);
}

/**
 * @brief Transfer one enemy, item or projectile
 *
 * @param c codec
 * @param e thing
 * @return none
 */
static void io_ent(codec_t *c, ent_t *e) {
  int kind = (int)e->kind;
  codec_int(c, &kind), e->kind = (kind_t)kind;
  codec_float(c, &e->pos.x), codec_float(c, &e->pos.y), codec_float(c, &e->z);
  io_vector(c, &e->vel), codec_float(c, &e->hp), codec_float(c, &e->damage);
  codec_float(c, &e->timer), codec_float(c, &e->wind), codec_float(c, &e->hurt);
  codec_bool(c, &e->awake), codec_bool(c, &e->dead);
}

/**
 * @brief ENTS: every enemy, item and projectile
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_ents(codec_t *c, game_t *g) {
  for (int i = 0; i < ENT_MAX; ++i)
    io_ent(c, &g->sim.ents[i]);
}

/**
 * @brief STAT: level counters and totals of the run
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_stat(codec_t *c, game_t *g) {
  io_tally(c, &g->sim.tally);
  io_tally(c, &g->flow.total);
  codec_int(c, &g->flow.ticks);
}

// Chunk names and their functions, in file order.
static const char NAMES[CHUNKS][5] = {"PLYR", "WRLD", "SECT", "ENTS", "STAT"};
static const chunk_fn FUNCS[CHUNKS] = {io_plyr, io_wrld, io_sect, io_ents,
                                       io_stat};

/**
 * @brief Transfer four letters and check them when reading
 *
 * @param c codec
 * @param name expected letters
 * @return none
 */
static void io_name(codec_t *c, const char *name) {
  uint32_t want = 0;
  for (int i = 0; i < 4; ++i)
    want |= (uint32_t)(unsigned char)name[i] << (8 * i);
  uint32_t got = want;
  codec_u32(c, &got);
  c->ok = c->ok && got == want;
}

/**
 * @brief Transfer the header: magic, version, flags and chunk count
 *
 * @param c codec
 * @return none
 */
static void io_header(codec_t *c) {
  uint16_t version = SAVE_VERSION, flags = 0;
  uint32_t count = CHUNKS;
  io_name(c, "KENG");
  codec_u16(c, &version), codec_u16(c, &flags), codec_u32(c, &count);
  c->ok = c->ok && version == SAVE_VERSION && count == CHUNKS;
}

/**
 * @brief Fill in the size of a chunk, or compare it when reading
 *
 * @param c codec after the content
 * @param mark codec at the size field
 * @param size size found in the file, used when reading
 * @return none
 */
static void close_chunk(codec_t *c, codec_t *mark, uint32_t size) {
  uint32_t used = (uint32_t)(c->pos - mark->pos - 4);
  if (c->writing)
    codec_u32(mark, &used);
  else
    c->ok = c->ok && used == size;
}

/**
 * @brief Transfer one chunk: name, size and content
 *
 * The size is written as 0 first and filled in when the content is known.
 *
 * @param c codec
 * @param g game
 * @param i chunk number
 * @return none
 */
static void io_chunk(codec_t *c, game_t *g, int i) {
  io_name(c, NAMES[i]);
  codec_t mark = *c;
  uint32_t size = 0;
  codec_u32(c, &size), FUNCS[i](c, g);
  close_chunk(c, &mark, size);
}

/**
 * @brief Transfer a whole file without its checksum
 *
 * @param g game
 * @param size bytes that may be used
 * @param writing direction
 * @return bytes used, 0 on failure
 */
static size_t io_game(game_t *g, size_t size, bool writing) {
  codec_t c = {bytes, size, 0, writing, true};
  io_header(&c);
  for (int i = 0; i < CHUNKS; ++i)
    io_chunk(&c, g, i);
  return c.ok ? c.pos : 0;
}

/**
 * @brief Write the buffer to a new file and put it in place of the old one
 *
 * @param path file
 * @param size bytes to write
 * @return true on success
 */
static bool store(const char *path, size_t size) {
  const char *temp = TextFormat("%s.tmp", path);
  FILE *f = fopen(temp, "wb");
  if (f == NULL)
    return false;
  bool ok = fwrite(bytes, 1, size, f) == size;
  return fclose(f) == 0 && ok && rename(temp, path) == 0;
}

bool save_write(const char *path, const flow_t *f, const sim_t *s) {
  work.flow = *f, work.sim = *s;
  size_t n = io_game(&work, SAVE_MAX - 4, true);
  codec_t end = {bytes, SAVE_MAX, n, true, n > 0};
  uint32_t crc = codec_crc(bytes, n);
  codec_u32(&end, &crc);
  return end.ok && store(path, end.pos);
}

/**
 * @brief Read a file into the buffer
 *
 * @param path file
 * @return bytes read, 0 when missing
 */
static size_t slurp(const char *path) {
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return 0;
  size_t n = fread(bytes, 1, SAVE_MAX, f);
  return fclose(f) == 0 ? n : 0;
}

/**
 * @brief Read a file and check its checksum
 *
 * @param path file
 * @return bytes before the checksum, 0 when missing or damaged
 */
static size_t fetch(const char *path) {
  size_t n = slurp(path);
  codec_t end = {bytes, n, n - 4, false, n > 4};
  uint32_t crc = 0;
  codec_u32(&end, &crc);
  return end.ok && crc == codec_crc(bytes, n - 4) ? n - 4 : 0;
}

/**
 * @brief Whether a player can exist
 *
 * @param p player
 * @return false for numbers that would index outside a table
 */
static bool sane_player(const player_t *p) {
  bool ok = p->weapon >= 0 && p->weapon < WEAPON_COUNT;
  for (int i = 0; i < AMMO_COUNT; ++i)
    ok = ok && p->ammo[i] >= 0 && p->ammo[i] <= AMMO_MAX[i];
  return ok && p->health.hp >= 0.0f && p->health.hp <= HEALTH_MAX &&
         p->health.armor >= 0.0f && p->health.armor <= ARMOR_MAX;
}

/**
 * @brief Whether a point lies on the map
 *
 * @param m map
 * @param p point
 * @return true inside
 */
static bool on_map(const tiled_map_t *m, Vector2 p) {
  return p.x >= 0.0f && p.y >= 0.0f && p.x < (float)m->width &&
         p.y < (float)m->height;
}

/**
 * @brief Whether one thing can exist
 *
 * @param m map
 * @param e thing
 * @return false for unknown kinds, places off the map and absurd speeds
 */
static bool sane_ent(const tiled_map_t *m, const ent_t *e) {
  return e->kind >= K_NONE && e->kind < K_COUNT && on_map(m, e->pos) &&
         fabsf(e->vel.x) <= SPEED_MAX && fabsf(e->vel.y) <= SPEED_MAX &&
         fabsf(e->vel.z) <= SPEED_MAX;
}

/**
 * @brief Whether every thing in the level can exist
 *
 * @param s simulation
 * @return true when all are fine
 */
static bool sane_ents(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (!sane_ent(&s->level.map, e))
      return false;
  return true;
}

/**
 * @brief Whether every sector moves in a known way
 *
 * @param l level
 * @return true when all are fine
 */
static bool sane_movers(const level_t *l) {
  for (int i = 0; i < DEF_MAX; ++i)
    if (l->movers[i].state < MOVE_NONE || l->movers[i].state > MOVE_BACK)
      return false;
  return true;
}

/**
 * @brief Whether a decoded game can be played
 *
 * @param g game
 * @return true when nothing is impossible
 */
static bool sane(const game_t *g) {
  return sane_player(&g->sim.player) && sane_ents(&g->sim) &&
         (!g->flow.carrying || sane_player(&g->flow.carry)) &&
         on_map(&g->sim.level.map, g->sim.player.pos) &&
         sane_movers(&g->sim.level) && g->sim.tick >= 0;
}

/**
 * @brief Decode the buffer into the work game
 *
 * The first pass finds the level number, then the map is loaded, and the
 * second pass puts everything that moves into it.
 *
 * @param n bytes before the checksum
 * @return true when the game can be played
 */
static bool decode(size_t n) {
  memset(&work, 0, sizeof(work));
  if (io_game(&work, n, false) != n || !flow_enter(&work.flow, &work.sim))
    return false;
  return io_game(&work, n, false) == n && sane(&work);
}

bool save_read(const char *path, flow_t *f, sim_t *s) {
  size_t n = fetch(path);
  if (n == 0 || !decode(n))
    return false;
  *f = work.flow, *s = work.sim;
  return true;
}

const char *save_path(int slot) {
  static char path[32];
  snprintf(path, sizeof(path), "slot%d.sav", slot + 1);
  return path;
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "binds.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "savegame.h"
#include "settings.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Difficulty: 0 easy, 1 normal, 2 hard.
#define SKILL 1
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

/**
 * @brief Screens
 */
typedef enum {
  ON_TITLE,   // First menu.
  ON_LOAD,    // Slots to load.
  ON_SAVE,    // Slots to save.
  ON_OPTIONS, // Options.
  ON_KEYS,    // Keys.
  ON_INTRO,   // Story.
  ON_PLAY,    // The game.
  ON_TALLY,   // Results of a level.
  ON_DEAD,    // The player lost.
  ON_END,     // Results of the run.
  ON_COUNT,   // Number of screens.
} screen_t;

// Rows of the title menu.
enum { ROW_NEW, ROW_LOAD, ROW_SAVE, ROW_OPTIONS, ROW_QUIT, TITLE_ROWS };
// Texts of these rows.
static const char *const TITLE_TEXT[TITLE_ROWS] = {
    "New game", "Load game", "Save game", "Options", "Quit"};

// Screens these rows open.
static const screen_t TITLE_TO[TITLE_ROWS] = {ON_INTRO, ON_LOAD, ON_SAVE,
                                              ON_OPTIONS, ON_TITLE};

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Current screen.
static screen_t screen;
// Current row of a menu.
static int pick;
// True while a level waits behind the menus.
static bool playing;
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// True while the keys screen waits for a key.
static bool waiting;
// Story.
static intro_t intro;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// False after the player chose to quit.
static bool running;
// Line below the menus.
static const char *note = "";

/**
 * @brief Go to a screen and pick its first row
 *
 * @param to screen
 * @return none
 */
static void open_screen(screen_t to) { screen = to, pick = 0, note = ""; }

/**
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
  if (IsWindowFullscreen() != (settings.value[OPT_FULLSCREEN] == 1))
    ToggleFullscreen();
  settings_save(&settings, SETTINGS_FILE);
}

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim);
  open_screen(ON_PLAY), playing = true;
}

/**
 * @brief Load the current level of the run and play it
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  running = flow_enter(&flow, &sim);
  resume();
}

/**
 * @brief Start a new run with the story
 *
 * @param none
 * @return none
 */
static void new_game(void) {
  flow_new(&flow, SKILL), intro = (intro_t){0};
  open_screen(ON_INTRO), playing = false;
}

/**
 * @brief Whether a menu key went down on this frame, with a click
 *
 * @param key raylib key
 * @return 1 or 0
 */
static int pressed(int key) {
  bool down = IsKeyPressed(key);
  if (down)
    audio_click();
  return down;
}

/**
 * @brief Move the pick with the up and down keys
 *
 * @param count rows of the menu
 * @return none
 */
static void move_pick(int count) {
  int step = pressed(KEY_DOWN) - pressed(KEY_UP);
  pick = menu_move(pick, count, step);
  note = step != 0 ? "" : note;
}

/**
 * @brief Do what the picked row of the title menu says
 *
 * @param none
 * @return none
 */
static void choose_title(void) {
  int row = pick;
  running = row != ROW_QUIT;
  if (row == ROW_NEW)
    new_game();
  else if (row != ROW_SAVE || playing)
    open_screen(TITLE_TO[row]);
}

/**
 * @brief Update the title menu, where Escape goes back to a waiting level
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  move_pick(TITLE_ROWS);
  if (pressed(KEY_ENTER))
    choose_title();
  else if (pressed(KEY_ESCAPE) && playing)
    resume();
}

/**
 * @brief Load the picked slot and play it
 *
 * @param none
 * @return none
 */
static void load_slot(void) {
  if (save_read(save_path(pick), &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Save to the picked slot
 *
 * @param none
 * @return none
 */
static void save_slot(void) {
  bool ok = save_write(save_path(pick), &flow, &sim);
  note = ok ? "Saved" : "Not saved!";
}

/**
 * @brief Update the slots to load or to save
 *
 * @param none
 * @return none
 */
static void update_slots(void) {
  move_pick(SAVE_SLOTS);
  if (pressed(KEY_ENTER))
    screen == ON_SAVE ? save_slot() : load_slot();
  else if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
}

/**
 * @brief Change the picked option with the left and right keys
 *
 * @param none
 * @return none
 */
static void change_option(void) {
  int step = pressed(KEY_RIGHT) - pressed(KEY_LEFT);
  if (step != 0)
    settings_change(&settings, (option_t)pick, step), apply_settings();
}

/**
 * @brief Do what the picked row of the options says
 *
 * @param none
 * @return none
 */
static void use_option(void) {
  if (pick < OPT_COUNT)
    change_option();
  else if (pressed(KEY_ENTER))
    open_screen(ON_KEYS);
}

/**
 * @brief Update the options
 *
 * @param none
 * @return none
 */
static void update_options(void) {
  move_pick(OPT_COUNT + 1);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
  else
    use_option();
}

/**
 * @brief Give the picked action the next key that goes down
 *
 * @param none
 * @return none
 */
static void update_binding(void) {
  int key = GetKeyPressed();
  if (key == 0)
    return;
  if (key != KEY_ESCAPE)
    binds_set(&binds, (action_t)pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update the keys screen
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  move_pick(ACT_COUNT);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_OPTIONS);
  else
    waiting = pressed(KEY_ENTER);
}

/**
 * @brief Update the keys screen, or wait for the new key
 *
 * @param none
 * @return none
 */
static void update_binds(void) { waiting ? update_binding() : update_keys(); }

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = binds_read(&binds, settings.value[OPT_SENSITIVITY], GetFrameTime());
  c.turn += pending.turn, c.tilt += pending.tilt;
  c.use = c.use || pending.use;
  c.weapon = c.weapon != 0 ? c.weapon : pending.weapon;
  pending = c;
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending);
  audio_events(sim.events, sim.player.weapon);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Open the results when the level is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_PLAYING)
    return;
  playing = false, screen = ON_DEAD;
  if (sim.status == SIM_DONE)
    screen = flow_finish(&flow, &sim) ? ON_TALLY : ON_END;
}

/**
 * @brief Update the running game
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  if (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())
    open_screen(ON_TITLE);
  check_end();
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  bool next = IsKeyPressed(KEY_ENTER);
  if (screen == ON_INTRO)
    next = intro_tick(&intro, next, GetFrameTime());
  if (next)
    screen == ON_END ? open_screen(ON_TITLE) : enter_level();
}

// Function that updates or draws one screen.
typedef void (*screen_fn)(void);

// What updates every screen.
static const screen_fn UPDATE[ON_COUNT] = {
    [ON_TITLE] = update_title, [ON_LOAD] = update_slots,
    [ON_SAVE] = update_slots,  [ON_OPTIONS] = update_options,
    [ON_KEYS] = update_binds,  [ON_INTRO] = update_pages,
    [ON_PLAY] = update_play,   [ON_TALLY] = update_pages,
    [ON_DEAD] = update_pages,  [ON_END] = update_pages};

/**
 * @brief Draw the title menu
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  menu_title("kENGINE");
  for (int i = 0; i < TITLE_ROWS; ++i)
    menu_row(i, TITLE_TEXT[i], "", i == pick);
}

/**
 * @brief Draw the slots
 *
 * @param none
 * @return none
 */
static void draw_slots(void) {
  menu_title(screen == ON_SAVE ? "Save game" : "Load game");
  for (int i = 0; i < SAVE_SLOTS; ++i)
    menu_row(i, TextFormat("Slot %d", i + 1), "", i == pick);
  menu_note(0.92f, note);
}

/**
 * @brief Text on the right side of an option
 *
 * @param row option number
 * @return value, the view in degrees
 */
static const char *option_value(int row) {
  return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
}

/**
 * @brief Draw the options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  menu_title("Options");
  for (int i = 0; i < OPT_COUNT; ++i)
    menu_row(i, OPTIONS[i].name, option_value(i), i == pick);
  menu_row(OPT_COUNT, "keys", "", pick == OPT_COUNT);
}

/**
 * @brief Text on the right side of an action
 *
 * @param row action number
 * @return name of its key
 */
static const char *key_value(int row) {
  bool wanted = waiting && row == pick;
  return wanted ? "press a key" : binds_key(binds.key[row]);
}

/**
 * @brief Draw the keys
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  menu_title("Keys");
  for (int i = 0; i < ACT_COUNT; ++i)
    menu_row(i, binds_action((action_t)i), key_value(i), i == pick);
}

/**
 * @brief Large text of the results
 *
 * @param none
 * @return text
 */
static const char *headline(void) {
  if (screen == ON_DEAD)
    return "You died";
  if (screen == ON_END)
    return "The keep is dark again";
  return CAMPAIGN[flow.level - 1].name;
}

/**
 * @brief Draw the results in two lines
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  const tally_t *t = screen == ON_END ? &flow.total : &sim.tally;
  menu_title(headline());
  menu_note(0.45f, TextFormat("Kills: %d of %d", t->kills, t->enemies));
  menu_note(0.9f, "Enter");
}

/**
 * @brief Draw the story
 *
 * @param none
 * @return none
 */
static void draw_intro(void) { intro_draw(&intro); }

/**
 * @brief Draw no menu, for the running game
 *
 * @param none
 * @return none
 */
static void draw_nothing(void) {}

// What draws every screen over the level.
static const screen_fn DRAW[ON_COUNT] = {
    [ON_TITLE] = draw_title,  [ON_LOAD] = draw_slots,
    [ON_SAVE] = draw_slots,   [ON_OPTIONS] = draw_options,
    [ON_KEYS] = draw_keys,    [ON_INTRO] = draw_intro,
    [ON_PLAY] = draw_nothing, [ON_TALLY] = draw_page,
    [ON_DEAD] = draw_page,    [ON_END] = draw_page};

/**
 * @brief Draw the level, also behind the menus
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = screen == ON_PLAY ? ticker_alpha(&ticker) : 1.0f;
  if (playing || screen == ON_DEAD)
    view_draw(&sim, view_camera(&sim, last_eye, alpha, angle));
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_game();
  DRAW[screen]();
  EndDrawing();
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = screen == ON_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Read the options and keys, or use the start values
 *
 * @param none
 * @return none
 */
static void load_options(void) {
  settings_reset(&settings), settings_load(&settings, SETTINGS_FILE);
  binds_reset(&binds), binds_load(&binds, KEYS_FILE);
  apply_settings();
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, "kENGINE"), SetExitKey(KEY_NULL);
  bool ok = audio_load();
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  return load_options(), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload(), audio_unload();
  CloseWindow();
}

int game_run(void) {
  bool ok = running = start();
  open_screen(ON_TITLE);
  while (running && !WindowShouldClose())
    UPDATE[screen](), update_cursor(), draw();
  stop();
  return ok ? 0 : 1;
}
```

## Build and run

```sh
make        # builds kengine
make run    # starts it
make test   # runs the tests, no window
```

Save in the middle of a fight. Close the program, start it, load the slot. Even the luck is the same, because the state of the random numbers is in the file.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### codec.c

- `one_byte` stores a byte when writing. In both directions it returns the byte that is in the buffer now.
- `transfer` first checks the space: 4 bytes at position 4 of a 6-byte buffer do not fit, so `ok` becomes false. The loop takes byte 0, 1, 2, 3 and puts them back at their places: `78 | 56 << 8 | 34 << 16 | 12 << 24` is `0x12345678`.
- `codec_u32`, `codec_u16` and `codec_int` call it with 4, 2 and 4 bytes. `memcpy` copies the bits of a signed number without changing them.
- `codec_float` does the same with the bits of a float and refuses "infinite" and "not a number".
- `codec_bool` uses one byte and refuses all but 0 and 1. It looks at the old value even when reading, so give the flag one first.
- `codec_crc` is the calculation from above. `i` counts bits. At every eighth bit a new byte is mixed in. `0u - (crc & 1u)` is all ones when the lowest bit is 1, and zero when it is 0. So the `&` keeps `EDB88320` or nothing, without an `if`.

### savegame.c, describing the game

- `game_t` joins run and level. `work` is one such game, used while writing and reading. `bytes` is the file in memory.
- `io_belongings`, `io_player` and `io_tally` name the fields of a player and of the counters.
- `io_plyr` transfers two players: the current one and the one carried into the level, for "try again".
- `io_nav` stores the walking field: the steps from every cell to the player. "No way" is -1, and adding 1 makes it fit into an unsigned number.
- `io_wrld`, `io_mover`, `io_sect`, `io_vector`, `io_ent`, `io_ents` and `io_stat` describe the rest. `NAMES` and `FUNCS` list the chunks in file order.

### savegame.c, the frame around it

- `io_name` writes four letters, or reads four and compares.
- `io_header` does the same with version and chunk count. A file of version 2 is refused, because we cannot know what it means.
- `io_chunk` writes a name, a size of 0 as a place holder, and the content. `mark` is a copy of the codec that still points at the size. `close_chunk` uses it to fill in the true size. When reading, it compares the size with what was used.
- `io_game` transfers header and chunks and returns the bytes used, or 0.
- `store` writes to `slot1.sav.tmp` and then renames it to `slot1.sav`. See below.
- `save_write` copies the game, encodes it, adds the checksum and stores it.

### savegame.c, reading

- `slurp` reads the file. `fetch` compares the last four bytes with a new checksum.
- `decode` reads the buffer twice. The first pass finds out which level it is. Then `flow_enter` loads that map, which resets everything else. The second pass puts the saved values into it.
- `sane_player`, `sane_movers` and `on_map` look for the impossible: weapon 99 of 4, more ammunition than fits, a place off the map. Such numbers would later read past the end of a table. `sane` asks them all.
- `sane_ent` checks one thing: a known kind, a place on the map, and at most 100 units per second along each axis. Why a speed limit? A shot's way is tested in pieces of 0.05 units. At 100 units per second one step is 1.67 units, 34 pieces. At a speed such as 10^30 the pieces never end, and the game would hang. `sane_ents` asks for all 320.
- `save_read` copies the result to the caller only when everything was right. Until then it works in `work`. So a bad file changes nothing.
- `save_path` makes the file name from the slot number.

### game.c, what is new

- `TITLE_TO` lists the screen each row opens. `choose_title` follows it. "Save game" does nothing when no level waits.
- `load_slot` plays the slot or writes a note. `save_slot` notes success or failure. `update_slots` and `draw_slots` serve both screens.
- `move_pick` clears the note when the pick moves.

## Under the hood

### The old file survives

Imagine writing over `slot1.sav` when the power fails. The old game is gone and the new one is half written. So `store` never touches the old file. It writes a second one and renames it at the end. On macOS and Linux a rename is atomic: at every moment the name belongs to the complete old file or to the complete new one. On Windows `rename` refuses when the new name exists already, so a Windows version needs another call there. We have not tested on Windows.

### The bug that showed up after 343 steps

The first version of this file passed every simple test. Then we let a bot play the original and the loaded game side by side. For 343 steps, almost six seconds, both were equal. In step 344 they were not.

The missing piece was the walking field. Enemies follow it to the player, and it is calculated again only every 15 steps. We had not saved it, because "it can be calculated". But a loaded game started with the field of the starting point, and 358 cells were different. We measured what followed. After the first step, one soldier stood 0.001 units away from his double. The field was corrected at the next update, but the soldier's place was not. The difference grew quietly, until in step 344 the bot walked a different way because of it. The field now takes 8,192 bytes, almost a third of the file, and the drift is gone.

The lesson: saved state is everything the next step reads, not everything you can see.

## Testing

`make test` prints:

```text
codec: byte order, limits, CRC-32 check value CBF43926: ok
savegame: 1800 steps after loading are the same
savegame: 25923 bytes, damaged and forged files refused: ok
```

`CBF43926` is the published CRC-32 of the text "123456789".

- **Same future:** a bot finishes level one and plays 900 steps of level two. We save, load, and let two bots play both games for 1,800 steps. After every step position, health and random state must be equal. At the end both are saved again, and the two files are equal byte for byte.
- **Damage:** one wrong bit in every seventh byte, many shorter lengths, one byte too many. Each file is refused, and run and level are unchanged. Once we also ran it with all 25,923 bytes and all 25,923 shorter lengths. None got through. That takes 16 seconds, so the normal test only samples.
- **Forged:** weapon 99, weapon -1, version 2, a wrong name and a fireball at 1,000 units per second, each with a correct new checksum. All are refused. A possible weapon and a fireball at 100 are accepted, which proves that the test forges correctly.
- **Old file:** three saves that must fail leave it as it was.

Broken on purpose, each version was caught: no walking field ("only 343 steps were the same"), no checksum test, no sanity checks, no speed limit, copying before checking, and writing without the temporary file.

## Common mistakes

- **Saving what you see.** Timers, random state and the walking field are invisible and equally important.
- **Loading straight into the running game.** A bad file has then already destroyed it.
- **Trusting the checksum.** It says "unchanged since writing", not "possible".
## Checkpoint

You are done when

- a loaded game stands where you saved it,
- an empty slot shows a note and the game goes on,
- `make test` prints the three lines.
## Exercises

1. Write the bytes of 1,000 as a 32-bit number.
2. Change one byte of `slot1.sav` with a hex editor. What does the menu say, and which function decides it?
3. You add the field `stamina` to the player. What must change?
## Answers

1. 1,000 is `0x3E8`, so `E8 03 00 00`.
2. "This slot is empty or damaged". `fetch` finds that the checksums differ.
3. One `codec_float` in `io_player` serves both directions. `SAVE_VERSION` becomes 2, because old files are shorter, and `sane_player` should check the limits. The test's place of the weapon moves by 4 bytes.
## What you learned

- Calculated bytes are the same on every computer.
- One function for both directions keeps writer and reader equal.
- A checksum finds accidents, sanity checks find the impossible.
- A temporary file and a rename protect the old save.
- Comparing two futures finds state that nobody thought of.

## Next

A finished level still shows only two lines. The next lesson counts everything: [0xCD - End Screen](chapter-0xCD-end-screen.md).
