/**
 * @file animsys.h
 * @brief Header for the animation system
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

#ifndef ANIMSYS_H
#define ANIMSYS_H

#include <stdbool.h>

// Maximum clips per player.
#define ANIM_CLIPS 8
// Seconds of crossfade when a clip changes.
#define ANIM_BLEND 0.2f

/**
 * @brief How a clip repeats
 */
typedef enum {
  ANIM_LOOP, // Restart forever.
  ANIM_ONCE, // Stop on the last frame.
} anim_mode_t;

/**
 * @brief One named animation
 */
typedef struct {
  int frames;       // Frames in the clip.
  float fps;        // Frames per second.
  anim_mode_t mode; // Repetition.
} clip_t;

/**
 * @brief The clips of one actor and which is playing
 */
typedef struct {
  clip_t clips[ANIM_CLIPS]; // Clip table.
  int count;                // Clips defined.
  int current;              // Playing clip.
  int previous;             // Clip being faded out.
  float time;               // Seconds in the current clip.
  float speed;              // Playback speed.
  float blend;              // 1 during a crossfade, down to 0.
  bool finished;            // A ONCE clip reached its end.
} player_t;

/**
 * @brief Empty a player
 *
 * @param p player
 * @return none
 */
void anim_init(player_t *p);

/**
 * @brief Add a clip
 *
 * @param p player
 * @param c clip
 * @return clip index, or -1 when full or invalid
 */
int anim_add(player_t *p, clip_t c);

/**
 * @brief Switch clips, starting a crossfade
 *
 * Asking for the clip that is already playing does nothing, unless it is a
 * ONCE clip that has finished: then it plays again from the first frame.
 *
 * @param p player
 * @param clip clip index
 * @return none
 */
void anim_play(player_t *p, int clip);

/**
 * @brief Advance time, blending and looping; nothing happens without clips
 *
 * @param p player
 * @param dt seconds since the last frame
 * @return none
 */
void anim_update(player_t *p, float dt);

/**
 * @brief Current frame index
 *
 * @param p player
 * @return frame, 0 when empty
 */
int anim_frame(const player_t *p);

/**
 * @brief Fraction of the clip played, 0..1
 *
 * @param p player
 * @return progress
 */
float anim_progress(const player_t *p);

/**
 * @brief Whether a ONCE clip has finished
 *
 * @param p player
 * @return true at the end
 */
bool anim_done(const player_t *p);

/**
 * @brief Current crossfade weight
 *
 * @param p player
 * @return 1 at the switch, 0 when the fade is over
 */
float anim_blend(const player_t *p);

#endif // ANIMSYS_H
