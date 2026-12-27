# Lesson 0x68 - Sector Floors and Ceilings

> **Before you start:** [Lesson 0x67 - Map Tests](chapter-0x67-map-tests.md)
>
> **Goal:** make sector heights physical. A body falls under gravity, lands on the floor, stops under the ceiling, and jumps when grounded. The vertical physics is tested; the demo is a side view where you walk and jump through columns of different floor and ceiling heights.
>
> **Files:** [`lessons/0x68-sector-floors-and-ceilings/`](../lessons/0x68-sector-floors-and-ceilings/)

Controls: `A`/`D` move, `Space` jumps, `Esc` exits.

By the end you will be able to explain vertical integration, floor and ceiling resolution, grounded detection, and how sector heights become collision.

## What you need

- Lessons `0x5B` (sector elevation) and `0x67` (map tests) finished
- `clang-format` for the format check

## Heights as gameplay

`0x5B` built floors and ceilings as geometry; `0x5A` moved them. This lesson makes them solid: the player's feet rest on the floor, the head stops at the ceiling, and walking into a raised floor steps up.

A sector is a pair of heights:

```c
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
} bounds_t;
```

A body is feet position, vertical velocity and a grounded flag:

```c
typedef struct {
  float z;       // Feet height.
  float vz;      // Vertical velocity.
  bool grounded; // On the floor.
} body_t;
```

## The physics step

```c
void body_step(body_t *b, bounds_t s, float dt) {
  b->vz -= GRAVITY * dt;
  b->z += b->vz * dt;
  b->grounded = false;
  if (b->z <= s.floor)
    b->z = s.floor, b->vz = 0.0f, b->grounded = true;
  resolve_ceiling(b, s.ceil);
}
```

Four steps:

1. **Accelerate:** gravity reduces vertical velocity.
2. **Integrate:** velocity moves the feet (`z += vz * dt`).
3. **Floor:** if the feet are below the floor, snap up, kill velocity and mark grounded.
4. **Ceiling:** if the head (feet plus body height) is above the ceiling, snap down and kill upward velocity.

This is **position clamping** - the simplest collision resolution. It is stable for small `dt` and simple scenes, and it hides the order dependence: the floor is resolved first, then the ceiling can push back down.

```c
static void resolve_ceiling(body_t *b, float ceil) {
  if (b->z + BODY_HEIGHT <= ceil)
    return;
  b->z = ceil - BODY_HEIGHT;
  b->vz = b->vz > 0.0f ? 0.0f : b->vz;
}
```

Only upward velocity is zeroed - a descending body keeps falling (it is under an overhang, not on the ceiling). A short sector (`ceil - floor < body height`) would squeeze the body between the clamps; level design must avoid it, and a robust engine would resolve it explicitly.

## Grounded and jumping

```c
bool body_jump(body_t *b) {
  if (!b->grounded)
    return false;
  b->vz = JUMP, b->grounded = false;
  return true;
}
```

`grounded` is recomputed every step, so jumping the moment you land works, and mid-air jumps are refused. The flag is also what a coyote-time or animation check would read.

## Eye height

```c
float body_eye(const body_t *b, float eye) { return b->z + eye; }
```

The camera or sprite is drawn at the feet plus an eye offset - a one-liner that keeps the offset in one place.

## The demo

Eight columns across the window with different floors and ceilings: a room, a raised platform, and a low-ceiling area. The player walks with `A`/`D` and jumps with `Space`.

- Walking onto the raised floor snaps the body up - the floor clamp does the step.
- Jumping under the low ceiling stops at the head height.
- Walking off a ledge falls under gravity to the lower floor.

It is a platformer slice with no platformer code beyond the physics step.

## New words

| Word | Meaning |
| --- | --- |
| integration | turning velocity into position over time |
| gravity | downward acceleration |
| grounded | standing on the floor |
| head bump | colliding with the ceiling |
| clamp resolution | snapping out of penetration |
| jump impulse | instantaneous upward velocity |
| eye height | camera offset above the feet |
| step up | snapping to a higher floor |

## The code

```
src/
  main.c      <- entry point
  game.c      <- columns, player and drawing
  game.h
  body.c      <- gravity, floor, ceiling and jump
  body.h
tests/
  body_test.c <- rest, fall, jump, ceiling, descend, eye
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
// src/body.h
#ifndef BODY_PHYSICS_H
#define BODY_PHYSICS_H

#include <stdbool.h>

// Gravity in units per second squared.
#define GRAVITY 22.0f
// Height of the body in units.
#define BODY_HEIGHT 1.8f
// Jump speed in units per second.
#define JUMP 8.0f

/**
 * @brief Floor and ceiling of a space
 */
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
} bounds_t;

/**
 * @brief Feet position and vertical velocity
 */
typedef struct {
  float z;       // Feet height.
  float vz;      // Vertical velocity.
  bool grounded; // On the floor.
} body_t;

/**
 * @brief One gravity step against a space
 *
 * @param b body
 * @param s space
 * @param dt seconds
 * @return none
 */
void body_step(body_t *b, bounds_t s, float dt);

/**
 * @brief Jump if grounded
 *
 * @param b body
 * @return true when it jumped
 */
bool body_jump(body_t *b);

/**
 * @brief Eye height for a camera
 *
 * @param b body
 * @param eye eye offset above the feet
 * @return world height
 */
float body_eye(const body_t *b, float eye);

#endif // BODY_PHYSICS_H
```

```c
// src/body.c
#include "body.h"

/**
 * @brief Stop a body that reaches the ceiling
 *
 * @param b body
 * @param ceil ceiling height
 * @return none
 */
static void resolve_ceiling(body_t *b, float ceil) {
  if (b->z + BODY_HEIGHT <= ceil)
    return;
  b->z = ceil - BODY_HEIGHT;
  b->vz = b->vz > 0.0f ? 0.0f : b->vz;
}

void body_step(body_t *b, bounds_t s, float dt) {
  b->vz -= GRAVITY * dt;
  b->z += b->vz * dt;
  b->grounded = false;
  if (b->z <= s.floor)
    b->z = s.floor, b->vz = 0.0f, b->grounded = true;
  resolve_ceiling(b, s.ceil);
}

bool body_jump(body_t *b) {
  if (!b->grounded)
    return false;
  b->vz = JUMP, b->grounded = false;
  return true;
}

float body_eye(const body_t *b, float eye) { return b->z + eye; }
```

```c
// src/game.c
#include "game.h"
#include "body.h"
#include "raylib.h"
#include "raymath.h"

// Number of sector columns across the window.
#define COLS 8
// Pixels per world unit.
#define SCALE 40.0f
// Ground line in pixels.
#define GROUND ((float)SCREEN_H - 30.0f)
// Player half width and speed.
#define HALF 10.0f
#define SPEED 260.0f

// Sector heights across the window: a room, a raised floor and a low ceiling.
static const bounds_t SECTORS[COLS] = {{0, 4}, {0, 4},    {1, 4},    {1, 4},
                                       {0, 4}, {0, 2.4f}, {0, 2.4f}, {0, 4}};
// Player horizontal position.
static float px = 40.0f;
// Player body.
static body_t body;

/**
 * @brief Sector under the player
 *
 * @param none
 * @return bounds
 */
static bounds_t sector_at(void) {
  int i = (int)(px / ((float)SCREEN_W / (float)COLS));
  i = i < 0 ? 0 : (i >= COLS ? COLS - 1 : i);
  return SECTORS[i];
}

/**
 * @brief Read the keys and move
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  px = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (IsKeyPressed(KEY_SPACE))
    body_jump(&body);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  body_step(&body, sector_at(), dt);
}

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Draw one sector column
 *
 * @param i column index
 * @return none
 */
static void draw_sector(int i) {
  float w = (float)SCREEN_W / (float)COLS;
  bounds_t s = SECTORS[i];
  DrawRectangle((int)((float)i * w), (int)screen_y(s.ceil), (int)w,
                (int)((s.ceil - s.floor) * SCALE), SKYBLUE);
  DrawRectangle((int)((float)i * w), (int)screen_y(s.floor), (int)w, 4,
                DARKGRAY);
}

/**
 * @brief Draw the sectors and the ground
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  for (int i = 0; i < COLS; ++i)
    draw_sector(i);
  DrawLine(0, (int)GROUND, SCREEN_W, (int)GROUND, DARKGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(px - HALF), (int)screen_y(body.z + BODY_HEIGHT),
                (int)(2 * HALF), (int)(BODY_HEIGHT * SCALE), MAROON);
}

/**
 * @brief Draw the body's height and vertical speed
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  DrawText(TextFormat("z %.2f  vz %.2f  %s", body.z, body.vz,
                      body.grounded ? "grounded" : "air"),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the body state
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  bounds_t s = sector_at();
  draw_body();
  DrawText(TextFormat("sector floor %.1f  ceil %.1f", s.floor, s.ceil), 10, 30,
           16, GRAY);
  DrawText("A/D move  Space jump  Esc quit", 10, 50, 16, GRAY);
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
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x68: Heights");
  body = (body_t){0.0f, 0.0f, false};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x68-sector-floors-and-ceilings
make run
```

Walk right onto the platform (you step up), then jump under the low ceiling and watch the head bump. Jump off the ledge and fall.

## Line by line

### `bounds_t` and `body_t`

The space and the body - four floats and a flag.

### `body_step`

Gravity, integration, floor resolution, ceiling resolution. The order is documented: floor first, ceiling second.

### `resolve_ceiling`

Early return when there is room; otherwise clamp the feet so the head touches the ceiling, and zero only upward velocity. A falling body under an overhang keeps falling.

### `body_jump`

Grounded check, impulse, clear the flag. Returns whether it happened so callers can play a sound.

### `body_eye`

Feet plus offset.

### `sector_at`

Player x to column, clamped with an explicit integer clamp - `raymath`'s `Clamp` is float-only and cannot index an array.

### `update_player`

Horizontal movement and jump input. Note that there is no horizontal collision here: moving right into a raised floor lets the floor clamp push the body up. `0x5F`'s step limit is the fuller version.

### `screen_y` and the draw functions

World height to pixel row with the ground line, each sector drawn as its open rectangle with a floor line, and the body as a square from its feet.

## Under the hood

- **Clamp versus swept resolution.** Clamping the final position is simple and can tunnel at high speeds or large `dt` - a fast fall could pass through a thin floor. Swept tests (`0x48`'s ray ideas) or substepping fix it.
- **Grounded detection.** `z <= floor` after integration is the simple test; a small tolerance and "was grounded last frame" support coyote time and stable jumps.
- **Head bumps.** Killing only upward velocity keeps overhangs sane; a full stop would glue the body to the ceiling.
- **Moving sectors.** A door or lift (`0x5A`) moving under the body should carry it - add the sector's delta to `z` before resolving.
- **Fixed timestep.** Physics with variable `dt` is frame-rate dependent; `0x0B`'s fixed tick is the standard fix.
- **Step up versus collision.** Here the floor clamp is the step; a real character controller checks a maximum step and refuses taller walls.
- **Short sectors.** `ceil - floor < body height` squeezes the body; level validation (`0x63`) should reject it.
- **Slopes.** Floor height as a function of position replaces the constant, and the body slides.

## Testing

`make test` runs `tests/body_test.c` against the real `body.c`:

- a resting body stays grounded at the floor
- a falling body descends and then lands
- a jump leaves the floor, refuses to repeat mid-air, rises and lands
- the ceiling clamps the head and zeroes upward velocity
- a descending body keeps its downward velocity through the ceiling clamp and lands
- the eye sits above the feet

The jump and ceiling tests are the ones that pin the grounded flag and the velocity rules. A test like this needs a start height the body can not fall through in one step, otherwise "falling" and "landed" happen in the same call.

## Common mistakes

- **Resolving the ceiling before the floor** in a way that leaves the body below the floor.
- **Reversing velocity on the ceiling.** Use zero, not bounce.
- **Zeroing downward velocity at the ceiling.** The body sticks.
- **Not recomputing grounded.**
- **Allowing a mid-air jump.**
- **A macro name colliding with the include guard.** A file named `body.h` has the guard `BODY_H`, so a constant for the body height needs another name, here `BODY_HEIGHT`.
- **Using a float clamp as an array index.** Cast or clamp with ints.
- **No step limit on the horizontal move.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- Walking right lifts you onto the platform without a jump.
- A jump under the low ceiling is shorter than a jump in the open.
- A second press of `Space` in the air does nothing.
- `make test` passes.

## Exercises

1. Add coyote time and jump buffering.
2. Sweep the fall to avoid tunneling.
3. Carry the body on a moving sector from `0x5A`.
4. Add a crouch that lowers the body height.
5. Add slopes with a height function.
6. Move to a fixed timestep.
7. Add a step limit to horizontal movement.
8. Draw an eye marker at `body_eye`.

## Answers

1. Keep the time since the body was last grounded and allow a jump while it is below 0.1 seconds. For buffering, remember a press for 0.1 seconds and jump when the body lands.
2. Split a long step into parts so that no part moves the body more than, say, 0.25 units, and resolve after each part.
3. Add the height change of the sector to `z` before calling `body_step`, but only when the body is grounded. Lesson `0x6B` does this.
4. Replace `BODY_HEIGHT` with a field in `body_t`. Before standing up again, check that the taller body fits under the ceiling.
5. Compute `floor` from x before the call: `floor = f0 + (f1 - f0) * (x - x0) / (x1 - x0)`.
6. Collect frame time in an accumulator and call `body_step` with 1/60 while at least that much is left, as in `0x0B`.
7. Look up the sector at the new x and refuse the move when its floor is more than the limit above `z`.
8. Draw a small circle at `screen_y(body_eye(&body, 1.6f))`.

## What you learned

- Sector heights become collision by clamping the body to floor and ceiling.
- Vertical integration is gravity, then position, then resolution.
- Grounded is a per-step flag that gates jumping.
- Ceiling resolution zeroes only upward velocity.
- Eye height is a body offset.
- Float clamps are not array indices, and include guards must not collide with constants.

## Next

[Lesson 0x69 - Sector UVs](chapter-0x69-sector-uvs.md): texturing walls and flats with world-aligned coordinates.
