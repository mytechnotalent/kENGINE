# Lesson 0x3F - Part II Review

> **Before you start:** [Lesson 0x3E - Packaging](chapter-0x3E-packaging.md)
>
> **Goal:** close Part II with a capstone tour. The program switches between four panels - 2D primitives, matrix transforms, a particle fountain and text - each one a module from an earlier lesson working inside the same window and loop. A tiny tested module handles the mode switching.
>
> **Files:** [`lessons/0x3F-part-ii-review/`](../lessons/0x3F-part-ii-review/)

Controls: `Left`/`Right` change the panel, `Space` bursts particles, `Esc` exits.

By the end you will have the whole of Part II in one picture: what each block added, what an engine has become, and what Part III will build on it.

## What you need

- Lesson `0x3E` finished
- `clang-format` for the format check

## Part II in one table

Part II (`0x20-0x3F`) grew the demos into a reusable library. Thirty-two lessons in eight blocks:

| Range | Block | Lessons |
| --- | --- | --- |
| `0x20-0x27` | Engine Skeleton | loop and systems, assets, errors, palette, math, render targets, 2D renderer, UI widgets |
| `0x28-0x2F` | Rendering and UI | debug draw, cameras, text input, events, mixer, shaders, font packing, input devices |
| `0x30-0x37` | Entities and Systems | text layout, ECS, scene graph, spatial hash, FSM, behavior tree, pathfinding, particles |
| `0x38-0x3F` | Engine Milestone | animation, hot reload, unit testing, small game, second game, performance, packaging, review |

Each block ended with a milestone: a working system, not a promise.

## What the engine has become

```
engine/
  loop and systems     0x20
  assets               0x21
  errors               0x22
  palette              0x23
  math                 0x24, 0x0C, 0x0D
  render targets       0x25
  renderer             0x26
  widgets              0x27
  debug draw           0x28
  cameras              0x29
  text input           0x2A
  events               0x2B
  mixer                0x2C
  shaders              0x2D
  fonts                0x2E
  devices              0x2F
  text layout          0x30
  entities             0x31
  hierarchy            0x32
  spatial index        0x33
  state machines       0x34
  behavior trees       0x35
  pathfinding          0x36
  particles            0x37
  animation            0x38
  hot reload           0x39
  testing              0x3A
```

Every module has the same shape: a header that declares, a `.c` that defines, a Makefile target, and a test that pins its behavior. That consistency is the engine.

## The tour

Four panels, one window:

- **Shapes:** raylib's 2D primitives - rectangles, circles, triangles, lines (`0x01`).
- **Matrices:** a square whose four corners go through `T * R * S` with `mat3` from `0x0D`, so it spins.
- **Particles:** the pool from `0x37` emitting upward with gravity and drag; `Space` adds a burst of 40.
- **Text:** the default font at several sizes (`0x06`), with the FPS drawn.

Switching modes is a one-int state machine, and the panel names live in a table - the same pattern as the state and FSM lessons at a smaller scale.

The point is not the panels; it is that modules written across 30 lessons compose in one program without changes. `mat3` and `particles` are copied verbatim from their lessons.

## What Part III will do

Part III (`0x40-0x5F`) is 3D foundations: meshes and UVs, materials, sector lighting, shaders in depth, billboards and sorting, rotation frames, frustum culling, fog, post-processing, 3D collision, raycasts and debug drawing - ending in a lit, textured level full of animated sprites.

Everything from Part II is the tooling for it: the renderer, the math, the camera, the ECS, the text, the tests.

## Where the book is

This is lesson 64 of 256, exactly one quarter of the way. The whole list is in the [index of the book](README.md).

## New words

| Word | Meaning |
| --- | --- |
| capstone | a final project combining earlier material |
| integration | making separately built pieces work together |
| regression | a bug that comes back |
| milestone | a checkpoint with something working |
| technical debt | shortcuts saved for later |
| coverage | which code the tests execute |

## The code

```
src/
  main.c       <- entry point
  game.c       <- the four panels and the loop
  game.h
  tour.c       <- mode switching
  tour.h
  mat3.c       <- 3x3 transforms, reused from 0x0D
  mat3.h
  square.c     <- a square's corners after a transform
  square.h
  particles.c  <- particle pool, reused from 0x37
  particles.h
tests/
  tour_test.c   <- init, next wrap, prev wrap, names
  square_test.c <- corners after moving, scaling and turning
```

`mat3.c/.h` and `particles.c/.h` are identical to Lessons `0x0D` and `0x37` and are not repeated here.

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
// src/tour.h
#ifndef TOUR_H
#define TOUR_H

// Number of tour panels.
#define TOUR_MODES 4

/**
 * @brief Which panel is showing
 */
typedef struct {
  int mode; // Current panel, 0..TOUR_MODES-1.
} tour_t;

/**
 * @brief Start on the first panel
 *
 * @param t tour
 * @return none
 */
void tour_init(tour_t *t);

/**
 * @brief Move to the next panel, wrapping
 *
 * @param t tour
 * @return none
 */
void tour_next(tour_t *t);

/**
 * @brief Move to the previous panel, wrapping
 *
 * @param t tour
 * @return none
 */
void tour_prev(tour_t *t);

/**
 * @brief Panel name
 *
 * @param t tour
 * @return name, or "?" when out of range
 */
const char *tour_name(const tour_t *t);

#endif // TOUR_H
```

```c
// src/tour.c
#include "tour.h"

// Panel names by mode.
static const char *NAMES[TOUR_MODES] = {"shapes", "matrices", "particles",
                                        "text"};

void tour_init(tour_t *t) { t->mode = 0; }

void tour_next(tour_t *t) { t->mode = (t->mode + 1) % TOUR_MODES; }

void tour_prev(tour_t *t) { t->mode = (t->mode + TOUR_MODES - 1) % TOUR_MODES; }

const char *tour_name(const tour_t *t) {
  if (t->mode < 0 || t->mode >= TOUR_MODES)
    return "?";
  return NAMES[t->mode];
}
```

```c
// src/square.h
#ifndef SQUARE_H
#define SQUARE_H

#include "mat3.h"

// Corners of a square.
#define SQUARE_CORNERS 4

/**
 * @brief Transform the four corners of a square centered at the origin
 *
 * The order is top left, bottom left, bottom right, top right, which is
 * counter-clockwise on the screen, as raylib's triangles need it.
 *
 * @param m matrix
 * @param half half the side before the transform
 * @param out receives SQUARE_CORNERS points
 * @return none
 */
void square_corners(mat3_t m, float half, Vector2 *out);

#endif // SQUARE_H
```

```c
// src/square.c
#include "square.h"

void square_corners(mat3_t m, float half, Vector2 *out) {
  const Vector2 corner[SQUARE_CORNERS] = {
      {-half, -half}, {-half, half}, {half, half}, {half, -half}};
  for (int i = 0; i < SQUARE_CORNERS; ++i)
    out[i] = mat3_apply(m, corner[i]);
}
```

```c
// src/game.c
#include "game.h"
#include "mat3.h"
#include "particles.h"
#include "square.h"
#include "tour.h"
#include "raylib.h"

// Rotation speed in radians per second.
#define SPIN 1.2f
// Particles per second.
#define RATE 60.0f
// Particle lifetime in seconds.
#define LIFE 1.0f
// Particles in one burst.
#define BURST 40

// Tour state.
static tour_t tour;
// Matrix panel angle.
static float angle;
// Particle pool.
static pool_t pool;
// Emission accumulator.
static float emit_acc;

/**
 * @brief Draw the triangle and the line
 *
 * @param none
 * @return none
 */
static void draw_shapes_extra(void) {
  DrawTriangle((Vector2){440, 80}, (Vector2){400, 170}, (Vector2){480, 170},
               SKYBLUE);
  DrawLine(560, 80, 700, 170, MAROON);
}

/**
 * @brief Draw the 2D primitive panel
 *
 * @param none
 * @return none
 */
static void draw_shapes(void) {
  DrawRectangle(60, 80, 160, 90, LIGHTGRAY);
  DrawRectangleLines(60, 80, 160, 90, DARKGRAY);
  DrawCircle(320, 125, 45.0f, ORANGE);
  DrawCircleLines(320, 125, 45.0f, DARKGRAY);
  draw_shapes_extra();
}

/**
 * @brief Draw the matrix panel: a spinning square made of two triangles
 *
 * @param none
 * @return none
 */
static void draw_matrix(void) {
  mat3_t rs = mat3_mul(mat3_rotate(angle), mat3_scale(1.5f, 1.5f));
  Vector2 c[SQUARE_CORNERS];
  square_corners(mat3_mul(mat3_translate(400, 225), rs), 40.0f, c);
  DrawTriangle(c[0], c[1], c[2], MAROON);
  DrawTriangle(c[0], c[2], c[3], MAROON);
  DrawText("T * R * S", 10, 40, 16, GRAY);
}

/**
 * @brief A particle with a random velocity
 *
 * @param at position
 * @param vel velocity
 * @return particle
 */
static particle_t particle_at(Vector2 at, Vector2 vel) {
  return (particle_t){at, vel, LIFE, LIFE, 4.0f, MAROON, false};
}

/**
 * @brief One random particle at the emitter
 *
 * @param none
 * @return particle
 */
static particle_t make_particle(void) {
  Vector2 vel = {(float)GetRandomValue(-120, 120),
                 (float)GetRandomValue(-220, -60)};
  return particle_at((Vector2){400, 300}, vel);
}

/**
 * @brief Emit particles at a steady rate
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void emit(float dt) {
  emit_acc += dt * RATE;
  while (emit_acc >= 1.0f)
    emit_acc -= 1.0f, pool_spawn(&pool, make_particle());
}

/**
 * @brief Emit many particles at once
 *
 * @param none
 * @return none
 */
static void burst(void) {
  for (int i = 0; i < BURST; ++i)
    pool_spawn(&pool, make_particle());
}

/**
 * @brief Draw the text panel
 *
 * @param none
 * @return none
 */
static void draw_text(void) {
  DrawText("raylib default font", 40, 80, 20, DARKGRAY);
  DrawText("scaled 40", 40, 120, 40, MAROON);
  DrawText(TextFormat("fps %d", GetFPS()), 40, 180, 20, GRAY);
}

/**
 * @brief Draw every particle
 *
 * @param none
 * @return none
 */
static void draw_pool(void) { pool_draw(&pool); }

// Panel for each mode, in order.
static void (*const PANELS[])(void) = {draw_shapes, draw_matrix, draw_pool,
                                       draw_text};

/**
 * @brief Draw the selected panel
 *
 * @param none
 * @return none
 */
static void draw_mode(void) {
  int mode = tour.mode;
  if (mode < 0 || mode >= TOUR_MODES)
    return;
  PANELS[mode]();
}

/**
 * @brief Read the mode and burst keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_RIGHT))
    tour_next(&tour);
  if (IsKeyPressed(KEY_LEFT))
    tour_prev(&tour);
  if (IsKeyPressed(KEY_SPACE))
    burst();
}

/**
 * @brief Advance the panels
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  angle += SPIN * dt;
  if (tour.mode == 2)
    emit(dt);
  pool_update(&pool, dt, (Vector2){0, 300}, 0.4f);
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
  draw_mode();
  DrawText(tour_name(&tour), 10, 10, 20, DARKGRAY);
  DrawText("left/right: mode  space: burst  Esc: quit", 10, 420, 16, GRAY);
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
 * @brief Initialize the tour, the pool and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  tour_init(&tour);
  pool_init(&pool);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x3F: Part II Review");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x3F-part-ii-review
make run
```

## Line by line

### `tour_t` and the mode functions

One integer. `next` and `prev` wrap with modulo, `prev` adding `TOUR_MODES` first to stay positive - the ring idiom from `0x02` and `0x08`. `tour_name` bounds-checks and returns `"?"` for an invalid mode, a table lookup like every enum-to-name mapping in the book.

### `draw_shapes`

The raylib primitives from `0x01`: filled and outlined rectangles, circles and triangles, and a line. The panel exists to show them together.

### `draw_matrix`

`T * R * S` - scale, then rotate by the running angle, then move to the center. This is `0x0D`'s ordering lesson: swap `T` and `R` and the square orbits the window's corner instead of spinning in place.

### `square_corners`

A matrix moves *points*. To see a square turn, all four corners must go through the matrix. Transforming only the middle would give (400, 225) at every angle, because the middle of a turning square does not move.

Follow the top left corner, (-40, -40), at an angle of 45 degrees:

```
S  times 1.5            (-60, -60)
R  turn 45 degrees      (0, -84.85)
T  add (400, 225)       (400, 140.15)
```

It is now straight above the center: the square stands on its tip. `DrawRectangle` can draw only upright boxes, so the panel fills the shape with two triangles, corners 0-1-2 and 0-2-3.

### `make_particle` and `emit`

A random upward velocity, the pool's spawn, and the rate accumulator from `0x37` and `0x2B`: add `dt * RATE`, emit while at least one whole particle is due, keep the remainder.

### `draw_text`

Two sizes of the default font plus the measured FPS. `0x06`'s atlas and `0x2E`'s packing are underneath.

### `draw_mode`

`PANELS` is a table of function pointers, one per mode, the same idea as `0x15`'s state table. `PANELS[1]()` calls `draw_matrix`. The check before it keeps a bad mode from reading past the end of the table. A fifth panel needs a new entry here, a new name in `tour.c`, and `TOUR_MODES` raised to 5.

### `update_keys`

Arrow keys move through the tour, `Space` calls `burst`, which spawns 40 particles at once. `IsKeyPressed` gives one action per press.

### `update`

Time the spin, emit only in the particle panel, update the pool in every panel (harmless, and the particles persist while you are away), then handle keys.

### `draw`

Panel, mode name and hints. The HUD is drawn last, in screen space.

### `game_init` and `game_run`

Initialize the tour and the pool, cap the frame rate, loop, close.

## Under the hood

- **Module composition.** Each module is a header plus an implementation with no hidden cross-dependencies. Copying `mat3` and `particles` into this lesson required no edits - the strongest evidence that the interfaces were designed well.
- **One binary, many modules.** The Makefile compiles every `.c` in `src` and links them with raylib. The linker resolves the calls (`0x04`), and `static` keeps each module's internals private.
- **The testing gate.** Every lesson's `make test` and the repository's `scripts/check.py` enforce the same standard: functions of at most 8 lines, complete doc tags, formatting. Consistency across 64 lessons came from that automation, not memory.
- **Regression history.** Several lessons fixed bugs their tests found - the corner clamp, the running behavior-tree child, the hash double count, the uninitialized pools. Those tests are the book's immune system.
- **Technical debt.** Known simplifications: AoS instead of archetype ECS, no Unicode in text input, one asset type in the cache, no dylib bundling. Each is documented where it matters and left for later parts.
- **What an engine is not.** It is not one file or one framework. It is a set of modules with contracts, tests and a build - which is what 64 lessons produced.

## Testing

`make test` runs `tests/tour_test.c` against the real `tour.c`:

- init starts at mode 0 with the name "shapes"
- next wraps through every mode back to 0
- prev wraps from 0 to the last
- every mode has a non-"?" name, and an out-of-range mode is safe

It also runs `tests/square_test.c` against the real `square.c` and `mat3.c`: without a turn the corners are at 340 and 460 across, 165 and 285 down; after 45 degrees the first corner is straight above the center.

The wrap tests pin the modulo arithmetic, the same property every ring and mode cycle in the book relies on.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `Right` steps through shapes, matrices, particles and text, and then starts again.
- In the matrices panel the square turns around its own middle, and its size does not change.
- `Space` in the particles panel throws 40 extra particles into the air.
- You can name the lesson for each module in this folder.

## Exercises

1. Add a fifth panel showing a 3D scene with the camera from `0x1D`.
2. Add keyboard number keys to jump to a panel directly.
3. Show each panel's module name and lesson number in the HUD.
4. Draw the tour with the CRT shader from `0x2D`.
5. Add a panel that plays the animation player from `0x38`.
6. Load the panel configuration from a file with `0x14`.
7. Add a panel listing every lesson with its test status.
8. Time each panel with `0x18` and draw the bars.

## Answers

1. Raise `TOUR_MODES` to 5, add the name "3d" and a function that draws between `BeginMode3D` and `EndMode3D`. The test for the names finds a forgotten one, because a missing entry is NULL.
2. For i from 0 to `TOUR_MODES - 1`, check `IsKeyPressed(KEY_ONE + i)` and set `tour.mode = i`. The key codes of the digits follow each other, so a loop is enough.
3. Turn the name table into a table of structs with a name, a module and a lesson. The HUD prints all three from the same row, so they cannot get out of step.
4. Draw the whole panel into a render target, then draw the target through the shader. The HUD can stay outside, so the text remains easy to read.
5. Keep a `player_t`, call `anim_update` in `update`, and draw a square whose size follows the frame. The files `animsys.c` and `animsys.h` can be copied without a change.
6. One line per panel in the order you want. Look each name up in the table, and refuse unknown ones. Without a file, use the built-in order.
7. Run `make test` for all lessons in a script, write one line per lesson into a text file, and let the panel read that file. The program itself should not run compilers.
8. Take `GetTime()` before and after `PANELS[mode]()`. It measures only the time to prepare the drawing; the graphics chip does its work later. Smooth the number over several frames, or it cannot be read.

## What you learned

- Part II turned demos into modules: headers, tests, Makefiles and one consistent style.
- Every block ended with a working milestone, from the engine skeleton to a packaged game.
- Modules written across many lessons compose unchanged - `mat3` and `particles` were copied with no edits.
- The same small patterns - bounded arrays, ring indices, function tables, `dt`-scaled updates - recur in every system.
- Testing and the automated style gate are what kept 64 lessons consistent.
- Part III builds 3D foundations on this tooling, and Part V the game itself.

## Next

[Lesson 0x40 - Mesh Basics](chapter-0x40-mesh-basics.md): vertices, indices and drawing your own geometry - the start of Part III.
