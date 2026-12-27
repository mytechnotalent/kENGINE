/**
 * @file wav.h
 * @brief Header for the WAV reader and writer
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
