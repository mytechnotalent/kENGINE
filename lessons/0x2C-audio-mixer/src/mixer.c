/**
 * @file mixer.c
 * @brief The stereo mixer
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

#include "mixer.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

void mixer_init(mixer_t *m) {
  m->count = 0;
  m->master = 1.0f;
  m->peak = 0.0f;
}

int mixer_add(mixer_t *m) {
  if (m->count >= MIX_MAX)
    return -1;
  m->channels[m->count] = (channel_t){1.0f, 0.0f, false};
  return m->count++;
}

channel_t *mixer_channel(mixer_t *m, int i) {
  if (i < 0 || i >= m->count)
    return NULL;
  return &m->channels[i];
}

/**
 * @brief Constant-power gains for a pan
 *
 * @param pan -1 left to 1 right
 * @param l receives the left gain
 * @param r receives the right gain
 * @return none
 */
static void pan_gains(float pan, float *l, float *r) {
  float a = (Clamp(pan, -1.0f, 1.0f) + 1.0f) * (PI / 4.0f);
  *l = cosf(a), *r = sinf(a);
}

/**
 * @brief Add one mono source to a stereo buffer
 *
 * @param src mono samples
 * @param frames sample count
 * @param out stereo buffer
 * @param l left gain
 * @param r right gain
 * @return none
 */
static void add_voice(const float *src, int frames, float *out, float l,
                      float r) {
  for (int i = 0; i < frames; ++i) {
    out[i * 2] += src[i] * l;
    out[i * 2 + 1] += src[i] * r;
  }
}

/**
 * @brief Mix one channel into the buffer
 *
 * @param c channel
 * @param src mono source
 * @param frames sample count
 * @param out stereo buffer
 * @param master master gain
 * @return none
 */
static void mix_one(const channel_t *c, const float *src, int frames,
                    float *out, float master) {
  float gl, gr;
  pan_gains(c->pan, &gl, &gr);
  if (c->muted || src == NULL)
    return;
  add_voice(src, frames, out, gl * c->gain * master, gr * c->gain * master);
}

/**
 * @brief Clamp one sample to [-1, 1]
 *
 * @param v sample
 * @return clamped sample
 */
static float clamp1(float v) {
  return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
}

/**
 * @brief Record the peak, then clamp the buffer
 *
 * @param m mixer
 * @param out stereo buffer
 * @param frames sample count
 * @return none
 */
static void finish(mixer_t *m, float *out, int frames) {
  m->peak = 0.0f;
  for (int i = 0; i < frames * 2; ++i) {
    m->peak = fmaxf(m->peak, fabsf(out[i]));
    out[i] = clamp1(out[i]);
  }
}

void mixer_mix(mixer_t *m, const float *const *sources, int voices, int frames,
               float *out) {
  memset(out, 0, sizeof(float) * (size_t)frames * 2);
  for (int v = 0; v < voices && v < m->count; ++v)
    mix_one(&m->channels[v], sources[v], frames, out, m->master);
  finish(m, out, frames);
}
