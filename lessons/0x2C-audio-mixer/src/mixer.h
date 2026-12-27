/**
 * @file mixer.h
 * @brief Header for the stereo mixer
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

#ifndef MIXER_H
#define MIXER_H

#include <stdbool.h>

// Maximum channels.
#define MIX_MAX 8

/**
 * @brief One mixer channel
 */
typedef struct {
  float gain; // Linear gain 0..1.
  float pan;  // -1 left, 0 center, 1 right.
  bool muted; // Skip this channel.
} channel_t;

/**
 * @brief All mixer state
 */
typedef struct {
  channel_t channels[MIX_MAX]; // Channels.
  int count;                   // Channels in use.
  float master;                // Master gain 0..1.
  float peak;                  // Largest sum in the last mix, before clamping.
} mixer_t;

/**
 * @brief Start with no channels and full master gain
 *
 * @param m mixer
 * @return none
 */
void mixer_init(mixer_t *m);

/**
 * @brief Add a channel at full gain, centered
 *
 * @param m mixer
 * @return channel index, or -1 when full
 */
int mixer_add(mixer_t *m);

/**
 * @brief Channel by index
 *
 * @param m mixer
 * @param i index
 * @return channel, or NULL when out of range
 */
channel_t *mixer_channel(mixer_t *m, int i);

/**
 * @brief Mix mono sources into a stereo buffer
 *
 * @param m mixer
 * @param sources one mono buffer per channel
 * @param voices number of sources
 * @param frames samples per source
 * @param out stereo output, 2 * frames floats
 * @return none
 */
void mixer_mix(mixer_t *m, const float *const *sources, int voices, int frames,
               float *out);

#endif // MIXER_H
