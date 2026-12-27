# Lesson 0x89 - Projectiles

> **Before you start:** [Lesson 0x88 - Hitscan](chapter-0x88-hitscan.md)
>
> **Goal:** let the shot move. A projectile integrates velocity and gravity every frame, then sweeps the path it travelled in short substeps against the box world from `0x88`, stopping at the first surface. Free flight, gravity, the wall stop and lifetime expiry are all tested. The demo launches a falling projectile from the left edge toward the mouse.
>
> **Files:** [`lessons/0x89-projectiles/`](../lessons/0x89-projectiles/)

Controls: `Space` fires at the mouse, `Esc` exits.

By the end you will be able to explain semi-implicit integration for a projectile, why the collision is a sweep over a segment instead of a point test, why the path is split into substeps, and how a "world" struct keeps function signatures short.

## What you need

- Lessons `0x88` (hitscan) and `0x68` (sector physics) finished
- `clang-format` for the format check

## A projectile is integration plus a sweep

Each frame does two things to a projectile:

1. **Integrate** - gravity changes the velocity, the velocity changes the position:
   `vel += gravity * dt` then `pos += vel * dt`.
2. **Collide** - check the whole segment from the old position to the new one against the world, and if it crosses a surface, stop there.

```c
static void integrate(proj_t *p, float dt, Vector3 gravity) {
  p->vel = Vector3Add(p->vel, Vector3Scale(gravity, dt));
  p->life -= dt;
}
```

Updating velocity *before* using it is called semi-implicit Euler, the same order as `0x68`'s body and `0x7F`'s particles. The other order, position first, is called explicit Euler. Under constant gravity both miss the exact curve by the same small amount: one lands a little short, the other a little far. The difference shows with springs and orbits, where the explicit order gains energy and flies apart. The book uses one order everywhere, so nobody has to remember which body uses which.

## Sweep, do not teleport

The naive collision -
`pos += vel * dt; if (inside_box(pos)) stop;` - tunnels: a fast projectile can jump clean over a thin wall between two frames and appear on the far side. This lesson never teleports: it casts the *segment* it travelled through the box world from `0x88`:

```c
static hs_hit_t try_step(proj_t *p, Vector3 part, const proj_world_t *w) {
  hs_hit_t h = hs_cast(w->boxes, w->count, p->pos, part, 1.0f);
  p->pos = h.hit ? h.p : Vector3Add(p->pos, part);
  p->alive = p->alive && !h.hit;
  return h;
}
```

- The direction is `part`, the frame's movement - not a unit vector. `t` is in direction units, so `max = 1.0f` means "within this movement".
- A hit places the projectile exactly at `h.p`, the entry point, and kills it.
- A miss still moves it by the full `part` - the segment is the movement either way.

The slab test from `0x88` catches a crossing no matter how thin the box or how fast the shot, because it solves for where the ray crosses each slab instead of sampling points.

## Why substeps

```c
static int substeps(float len) {
  int n = (int)ceilf(len / PROJ_MAX_STEP);
  return n < 1 ? 1 : n;
}

static void advance(proj_t *p, Vector3 move, const proj_world_t *w,
                    hs_hit_t *out) {
  int steps = substeps(Vector3Length(move));
  Vector3 part = Vector3Scale(move, 1.0f / (float)steps);
  *out = (hs_hit_t){0};
  for (int i = 0; i < steps && !out->hit; ++i)
    *out = try_step(p, part, w);
}
```

The sweep already prevents tunneling, so why cut the segment up?

- **Reaction points.** With a bounce, or an effect at every surface, each substep is a chance to change direction and go on from there.
- **A moving world.** A door or an enemy that moves during the frame can be moved a little between two substeps. One long cast would see only one position.

There is a price. At 500 units per second one step of 1/60 second covers 8.33 units; with `PROJ_MAX_STEP` at 0.25 that is 34 casts instead of 1. A faster shot costs more casts. If nothing reacts along the way, one cast per frame gives the same answer.

`advance` clears the output, walks the substeps, and stops as soon as one hits - the loop condition `!out->hit` does the stopping.

## The world struct

```c
typedef struct {
  const hs_box_t *boxes; // Boxes.
  int count;             // Box count.
  Vector3 gravity;       // Downward pull.
} proj_world_t;
```

Grouping the boxes, their count and the gravity into one value keeps signatures to a single line and call sites readable:

```c
proj_update(&proj, TICK_DT, &world, &last_hit);
```

The struct borrows the boxes - `const hs_box_t *`, no ownership - so it can be built for free every frame or kept as a static as the demo does.

## The frame

```c
bool proj_update(proj_t *p, float dt, const proj_world_t *w, hs_hit_t *out) {
  if (!p->alive || dt <= 0.0f)
    return false;
  integrate(p, dt, w->gravity);
  advance(p, Vector3Scale(p->vel, dt), w, out);
  p->alive = p->alive && p->life > 0.0f;
  return out->hit;
}
```

Guards first (dead or frozen projectiles do nothing), integrate, sweep, then settle the lifetime: `alive` stays false if the sweep killed it and becomes false when the life runs out. It returns whether this frame hit, so the caller can spawn an explosion or a sound.

## The demo

Three walls, gravity pulling down, and a projectile launched from the left edge toward the mouse at 500 pixels per second. It arcs, hits a wall - highlighted in gold - or flies off. It then rests for half a second, so you can see where it stopped, and a new one is launched. The HUD shows life, velocity and the last hit id.

## New words

| Word | Meaning |
| --- | --- |
| projectile | a shot that travels over time |
| integrate | advance position and velocity by `dt` |
| semi-implicit | velocity updated before position |
| sweep | collide the whole travelled segment |
| substep | one short piece of the segment |
| tunneling | skipping past a thin obstacle |
| direction units | `t` measured in lengths of the movement |
| world struct | the boxes, count and gravity bundled |
| borrow | holding a pointer without owning |

## The code

```
src/
  main.c        <- entry point
  game.c        <- walls, launch and HUD
  game.h
  projectile.c  <- integrate, substeps and sweep
  projectile.h
  hitscan.c     <- the slab test, reused from 0x88
  hitscan.h
  ticker.c      <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  projectile_test.c <- init, free, gravity, hit, no tunnel, expire, zero dt,
                       dead
```

`hitscan` is the module from `0x88` and is not repeated here.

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
// src/projectile.h
#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "hitscan.h"
#include "raylib.h"
#include <stdbool.h>

// Lifetime in seconds.
#define PROJ_LIFE 3.0f
// Longest substep in world units.
#define PROJ_MAX_STEP 0.25f

/**
 * @brief A flying projectile
 */
typedef struct {
  Vector3 pos; // Position.
  Vector3 vel; // Velocity.
  float life;  // Seconds left.
  bool alive;  // Still flying.
} proj_t;

/**
 * @brief The boxes and pull a projectile flies through
 */
typedef struct {
  const hs_box_t *boxes; // Boxes.
  int count;             // Box count.
  Vector3 gravity;       // Downward pull.
} proj_world_t;

/**
 * @brief Start a projectile at full life
 *
 * @param p projectile
 * @param pos position
 * @param vel velocity
 * @return none
 */
void proj_init(proj_t *p, Vector3 pos, Vector3 vel);

/**
 * @brief Apply gravity, age and sweep the frame's path
 *
 * The path is split into short substeps, each cast against the boxes, so
 * a fast projectile stops at the first surface it crosses instead of
 * jumping past it.
 *
 * @param p projectile
 * @param dt seconds since the last frame
 * @param w world
 * @param out receives the hit, out->hit false when clear
 * @return true when this frame hit something
 */
bool proj_update(proj_t *p, float dt, const proj_world_t *w, hs_hit_t *out);

#endif // PROJECTILE_H
```

```c
// src/projectile.c
#include "projectile.h"
#include "raymath.h"
#include <math.h>

void proj_init(proj_t *p, Vector3 pos, Vector3 vel) {
  p->pos = pos;
  p->vel = vel;
  p->life = PROJ_LIFE;
  p->alive = true;
}

/**
 * @brief Apply gravity and age
 *
 * @param p projectile
 * @param dt seconds
 * @param gravity acceleration
 * @return none
 */
static void integrate(proj_t *p, float dt, Vector3 gravity) {
  p->vel = Vector3Add(p->vel, Vector3Scale(gravity, dt));
  p->life -= dt;
}

/**
 * @brief Number of substeps for a distance
 *
 * @param len distance
 * @return steps, at least one
 */
static int substeps(float len) {
  int n = (int)ceilf(len / PROJ_MAX_STEP);
  return n < 1 ? 1 : n;
}

/**
 * @brief One substep against the world
 *
 * @param p projectile
 * @param part substep movement
 * @param w world
 * @return the hit, hit.hit false when clear
 */
static hs_hit_t try_step(proj_t *p, Vector3 part, const proj_world_t *w) {
  hs_hit_t h = hs_cast(w->boxes, w->count, p->pos, part, 1.0f);
  p->pos = h.hit ? h.p : Vector3Add(p->pos, part);
  p->alive = p->alive && !h.hit;
  return h;
}

/**
 * @brief Move in substeps until a hit
 *
 * @param p projectile
 * @param move total movement
 * @param w world
 * @param out receives the hit
 * @return none
 */
static void advance(proj_t *p, Vector3 move, const proj_world_t *w,
                    hs_hit_t *out) {
  int steps = substeps(Vector3Length(move));
  Vector3 part = Vector3Scale(move, 1.0f / (float)steps);
  *out = (hs_hit_t){0};
  for (int i = 0; i < steps && !out->hit; ++i)
    *out = try_step(p, part, w);
}

bool proj_update(proj_t *p, float dt, const proj_world_t *w, hs_hit_t *out) {
  if (!p->alive || dt <= 0.0f)
    return false;
  integrate(p, dt, w->gravity);
  advance(p, Vector3Scale(p->vel, dt), w, out);
  p->alive = p->alive && p->life > 0.0f;
  return out->hit;
}
```

```c
// src/game.c
#include "game.h"
#include "hitscan.h"
#include "projectile.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Boxes in the demo.
#define N 3
// Launch speed in pixels per second.
#define LAUNCH 500.0f
// Seconds a stopped projectile stays on screen.
#define REST 0.5f
// Where the projectile starts.
#define START ((Vector2){40, 400})

// The boxes, the world, the projectile and its last hit.
static hs_box_t boxes[N];
static proj_world_t world;
static proj_t proj;
static hs_hit_t last_hit;
// Seconds left before the next automatic shot.
static float rest;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Build the demo boxes and the world
 *
 * @param none
 * @return none
 */
static void build(void) {
  boxes[0] = (hs_box_t){{560, 220, -1}, {620, 420, 1}, 0};
  boxes[1] = (hs_box_t){{360, 100, -1}, {420, 300, 1}, 1};
  boxes[2] = (hs_box_t){{100, 320, -1}, {260, 380, 1}, 2};
  world = (proj_world_t){boxes, N, {0, 300, 0}};
}

/**
 * @brief Aim from the start point at the mouse and launch
 *
 * @param none
 * @return none
 */
static void fire(void) {
  Vector2 d = Vector2Normalize(Vector2Subtract(GetMousePosition(), START));
  Vector3 vel = {d.x * LAUNCH, d.y * LAUNCH, 0};
  proj_init(&proj, (Vector3){START.x, START.y, 0}, vel);
  last_hit = (hs_hit_t){0};
  rest = REST;
}

/**
 * @brief Launch on Space
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    fire();
}

/**
 * @brief Count down the rest and fire again when it ends
 *
 * @param none
 * @return none
 */
static void wait_and_fire(void) {
  rest -= TICK_DT;
  if (rest <= 0.0f)
    fire();
}

/**
 * @brief Fly one step, or rest when the projectile has stopped
 *
 * @param none
 * @return none
 */
static void tick(void) {
  if (proj.alive)
    proj_update(&proj, TICK_DT, &world, &last_hit);
  else
    wait_and_fire();
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw the boxes, highlighting the hit one
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < N; ++i)
    DrawRectangleLines((int)boxes[i].min.x, (int)boxes[i].min.y,
                       (int)(boxes[i].max.x - boxes[i].min.x),
                       (int)(boxes[i].max.y - boxes[i].min.y),
                       last_hit.hit && last_hit.id == i ? GOLD : LIGHTGRAY);
}

/**
 * @brief Draw the projectile
 *
 * @param none
 * @return none
 */
static void draw_proj(void) {
  DrawCircleV((Vector2){proj.pos.x, proj.pos.y}, 6.0f,
              proj.alive ? MAROON : DARKGRAY);
}

/**
 * @brief Draw the state readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("life %.2f  vel %.0f, %.0f  hit %d", proj.life,
                      proj.vel.x, proj.vel.y, last_hit.hit ? last_hit.id : -1),
           10, 10, 16, DARKGRAY);
  DrawText("Space: fire at the mouse   Esc quit", 10, 30, 16, GRAY);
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
  draw_boxes();
  draw_proj();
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
 * @brief Open the window, build the world and launch once
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x89: Projectiles");
  build();
  fire();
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
cd lessons/0x89-projectiles
make run
```

A projectile arcs out from the left edge half a second after the last one stopped. Aim with the mouse and press `Space` to fire early. Watch it bend under gravity and stick exactly on a wall's face - never beyond it.

## Line by line

### `proj_t` and `proj_world_t`

A projectile is position, velocity, life and a flag; the world is borrowed boxes plus gravity. Values and borrows, no ownership.

### `proj_init`

Full life, alive, at the given state.

### `integrate`

Gravity on velocity, life down. Two lines of physics.

### `substeps`

Distance over the maximum, rounded up, at least one - the count that bounds each cast.

### `try_step`

Cast the piece, move to the hit or by the piece, kill on hit. The `h.hit ? h.p : ...` form keeps it one line per effect.

### `advance`

Clear the output, walk the pieces, stop at the first hit via the loop condition.

### `proj_update`

Guards, integrate, sweep, settle life, report the hit. Eight lines that are the whole projectile.

### The demo

`build` fills the walls and the world struct, `fire` aims at the mouse, `tick` flies a living projectile, `wait_and_fire` counts down the rest of a stopped one and launches the next, and the draw helpers show boxes, projectile and readings.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Bouncing.** On a hit, reflect the velocity and continue instead of killing - the substep loop already stops at each surface, so a bounce is one more reaction per step.
- **Grenades versus rockets.** A rocket explodes on the first hit; a grenade bounces and only explodes on a fuse. Both are this update with a different hit reaction.
- **Hit position uses.** The entry point feeds decals, impact sparks and sound - the same value `0x88` returns.
- **Moving targets.** Enemies move between frames; the sweep is against the world as it is this frame, which is why substeps and a fixed timestep (`0x0B`) matter for fairness.
- **Fast rays versus thick frames.** Very fast projectiles want a cap on `dt` or more substeps; `PROJ_MAX_STEP` is the dial.
- **Pooling.** Hundreds of projectiles live in a pool (`0x37`) of `proj_t` with the same update per active slot.
- **Continuous versus discrete.** The point test is one line and wrong at speed; the sweep is ten lines and right. Games ship the sweep.
- **Data-driven shots.** Speed, gravity scale, life and size per weapon type become a table; the update stays the same.

## Testing

`make test` runs `tests/projectile_test.c` against the real `projectile.c` (with `hitscan.c`):

- init starts alive at full life with the given state
- in empty space the position moves by velocity times time, no hit
- gravity lowers the vertical velocity and curves the position down
- a wall hit stops on the wall's face, reports its id and kills the projectile
- a projectile moving 10 units per frame still stops at a 0.1-unit-thin wall
- the projectile dies when its life runs out
- a zero frame changes nothing
- a dead projectile does not move

The thin-wall test is the core: it is the tunneling case a point test fails.

## Common mistakes

- **`pos += vel * dt` then a point test.** Tunneling.
- **Applying the move again after the sweep.** The sweep already moves on a miss.
- **Using a unit direction with `max = 1`.** The limit then means one unit, not one frame of movement.
- **Forgetting to stop the substep loop after a hit.** The projectile slides through the wall in later substeps.
- **Gravity after the move.** The velocity lags a frame; integrate first.
- **Not clearing `out`.** A stale hit from the last frame reads as a new one.
- **Updating a dead projectile.** The guard exists.
- **A two-line signature per argument.** Bundle related state into a world struct.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The projectile stops on the face of a wall and stays there for half a second.
- The wall it hit is drawn in gold for as long as it rests.
- `Space` launches a new one at any moment.
- `make test` ends without an assertion message.

## Exercises

1. Make the projectile bounce off walls with a restitution factor.
2. Add a fuse and an explosion radius on expiry.
3. Cap `dt` and compare the trajectory stability.
4. Spawn a spark particle at the hit point.
5. Pool twenty projectiles and fire them all.
6. Add drag: `vel *= 1 - drag * dt`.
7. Draw a fading trail of recent positions.
8. Compare the swept stop against a point-test version in a test and show the tunnel.

## Answers

1. Find the face from the hit point: the axis on which the point touches `min` or `max`. Flip that part of the velocity, multiply it by 0.6, and leave `alive` true.
2. When `life` reaches 0, compare the distance to every target with the radius, and scale the damage by `1 - distance / radius`.
3. The demo already has fixed steps. Try 1/20 instead of 1/60 in a test: the curve has corners, and the landing point moves by a few units.
4. `last_hit.p` is the point. Start the particles in the step in which `proj_update` returned true.
5. Keep `proj_t pool[20]`, launch into the first one that is not alive, and update all of them.
6. Do it in `integrate` after gravity. Keep `drag * dt` below 1, or the velocity changes its sign.
7. Store the last 20 positions in a ring, as in `0x7E`, and draw them with falling alpha.
8. Move 10 units per step toward a wall 0.1 thick. The point test looks at 0, 10, 20 and never sees the wall; the sweep stops at its face.

## What you learned

- A projectile is integration plus a collision sweep.
- Velocity first, then position: one order for every body in the book.
- Sweeping the segment removes tunneling; substepping gives room for reactions along the way.
- A hit stops the projectile at the surface and reports where.
- Lifetime and guards keep the update total.
- Bundling state into a world struct keeps signatures short and call sites clear.

## Next

[Lesson 0x8A - Damage and Armor](chapter-0x8A-damage-and-armor.md): what a hit is worth - damage, armor absorption and the health that survives it.
