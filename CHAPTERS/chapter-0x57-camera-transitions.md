# Lesson 0x57 - Camera Transitions

> **Before you start:** [Lesson 0x56 - Screen Shake](chapter-0x56-screen-shake.md)
>
> **Goal:** blend smoothly between camera shots. Store shots as position, target and field of view, ease from one to the next over a duration, and sample an interpolated camera every frame. The shot list and transition state are tested; the demo cycles four framings.
>
> **Files:** [`lessons/0x57-camera-transitions/`](../lessons/0x57-camera-transitions/)

Controls: `Space` moves to the next shot, `R` returns to the first, `Esc` exits.

By the end you will be able to explain the difference between a cut and a blend, how easing shapes a transition, how a camera is interpolated (and why the look-at target matters), and how a shot list drives a cutscene.

## What you need

- Lesson `0x56` finished
- `clang-format` for the format check

## Cuts and blends

A **cut** switches instantly to the next shot - punchy, used for action. A **blend** interpolates over time - smooth, used for intros, death cams and cinematic moves.

Both come from the same structure: a list of shots and a current transition.

```
shot A ---- blend (1.5 s) ----> shot B
         (or a cut: 0 s)
```

A shot is a complete camera framing:

```c
typedef struct {
  Vector3 pos;    // Eye.
  Vector3 target; // Look-at.
  float fov;      // Zoom.
  float duration; // Seconds to reach this shot.
} shot_t;
```

Position alone is not enough: the target decides where the camera looks, and the fov adds a zoom that can sell a transition with no movement at all.

## The transition state

```c
typedef struct {
  shot_t shots[SHOT_MAX];
  int count;
  int from;    // Shot being left.
  int to;      // Shot being entered.
  shot_t start; // View the blend starts from.
  float time;  // Seconds into the blend.
  bool active; // Blending right now.
} cut_t;
```

- `cut_play(from, to)` validates the indices, sets the pair and the timer, and marks active.
- `cut_to(to)` starts a blend from wherever the camera is at this moment.
- `cut_update(dt)` advances the timer and, at the destination's duration, snaps `from = to` and clears active.
- `cut_sample()` returns the current camera: the source shot when idle, an interpolated one while active.

When idle, `from == to`, so sampling is that shot - the invariant that makes the finished state simple.

## Progress and easing

```
t = clamp(time / duration, 0, 1)
t = t * t * (3 - 2t)        // smoothstep
```

Linear interpolation starts and stops abruptly. Smoothstep has zero velocity at both ends - the camera accelerates out and decelerates in, which reads as a deliberate camera move.

Other easings (ease-in, ease-out, cubic, elastic) change the feel; the structure is the same.

The guard for a zero duration returns 1 (instant), avoiding a division by zero.

## Interpolating a camera

```c
return (shot_t){Vector3Lerp(a->pos, b->pos, t),
                Vector3Lerp(a->target, b->target, t),
                a->fov + (b->fov - a->fov) * t, 0.0f};
```

Every field is lerped with the same eased `t`. Interpolating the target keeps the subject centered along the whole path - interpolating only the position would swing the gaze.

The fov lerp gives a zoom: the same position with a narrower fov pushes in.

For a full engine you might interpolate orientations with slerp instead, but for a look-at camera the target interpolation handles rotation implicitly and feels natural.

## Chaining shots

The demo calls `cut_to((to + 1) % count)` on `Space`. When the camera rests, the blend begins at the current shot.

What if `Space` comes in the middle of a blend? Starting again from the old shot would throw the camera back: halfway between z = 10 and z = 6 it stands at 8, and would jump to 10. So `cut_to` first saves the current view in `start` and blends from there. The camera changes direction without a jump. Its speed does drop to zero for a moment, because smoothstep starts slowly. A cutscene is a sequence of such calls - often on a timer instead of a key.

`R` resets to the first shot by assigning the fields directly - a hard cut.

## The demo

Four shots around a spinning cube: a wide view, a close view, an overhead view and a side view, each with a different fov. Press `Space` repeatedly and watch the camera glide between them, the cube staying centered because the target moves with the position.

## New words

| Word | Meaning |
| --- | --- |
| shot | one complete camera framing |
| cut | instantaneous switch |
| blend | interpolated switch |
| transition | the blend from one shot to another |
| easing | the curve shaping progress over time |
| smoothstep | ease-in-out with zero end velocities |
| sample | the current interpolated camera |
| look-at | orienting the camera toward a target |
| keyframe | an authored value at a point in time |
| cutscene | a scripted sequence of shots |

## The code

```
src/
  main.c      <- entry point
  game.c      <- shots, cube and HUD
  game.h
  shot.c      <- shots, transition, sampling and easing
  shot.h
tests/
  shot_test.c <- init, add, play, update, sample, ease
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
// src/shot.h
#ifndef SHOT_H
#define SHOT_H

#include "raylib.h"
#include <stdbool.h>

// Maximum shots.
#define SHOT_MAX 8

/**
 * @brief One camera framing
 */
typedef struct {
  Vector3 pos;    // Eye position.
  Vector3 target; // Look-at point.
  float fov;      // Vertical field of view.
  float duration; // Seconds to reach this shot.
} shot_t;

/**
 * @brief Shot list and the active transition
 */
typedef struct {
  shot_t shots[SHOT_MAX]; // Shots.
  int count;              // Shots added.
  int from;               // Shot being left.
  int to;                 // Shot being entered.
  shot_t start;           // View the blend starts from.
  float time;             // Seconds into the transition.
  bool active;            // A transition is running.
} cut_t;

/**
 * @brief Empty the shot list
 *
 * @param c shots
 * @return none
 */
void cut_init(cut_t *c);

/**
 * @brief Add a shot
 *
 * @param c shots
 * @param s shot
 * @return false when full
 */
bool cut_add(cut_t *c, shot_t s);

/**
 * @brief Start blending from one shot to another
 *
 * @param c shots
 * @param from source index
 * @param to destination index
 * @return false on invalid or equal indices
 */
bool cut_play(cut_t *c, int from, int to);

/**
 * @brief Blend to a shot from wherever the camera is now
 *
 * @param c cut state
 * @param to shot index
 * @return false when the index is bad or the camera already rests there
 */
bool cut_to(cut_t *c, int to);

/**
 * @brief Advance the transition
 *
 * @param c shots
 * @param dt seconds since the last frame
 * @return none
 */
void cut_update(cut_t *c, float dt);

/**
 * @brief Current camera, interpolated while transitioning
 *
 * @param c shots
 * @return sampled shot, duration zero
 */
shot_t cut_sample(const cut_t *c);

/**
 * @brief Smooth ease in and out
 *
 * @param t fraction, clamped to 0..1
 * @return eased fraction
 */
float ease_in_out(float t);

#endif // SHOT_H
```

```c
// src/shot.c
#include "shot.h"
#include "raymath.h"

void cut_init(cut_t *c) {
  c->count = 0;
  c->from = 0;
  c->to = 0;
  c->time = 0.0f;
  c->active = false;
}

bool cut_add(cut_t *c, shot_t s) {
  if (c->count >= SHOT_MAX)
    return false;
  c->shots[c->count++] = s;
  return true;
}

bool cut_play(cut_t *c, int from, int to) {
  if (from < 0 || to < 0 || from >= c->count || to >= c->count || from == to)
    return false;
  c->from = from, c->to = to, c->time = 0.0f, c->active = true;
  c->start = c->shots[from];
  return true;
}

bool cut_to(cut_t *c, int to) {
  if (to < 0 || to >= c->count || (!c->active && to == c->from))
    return false;
  c->start = cut_sample(c);
  c->to = to, c->time = 0.0f, c->active = true;
  return true;
}

void cut_update(cut_t *c, float dt) {
  if (!c->active)
    return;
  c->time += dt;
  if (c->time < c->shots[c->to].duration)
    return;
  c->time = 0.0f, c->from = c->to, c->active = false;
}

/**
 * @brief Eased progress of the transition
 *
 * @param c shots
 * @return 0..1
 */
static float progress(const cut_t *c) {
  if (!c->active || c->shots[c->to].duration <= 0.0f)
    return 1.0f;
  return ease_in_out(Clamp(c->time / c->shots[c->to].duration, 0.0f, 1.0f));
}

shot_t cut_sample(const cut_t *c) {
  float t = progress(c);
  const shot_t *a = &c->start, *b = &c->shots[c->to];
  return (shot_t){Vector3Lerp(a->pos, b->pos, t),
                  Vector3Lerp(a->target, b->target, t),
                  a->fov + (b->fov - a->fov) * t, 0.0f};
}

float ease_in_out(float t) {
  t = Clamp(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}
```

```c
// src/game.c
#include "game.h"
#include "shot.h"
#include "raylib.h"
#include <math.h>

// Rotation speed of the cube in radians per second.
#define SPIN 1.2f

// Shots and transition.
static cut_t cut;
// Cube angle.
static float angle;

/**
 * @brief Advance the transition and read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  cut_update(&cut, GetFrameTime());
  angle += SPIN * GetFrameTime();
  if (IsKeyPressed(KEY_SPACE))
    cut_to(&cut, (cut.to + 1) % cut.count);
  if (IsKeyPressed(KEY_R))
    cut.from = cut.to = 0, cut.active = false;
}

/**
 * @brief Draw the cubes and the grid
 *
 * @param none
 * @return none
 */
static void draw_cubes(void) {
  DrawGrid(20, 1.0f);
  DrawCube((Vector3){0, 1, 0}, 2, 2, 2, MAROON);
  DrawCubeWires((Vector3){0, 1, 0}, 2, 2, 2, DARKGRAY);
  DrawCube((Vector3){cosf(angle) * 4.0f, 1.0f, sinf(angle) * 4.0f}, 1, 1, 1,
           BLUE);
}

/**
 * @brief Draw the scene from the sampled camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  shot_t s = cut_sample(&cut);
  Camera3D view = {s.pos, s.target, {0, 1, 0}, s.fov, CAMERA_PERSPECTIVE};
  BeginMode3D(view);
  draw_cubes();
  EndMode3D();
}

/**
 * @brief Draw the transition state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("shot %d -> %d  %s", cut.from, cut.to,
                      cut.active ? "blending" : "idle"),
           10, 10, 16, DARKGRAY);
  DrawText("Space: next shot  R: reset  Esc quit", 10, 30, 16, GRAY);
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
  draw_world();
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
 * @brief Create the shots and start the loop
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  cut_init(&cut);
  cut_add(&cut, (shot_t){{0, 3, 12}, {0, 1, 0}, 60, 1.5f});
  cut_add(&cut, (shot_t){{5, 2, 5}, {0, 1, 0}, 45, 1.5f});
  cut_add(&cut, (shot_t){{0, 10, 1}, {0, 0, 0}, 70, 1.5f});
  cut_add(&cut, (shot_t){{-6, 2, 6}, {0, 1, 0}, 50, 1.5f});
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x57: Camera Transitions");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x57-camera-transitions
make run
```

Press `Space` a few times: the camera glides between framings, zooming and panning while the cube stays centered.

## Line by line

### `shot_t`

The whole camera: eye, look-at and zoom, plus the time to reach it. Two vectors of three floats, the field of view and the duration: 8 floats, 32 bytes.

### `cut_t`

The shot list plus a transition: from, to, start view, elapsed time, active. Seven fields hold an entire cutscene state.

### `cut_init`

Empty list, self-transition, idle.

### `cut_add`

Capacity check and append - bounded list as always.

### `cut_play`

Validate both indices and that they differ. Set the pair, copy the source shot into `start`, reset the timer, activate. Returns whether it started.

### `cut_to`

Samples the camera *before* changing anything, stores that view in `start`, then aims at the new shot. Moving to the shot the camera already rests on is refused.

### `cut_update`

Idle does nothing. Otherwise accumulate and finish when the destination's duration elapses: snap `from` to `to`, clear active. The next sample is the destination shot exactly.

### `progress`

Idle or zero duration means 1 - fully at the destination. Otherwise the clamped ratio through the easing.

### `cut_sample`

Ease, then go from `start` to the destination: lerp position, target and fov. The duration field of the result is zero because it describes a camera, not a shot.

### `ease_in_out`

Clamp and smoothstep - the `0x30` curve, now for camera motion.

### `update` in the game

Transition, cube spin, and the two keys. `Space` goes to the shot after `cut.to`, so pressing it three times quickly ends at the third shot.

### `draw_world`

Sample, build the `Camera3D`, draw the scene. The camera data is the only link between the transition module and raylib.

## Under the hood

- **Splines for camera paths.** Lerping between two shots is straight; a sequence often uses Catmull-Rom through the positions for a curved path, with the same eased parameter.
- **Orientation interpolation.** For a free camera, slerp between quaternions avoids the artifacts of lerping Euler angles. A look-at camera sidesteps this by interpolating the target.
- **FOV versus dolly.** Zooming by narrowing the fov compresses perspective differently from moving closer - both are used for effect.
- **Cutscene systems.** Timelines of shots, events, dialogue and animation, often authored in an editor and serialized (`0x17`), with our struct as the runtime piece.
- **Weighted blending.** Instead of one transition, several shots can be weighted and blended (a virtual camera), which is how animation blend trees handle cameras too.
- **Interactions with shake.** `0x56` is applied *after* the sampled shot, as an offset, so a transition and a shake compose.
- **Fixed timestep.** Sampling at render time but updating at a fixed tick keeps transitions deterministic (`0x0B`).
- **Motion comfort.** Long blends with fov changes can be disorienting; games offer speed and intensity options.

## Testing

`make test` runs `tests/shot_test.c` against the real `shot.c`:

- init is empty and idle
- shots add up to capacity
- playing rejects equal and out-of-range indices, accepts a valid pair
- updating advances and finishes, leaving `from == to`
- sampling returns the source before playing, the midpoint halfway (position and fov), and the destination after finishing
- a new move during a blend starts at the current view, without a jump
- easing is 0 at 0, 1 at 1, symmetric at 0.5, slow at 0.25 and clamps outside

The midpoint test is the important one: it fails if position and fov use different parameters.

## Common mistakes

- **Interpolating position but not the target.** The camera's gaze swings wrongly.
- **Not clamping progress.** Overshoot before the finish.
- **Linear easing where a slow start is wanted.**
- **Using the source's duration instead of the destination's.** Ambiguous - pick one and document it.
- **Forgetting to reset `time` on finish.** The next transition starts already advanced.
- **Playing a shot to itself.** Division by zero or a wasted blend; rejected.
- **Resetting by re-initializing the list.** The shots are lost; reset indices instead.
- **Sampling before any shot exists.** Index 0 on an empty list - check `count`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The camera leaves and arrives softly, and the cube stays near the middle.
- Press `Space` in the middle of a move: the camera turns toward the next shot without a jump.
- `R` cuts back to the first shot at once.
- `make test` passes.

## Exercises

1. Add a cut mode: a duration of zero switches instantly.
2. Chain several shots automatically on a timer.
3. Use a Catmull-Rom spline through the shot positions.
4. Add a look-at roll or an up-vector per shot.
5. Add ease-in and ease-out variants selectable per shot.
6. Blend a shake (`0x56`) on top of the sampled camera.
7. Author the shots in a file and load them with `0x17`.
8. Add an event fired when a transition finishes.

## Answers

1. It works already: `progress` returns 1 for a duration of 0, and the next `cut_update` ends the blend. Set the duration of one shot to 0 to see it.
2. When `cut.active` is false, add `dt` to a timer. At 2 seconds call `cut_to` for the next shot and reset the timer.
3. Use the shot before `start` and the one after the destination as extra control points. The path then curves through the shots.
4. Add `Vector3 up` to `shot_t`, blend it like the position, normalize it, and pass it to the `Camera3D`.
5. Add an `ease` field and switch on it in `progress`: `t * t` for a slow start, `1 - (1 - t) * (1 - t)` for a soft end.
6. Add `shake_offset` times 0.01 to `pos` and `target` of the sampled shot, right before building the `Camera3D`.
7. Write one line per shot with 8 numbers. Read them in a loop and call `cut_add`.
8. Let `cut_update` return true in the frame in which the blend ends, and react to it in `update`.

## What you learned

- Shots are complete camera framings: position, target and fov.
- A transition tracks from/to, elapsed time and an active flag, and snaps on completion.
- Progress is normalized and eased; smoothstep has zero velocity at both ends.
- Interpolating all fields with one eased parameter keeps the camera coherent, and the target interpolation preserves framing.
- Idle is `from == to`, which makes sampling trivial.
- Chaining uses the current shot as the next source.

## Next

[Lesson 0x58 - Raycasting Renderer](chapter-0x58-raycasting-renderer.md): a Wolfenstein-style column raycaster, the start of block 12.
