# Lesson 0x38 - Animation System

> **Before you start:** [Lesson 0x37 - Particles](chapter-0x37-particles.md)
>
> **Goal:** turn `0x08`'s single animation into a system: a table of named clips, one player that selects and times them, loop/once modes, playback speed and a crossfade weight when switching.
>
> **Files:** [`lessons/0x38-animation-system/`](../lessons/0x38-animation-system/)

Controls: `1` idle, `2` walk, `3` attack, `Esc` exits.

By the end you will be able to explain a clip versus a player, how time becomes a frame index, how looping and one-shot clips differ, what a crossfade weight is for, and how an animation state machine connects clips to gameplay.

## What you need

- Lesson `0x37` finished
- `clang-format` for the format check

## From one animation to a system

`0x08` had one `anim_t`: four numbers for one looping animation. A real actor has many animations - idle, walk, run, attack, hurt, die - and switches between them. The system splits into:

- **Clip:** immutable description of one animation (frames, frames per second, repetition).
- **Player:** mutable state - which clip, how far into it, speed, blend, finished.

```
clip table:   [ idle ][ walk ][ attack ] ...
                  ^
player:       current = 1, time = 0.42, speed = 1.0, blend = 0.0
```

The clip is data, shared by every actor that plays it. The player is per actor.

```c
typedef struct {
  int frames;       // Frames in the clip.
  float fps;        // Frames per second.
  anim_mode_t mode; // Repetition.
} clip_t;

typedef struct {
  clip_t clips[ANIM_CLIPS];
  int count;
  int current;
  int previous;
  float time;
  float speed;
  float blend;
  bool finished;
} player_t;
```

## Time to frame

A clip's duration is `frames / fps` seconds. The frame at time `t` is:

```
frame = (int)(t * fps)
```

clamped to `frames - 1` so the last frame holds instead of reading past the sheet. At 10 FPS, `t = 0.25` gives frame 2 - the third picture, since frames index from zero.

The cast truncates, which is what you want: frame `n` spans `[n/fps, (n+1)/fps)`.

## Loop and once

- **Loop:** `time = fmod(time, duration)` - it never ends, wrapping at the duration.
- **Once:** clamp `time` to the duration and set `finished`. An attack animation plays once and then reports done, so the state machine can return to idle.

`fmod` is the same wrap as `0x02`'s motion and `0x0E`'s ring index. Floating-point boundaries are the trap: at exactly `duration`, `fmod` can yield something like `0.0999999` instead of `0.1`, so tests should avoid asserting on a frame right at a wrap.

## Speed

`time += dt * speed` scales playback: speed 2 plays twice as fast, 0.5 half. Negative speed reverses (an exercise). The blend decay uses real time, not scaled time - the fade should take the same wall-clock time regardless of playback speed.

## Crossfading

Switching clips instantly pops. A **crossfade** eases from the old clip to the new one:

```c
void anim_play(player_t *p, int clip) {
  bool same = clip == p->current;
  if (clip < 0 || clip >= p->count || (same && !p->finished))
    return;
  p->previous = p->current, p->blend = same ? 0.0f : 1.0f;
  p->current = clip, p->time = 0.0f, p->finished = false;
}
```

What if the clip you ask for is the one already playing? While it runs, nothing happens; otherwise holding the walk key would restart the walk every frame and freeze it on its first picture. But a one-shot clip that has *finished* must start over, or a hero could attack only once. There is nothing to fade from in that case, so `blend` stays 0.

`blend` starts at 1 and decays to 0 over `ANIM_BLEND` seconds. The renderer draws the previous clip's frame with weight `blend` and the new one with `1 - blend`:

```
weight old = blend
weight new = 1 - blend
```

This lesson tracks and displays the weight; the drawing is a colored square, so the visible blend is the bar in the HUD. With sprite frames you would draw both frames with alpha.

## The animation state machine

Clips do not switch themselves. Gameplay decides:

```
idle --move--> walk
walk --stop--> idle
any  --fire--> attack (once) --finished--> idle
```

That is `0x34`'s FSM whose states are clips, or `0x15`'s state table with animation ids. The `finished` flag is the transition trigger out of one-shot clips. Our demo leaves the choice to the keys, but the mechanism is there.

Clip **events** (a footstep at frame 3, a damage window at frame 5) are the next layer: a table of `(clip, frame, event)` checked when the frame changes.

## The demo

Three clips: idle (4 frames at 6 FPS, loop), walk (6 at 10, loop), attack (4 at 14, once). The square's size follows the frame and its color follows the clip; the HUD shows the frame index, progress and the crossfade bar.

## New words

| Word | Meaning |
| --- | --- |
| clip | one named animation: frames, rate, mode |
| player | per-actor playback state |
| frame index | which picture is showing |
| duration | frames divided by rate, in seconds |
| loop | repeat forever |
| once | play to the end and stop |
| crossfade | blend from the old clip to the new |
| blend weight | 1 at the switch, 0 when the fade ends |
| playback speed | time multiplier |
| animation event | a callback at a specific frame |
| state machine | rules connecting clips |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the three clips and the display
  game.h
  animsys.c   <- clips, player, blending
  animsys.h
tests/
  animsys_test.c <- init, add, play, frames, loop, once, speed/blend,
                     progress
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
// src/animsys.h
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
```

```c
// src/animsys.c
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
```

```c
// src/game.c
#include "game.h"
#include "animsys.h"
#include "raylib.h"

// Clip names by index.
static const char *NAMES[] = {"idle", "walk", "attack"};
// Actor colors by clip.
static const Color COLORS[] = {GRAY, GREEN, MAROON};

// The actor's animation.
static player_t anim;

/**
 * @brief Draw the actor at the current frame
 *
 * @param none
 * @return none
 */
static void draw_actor(void) {
  int f = anim_frame(&anim);
  Color c = COLORS[anim.current % 3];
  float s = 40.0f + 8.0f * (float)f;
  DrawRectangle((int)(400.0f - s / 2.0f), (int)(225.0f - s / 2.0f), (int)s,
                (int)s, c);
}

/**
 * @brief Draw the clip state, the blend bar and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s  frame %d  %.0f%%", NAMES[anim.current],
                      anim_frame(&anim), anim_progress(&anim) * 100.0f),
           10, 10, 16, DARKGRAY);
  DrawRectangle(10, 40, (int)(anim_blend(&anim) * 200.0f), 8, MAROON);
  DrawText("1 idle  2 walk  3 attack  Esc quit", 10, 60, 16, GRAY);
}

/**
 * @brief Read the clip keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_ONE))
    anim_play(&anim, 0);
  if (IsKeyPressed(KEY_TWO))
    anim_play(&anim, 1);
  if (IsKeyPressed(KEY_THREE))
    anim_play(&anim, 2);
}

/**
 * @brief Advance the animation and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  anim_update(&anim, GetFrameTime());
  update_keys();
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
  draw_actor();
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
 * @brief Open the window and add the clips
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x38: Animation");
  anim_init(&anim);
  anim_add(&anim, (clip_t){4, 6.0f, ANIM_LOOP});
  anim_add(&anim, (clip_t){6, 10.0f, ANIM_LOOP});
  anim_add(&anim, (clip_t){4, 14.0f, ANIM_ONCE});
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x38-animation-system
make run
```

Press `2` and watch the blend bar drain while the frame index restarts. Press `3`: the attack clip plays once and holds its last frame. Press `3` again and it plays again.

## Line by line

### `anim_init`

Zero everything, then speed 1. A `{0}` player would be frozen at speed 0.

### `anim_add`

Reject invalid clips (zero frames or rate) before storing. Returns the index so callers can name clips.

### `anim_play`

Validates the index, ignores a request for the clip that is still running, records the old one for blending, resets time and the finished flag. Follow the attack clip, 4 frames at 14 per second, which lasts 4 / 14 = 0.29 seconds. Pressing `3` at 0.1 seconds does nothing. At 0.29 seconds `finished` becomes true, and the next press sets time back to 0.

### `duration`

Frames divided by rate, guarded against a zero rate. Called in several places, so it lives once.

### `update_blend`

Decay by `dt / ANIM_BLEND`, clamped at zero. Linear fade, frame-rate independent because it divides by seconds.

### `update_time`

Once clamps and sets `finished`; loop wraps with `fmod`. The duration is computed twice in the once branch - readable, and the compiler folds it.

### `anim_update`

Leave at once when there are no clips. Then advance time by scaled `dt`, fade the blend, and fix up the time according to the mode.

The first check matters more than it looks. An empty clip has a duration of 0, and `fmodf(0.1, 0)` is not a number, written NaN. NaN plus anything is NaN again, so the player's time would stay broken forever, even after real clips were added.

### `anim_frame`

Time times rate, truncated, clamped to the last frame. Empty clips return 0.

### `anim_progress` and accessors

Progress is time over duration for the HUD; the blend and done accessors keep fields read-only from outside.

### The game

Three clips added once, keys switch, the square's size follows the frame and its color the clip. The blend bar is the crossfade weight draining.

## Under the hood

- **Sprite vs skeletal.** Here each frame is a whole picture. Skeletal animation stores bones and keyframed rotations and blends poses; the player/state concepts are the same.
- **Keyframes and interpolation.** Clips are usually sparse keys with interpolation, not one entry per frame - smaller and smoother.
- **Blending.** A true crossfade interpolates poses or draws both frames with alpha. The weight is what this lesson exposes.
- **Blend trees.** Walking speed can blend idle/walk/run continuously by a parameter - a 1D blend space - rather than switching clips.
- **Additive layers.** Aim offsets, breathing or hit reactions add on top of the base clip.
- **Root motion.** Animation can drive the character's movement; gameplay or animation must own position, not both.
- **Events.** Footstep sounds, damage windows and spawn points are keyed to frames and fired on frame changes.
- **State machines.** Engines pair clips with transition graphs (Unity's Animator, Unreal's Animation Blueprints) - `0x34` with animation data.
- **GPU skinning.** Bone matrices from `0x32`'s hierarchy are sent to a shader that deforms vertices.
- **Determinism.** Floating time and dt make exact frame boundaries fragile; tests avoid wrap boundaries, as this lesson's did.

## Testing

`make test` runs `tests/animsys_test.c` against the real `animsys.c`:

- init leaves an empty player at speed 1
- valid clips are added, invalid ones refused
- playing resets time and starts the blend
- time advances into frames
- loop clips wrap
- once clips finish and hold the last frame
- a finished once clip plays again when asked, a running one is not restarted
- updating a player with no clips leaves its time at 0
- speed scales time and the blend drains
- progress reaches the middle

The loop test first failed at a wrap boundary (`0.5` fmod `0.4` is not exactly `0.1`), so it was split into boundary-free loop and once cases - a lesson about floats in tests.

## Common mistakes

- **Zero speed after zero-initializing.** Set speed 1.
- **Dividing by a zero rate or frame count.** Validate clips.
- **Forgetting to reset time on a switch.** The new clip starts mid-way.
- **Wrapping a ONCE clip.** It never finishes.
- **Clamping the frame index only in drawing.** Read past the sheet elsewhere.
- **Restarting a clip that is still running.** Holding a key would freeze it on frame 0; the play guard ignores the request.
- **Never allowing a restart.** Then a one-shot clip plays once per game.
- **Assuming a frame at an exact boundary.** Floating point disagrees.
- **Coupling clip choice to the animation module.** Gameplay or a state machine decides.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Press `3`: the attack plays once and stops on its last picture. Press `3` again: it plays again.
- Press `3` twice quickly: the second press does nothing, because the clip is still running.
- Press `2`: the red bar shrinks to nothing in 0.2 seconds.
- You can work out the picture at 0.25 seconds and 10 frames per second: it is number 2.

## Exercises

1. Support ping-pong mode.
2. Add animation events `(clip, frame, callback)`.
3. Draw both frames during a crossfade with alpha.
4. Add a 1D blend space between idle and walk based on speed.
5. Add reverse playback with negative speed.
6. Drive clip changes from an FSM (`0x34`) on `finished`.
7. Load clips from a JSON file (`0x1B`).
8. Animate a sprite sheet from `0x08` with the player.

## Answers

1. With n frames the cycle has `2 * n - 2` steps, because the two ends are shown once. For 4 frames the order is 0 1 2 3 2 1. Take the step modulo 6, and when it is larger than 3, use 6 minus the step.
2. Remember the frame of the last update. When it changed, call the entries for every frame in between, not only for the new one: at low FPS a step can jump over the footstep. A wrap from the last frame to 0 needs care.
3. Store the time of the old clip as well when the switch happens. Draw its frame with alpha `blend` and the new one with `1 - blend`. For a moment both are half transparent; drawing the new one fully and the old one on top looks more solid.
4. Divide the speed by the top speed to get a value from 0 to 1 and draw the two clips with those weights. Keep both at the same fraction of their length, so the feet move together, which means the clips need matching steps.
5. `fmodf` keeps the sign, so a time of -0.1 stays negative. Add the duration when the result is below 0. A ONCE clip must then finish at 0 instead of at its end.
6. Give the machine an event `FINISHED` and fire it when `anim_done` is true. A row from attack to idle does the rest, and each state's entry action calls `anim_play` with its clip.
7. One object per clip with `frames`, `fps` and `mode` is enough. Pass each through `anim_add` and check for -1: a clip with 0 frames in the file must not get into the table.
8. The source rectangle is `frame * width, clip * height, width, height`, with one row per clip in the sheet. Draw it with `DrawTexturePro` in place of the square.

## What you learned

- An animation system separates immutable clips from per-actor player state.
- Time becomes a frame index by multiplying by the rate and clamping.
- Loop clips wrap with `fmod`; once clips clamp and report finished.
- Speed scales playback; blending fades between clips on real time.
- Crossfade weight is the 0..1 value a renderer uses to draw both.
- A state machine connects clips to gameplay, and events attach to frames.
- Float boundaries make exact-frame assertions fragile.

## Next

[Lesson 0x39 - Hot Reload](chapter-0x39-hot-reload.md): changing assets and code without restarting.
