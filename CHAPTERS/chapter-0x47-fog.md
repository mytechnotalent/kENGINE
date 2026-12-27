# Lesson 0x47 - Fog

> **Before you start:** [Lesson 0x46 - Frustum Culling](chapter-0x46-frustum-culling.md)
>
> **Goal:** fade the world with distance. Implement linear and exponential fog factors, blend object colors toward the fog color, and watch a corridor of pillars dissolve into the background. This closes block 9.
>
> **Files:** [`lessons/0x47-fog/`](../lessons/0x47-fog/)

Controls: `WASD` move, arrows look, `F` toggles linear/exponential, `Z`/`X` lower and raise the range or density, `Esc` exits.

By the end you will be able to explain why fog exists, the linear and exponential models, how a fog factor blends a color, where fog is applied in a pipeline, and why the background must match the fog color.

## What you need

- Lesson `0x46` finished
- `clang-format` for the format check

## Why fog

- **Depth cue:** distant things fade, like in real haze, which helps judge distance.
- **Atmosphere:** a color and density set a mood - gray rain, orange dusk, green swamp.
- **Hides the far plane:** objects pop out at the far clip distance; fog makes them invisible first.
- **Perceived performance:** detail you cannot see need not be drawn crisply, and level designers can end the world gracefully.
- **Style:** DOOM's darkness was a fog of sorts, and many retro games use fog as an aesthetic.

It is one of the cheapest effects in graphics: one blend per fragment.

## Fog models

### Linear

```
factor = (distance - near) / (far - near), clamped to 0..1
```

Clear until `near`, fully fogged at `far`, a straight ramp between. Easy to tune: two distances. The ramp has a visible start and end, which can look artificial.

### Exponential

```
factor = 1 - exp(-density * distance)
```

Starts at 0 at the eye and approaches 1 asymptotically, never fully reaching it. It matches how haze actually accumulates and has one knob, `density`. Exponential-squared (`1 - exp(-(density*d)²)`) stays clearer near the eye and thickens faster farther out. At density 0.02 and 10 units it gives 0.04 instead of 0.18; at 100 units it gives 0.98 instead of 0.86.

```
density 0.02:  d=10 -> 0.18   d=50 -> 0.63   d=100 -> 0.86
```

Our `fog_exp` clamps negative distances to 0, so the factor is always in `[0, 1)` for positive density.

## Applying fog

The factor blends the object color toward the fog color:

```
out = lerp(object, fog_color, factor)
```

Per channel, clamped, alpha unchanged - the same mix as `0x44`'s light blend. At factor 0 the object is untouched; at 1 it is exactly the fog color and disappears against a matching background.

**The background must match the fog color**, or distant objects fade to a color that differs from what is behind them and the illusion breaks. The demo clears the screen with the same `SKY` color it fogs toward.

## Where fog is computed

- **Per vertex:** cheap, coarse - a large triangle has one fog value per corner, interpolated. Fine for distant geometry.
- **Per fragment:** one exp or division per pixel - still cheap, and correct. This is what shaders do.
- **Post-process:** use the depth buffer to reconstruct distance and fog the whole image - ideal for combining with other effects (`0x2D`).
- **Fixed-function:** old OpenGL had `GL_FOG` built in; modern APIs leave it to shaders.

The demo computes per object (per pillar), a coarse version that still reads correctly along a corridor.

## Distance metric

Distance from the eye (radial) versus depth along the view axis:

- **Radial** fog is view-independent: turning the camera does not change an object's fog.
- **Depth-based** fog matches a projection plane and makes the corners of the screen *less* foggy. An object 10 units deep and 10 units to the side is 14.1 units away, but its depth is only 10. Turn toward it and its depth grows to 14.1, so its fog changes when you turn.

Most games use view-depth or a blend of both. The demo uses radial distance, which is the simplest and rotation-invariant.

## The demo

Forty-eight pillars stand in two rows, 3 units left and right of the middle, and recede along -z at four-unit spacing. The last pair is 104 units from the start, past the linear `far` of 90, so it has faded out completely. The rows leave the middle free: pillars placed exactly in line with the camera would hide behind the first one. Each frame, each pillar computes its fog factor by its distance from the camera and blends its base color toward the sky. The far ones vanish into the background. Fly forward and pillars emerge from the fog.

`F` switches linear/exponential, `Z`/`X` adjust `far` or `density`, so the difference between the models is immediate: linear has a hard start, exponential creeps in.

## New words

| Word | Meaning |
| --- | --- |
| fog | distance-based color fade |
| fog factor | 0 clear to 1 fully fogged |
| fog color | the color distant objects become |
| near / far | linear fog start and end |
| density | exponential fog rate |
| exponential fog | `1 - e^(-density*d)` |
| height fog | fog thicker near the ground |
| volumetric fog | fog computed through space with light shafts |
| radial distance | distance from the eye |
| view depth | distance along the view axis |
| skybox | background geometry or color |
| atmospheric perspective | the real-world haze this imitates |

## The code

```
src/
  main.c      <- entry point
  game.c      <- corridor, camera and toggles
  game.h
  fog.c       <- linear, exponential and color blend
  fog.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  fog_test.c  <- linear, inverted range, exponential, zero density, apply
```

`camera3d.c/.h` are identical to Lesson `0x1D` and are not repeated here.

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
// src/fog.h
#ifndef FOG_H
#define FOG_H

#include "raylib.h"

/**
 * @brief Fog settings
 */
typedef struct {
  Color color;   // Fog and background color.
  float near;    // Linear fog start distance.
  float far;     // Linear fog end distance.
  float density; // Exponential density per world unit.
} fog_t;

/**
 * @brief Linear fog factor
 *
 * @param f fog
 * @param dist distance from the eye
 * @return 0 near the eye, 1 past the far distance
 */
float fog_linear(const fog_t *f, float dist);

/**
 * @brief Exponential fog factor
 *
 * @param f fog
 * @param dist distance from the eye
 * @return 0 at the eye, approaching 1 far away
 */
float fog_exp(const fog_t *f, float dist);

/**
 * @brief Blend a color toward the fog color
 *
 * @param f fog
 * @param c object color
 * @param factor fog amount, 0 for the object and 1 for full fog
 * @return blended color, alpha unchanged
 */
Color fog_apply(const fog_t *f, Color c, float factor);

#endif // FOG_H
```

```c
// src/fog.c
#include "fog.h"
#include <math.h>

/**
 * @brief Blend one channel
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return blended channel
 */
static unsigned char mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

float fog_linear(const fog_t *f, float dist) {
  if (f->far <= f->near)
    return dist >= f->far ? 1.0f : 0.0f;
  float k = (dist - f->near) / (f->far - f->near);
  return k < 0.0f ? 0.0f : (k > 1.0f ? 1.0f : k);
}

float fog_exp(const fog_t *f, float dist) {
  float d = dist > 0.0f ? dist : 0.0f;
  return 1.0f - expf(-f->density * d);
}

Color fog_apply(const fog_t *f, Color c, float factor) {
  factor = factor < 0.0f ? 0.0f : (factor > 1.0f ? 1.0f : factor);
  return (Color){mix(c.r, f->color.r, factor), mix(c.g, f->color.g, factor),
                 mix(c.b, f->color.b, factor), c.a};
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "fog.h"
#include "raylib.h"
#include "raymath.h"

// Number of pillars, two per row.
#define COUNT 48
// Distance of each pillar row from the middle of the corridor.
#define HALF_W 3.0f
// Spacing along -z.
#define SPACING 4.0f
// Pillar size.
#define PILLAR 2.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Background and fog color.
static const Color SKY = {36, 40, 54, 255};
// Pillar base colors.
static const Color BASES[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// Fog settings.
static fog_t fog = {SKY, 8.0f, 90.0f, 0.02f};
// The camera.
static cam_t cam;
// Exponential mode.
static bool exponential;

/**
 * @brief Fog factor under the current mode
 *
 * @param dist distance from the eye
 * @return 0..1
 */
static float factor(float dist) {
  return exponential ? fog_exp(&fog, dist) : fog_linear(&fog, dist);
}

/**
 * @brief Center of one pillar; even on the left, odd on the right
 *
 * @param i pillar index
 * @return world position
 */
static Vector3 pillar_pos(int i) {
  float x = i % 2 ? HALF_W : -HALF_W;
  return (Vector3){x, 1.0f, -(float)(i / 2 + 1) * SPACING};
}

/**
 * @brief Draw the pillars, each fogged by its distance
 *
 * @param none
 * @return none
 */
static void draw_pillars(void) {
  for (int i = 0; i < COUNT; ++i) {
    Vector3 p = pillar_pos(i);
    float d = Vector3Distance(p, cam.pos);
    DrawCube(p, PILLAR, PILLAR, PILLAR,
             fog_apply(&fog, BASES[i % 4], factor(d)));
  }
}

/**
 * @brief One key pair as -1, 0 or 1
 *
 * @param pos key for the positive direction
 * @param neg key for the negative direction
 * @return axis value
 */
static float axis(int pos, int neg) {
  return (float)IsKeyDown(pos) - (float)IsKeyDown(neg);
}

/**
 * @brief Turn and move the camera
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Move the fog range or density
 *
 * @param dfar change in far distance
 * @param dden change in density
 * @return none
 */
static void adjust(float dfar, float dden) {
  fog.far = Clamp(fog.far + dfar, 10.0f, 200.0f);
  fog.density = Clamp(fog.density + dden, 0.0f, 0.2f);
}

/**
 * @brief Read the mode and adjustment keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_F))
    exponential = !exponential;
  if (IsKeyPressed(KEY_X))
    adjust(10.0f, 0.005f);
  if (IsKeyPressed(KEY_Z))
    adjust(-10.0f, -0.005f);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  update_keys();
}

/**
 * @brief Draw the mode and the fog values
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s  far %.0f  density %.3f",
                      exponential ? "exp" : "linear", fog.far, fog.density),
           10, 10, 16, RAYWHITE);
  DrawText("WASD move  arrows look  F: mode  Z/X: adjust  Esc quit", 10, 30, 16,
           LIGHTGRAY);
}

/**
 * @brief Draw the 3D corridor
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(40, 1.0f);
  draw_pillars();
  EndMode3D();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(SKY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x47: Fog");
  cam = (cam_t){{0, 2, 8}, 0.0f, -0.1f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x47-fog
make run
```

Walk forward: pillars emerge from the haze. Press `F`: linear fog starts abruptly at the near distance while exponential creeps in from the eye.

## Line by line

### `mix`

One channel lerp with a clamp before the cast - the rule from every color blend in the book.

### `fog_linear`

Degenerate range guard (inverted or equal near/far becomes a step), then the normalized ramp clamped to `0..1`. Distances before `near` are 0, after `far` are 1.

### `fog_exp`

Negative distances clamp to 0 so the factor never goes negative; `1 - e^(-density*d)` is 0 at the eye and rises toward 1. Density 0 gives exactly 0 - clear air.

### `fog_apply`

Clamp the factor, blend each channel toward the fog color, keep alpha. Full fog returns the fog color exactly, which is what makes objects disappear against a matching background.

### `factor`

Mode switch between the two models.

### `pillar_pos`

`i % 2` picks the side and `i / 2` the row. Pillar 5 is odd, so `x = 3`; its row is 2, so `z = -(2 + 1) * 4 = -12`.

### `draw_pillars`

For each pillar: its world position, the radial distance to the camera, the factor, and the blended color. The loop is the whole demo - fog needs no shader here.

### `update_camera` and `axis`

The standard fly camera from previous lessons.

### `adjust`

Clamps both the linear `far` and the exponential `density` so the keys always do something sensible in either mode.

### `update_keys`

`F` toggles, `Z`/`X` adjust both parameters at once.

### `draw_hud`, `draw_world`, `draw`, `loop`, `game_run`

Text over the corridor, the 3D block, the frame, the loop.

## Under the hood

- **Fog in the pipeline.** Applied after texturing and before or with the final color write. It is a per-fragment blend, so it composes with lighting (`0x44`) by blending after lighting.
- **Fog and transparency.** Fogged transparent sprites still blend - usually fog first, then alpha. Sorting (`0x45`) still applies.
- **Depth-based fog.** Using the depth buffer gives exact per-pixel distance in a post-process, and lets fog coexist with any amount of geometry (`0x2D`).
- **Volumetric fog.** Raymarched through a density field with light scattering, producing light shafts - far more expensive, far more atmospheric.
- **Height fog.** Density falling with height, so valleys pool with mist - a common level-look technique.
- **DOOM's colormap** was fog made literal: distance darkened palette entries (`0x44`). Modern fog is the same idea in color space.
- **Skybox matching.** The horizon color must equal the fog color or the world edge shows.
- **Gamma.** Blending in sRGB is not physically linear; subtle for fog, noticeable in gradients.
- **Performance.** One exp per fragment is cheap; per-vertex is cheaper; post-process is one fullscreen pass.

## Testing

`make test` runs `tests/fog_test.c` against the real `fog.c`:

- linear is 0 before near, 1 at and beyond far, and 0.5 in the middle
- an inverted range degrades to a step instead of dividing by a negative span
- exponential is 0 at the eye, monotonic, and near 1 far away
- zero density leaves everything clear
- applying 0, 0.5 and 1 reaches the object color, the midpoint and the fog color, with alpha preserved

The inverted-range and zero-density cases pin the two guards that would otherwise produce division by zero or negative factors.

## Common mistakes

- **Background color different from fog color.** Objects fade to a visible mismatch.
- **No range guard.** Inverted near/far gives negative factors.
- **Negative distances in exponential fog.** The factor goes negative or wraps.
- **Forgetting to clamp the factor in apply.** Channel values leave `0..255`.
- **Fogging the skybox twice.** Sky and fog colors disagree.
- **Applying fog before lighting.** The light then brightens the fog.
- **Fog on the HUD.** Interface elements fade with the world - draw UI after.
- **Radial fog where depth was intended.** Corners look different.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The far end of the corridor blends into the background, and pillars emerge as you walk forward.
- `Z` pulls the fog closer and `X` pushes it away; the arrows only turn the view.
- You can compute the linear factor at 49 units with near 8 and far 90: `(49 - 8) / 82 = 0.5`.
- `make test` passes.

## Exercises

1. Add exponential-squared fog and compare.
2. Implement height fog with a vertical density falloff.
3. Move fog to a fragment shader with the depth texture from `0x25`.
4. Blend radial and depth-based distance.
5. Add a day/night fog color that changes over time.
6. Fog the grid lines too, by drawing them as fogged quads.
7. Add a volumetric light shaft with raymarching.
8. Compare the fog factor at several distances in a table.

## Answers

1. Return `1 - expf(-x * x)` with `x = density * dist`. It starts flat, like still air close to you.
2. Multiply the density by `expf(-height * k)`. With `k = 0.5`, fog 2 units up has 37% of its ground density.
3. Rebuild the distance from the depth value with `near * far / (far - d * (far - near))`, then mix toward the fog color in the shader.
4. Use `lerp(radial, depth, 0.5)`. For the object at depth 10 and distance 14.1 that is 12.05.
5. Interpolate the fog color between two colors with `ColorLerp`, and clear the background with the same color.
6. Draw each line as short pieces and give each piece the fog of its middle. The lines then end in the haze too.
7. March along the ray in steps, add the light reaching each point times the density, and stop at the depth of the scene.
8. With near 8, far 90 and density 0.02: at 10 units 0.02 and 0.18, at 50 units 0.51 and 0.63, at 100 units 1.00 and 0.86 (linear, exponential).

## What you learned

- Fog fades distant objects toward a background color for depth, mood and hiding the far plane.
- Linear fog ramps between near and far; exponential fog accumulates with density.
- A fog factor blends per channel toward the fog color, with alpha preserved.
- The background must match the fog color for objects to disappear cleanly.
- Fog can be computed per object, per vertex, per fragment or in a post-process pass.
- Radial and depth-based distances differ, and both have uses.
- The same idea powered DOOM's darkness through its colormap.

## Next

[Lesson 0x48 - 3D Collision](chapter-0x48-3d-collision.md): boxes, spheres and swept tests in a 3D world - the start of block 10.
