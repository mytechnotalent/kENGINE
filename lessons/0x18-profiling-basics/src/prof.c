/**
 * @file prof.c
 * @brief Rolling timing samples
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

#include "prof.h"

void prof_init(prof_t *p) {
  p->count = 0;
  p->next = 0;
}

void prof_add(prof_t *p, float ms) {
  p->samples[p->next] = ms;
  p->next = (p->next + 1) % PROF_SAMPLES;
  if (p->count < PROF_SAMPLES)
    ++p->count;
}

float prof_avg(const prof_t *p) {
  float sum = 0.0f;
  for (int i = 0; i < p->count; ++i)
    sum += p->samples[i];
  return p->count ? sum / (float)p->count : 0.0f;
}

float prof_max(const prof_t *p) {
  float v = 0.0f;
  for (int i = 0; i < p->count; ++i)
    if (p->samples[i] > v)
      v = p->samples[i];
  return v;
}

float prof_min(const prof_t *p) {
  float v = p->count ? p->samples[0] : 0.0f;
  for (int i = 1; i < p->count; ++i)
    if (p->samples[i] < v)
      v = p->samples[i];
  return v;
}

int prof_over(const prof_t *p, float ms) {
  int n = 0;
  for (int i = 0; i < p->count; ++i)
    if (p->samples[i] > ms)
      ++n;
  return n;
}
