/**
 * @file wav.c
 * @brief The WAV reader and writer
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
