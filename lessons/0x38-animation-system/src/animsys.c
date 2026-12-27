/**
 * @file animsys.c
 * @brief The animation system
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

#include "animsys.h"
#include "raymath.h"
#include <math.h>

void anim_init(player_t *p) {
  *p = (player_t){0};
  p->speed = 1.0f;
}

int anim_add(player_t *p, clip_t c) {
  if (p->count >= ANIM_CLIPS || c.frames <= 0 || c.fps <= 0.0f)
    return -1;
  p->clips[p->count] = c;
  return p->count++;
}

void anim_play(player_t *p, int clip) {
  bool same = clip == p->current;
  if (clip < 0 || clip >= p->count || (same && !p->finished))
    return;
  p->previous = p->current, p->blend = same ? 0.0f : 1.0f;
  p->current = clip, p->time = 0.0f, p->finished = false;
}

/**
 * @brief Length of a clip in seconds
 *
 * @param c clip
 * @return duration, 0 when invalid
 */
static float duration(const clip_t *c) {
  return c->fps > 0.0f ? (float)c->frames / c->fps : 0.0f;
}

/**
 * @brief Fade the crossfade weight out
 *
 * @param p player
 * @param dt seconds since the last frame
 * @return none
 */
static void update_blend(player_t *p, float dt) {
  if (p->blend > 0.0f)
    p->blend = fmaxf(p->blend - dt / ANIM_BLEND, 0.0f);
}

/**
 * @brief Wrap or clamp the time for the clip's mode
 *
 * @param p player
 * @param c clip
 * @return none
 */
static void update_time(player_t *p, const clip_t *c) {
  if (c->mode == ANIM_ONCE)
    p->finished = p->time >= duration(c), p->time = fminf(p->time, duration(c));
  else
    p->time = fmodf(p->time, duration(c));
}

void anim_update(player_t *p, float dt) {
  if (p->count == 0)
    return;
  p->time += dt * p->speed;
  update_blend(p, dt);
  update_time(p, &p->clips[p->current]);
}

int anim_frame(const player_t *p) {
  const clip_t *c = &p->clips[p->current];
  if (c->frames <= 0)
    return 0;
  int f = (int)(p->time * c->fps);
  return f < c->frames ? f : c->frames - 1;
}

float anim_progress(const player_t *p) {
  float d = duration(&p->clips[p->current]);
  return d > 0.0f ? p->time / d : 0.0f;
}

bool anim_done(const player_t *p) { return p->finished; }

float anim_blend(const player_t *p) { return p->blend; }
