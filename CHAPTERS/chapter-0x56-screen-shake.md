# Lesson 0x56 - Screen Shake

> **Before you start:** [Lesson 0x55 - Debug 3D](chapter-0x55-debug-3d.md)
>
> **Goal:** add impact feedback the good way. Events add *trauma*, the visible shake is trauma squared, and the offset comes from smooth noise rather than per-frame randomness - so it decays naturally instead of strobing. The shake math is tested; the demo shakes a 2D scene.
>
> **Files:** [`lessons/0x56-screen-shake/`](../lessons/0x56-screen-shake/)

Controls: `Space` shakes, `R` resets, `Esc` exits.

By the end you will be able to explain the trauma model, why the shake is squared, why smooth noise beats random offsets, and how shake is applied as a transform.

## What you need

- Lesson `0x55` finished
- `clang-format` for the format check

## The trauma model

A common mistake is to shake with a random offset that decays linearly:

```c
offset = random(-1, 1) * intensity;   // every frame
intensity -= decay * dt;
```

It looks like vibration, not impact - the random sign flips every frame and the decay feels abrupt.

The better model (popularized by Squirrel Eiserloh's "juicing" talk):

```
trauma  in 0..1       events add, linear decay
amount  = trauma²    drives the offset
offset  = amount * max_offset * noise(seed, time * frequency)
angle   = amount * max_angle  * noise(seed2, time * frequency)
```

- **Trauma accumulates and clamps at 1.** A small hit adds 0.2, a big one 0.6, several stack.
- **Amount is squared.** `0.5² = 0.25`: small trauma is barely felt, big trauma is strong, and the decay slows perceptually - a natural falloff without tuning a curve.
- **Offset uses smooth noise**, sampled at a frequency - not a new random each frame. Neighboring frames are close, so it looks like a moving camera, not a broken one.
- **Rotation adds a lot** of perceived violence for one extra line.

`shake_update` decays trauma and advances the noise clock; the rest is read-only.

## Smooth noise

We need a function of time that is smooth, bounded and looks random:

```
value noise: hash the integer lattice, interpolate with smoothstep
```

```c
int i = (int)floorf(t);
float f = t - (float)i;
f = f * f * (3.0f - 2.0f * f);          // smoothstep
return lerp(hash(i, seed), hash(i + 1, seed), f) * 2.0f - 1.0f;
```

The hash (`0x0E`, `0x54`) gives a value per integer, the smoothstep joins them with zero slope at each point, and the result maps to `-1..1`. Each seed gives a different list of values, and with it independent x, y and angle channels.

Frequency controls how fast it wiggles: `time * 25` means a new wiggle about 25 times per second - fast enough for impact, smooth enough not to strobe.

## Applying the shake

Two options:

- **Transform the whole scene:** `rlPushMatrix`, translate by the offset, rotate by the angle, draw, `rlPopMatrix`. Works for 2D and for UI-adjacent layers.
- **Offset the camera:** add the shake to the camera position after collision (`0x51`), so the world moves but the HUD does not.

The demo uses a matrix transform around the world drawing, keeping the HUD steady - shaking the HUD too would look broken rather than impactful.

## Accessibility

Screen shake causes real discomfort for some players, and is a known migraine trigger. Every game with shake should offer a reduce or disable option - the `shake` struct being one tunable (set offset and angle to zero) makes that trivial.

## The demo

Rectangles, a circle, a triangle and a line drawn under the shake transform. `Space` adds 0.6 trauma; the bars show trauma and amount; the scene jolts and settles. At 1.5 trauma per second, 0.6 is gone after `0.6 / 1.5 = 0.4` seconds. Press `Space` several times to fill the bar to 1.0, which takes 0.67 seconds to empty.

## New words

| Word | Meaning |
| --- | --- |
| trauma | accumulated shake energy, 0..1 |
| amount | perceptual shake, trauma squared |
| decay | trauma lost per second |
| frequency | noise speed |
| value noise | smooth interpolation of hashed lattice values |
| seed | selects an independent noise sequence |
| camera shake | offsetting the camera instead of the scene |
| hit stop | freezing time briefly for impact |
| directional shake | impulse along a hit direction |
| comfort options | player settings to reduce motion |

## The code

```
src/
  main.c      <- entry point
  game.c      <- scene, transform and bars
  game.h
  shake.c     <- trauma, noise, offset and angle
  shake.h
tests/
  shake_test.c <- trauma, amount, noise, bounds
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
// src/shake.h
#ifndef SHAKE_H
#define SHAKE_H

#include "raylib.h"

/**
 * @brief Trauma-based screen shake state
 */
typedef struct {
  float trauma;    // 0..1, what events add.
  float decay;     // Trauma lost per second.
  float offset;    // Maximum translation in pixels.
  float angle;     // Maximum rotation in degrees.
  float frequency; // Noise speed.
  float time;      // Seconds since the shake started.
} shake_t;

/**
 * @brief Start with no trauma
 *
 * @param s shake
 * @param decay trauma lost per second
 * @param offset maximum translation in pixels
 * @param angle maximum rotation in degrees
 * @return none
 */
void shake_init(shake_t *s, float decay, float offset, float angle);

/**
 * @brief Add an event's trauma
 *
 * @param s shake
 * @param amount trauma to add, clamped to a total of 1
 * @return none
 */
void shake_add(shake_t *s, float amount);

/**
 * @brief Advance time and decay trauma
 *
 * @param s shake
 * @param dt seconds since the last frame
 * @return none
 */
void shake_update(shake_t *s, float dt);

/**
 * @brief Amount of shake, trauma squared
 *
 * @param s shake
 * @return 0..1
 */
float shake_amount(const shake_t *s);

/**
 * @brief Smooth signed noise for one seed
 *
 * @param seed selects the sequence
 * @param t time
 * @return -1..1
 */
float shake_noise(float seed, float t);

/**
 * @brief Current camera translation
 *
 * @param s shake
 * @return offset in pixels
 */
Vector2 shake_offset(const shake_t *s);

/**
 * @brief Current camera rotation
 *
 * @param s shake
 * @return degrees
 */
float shake_angle(const shake_t *s);

#endif // SHAKE_H
```

```c
// src/shake.c
#include "shake.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Hash a lattice point to 0..1
 *
 * @param i lattice index
 * @param seed unused constant
 * @return value in 0..1
 */
static float hash01(int i, int seed) {
  unsigned h = (unsigned)i * 374761393u + (unsigned)seed * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (float)((h ^ (h >> 16)) & 0xFFFFFFu) / 16777215.0f;
}

void shake_init(shake_t *s, float decay, float offset, float angle) {
  s->trauma = 0.0f;
  s->decay = decay;
  s->offset = offset;
  s->angle = angle;
  s->frequency = 25.0f;
  s->time = 0.0f;
}

void shake_add(shake_t *s, float amount) {
  s->trauma = Clamp(s->trauma + amount, 0.0f, 1.0f);
}

void shake_update(shake_t *s, float dt) {
  s->time += dt;
  s->trauma = fmaxf(s->trauma - s->decay * dt, 0.0f);
}

float shake_amount(const shake_t *s) { return s->trauma * s->trauma; }

/**
 * @brief Interpolate two values
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return interpolated value
 */
static float lerp01(float a, float b, float t) { return a + (b - a) * t; }

float shake_noise(float seed, float t) {
  int i = (int)floorf(t), k = (int)seed;
  float f = t - (float)i;
  f = f * f * (3.0f - 2.0f * f);
  return lerp01(hash01(i, k), hash01(i + 1, k), f) * 2.0f - 1.0f;
}

Vector2 shake_offset(const shake_t *s) {
  float a = shake_amount(s) * s->offset;
  float t = s->time * s->frequency;
  return (Vector2){a * shake_noise(1.0f, t), a * shake_noise(2.0f, t)};
}

float shake_angle(const shake_t *s) {
  return shake_amount(s) * s->angle * shake_noise(3.0f, s->time * s->frequency);
}
```

```c
// src/game.c
#include "game.h"
#include "shake.h"
#include "raylib.h"
#include "rlgl.h"

// Maximum offset in pixels and rotation in degrees.
#define OFFSET 24.0f
#define ANGLE 2.0f
// Trauma lost per second.
#define DECAY 1.5f

// Shake state.
static shake_t shake;

/**
 * @brief Draw the scene that gets shaken
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawRectangle(60, 60, 160, 90, LIGHTGRAY);
  DrawCircle(400, 225, 70, ORANGE);
  DrawTriangle((Vector2){560, 120}, (Vector2){520, 220}, (Vector2){620, 220},
               SKYBLUE);
  DrawText("shake me", 340, 60, 20, DARKGRAY);
  DrawLine(40, 360, 760, 360, MAROON);
}

/**
 * @brief Shift the view and turn it about the middle of the window
 *
 * @param o offset in pixels
 * @return none
 */
static void apply_shake(Vector2 o) {
  float cx = SCREEN_W / 2.0f, cy = SCREEN_H / 2.0f;
  rlTranslatef(cx + o.x, cy + o.y, 0.0f);
  rlRotatef(shake_angle(&shake), 0, 0, 1);
  rlTranslatef(-cx, -cy, 0.0f);
}

/**
 * @brief Draw the world under the shake transform
 *
 * @param none
 * @return none
 */
static void draw_shaken(void) {
  rlPushMatrix();
  apply_shake(shake_offset(&shake));
  draw_world();
  rlPopMatrix();
}

/**
 * @brief Read the shake and reset keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    shake_add(&shake, 0.6f);
  if (IsKeyPressed(KEY_R))
    shake.trauma = 0.0f;
}

/**
 * @brief Draw one labeled bar
 *
 * @param label text
 * @param v value 0..1
 * @param y top in pixels
 * @return none
 */
static void bar(const char *label, float v, int y) {
  DrawText(label, 10, y, 16, DARKGRAY);
  DrawRectangle(80, y, (int)(v * 200.0f), 10, MAROON);
}

/**
 * @brief Draw the trauma and amount bars
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  bar("trauma", shake.trauma, 380);
  bar("amount", shake_amount(&shake), 400);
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
  draw_shaken();
  draw_hud();
  DrawText("Space: shake  R: reset  Esc quit", 250, 390, 16, GRAY);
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
    shake_update(&shake, GetFrameTime());
    update_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x56: Screen Shake");
  shake_init(&shake, DECAY, OFFSET, ANGLE);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x56-screen-shake
make run
```

Press `Space`: the scene jolts and settles, with the bars showing trauma and trauma².

## Line by line

### `hash01`

An integer lattice value from a mix of multipliers and xorshift - the `0x54` hash, here for noise lattice points.

### `shake_init`

No trauma, plus the tunables: decay rate, maximum offset and angle, noise frequency, clock.

### `shake_add`

Accumulate and clamp - several events stack up to a full shake, never beyond.

### `shake_update`

Advance the clock and reduce trauma, floored at zero. Linear decay plus the squared amount gives the perceptual falloff.

### `shake_amount`

One multiply: `trauma * trauma`.

### `lerp01` and `shake_noise`

Interpolate hashed lattice values with smoothstep, remapped to `-1..1`. The seed goes into the hash, so every seed has its own list of random values. Shifting one list by some seconds would not be enough: the vertical movement would repeat the horizontal one a moment later.

### `shake_offset`

Amount times maximum offset, times noise on two seeds at the shared clock - a 2D wobble. Because the amount scales everything, zero trauma means exactly zero offset.

### `shake_angle`

The same for rotation with a third seed.

### `draw_world`

Shapes to shake: a rectangle, circle, triangle, text and line - something with edges so the shake is visible.

### `draw_shaken`

Push the matrix, apply the shake, draw, pop. The transform applies to everything drawn inside, and the pop restores the HUD's coordinates.

### `apply_shake`

A rotation always turns around the point `(0, 0)`, the top-left corner of the window. To turn around the middle, the last line moves the middle of the picture to `(0, 0)`, the rotation turns it, and the first line moves it back, plus the shake offset. The calls are written in the opposite order of what happens to a point (`0x0D`). Without this, 2 degrees would push the far corner `918 * 0.035 = 32` pixels away, more than the offset itself.

### `update_keys` and the bars

Space adds trauma, `R` clears it; the bars visualize trauma and its square, so the difference between them is visible.

### `loop` and `game_run`

Decay by `dt`, read keys, draw - and the same frame skeleton as always.

## Under the hood

- **Random per frame versus noise.** A random offset each frame is vibration; smooth noise is a camera being buffeted. The frequency controls the character.
- **Squared trauma.** It shapes the decay curve for free: fast drop at first, gentle tail, and small events barely register.
- **Directional shake.** An impulse from a hit direction can offset the noise (or drive a spring toward a direction), giving a kick rather than a wobble.
- **Hit stop.** Freezing updates for a few frames on impact, combined with shake, feels far stronger than either alone.
- **Camera versus world versus UI.** Shaking the camera moves the view; shaking the world matrix moves the scene; shaking the HUD looks like a bug. Pick deliberately.
- **3D application.** Add the offset to the camera position (after `0x51`'s boom) and the angle to its rotation - the same numbers, applied to the view matrix.
- **Frame-rate independence.** Decay is per second; the noise clock is per second; both behave at any FPS.
- **Accumulation and caps.** Clamping trauma keeps stacked explosions from becoming nauseating - and a comfort setting can scale it down.
- **Alternative models.** Spring-damper shake (physical, directional) and Perlin-noise shake (smoother) are common; the trauma model is the simplest good default.

## Testing

`make test` runs `tests/shake_test.c` against the real `shake.c`:

- trauma starts at zero, adds clamp at one, decays by `decay * dt`, and floors at zero
- amount is trauma squared
- noise stays in `-1..1`, changes continuously, and differs between seeds, also when one is shifted in time
- offset and angle are zero at rest and within their maxima at full trauma

The continuity test is the one that distinguishes noise from per-frame randomness.

## Common mistakes

- **A new random offset every frame.** Strobing instead of shake.
- **Using trauma directly instead of its square.** The decay feels wrong.
- **Not clamping trauma.** Stacked events become extreme.
- **Shaking the HUD with the world.**
- **Forgetting to restore the matrix.** Everything after is offset.
- **Frame-dependent decay.** Multiply by `dt`.
- **No comfort option.** A real accessibility issue.
- **Same seed for x, y and angle.** The axes move in lockstep.

## Checkpoint

Before moving on, check that you can say yes to each line:

- One press of `Space` shakes the scene for about 0.4 seconds, and the bars stay still.
- The amount bar is always shorter than the trauma bar, except at 0 and 1.
- You can compute the amount for trauma 0.6: 0.36, so the offset is at most 8.6 of 24 pixels.
- `make test` passes.

## Exercises

1. Add directional shake from a hit vector.
2. Add hit stop on the same key.
3. Add a comfort setting that scales offset and angle.
4. Shake a 3D camera in the room from `0x41`.
5. Add a spring-damper shake and compare.
6. Draw the noise curves for the three seeds.
7. Decay with an exponential instead of linear and compare.
8. Shake the UI deliberately and explain why games rarely do.

## Answers

1. Add `hit * amount * 20` to the offset, with `hit` as a unit vector away from the blow.
2. Keep a timer of 0.05 seconds and pass `dt = 0` to the world while it runs. Update the shake with the real `dt`.
3. Multiply the results of `shake_offset` and `shake_angle` by a setting from 0 to 1. At 0 the game never moves the view.
4. Add the offset times 0.01 to the camera position along its right and up vectors, after moving the player.
5. Give the offset a velocity: `v += (-k * x - c * v) * dt; x += v * dt`. With `k = 200` and `c = 12` it swings back and forth a few times and rests.
6. Call `shake_noise(seed, t)` for 200 values of `t` and connect them with lines. Three different curves appear.
7. Use `trauma *= expf(-3 * dt)`. It never reaches exactly 0, so stop below 0.01.
8. Move `draw_hud` between push and pop. The numbers become hard to read at the moment you need them, which is why games keep them still.

## What you learned

- Trauma accumulates from events, is clamped and decays, and the visible amount is its square.
- Smooth noise at a frequency gives camera-like shake; per-frame randomness strobes.
- Independent seeds give independent x, y and rotation channels.
- The shake is applied as a transform (matrix or camera offset), keeping the HUD steady.
- Rotation adds perceived intensity cheaply.
- Comfort options are part of correct shake design.

## Next

[Lesson 0x57 - Camera Transitions](chapter-0x57-camera-transitions.md): easing between camera positions for intros, cutscenes and death cams.
