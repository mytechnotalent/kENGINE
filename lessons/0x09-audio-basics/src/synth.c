/**
 * @file synth.c
 * @brief PCM tone generation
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

#include "synth.h"
#include <math.h>
#include <stdlib.h>

// Pi, for the sine.
#define SYNTH_PI 3.14159265f
// Full-scale sample value.
#define SYNTH_MAX 32767.0f
// Headroom so the tone never clips.
#define SYNTH_GAIN 0.5f

void synth_tone(short *out, int count, float freq, float decay) {
  for (int i = 0; i < count; ++i) {
    float t = (float)i / (float)SAMPLE_RATE;
    float env = expf(-t / decay);
    float s = sinf(2.0f * SYNTH_PI * freq * t) * env * SYNTH_MAX * SYNTH_GAIN;
    out[i] = (short)s;
  }
}

int synth_peak(const short *samples, int count) {
  int peak = 0;
  for (int i = 0; i < count; ++i)
    if (abs(samples[i]) > peak)
      peak = abs(samples[i]);
  return peak;
}

float synth_note(int semitone) {
  return 440.0f * powf(2.0f, (float)semitone / 12.0f);
}
