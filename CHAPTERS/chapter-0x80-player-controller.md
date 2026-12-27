# Lesson 0x80 - Player Controller

> **Before you start:** [Lesson 0x7F - Particle Pool Revisit](chapter-0x7F-particle-pool-revisit.md)
>
> **Goal:** turn intent into motion. A command (move, look, jump) is applied to the player's physical state against a height map: slide along walls, step up small ledges, jump and land. The controller is tested; the demo is a top-down view where you walk, look and jump.
>
> **Files:** [`lessons/0x80-player-controller/`](../lessons/0x80-player-controller/)

Controls: `WASD` move, arrow keys look, `Space` jump, `Esc` exits.

By the end you will be able to explain the input/state/render split, axis-separated collision with step-up, the order of horizontal and vertical updates, and how a height map encodes both walls and elevation.

## What you need

- Lessons `0x79` (input buffer) and `0x68` (floors and ceilings) finished
- `clang-format` for the format check

## The shape of a controller

```
input -> cmd_t -> player_update -> player_t -> renderer
```

- **`cmd_t`** is intent for one frame: a move direction, a look delta, a jump flag. It knows nothing about physics.
- **`player_t`** is state: position, height, vertical velocity, facing, grounded.
- **`player_update`** is the only thing that changes state: apply intent to physics.

Keeping them separate means the same controlled player can be driven by a keyboard, a gamepad (`0x7A`), a replay, or an AI - and that the physics can be tested with no window.

```c
typedef struct {
  Vector2 pos;   // Feet position on the map plane.
  float z;       // Height above the datum.
  float vz;      // Vertical velocity.
  float yaw;     // Facing in radians.
  bool grounded; // Standing on a floor.
} player_t;
```

## The height map

```c
typedef struct {
  int width, height;
  const char *const *rows;
} heightmap_t;
```

Each cell is a character: `#` is solid, a digit is a floor height in half units (`'1'` is 0.5). One string per row gives walls *and* elevation in a form you can read:

```
##########
#00000000#
#01111000#
#01001020#
```

The floor of a cell is `(c - '0') * UNIT`, and `#` is solid. The `2` in the last row is a full-unit block: 2 * 0.5 = 1.0.

## Horizontal movement and step-up

Each axis is tried separately against the destination:

```c
static bool blocked(const heightmap_t *m, float x, float y, float feet) {
  int cx = (int)floorf(x), cy = (int)floorf(y);
  if (cx < 0 || cy < 0 || cx >= m->width || cy >= m->height)
    return true;
  if (m->rows[cy][cx] == '#')
    return true;
  return cell_floor(m, cx, cy) - feet > STEP_UP;
}
```

A cell blocks when it is solid or its floor is more than a step above the feet. Trying x then y independently gives **sliding**: a wall stops one axis and leaves the other free - the same rule as `0x1E` and the raycaster.

The step-up is implicit: a cell at most `STEP_UP` higher is allowed, and the vertical step's floor clamp then lifts the feet onto it.

## Vertical movement

```c
static void move_vertical(player_t *p, const cmd_t *c, const heightmap_t *m,
                          float dt) {
  jump(p, c);
  p->vz -= GRAVITY * dt;
  p->z += p->vz * dt;
  land(p, m);
}
```

- **Jump** only when grounded: set the upward velocity and clear the flag.
- **Gravity** and **integration** as in `0x68`.
- **Land** sets `grounded` from one question, "are the feet at or below the floor?", and if so clamps them and zeroes the velocity.

Asking the question every step matters at a ledge. Walk from a floor of 0.5 onto a floor of 0: the feet are still near 0.5, so `z <= floor` is false, `grounded` becomes false, and `Space` does nothing until you land. A version that only ever sets `grounded` to true would let the player jump in mid-air.

The order inside `player_update` is yaw, horizontal, vertical. Horizontal first means the vertical step lands on the floor of the *new* cell - so stepping up happens the same frame you move.

## Radius

`blocked` checks only the cell under the player's center. With `PLAYER_RADIUS` defined, a fuller version would check the four corners of the square around the position, as `0x1E` did - the center-only test can clip a corner. The constant is there to mark the gap.

## The demo

A top-down view of the height map: cells colored by floor height, darker for walls. The maroon dot is the player with a line for its facing. `WASD` moves (stepping up the half-unit ledges), arrows turn, `Space` jumps (the HUD shows `z` and grounded). Walk onto the raised cells and off them, and use a jump to get onto the full-unit block. The `#` walls block at every height.

## New words

| Word | Meaning |
| --- | --- |
| controller | code turning intent into state changes |
| intent | this frame's desired actions |
| height map | grid of floor heights and solids |
| step-up | climbing a small floor difference |
| sliding | moving along a wall by resolving axes |
| grounded | standing on a floor |
| jump impulse | instantaneous upward velocity |
| radius | the body's extent for collision |
| floor clamp | snapping the feet to the floor |

## The code

```
src/
  main.c      <- entry point
  game.c      <- map, input and drawing
  game.h
  player.c    <- movement, step-up and jump
  player.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  player_test.c <- init, wall, steps, jump, look, idle and ledge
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
// src/player.h
#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"
#include <stdbool.h>

// Player size and speeds in world units.
#define PLAYER_RADIUS 0.3f
#define PLAYER_SPEED 4.0f
#define JUMP_SPEED 6.0f
#define GRAVITY 20.0f
// Maximum step up in world units.
#define STEP_UP 0.6f
// One map digit in world units.
#define UNIT 0.5f

/**
 * @brief A height map: '#' solid, digits are floor heights
 */
typedef struct {
  int width, height;       // Size.
  const char *const *rows; // Row strings.
} heightmap_t;

/**
 * @brief The player's physical state
 */
typedef struct {
  Vector2 pos;   // Feet position on the map plane.
  float z;       // Height above the datum.
  float vz;      // Vertical velocity.
  float yaw;     // Facing in radians.
  bool grounded; // Standing on a floor.
} player_t;

/**
 * @brief One frame of intent
 */
typedef struct {
  Vector2 move; // Desired direction, each -1..1.
  float look;   // Yaw change in radians.
  bool jump;    // Jump pressed.
} cmd_t;

/**
 * @brief Place the player with its feet at height zero
 *
 * @param p player
 * @param pos initial position
 * @return none
 */
void player_init(player_t *p, Vector2 pos);

/**
 * @brief Advance the player one frame
 *
 * @param p player
 * @param c intent
 * @param m map
 * @param dt seconds since the last frame
 * @return none
 */
void player_update(player_t *p, const cmd_t *c, const heightmap_t *m, float dt);

#endif // PLAYER_H
```

```c
// src/player.c
#include "player.h"
#include <math.h>

/**
 * @brief Floor height of a cell
 *
 * @param m map
 * @param x column
 * @param y row
 * @return height, 0 outside
 */
static float cell_floor(const heightmap_t *m, int x, int y) {
  if (x < 0 || y < 0 || x >= m->width || y >= m->height)
    return 0.0f;
  char c = m->rows[y][x];
  return c == '#' ? 0.0f : (float)(c - '0') * UNIT;
}

/**
 * @brief Whether a position is blocked at a feet height
 *
 * Solid cells block; floors more than a step above the feet block.
 *
 * @param m map
 * @param x position
 * @param y position
 * @param feet feet height
 * @return true when blocked
 */
static bool blocked(const heightmap_t *m, float x, float y, float feet) {
  int cx = (int)floorf(x), cy = (int)floorf(y);
  if (cx < 0 || cy < 0 || cx >= m->width || cy >= m->height)
    return true;
  if (m->rows[cy][cx] == '#')
    return true;
  return cell_floor(m, cx, cy) - feet > STEP_UP;
}

/**
 * @brief Try one axis of movement
 *
 * @param p player
 * @param m map
 * @param dx x change
 * @param dy y change
 * @return none
 */
static void try_move(player_t *p, const heightmap_t *m, float dx, float dy) {
  if (!blocked(m, p->pos.x + dx, p->pos.y + dy, p->z))
    p->pos.x += dx, p->pos.y += dy;
}

/**
 * @brief Apply horizontal intent
 *
 * @param p player
 * @param c intent
 * @param m map
 * @param dt seconds
 * @return none
 */
static void move_horizontal(player_t *p, const cmd_t *c, const heightmap_t *m,
                            float dt) {
  try_move(p, m, c->move.x * PLAYER_SPEED * dt, 0.0f);
  try_move(p, m, 0.0f, c->move.y * PLAYER_SPEED * dt);
}

/**
 * @brief Apply the jump impulse
 *
 * @param p player
 * @param c intent
 * @return none
 */
static void jump(player_t *p, const cmd_t *c) {
  if (c->jump && p->grounded)
    p->vz = JUMP_SPEED, p->grounded = false;
}

/**
 * @brief Resolve the feet against the cell floor
 *
 * @param p player
 * @param m map
 * @return none
 */
static void land(player_t *p, const heightmap_t *m) {
  float floor = cell_floor(m, (int)floorf(p->pos.x), (int)floorf(p->pos.y));
  p->grounded = p->z <= floor;
  if (p->grounded)
    p->z = floor, p->vz = 0.0f;
}

/**
 * @brief Apply jump, gravity and the floor
 *
 * @param p player
 * @param c intent
 * @param m map
 * @param dt seconds
 * @return none
 */
static void move_vertical(player_t *p, const cmd_t *c, const heightmap_t *m,
                          float dt) {
  jump(p, c);
  p->vz -= GRAVITY * dt;
  p->z += p->vz * dt;
  land(p, m);
}

void player_init(player_t *p, Vector2 pos) {
  p->pos = pos;
  p->z = 0.0f, p->vz = 0.0f, p->yaw = 0.0f;
  p->grounded = false;
}

void player_update(player_t *p, const cmd_t *c, const heightmap_t *m,
                   float dt) {
  p->yaw += c->look;
  move_horizontal(p, c, m, dt);
  move_vertical(p, c, m, dt);
}
```

```c
// src/game.c
#include "game.h"
#include "player.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Cell size in pixels.
#define CELL 60
// Grid size.
#define COLS 10
#define ROWS 7
// Turn speed in radians per second.
#define TURN 2.0f

// The level: '#' solid, digits are floor heights in half units.
static const char *const LEVEL[] = {"##########", "#00000000#", "#01111000#",
                                    "#01001020#", "#00001000#", "#00000110#",
                                    "##########"};
// The map.
static const heightmap_t MAP = {COLS, ROWS, LEVEL};
// The player.
static player_t player;
// A jump press waiting for the next step.
static bool want_jump;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Color for a cell by its character
 *
 * @param c cell
 * @return fill color
 */
static Color cell_color(char c) {
  if (c == '#')
    return DARKGRAY;
  int h = c - '0';
  return (Color){(unsigned char)(220 - h * 60), (unsigned char)(220 - h * 30),
                 (unsigned char)(200 + h * 10), 255};
}

/**
 * @brief Draw the map
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x) {
      DrawRectangle(x * CELL, y * CELL, CELL, CELL, cell_color(LEVEL[y][x]));
      DrawRectangleLines(x * CELL, y * CELL, CELL, CELL, LIGHTGRAY);
    }
}

/**
 * @brief Draw the player and its facing
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 p = {player.pos.x * (float)CELL, player.pos.y * (float)CELL};
  Vector2 dir = {cosf(player.yaw), sinf(player.yaw)};
  DrawCircleV(p, 6.0f, MAROON);
  DrawLineEx(p, Vector2Add(p, Vector2Scale(dir, 18.0f)), 3.0f, MAROON);
}

/**
 * @brief Build intent from the keyboard
 *
 * @param none
 * @return command
 */
/**
 * @brief This frame's movement direction
 *
 * @param none
 * @return -1..1 on each axis
 */
static Vector2 read_move(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Build one step's intent from the keyboard
 *
 * @param none
 * @return command
 */
static cmd_t read_cmd(void) {
  cmd_t c;
  c.move = read_move();
  c.look = (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * TURN * TICK_DT;
  c.jump = want_jump;
  want_jump = false;
  return c;
}

/**
 * @brief Remember a jump press until a step uses it
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  want_jump = want_jump || IsKeyPressed(KEY_SPACE);
}

/**
 * @brief Advance the player by one fixed step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  cmd_t c = read_cmd();
  player_update(&player, &c, &MAP, TICK_DT);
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
 * @brief Draw the height and state
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("z %.2f  %s  yaw %.0f", player.z,
                      player.grounded ? "grounded" : "air",
                      player.yaw * RAD2DEG),
           10, 427, 16, DARKGRAY);
  DrawText("WASD move  arrows look  Space jump  Esc quit", 250, 427, 16, GRAY);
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
  draw_map();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x80: Player");
  player_init(&player, (Vector2){2.5f, 2.5f});
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x80-player-controller
make run
```

Walk right onto the half-unit ledges (you step up), then walk into the darker full-unit block on the right (you stop, because 1.0 is more than one step). Jump with `Space` - the HUD shows your height and whether you are grounded.

## Line by line

### `player_t` and `cmd_t`

State and intent. The controller's whole interface.

### `player_init`

Position plus zeroed height, velocity, yaw and grounded.

### `cell_floor`

The character to height: digits times `UNIT`, `#` treated as 0 (but blocked before the height matters), outside as 0.

### `blocked`

Bounds, solid, then the step limit against the feet. The one predicate that defines what the map allows.

### `try_move`

The all-or-nothing axis test: commit both coordinates only if the destination is free.

### `move_horizontal`

X then Y. The order means a diagonal into a corner stops on the first blocked axis and slides on the other.

### `jump`

The grounded gate and impulse.

### `land`

Compare the feet with the floor of the current cell and store the answer in `grounded`. Only when it is true are the feet clamped and the velocity zeroed.

### `move_vertical`

Jump, gravity, integrate, land - the `0x68` step without a ceiling.

### `player_update`

Yaw, then horizontal, then vertical. Six lines that are the entire controller.

### The demo

`cell_color` shades by height, `draw_map` paints the grid, `draw_player` the dot and facing, `read_keys` remembers a jump press in `want_jump`, because a frame can run zero steps and the press must not get lost. `read_cmd` builds the intent of one step (`look` scaled by `TICK_DT`), and `tick` applies it and clears the press.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Center-only collision.** A radius-aware version tests the square's corners (as `0x1E` did); the demo's center test can clip a corner at high speed.
- **Swept collision.** At a much higher speed, or with walls thinner than one step, the discrete try can tunnel; substepping or a swept test (`0x48`) fixes it.
- **Step-up versus stairs.** The step limit is what lets a controller climb `0x6C`'s stairs and `0x5B`'s platforms without a special case.
- **Coyote time and jump buffering** (`0x79`) wrap this controller's jump gate to make it forgiving.
- **Fixed timestep.** With a variable `dt`, one frame of 0.5 s would move the player 2 cells at speed 4 and carry it straight through a one-cell wall. With the fixed step the longest move is 4 / 60 = 0.067 cells.
- **Input mapping.** `0x0A`, `0x2F` and `0x7A` produce the `cmd_t`'s fields from any device.
- **Camera.** `0x1D`/`0x78` turn the state into a view; the controller stays in world units.
- **Ceilings.** The `0x68` version adds a head check; this demo omits it for brevity.
- **Slopes.** A height function instead of a constant floor would let the controller walk inclines.

## Testing

`make test` runs `tests/player_test.c` against the real `player.c`:

- init leaves the player at zero height, not grounded
- walking into a wall stops before it
- a half-unit step is climbed (height becomes 0.5) while a full-unit step stops
- a jump leaves the ground and returns grounded at the floor
- walking off a ledge clears grounded, and a jump in the air is refused
- look accumulates and an empty command moves nothing

The step test is the important one: it pins both the step-up allowance and the blocking limit in one run.

## Common mistakes

- **Resolving the whole move at once.** No sliding.
- **Ignoring the step limit.** Walls become climbable.
- **Applying the floor clamp before horizontal movement.** The step up happens a frame late.
- **A jump gate that ignores grounded.** Air jumps.
- **Using a float clamp as an array index** (`0x68`'s bug).
- **Center-only collision with fast movement.** Tunneling.
- **Adding a fixed look angle once per frame.** Turn speed then depends on FPS; add it once per step.
- **Treating `#` as height 0.** It must block.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Walking onto a light blue half-unit cell raises `z` to 0.50 without a jump.
- Walking into the full-unit block stops you; jumping onto it works and `z` ends at 1.00.
- Walking diagonally into a wall slides along it.
- Pressing `Space` while falling off a ledge does nothing.
- `make test` ends without an assertion message.

## Exercises

1. Add radius-aware corner checks.
2. Add ceiling collision from `0x68`.
3. Add coyote time and jump buffering.
4. Print how many steps each frame runs, then drag the window and watch the number.
5. Add a first-person camera from `0x1D`.
6. Add slopes as a height function.
7. Add crouching with a lower body height.
8. Test tunneling at high speed and fix it with substeps.

## Answers

1. Call `blocked` for the four points `(x +- PLAYER_RADIUS, y +- PLAYER_RADIUS)` and refuse the move when any of them is blocked.
2. Give each cell a ceiling height. When `z` plus the body height passes it, set `z` to the ceiling minus the body height and `vz` to 0.
3. Keep two timers. Set the first to 0.1 s while grounded and the second to 0.1 s on a press, count both down, and jump when both are above zero.
4. Print the return value of `ticker_update`. It is 1 most of the time, sometimes 0 or 2, and never more than 5, even right after a drag.
5. Place the camera at `(pos.x, z + eye, pos.y)` and aim it along `(cosf(yaw), 0, sinf(yaw))`. The controller does not change.
6. Replace `cell_floor` with a function of the exact position, for example `low + (high - low) * fraction` across the cell.
7. Lower the eye and the body height while the key is held, and stand up only when the ceiling leaves room.
8. With a speed of 90 cells per second one step moves 1.5 cells and can skip a wall. Split the move into parts of at most 0.5 cells and test each part.

## What you learned

- A controller separates intent, state and rendering.
- A height map encodes walls and elevation in one grid.
- Axis-separated movement gives sliding, and the step limit gives step-up.
- Horizontal before vertical makes stepping up immediate.
- Grounded gates jumping; gravity and the floor clamp handle the rest.
- The center-only, discrete collision has known limits that radius checks, swept tests and substepping address.

## Next

[Lesson 0x81 - Weapon Base](chapter-0x81-weapon-base.md): a weapon that owns its state, animation and firing rules.
