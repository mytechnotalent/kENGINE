# Lesson 0x1C - LMMS Basics

> **Before you start:** [Lesson 0x1B - Tiled Basics](chapter-0x1B-tiled-basics.md)
>
> **Goal:** learn the audio tool and connect it to the game. Make a sound in LMMS, understand the WAV file it exports, and build the C code that reads WAV bytes, plays them through raylib and draws the waveform.
>
> **Files:** [`lessons/0x1C-lmms-basics/`](../lessons/0x1C-lmms-basics/)

Controls: `R` goes to the next note and regenerates the clip, `Space` plays it, `Esc` exits.

This lesson is half tool, half code. The tool part covers LMMS and the WAV format; the code part is a tested WAV reader and writer plus a waveform viewer.

## What you need

- Lesson `0x1B` finished
- LMMS for the workflow (the code runs without it)
- `clang-format` for the format check

## What LMMS is

LMMS is a free digital audio workstation - a program for making sound on a computer. Its main pieces:

- **Instruments:** synthesizers and samplers you play with notes.
- **Song editor:** a timeline where patterns are arranged.
- **Piano roll / pattern editor:** where individual notes are drawn.
- **Mixer:** channels with volume and effects.
- **FX:** reverb, delay, distortion, filters, compressors.

For sound effects you need less than for music:

1. Pick an instrument (for example a simple sine or square synth).
2. Draw one short note in the pattern editor.
3. Shape the **envelope** - quick attack, short decay - so it sounds like a shot, a pickup or a door.
4. Add an effect or two (a little delay, a filter sweep).
5. Export as OGG or WAV.

```
short click:   attack 1 ms, decay 60 ms
door:          slow attack, long decay, low pitch
pickup:        two rising notes
```

For the game, OGG is the shipping format - small files, and raylib loads them directly with `LoadSound`. WAV is uncompressed and huge, but it is the format you can *parse yourself*, which is what the rest of this lesson does. LMMS exports both, so the same sound serves both purposes.

Where files go: the LMMS project (`.mmpz`) in `assets/sfx/src`, the exported `.ogg` in `assets/sfx`. Keep the project - it is the editable source, like `.aseprite` for art.

## What a WAV file is

A WAV file is a **RIFF** container - a tagged, chunked binary format shared with AVI and WebP (originally from Electronic Arts' IFF). The layout:

```
"RIFF"  u32 size  "WAVE"
  "fmt " u32 size  <format fields>
  "data"  u32 size  <PCM bytes>
  [other chunks...]
```

Every chunk is: a four-byte id, a four-byte little-endian size, then that many bytes. If the size is odd, one padding byte follows so the next chunk starts on an even offset.

The `fmt ` chunk (note the space) for plain PCM holds:

| Offset | Size | Field | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | audio format | 1 = PCM |
| 2 | 2 | channels | 1 mono, 2 stereo |
| 4 | 4 | sample rate | 44100 frames per second |
| 8 | 4 | byte rate | rate * block align |
| 12 | 2 | block align | channels * bits / 8 |
| 14 | 2 | bits per sample | 8 or 16 |

The `data` chunk is the actual sound: samples back to back.

- **8-bit** samples are unsigned bytes (0-255), centered at 128.
- **16-bit** samples are signed, little-endian (low byte first), -32768 to 32767.
- **Stereo** interleaves channels: left, right, left, right.
- One **frame** is one sample per channel. A one-second mono 44.1 kHz clip has 44,100 frames and 88,200 bytes of 16-bit data.

A canonical 44-byte mono 16-bit header:

```
offset  bytes            meaning
0       "RIFF"           chunk id
4       36 + data size   size of the rest
8       "WAVE"           form type
12      "fmt "           format chunk
16      16               its size
20      01 00            PCM
22      01 00            mono
24      44 AC 00 00      44100
28      88 58 01 00      byte rate (88200)
32      02 00            block align
34      10 00            16 bits
36      "data"           data chunk
40      data size        PCM bytes
44      <samples>        little-endian signed pairs
```

This is exactly the kind of format reverse engineers read by hand - and now we write the parser.

## The C side

The `wav` module has five functions:

- `wav_parse(wav_t*, bytes, size)` - validate and decode a byte buffer (pure, testable).
- `wav_load(wav_t*, path)` - read a file and parse it.
- `wav_write(path, samples, frames, rate)` - write mono 16-bit PCM.
- `wav_free(wav_t*)` - release the copied PCM.
- `wav_sample(wav_t*, frame)` - one frame as a float in `[-1, 1]`, for drawing.

The demo generates a decaying sine, writes it as `loop.wav`, loads it back through the parser, plays it with raylib and draws its waveform.

## New words

| Word | Meaning |
| --- | --- |
| DAW | digital audio workstation |
| instrument | a sound generator played by notes |
| envelope | how a sound's volume changes over time |
| mixer | combines channels with volume and effects |
| export | rendering a project to an audio file |
| RIFF | tagged chunk container used by WAV |
| chunk | id, size and payload |
| PCM | raw sample values |
| header | the metadata before the samples |
| frame | one sample per channel |
| interleaved | channels alternating sample by sample |
| waveform | the shape of samples over time |

## The code

```
src/
  main.c      <- entry point
  game.c      <- generate, save, load, play, draw
  game.h
  wav.c       <- WAV reader and writer
  wav.h
  textfile.c  <- file reading, reused from 0x12
  textfile.h
tests/
  wav_test.c  <- roundtrip, bad magic, truncation, bounds, missing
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
// src/wav.h
#ifndef WAV_H
#define WAV_H

#include <stdbool.h>

// Maximum file size in bytes.
#define WAV_MAX (1 << 20)

/**
 * @brief A decoded PCM WAV file
 */
typedef struct {
  unsigned char *data; // PCM bytes, owned by this struct.
  int size;            // Bytes in data.
  int rate;            // Samples per second.
  int channels;        // 1 mono, 2 stereo.
  int bits;            // 8 or 16.
  int frames;          // Sample frames.
} wav_t;

/**
 * @brief Parse WAV bytes, copying the PCM data
 *
 * @param w output
 * @param bytes file bytes
 * @param size byte count
 * @return true on success
 */
bool wav_parse(wav_t *w, const unsigned char *bytes, int size);

/**
 * @brief Read and parse a WAV file
 *
 * @param w output
 * @param path file path
 * @return true on success
 */
bool wav_load(wav_t *w, const char *path);

/**
 * @brief Write mono 16-bit PCM as a WAV file
 *
 * @param path file path
 * @param samples signed 16-bit samples
 * @param frames sample count
 * @param rate samples per second
 * @return true on success
 */
bool wav_write(const char *path, const short *samples, int frames, int rate);

/**
 * @brief Release the PCM data
 *
 * @param w wav
 * @return none
 */
void wav_free(wav_t *w);

/**
 * @brief One sample as a float in [-1, 1]
 *
 * @param w wav
 * @param frame frame index
 * @return left-channel value, 0 when out of range
 */
float wav_sample(const wav_t *w, int frame);

#endif // WAV_H
```

```c
// src/wav.c
#include "wav.h"
#include "textfile.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Buffer for the last loaded file.
static unsigned char bytes[WAV_MAX];

/**
 * @brief Read a little-endian 32-bit value
 *
 * @param p bytes
 * @return value
 */
static uint32_t rd32(const unsigned char *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
         ((uint32_t)p[3] << 24);
}

/**
 * @brief Read a little-endian 16-bit value
 *
 * @param p bytes
 * @return value
 */
static uint16_t rd16(const unsigned char *p) {
  return (uint16_t)(p[0] | (p[1] << 8));
}

/**
 * @brief Whether a chunk of a length fits at an offset
 *
 * @param size file size
 * @param off chunk offset
 * @param n chunk length
 * @return true when it fits
 */
static bool chunk_fits(int size, int off, int n) {
  return n >= 0 && n <= size - off - 8;
}

/**
 * @brief Validate the chunk at an offset
 *
 * @param b file bytes
 * @param size file size
 * @param off chunk offset
 * @param len receives the chunk length
 * @return offset of the chunk body, or -1
 */
static int next_chunk(const unsigned char *b, int size, int off, int *len) {
  if (off < 0 || off > size - 8)
    return -1;
  *len = (int)rd32(b + off + 4);
  return chunk_fits(size, off, *len) ? off + 8 : -1;
}

/**
 * @brief Offset of the chunk after one
 *
 * @param off chunk offset
 * @param len chunk length
 * @return next offset
 */
static int skip_chunk(int off, int len) { return off + 8 + len + (len & 1); }

/**
 * @brief Find a chunk by id
 *
 * @param b file bytes
 * @param size file size
 * @param off first chunk offset
 * @param id four-character id
 * @param len receives the chunk length
 * @return offset of the chunk body, or -1
 */
static int find_chunk(const unsigned char *b, int size, int off, const char *id,
                      int *len) {
  for (int body; (body = next_chunk(b, size, off, len)) >= 0;
       off = skip_chunk(off, *len))
    if (memcmp(b + off, id, 4) == 0)
      return body;
  return -1;
}

/**
 * @brief Whether the format is supported
 *
 * @param channels channel count
 * @param rate sample rate
 * @param bits bits per sample
 * @return true for mono or stereo 8 or 16-bit
 */
static bool format_ok(int channels, int rate, int bits) {
  return channels >= 1 && rate > 0 && (bits == 8 || bits == 16);
}

/**
 * @brief Allocate and copy the PCM bytes
 *
 * @param w wav
 * @param b file bytes
 * @param data data offset
 * @param len data length
 * @return true when allocated
 */
static bool copy_bytes(wav_t *w, const unsigned char *b, int data, int len) {
  w->data = malloc((size_t)len);
  if (w->data == NULL)
    return false;
  memcpy(w->data, b + data, (size_t)len);
  return true;
}

/**
 * @brief Copy the PCM data and compute the frame count
 *
 * @param w wav
 * @param b file bytes
 * @param data data offset
 * @param len data length
 * @param frame_bytes bytes per frame
 * @return true when at least one frame was copied
 */
static bool copy_pcm(wav_t *w, const unsigned char *b, int data, int len,
                     int frame_bytes) {
  if (len < frame_bytes || !copy_bytes(w, b, data, len))
    return false;
  w->size = len, w->frames = len / frame_bytes;
  return true;
}

/**
 * @brief Read the fmt chunk into the wav
 *
 * @param w wav
 * @param b file bytes
 * @param fmt fmt chunk body offset
 * @return true when the format is supported
 */
static bool read_fmt(wav_t *w, const unsigned char *b, int fmt) {
  int channels = rd16(b + fmt + 2), rate = (int)rd32(b + fmt + 4);
  int bits = rd16(b + fmt + 14);
  if (!format_ok(channels, rate, bits))
    return false;
  w->channels = channels, w->rate = rate, w->bits = bits;
  return true;
}

/**
 * @brief Fill the wav from validated fmt and data offsets
 *
 * @param w wav
 * @param b file bytes
 * @param fmt fmt chunk body offset
 * @param data data chunk body offset
 * @param len data length
 * @return true on success
 */
static bool wav_fill(wav_t *w, const unsigned char *b, int fmt, int data,
                     int len) {
  if (!read_fmt(w, b, fmt))
    return false;
  return copy_pcm(w, b, data, len, w->channels * (w->bits / 8));
}

/**
 * @brief Whether the bytes start a RIFF/WAVE file
 *
 * @param b file bytes
 * @param size file size
 * @return true when it is a wav
 */
static bool is_wav(const unsigned char *b, int size) {
  return size >= 12 && memcmp(b, "RIFF", 4) == 0 &&
         memcmp(b + 8, "WAVE", 4) == 0;
}

/**
 * @brief Find the fmt and data chunk bodies
 *
 * @param b file bytes
 * @param size file size
 * @param fmt receives the fmt offset
 * @param data receives the data offset
 * @param len receives the data length
 *
 * @return true when both are valid
 */
static bool find_parts(const unsigned char *b, int size, int *fmt, int *data,
                       int *len) {
  if ((*fmt = find_chunk(b, size, 12, "fmt ", len)) < 0 || *len < 16)
    return false;
  return (*data = find_chunk(b, size, 12, "data", len)) >= 0;
}

bool wav_parse(wav_t *w, const unsigned char *b, int size) {
  int len, fmt, data;
  if (!is_wav(b, size) || !find_parts(b, size, &fmt, &data, &len))
    return false;
  return wav_fill(w, b, fmt, data, len);
}

bool wav_load(wav_t *w, const char *path) {
  int n = file_read(path, (char *)bytes, (int)sizeof(bytes));
  return n > 0 && wav_parse(w, bytes, n);
}

/**
 * @brief Write a little-endian 16-bit value
 *
 * @param f file
 * @param v value
 * @return none
 */
static void wr16(FILE *f, uint16_t v) {
  fputc((int)(v & 0xFF), f), fputc((int)((v >> 8) & 0xFF), f);
}

/**
 * @brief Write a little-endian 32-bit value
 *
 * @param f file
 * @param v value
 * @return none
 */
static void wr32(FILE *f, uint32_t v) {
  fputc((int)(v & 0xFF), f), fputc((int)((v >> 8) & 0xFF), f);
  fputc((int)((v >> 16) & 0xFF), f), fputc((int)((v >> 24) & 0xFF), f);
}

/**
 * @brief Write a mono 16-bit WAV header
 *
 * @param f file
 * @param bytes PCM size in bytes
 * @param rate samples per second
 * @return none
 */
static void write_header(FILE *f, int bytes, int rate) {
  fwrite("RIFF", 1, 4, f), wr32(f, (uint32_t)(36 + bytes));
  fwrite("WAVEfmt ", 1, 8, f), wr32(f, 16);
  wr16(f, 1), wr16(f, 1), wr32(f, (uint32_t)rate), wr32(f, (uint32_t)rate * 2);
  wr16(f, 2), wr16(f, 16);
  fwrite("data", 1, 4, f), wr32(f, (uint32_t)bytes);
}

bool wav_write(const char *path, const short *samples, int frames, int rate) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  write_header(f, frames * 2, rate);
  bool ok = fwrite(samples, 2, (size_t)frames, f) == (size_t)frames;
  return fclose(f) == 0 && ok;
}

void wav_free(wav_t *w) {
  free(w->data);
  memset(w, 0, sizeof(*w));
}

/**
 * @brief One 16-bit little-endian sample, sign extended
 *
 * @param d byte pair
 * @return signed value
 */
static int sample16(const unsigned char *d) {
  int v = d[0] | (d[1] << 8);
  return v >= 32768 ? v - 65536 : v;
}

float wav_sample(const wav_t *w, int frame) {
  if (frame < 0 || frame >= w->frames)
    return 0.0f;
  int i = frame * w->channels * (w->bits / 8);
  if (w->bits == 8)
    return ((float)w->data[i] - 128.0f) / 128.0f;
  return (float)sample16(&w->data[i]) / 32768.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "wav.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Sample rate in Hz.
#define RATE 44100
// Clip length in seconds.
#define SECONDS 1
// Samples in the clip.
#define TONE_SAMPLES (RATE * SECONDS)
// Waveform area on screen.
#define WAVE_X 50
#define WAVE_Y 150
#define WAVE_W 700
#define WAVE_H 200
// File the clip is written to, relative to the lesson folder.
#define WAV_PATH "loop.wav"

// PCM of the current note.
static short pcm[TONE_SAMPLES];
// Loaded clip.
static wav_t clip;
// Current note in Hz.
static float note = 220.0f;

/**
 * @brief Fill pcm with a decaying sine at the current note
 *
 * @param none
 * @return none
 */
static void fill_pcm(void) {
  for (int i = 0; i < TONE_SAMPLES; ++i) {
    float t = (float)i / (float)RATE;
    float env = expf(-t * 3.0f);
    pcm[i] = (short)(sinf(2.0f * PI * note * t) * env * 12000.0f);
  }
}

/**
 * @brief Build a raylib sound from the loaded clip
 *
 * @param none
 * @return sound
 */
static Sound make_sound(void) {
  Wave wave = {(unsigned int)clip.frames, (unsigned int)clip.rate,
               (unsigned int)clip.bits, (unsigned int)clip.channels, clip.data};
  return LoadSoundFromWave(wave);
}

/**
 * @brief Play the loaded clip once
 *
 * @param none
 * @return none
 */
static void play_clip(void) {
  static Sound snd;
  static bool loaded;
  if (loaded)
    StopSound(snd), UnloadSound(snd);
  snd = make_sound(), loaded = true;
  PlaySound(snd);
}

/**
 * @brief Regenerate the file, reload it and play it
 *
 * @param none
 * @return none
 */
static void regenerate(void) {
  wav_free(&clip);
  fill_pcm();
  wav_write(WAV_PATH, pcm, TONE_SAMPLES, RATE);
  wav_load(&clip, WAV_PATH);
  play_clip();
}

/**
 * @brief Move to the next note and regenerate
 *
 * @param none
 * @return none
 */
static void next_note(void) {
  note = note >= 880.0f ? 220.0f : note * 2.0f;
  regenerate();
}

/**
 * @brief Handle the note and play keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    next_note();
  if (IsKeyPressed(KEY_SPACE))
    play_clip();
}

/**
 * @brief Draw the waveform of the loaded clip
 *
 * @param none
 * @return none
 */
static void draw_wave(void) {
  int mid = WAVE_Y + WAVE_H / 2;
  for (int x = 0; x < WAVE_W; ++x) {
    int i = x * clip.frames / WAVE_W;
    int y = mid - (int)(wav_sample(&clip, i) * (float)(WAVE_H / 2));
    DrawLine(WAVE_X + x, mid, WAVE_X + x, y, MAROON);
  }
}

/**
 * @brief Draw the clip statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("note: %.0f Hz   frames: %d   rate: %d", note,
                      clip.frames, clip.rate),
           10, 10, 16, DARKGRAY);
  DrawText("R: next note   Space: play   Esc: quit", 10, 30, 16, GRAY);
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
  draw_wave();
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
 * @brief Start audio, load the first clip and cap the frame rate
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  InitAudioDevice();
  SetTargetFPS(60);
  regenerate();
}

/**
 * @brief Release the clip, the audio device and the window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  wav_free(&clip);
  CloseAudioDevice();
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1C: LMMS");
  game_init();
  loop();
  game_close();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x1C-lmms-basics
make run
```

Press `R` a few times to hear higher notes and see the waveform change.

## Line by line

### `wav_t`

Owned PCM bytes plus the format fields. `frames` is derived: `size / (channels * bits/8)`.

### `rd32` and `rd16`

Assemble little-endian integers from bytes by shifting. `rd32` returns `uint32_t`, so the shifts are unsigned and defined. Reading with a cast `*(uint32_t *)p` would break alignment and endianness.

### `next_chunk` and `find_chunk`

`next_chunk` validates: is there room for an 8-byte header, and does the declared size fit inside the file?

```c
static bool chunk_fits(int size, int off, int n) {
  return n >= 0 && n <= size - off - 8;
}
```

The subtraction matters. Take a 44-byte file with a chunk at offset 36 that claims to be `0x7FFFFFFF` bytes long. `36 + 8 + 0x7FFFFFFF` does not fit in an `int`, and signed overflow is undefined behavior. `44 - 36 - 8` is 0, the claim is larger than 0, and the chunk is refused. A size of `0x80000000` or more turns negative in the conversion to `int`, which `n >= 0` catches.

`find_chunk` walks chunk headers, comparing ids with `memcmp`, advancing `off += 8 + len + (len & 1)` - the `(len & 1)` skips the padding byte after odd lengths. Unknown chunks (LIST, fact, bext) are skipped.

### `format_ok`

Rejects zero channels, zero rate, and bit depths other than 8 or 16. The parser documents its limits.

### `copy_pcm`

First it checks that the data holds at least one frame: `frame_bytes` is 2 for mono 16-bit, so 0 or 1 bytes are refused. The check comes before the allocation, so there is nothing to clean up when it fails. Then `copy_bytes` allocates exactly the data length and copies it. Ownership moves to the `wav_t`; `wav_free` releases it.

### `read_fmt` and `wav_fill`

`read_fmt` reads the fmt fields at their fixed offsets (channels at +2, rate at +4, bits at +14), validates them and stores them. `wav_fill` calls it and then copies the samples. On any problem the answer is false and nothing was allocated - callers treat false as "no wav".

### `wav_parse`

Magic first (`RIFF` at 0, `WAVE` at 8), then the two chunks. Every check fails safely on truncated files, because `find_chunk` bounds every read.

### `wav_load`

Reads into a static buffer with the bounded `file_read` from `0x12`, then parses. The static buffer keeps 1 MiB off the stack; it is reused per load, which is fine because `wav_parse` copies what it needs.

### `wr16` / `wr32` / `write_header`

The reverse of the readers: shift and `fputc`. The header writes the canonical 44-byte layout: RIFF size `36 + data`, `WAVEfmt `, the format fields for mono 16-bit, then `data` and its size.

### `wav_write`

Open binary, write the header, write the samples (2 bytes each), check the count, close. Success needs both the full count and a clean `fclose`, as in `0x12`.

### `wav_free`

`free` then zero the struct, so a double free becomes a free of `NULL` (harmless).

### `wav_sample`

Bounds check, then byte offset `frame * channels * bytes_per_sample`. 8-bit is unsigned centered at 128; 16-bit combines two little-endian bytes and reinterprets values above 32767 as negative. The result is divided by full scale so drawing can multiply it. Stereo uses the left channel.

### The game

`fill_pcm` computes a decaying sine - the same synthesis as `0x09`. `wav_write` saves it, `wav_load` reads it back through the parser, `make_sound` wraps the PCM in raylib's `Wave` and uploads it. `play_clip` keeps one `Sound` in a function-level static: static locals keep their value between calls, so the next note can stop and unload the previous sound. `StopSound` before `UnloadSound` avoids freeing a source that is still playing.

`draw_wave` samples one value per screen column and draws a vertical line from the center - a quick waveform view. One sample per column can miss peaks; averaging the minimum and maximum per column is an exercise.

## Under the hood

- **RIFF** is a little-endian chunk format from the IFF family. Sizes count only the payload, and odd payloads are padded - which is why the walker rounds up.
- **WAV is a container, not a codec.** `fmt ` can say PCM, IEEE float, ADPCM, or a compressed codec. This parser supports the two common PCM depths.
- **Endianness.** x86 and arm64 are little-endian, so a naive struct overlay would *happen* to work - and break on big-endian machines and on misaligned buffers. Explicit byte assembly is portable.
- **8-bit vs 16-bit.** 8-bit WAV is unsigned (128 is silence); 16-bit is signed (0 is silence). Forgetting the 128 offset makes 8-bit audio sound like noise with a huge DC offset.
- **Stereo interleaving.** Frames are `[L R][L R]`; the sample index is `frame * channels`. Our drawing reads the left channel only.
- **raylib's `Wave`** is metadata plus a data pointer: `frameCount`, `sampleRate`, `sampleSize`, `channels`, `data`. `LoadSoundFromWave` converts and copies into the audio device's buffer.
- **Sound lifetime.** A `Sound` owns device memory; unloading one that is playing can crash or click. Stop first. The `static` sound in `play_clip` is deliberate: one owner for the process lifetime.
- **OGG vs WAV.** OGG Vorbis is compressed (roughly a tenth the size) and raylib decodes it. WAV is uncompressed but parseable by you. Ship OGG, inspect WAV.
- **Latency.** The audio device's period (about 30 ms here) is the floor between `PlaySound` and the speaker.
- **LMMS exports** at 44.1 kHz or 48 kHz, mono or stereo. Match the game's expectations, or resample.
- **Waveform drawing** maps frames to columns: `i = x * frames / width`. Integer math avoids float drift, and the division happens per column.

## Testing

`make test` runs `tests/wav_test.c` against the real `wav.c`:

- samples written then loaded keep their values and format
- a corrupted magic number is rejected
- a truncated file is rejected, whatever byte it is cut at
- a chunk that claims to be almost 2 GB long is rejected
- out-of-range frames read as silence
- a missing file fails cleanly

The truncation and magic tests prove the bounds checks are doing their job, not merely existing.

## Common mistakes

- **Assuming the data chunk comes first.** Walk chunks by id.
- **Forgetting the padding byte** after an odd chunk size.
- **Using the declared chunk size as trusted length.** Validate against the file size.
- **Reading 16-bit samples as unsigned.** They are signed.
- **Forgetting the 128 offset** for 8-bit samples.
- **Overlaying a struct on the header.** Padding and endianness bite.
- **Unloading a playing sound.** Stop first.
- **Treating a WAV as one format.** It is a container.
- **Losing the LMMS source.** Export OGG but commit the project too.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `Space` plays the clip.
- `R` gives a higher note and a tighter waveform.
- `make test` finishes without an assertion message, including damaged WAV files.

## Exercises

1. Draw the waveform with min and max per column instead of one sample.
2. Add support for stereo playback drawing both channels.
3. Parse the `LIST` info chunk and show the title and artist.
4. Export the generated clip as `.qoa` with raylib's `ExportWave` (it cannot write OGG) and compare file sizes.
5. Add a rectangle selection that loops a region of the waveform.
6. Make a small step sequencer: four notes, one per second, written to one WAV.
7. Load a real LMMS export and display it.
8. Add a histogram of sample amplitudes under the waveform.

## Answers

1. Each column covers `frames / width` samples. Draw a vertical line from the smallest to the largest, so no short peak is lost.
2. Frames are stored left, right, left, right. Draw even samples in the upper half and odd ones in the lower half.
3. A `LIST` chunk contains the text `INFO` and then small chunks: `INAM` is the title, `IART` the artist. Data of odd length is followed by one extra byte.
4. Half a second of 16-bit mono at 44,100 Hz is 22,050 samples: 44 + 44,100 = 44,144 bytes as WAV. In our run the QOA file had 8,952 bytes, about a fifth. QOA always stores 16-bit samples in fewer bits, so it loses a little quality.
5. Convert mouse x to a frame number, copy that range into its own `Wave`, and start it again when it ends.
6. Four seconds need `4 * rate` samples. Generate each note into its own quarter, and let it fade out before the next one starts.
7. Export as 16-bit PCM WAV. The reader refuses 24-bit and 32-bit float files.
8. Divide the range -1 to 1 into for example 32 buckets and count. A sine has most samples near its peaks, because it moves slowest there.

## What you learned

- LMMS is a DAW: instruments, patterns, mixer and effects, exported to OGG or WAV.
- OGG is small for shipping; WAV is simple enough to parse and generate.
- A WAV is a RIFF container of chunks: `fmt ` describes the format, `data` holds PCM.
- Samples are 8-bit unsigned or 16-bit signed little-endian, interleaved for stereo, grouped in frames by sample rate.
- A parser must validate every size before reading, and walk chunk padding.
- raylib's `Wave` wraps PCM metadata, and `Sound` owns the uploaded copy.
- Source and export both belong in the repository, in different folders.

## Next

[Lesson 0x1D - The 3D Camera](chapter-0x1D-3d-camera.md): moving from a flat
grid to a perspective view you can walk through.
