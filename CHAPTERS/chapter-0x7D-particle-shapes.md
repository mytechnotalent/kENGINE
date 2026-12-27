# Lesson 0x7D - Particle Shapes

> **Before you start:** [Lesson 0x7C - Particle Emitters](chapter-0x7C-particle-emitters.md)
>
> **Goal:** one particle, several looks. A draw-geometry function turns a particle's position, velocity, size and remaining life into what the renderer needs - a dot, a motion streak or an expanding ring - and the demo switches between them. The geometry is tested.
>
> **Files:** [`lessons/0x7D-particle-shapes/`](../lessons/0x7D-particle-shapes/)

Controls: `1` point, `2` streak, `3` ring, `Esc` exits.

By the end you will be able to explain why particle visuals are separate from particle simulation, how a streak derives from velocity, why a ring's radius grows as life falls, and how alpha ties the drawing to the lifetime.

## What you need

- Lesson `0x7C` (particle emitters) finished
- `clang-format` for the format check

## Simulation versus appearance

`0x7C` spawned particles and moved them. This lesson is about how they *look*: the same pool of particles can be dots, sparks or shockwaves depending on one function.

```c
typedef struct {
  Vector2 a;    // Start or center.
  Vector2 b;    // Streak end.
  float radius; // Dot radius, streak width, ring radius.
  float alpha;  // 0..1 opacity.
} pdraw_t;
```

The renderer receives this and draws lines, circles or rings. Keeping the geometry computation pure means the look can be tested with no window.

## The three shapes

**Point** - a dot at the position:

```
{pos, pos, size, life}
```

**Streak** - a line from the particle backward along its velocity:

```c
Vector2 tail = Vector2Subtract(pos, Vector2Scale(unit(vel), size * 2.0f));
return (pdraw_t){pos, tail, size * 0.5f, a};
```

The head is the particle, the tail is behind it - opposite the direction of motion - like motion blur. The length is twice the size and the width half of it: at size 8 the streak is 16 pixels long and 4 wide, at any speed. Making it longer for fast particles is an exercise. A zero velocity has no direction, so the guard returns a zero unit vector and the streak collapses to a point rather than producing NaN.

**Ring** - an outline that expands as the particle dies:

```c
float radius = kind == PS_RING ? size * (1.0f - a) : size;
```

At birth (`life = 1`) the radius is zero; at death (`life = 0`) it is the full size - a shockwave. Inverting life is the whole trick.

## Alpha from life

Every shape sets `alpha = clamp01(life)`, and the demo fades the color by it:

```c
Color c = Fade(MAROON, d.alpha);
```

So every particle fades as it dies. A dot and a streak keep their size, a ring grows. The lifetime drives the opacity of all three and the geometry of the ring, and clamping keeps a negative life (one frame past death) from producing negative alpha.

## Drawing

```c
if (shape == PS_STREAK)
  DrawLineEx(d.a, d.b, d.radius, c);
else if (shape == PS_RING)
  DrawCircleLines((int)d.a.x, (int)d.a.y, d.radius, c);
else
  DrawCircleV(d.a, d.radius, c);
```

Each shape maps to one raylib primitive. A real engine would batch these into a vertex buffer, but the idea is identical: geometry + color per particle.

## The demo

Sixty particles burst from the center in random directions, drag, age and respawn. Press `1`, `2`, `3`: the same motion becomes dots, comets or rings - the clearest possible demonstration that appearance is independent of simulation.

## New words

| Word | Meaning |
| --- | --- |
| draw geometry | the shape data computed for one particle |
| streak | line along the direction of motion |
| ring | expanding outline |
| unit vector | direction with length 1 |
| alpha | opacity |
| clamp | restrict to a range |
| degenerate | input where a formula breaks (zero velocity) |
| primitive | basic drawable (circle, line) |

## The code

```
src/
  main.c      <- entry point
  game.c      <- particles and the shape switch
  game.h
  pshape.c    <- draw geometry per shape
  pshape.h
tests/
  pshape_test.c <- point, streak, still streak, ring, clamp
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
// src/pshape.h
#ifndef PSHAPE_H
#define PSHAPE_H

#include "raylib.h"

/**
 * @brief Kinds of particle drawing
 */
typedef enum {
  PS_POINT,  // Small dot.
  PS_STREAK, // Line along the velocity.
  PS_RING,   // Expanding outline.
  PS_KINDS,  // Number of kinds.
} pshape_t;

/**
 * @brief Geometry for one particle draw
 */
typedef struct {
  Vector2 a;    // Start or center.
  Vector2 b;    // Streak end.
  float radius; // Dot radius, streak width, ring radius.
  float alpha;  // 0..1 opacity.
} pdraw_t;

/**
 * @brief Compute the draw geometry of one particle
 *
 * @param kind drawing kind
 * @param pos center
 * @param vel velocity
 * @param size base size in pixels
 * @param life remaining life, 0..1
 * @return geometry
 */
pdraw_t shape_of(pshape_t kind, Vector2 pos, Vector2 vel, float size,
                 float life);

#endif // PSHAPE_H
```

```c
// src/pshape.c
#include "pshape.h"
#include "raymath.h"

/**
 * @brief Unit vector, or zero for a zero input
 *
 * @param v vector
 * @return unit vector
 */
static Vector2 unit(Vector2 v) {
  float len = Vector2Length(v);
  return len > 0.0001f ? Vector2Scale(v, 1.0f / len) : (Vector2){0};
}

/**
 * @brief Clamp a value to 0..1
 *
 * @param v value
 * @return clamped value
 */
static float clamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

/**
 * @brief Geometry for a motion streak
 *
 * @param pos head
 * @param vel velocity
 * @param size base size
 * @param a alpha
 * @return geometry
 */
static pdraw_t streak(Vector2 pos, Vector2 vel, float size, float a) {
  Vector2 tail = Vector2Subtract(pos, Vector2Scale(unit(vel), size * 2.0f));
  return (pdraw_t){pos, tail, size * 0.5f, a};
}

pdraw_t shape_of(pshape_t kind, Vector2 pos, Vector2 vel, float size,
                 float life) {
  float a = clamp01(life);
  if (kind == PS_STREAK)
    return streak(pos, vel, size, a);
  float radius = kind == PS_RING ? size * (1.0f - a) : size;
  return (pdraw_t){pos, pos, radius, a};
}
```

```c
// src/game.c
#include "game.h"
#include "pshape.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Particles on screen.
#define COUNT 60
// Base particle size in pixels.
#define SIZE 9.0f
// Drag applied to velocity.
#define DRAG 1.6f

/**
 * @brief One particle
 */
typedef struct {
  Vector2 pos; // Center.
  Vector2 vel; // Velocity.
  float life;  // Remaining life, 0..1.
} part_t;

// The particles.
static part_t p[COUNT];
// Drawing kind.
static pshape_t shape = PS_POINT;

/**
 * @brief A fresh particle at the center
 *
 * @param none
 * @return particle
 */
static part_t spawn(void) {
  float a = (float)GetRandomValue(0, 359) * DEG2RAD;
  float sp = (float)GetRandomValue(80, 220);
  return (part_t){{400, 300}, {cosf(a) * sp, sinf(a) * sp}, 1.0f};
}

/**
 * @brief Move, age and respawn one particle
 *
 * @param q particle
 * @param dt seconds
 * @return none
 */
static void step(part_t *q, float dt) {
  q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
  q->vel = Vector2Scale(q->vel, 1.0f - DRAG * dt);
  q->life -= dt * 0.6f;
  if (q->life <= 0.0f)
    *q = spawn();
}

/**
 * @brief Read the shape keys
 *
 * @param none
 * @return none
 */
static void read_shape(void) {
  if (IsKeyPressed(KEY_ONE))
    shape = PS_POINT;
  if (IsKeyPressed(KEY_TWO))
    shape = PS_STREAK;
  if (IsKeyPressed(KEY_THREE))
    shape = PS_RING;
}

/**
 * @brief Move, age and respawn the particles
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  for (int i = 0; i < COUNT; ++i)
    step(&p[i], dt);
  read_shape();
}

/**
 * @brief Draw a pose with the primitive its shape needs
 *
 * @param shape drawing kind
 * @param d pose
 * @param c color
 * @return none
 */
static void draw_pose(pshape_t shape, pdraw_t d, Color c) {
  if (shape == PS_STREAK)
    DrawLineEx(d.a, d.b, d.radius, c);
  else if (shape == PS_RING)
    DrawCircleLines((int)d.a.x, (int)d.a.y, d.radius, c);
  else
    DrawCircleV(d.a, d.radius, c);
}

/**
 * @brief Draw one particle with the current shape
 *
 * @param q particle
 * @return none
 */
static void draw_one(const part_t *q) {
  pdraw_t d = shape_of(shape, q->pos, q->vel, SIZE, q->life);
  draw_pose(shape, d, Fade(MAROON, d.alpha));
}

/**
 * @brief Draw every particle
 *
 * @param none
 * @return none
 */
static void draw_all(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_one(&p[i]);
}

/**
 * @brief Draw the shape name and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"point", "streak", "ring"};
  DrawText(TextFormat("shape: %s", names[shape]), 10, 10, 20, DARKGRAY);
  DrawText("1 point  2 streak  3 ring   Esc quit", 10, 40, 16, GRAY);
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
  draw_all();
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
 * @brief Seed the particles
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  for (int i = 0; i < COUNT; ++i)
    p[i] = spawn();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7D: Shapes");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x7D-particle-shapes
make run
```

Press `1`, `2`, `3` and watch the same burst become soft dots, comet tails, or expanding rings.

## Line by line

### `pshape_t` and `pdraw_t`

The shape kinds and the geometry they produce: two points, a radius and an alpha. One struct serves all three drawings.

### `unit`

Normalize with a zero guard - the degenerate case that would otherwise divide by zero.

### `clamp01`

Keeps life-derived values in `0..1`.

### `streak`

Tail = head minus the unit direction times twice the size. The width is half the size. With zero velocity the unit is zero and the tail equals the head.

### `shape_of`

Clamp life first. Streaks take their own path. Rings invert life for the radius; everything else uses the base radius. All shapes share the position and alpha.

### `part_t`, `p`, `shape`

The demo's pool and the selected drawing.

### `spawn`

Random direction and speed via raylib's generator, full life. The randomness is the demo's, not the lesson's - `0x0E` covers seeded generators.

### `update`

Integrate, drag, age, respawn; then the shape keys.

### `draw_one`

Geometry from the module, color faded by alpha, and a primitive per shape - `DrawLineEx` for the streak, `DrawCircleLines` for the ring, `DrawCircleV` for the dot.

### `draw_all`, `draw_hud`, `draw`, `loop`, `game_init`

The rest of the frame.

## Under the hood

- **Appearance and simulation are separate.** A pool plus a draw function means the same particles can look like smoke, sparks or magic by swapping one function - and a shader can replace it later.
- **Streaks from velocity.** The direction is the unit velocity; the length is a size multiplier. Real motion blur averages several frames, but the velocity streak is the cheap approximation.
- **Rings from life.** Inverting life gives an expanding shockwave; the same idea makes expanding hit flashes.
- **Alpha and blending.** `Fade` multiplies alpha; additive blending (`0x4B`) makes sparks glow, alpha blending makes smoke.
- **Billboard sprites.** A fourth shape would draw a textured quad - the UV math from `0x60`.
- **Degenerate guards.** Zero velocity, zero size, negative life - each would produce NaN or negative radius without checks.
- **Batching.** Thousands of particles become one vertex buffer; the per-particle geometry is exactly what this module computes.
- **GPU particles.** The same math in a vertex shader, with the shape as a uniform.

## Testing

`make test` runs `tests/pshape_test.c` against the real `pshape.c`:

- the point shape is a dot at the position with the base radius and the given alpha
- the streak trails opposite the velocity with the expected length and width
- a still streak collapses to its head
- the ring radius is 0 at full life, half at half life, and full at death
- alpha clamps outside `0..1`

The ring test is the important one: it pins the inversion of life.

## Common mistakes

- **Streaking forward instead of backward.** The tail must trail.
- **No zero-velocity guard.** NaN from the normalization.
- **Unclamped life.** Negative alpha or radius.
- **Ring radius proportional to life.** It should expand as life falls.
- **Forgetting to fade by alpha.**
- **Drawing geometry outside the camera.**
- **Mixing shape kinds in one draw call without a switch.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- `1`, `2` and `3` change the look while the particles keep moving.
- A streak points back to where its particle came from.
- A ring starts as a dot and is largest when it is almost invisible.
- `make test` passes.

## Exercises

1. Add a textured quad shape.
2. Add additive blending for the streak.
3. Scale the streak by speed.
4. Add a star shape from two rotated lines.
5. Batch all particles into one vertex array.
6. Implement the shapes in a shader.
7. Add a color ramp by life.
8. Draw the same particles as 3D billboards (`0x1F`).

## Answers

1. Add `PS_SPRITE`, reuse the center and radius, and draw with `DrawTexturePro` into a square of side `2 * radius`.
2. Wrap the drawing in `BeginBlendMode(BLEND_ADDITIVE)` and `EndBlendMode()`, on a dark background.
3. Replace `size * 2.0f` by `Vector2Length(vel) * 0.05f`, limited to a sensible range.
4. Draw four lines through the center, turned by 0, 45, 90 and 135 degrees, each `2 * radius` long.
5. Collect two triangles per particle in one array and draw them between one `rlBegin(RL_TRIANGLES)` and `rlEnd()`.
6. Draw a square per particle and let the fragment shader use the distance from its center: below 0.5 for a dot, near 0.5 for a ring.
7. Mix two colors with `ColorLerp(end, start, alpha)` before the fade.
8. Use `DrawBillboard` with the particle's 3D position and a small round texture.

## What you learned

- Particle appearance is a pure function of position, velocity, size and life.
- A streak is the velocity direction drawn backward from the head.
- A ring inverts life to expand as it fades.
- Alpha from life ties opacity to the simulation.
- Degenerate inputs need guards.
- One geometry struct can serve several primitives, and the same particles can look completely different.

## Next

[Lesson 0x7E - Particle Trails](chapter-0x7E-particle-trails.md): ribbons left behind moving points.
