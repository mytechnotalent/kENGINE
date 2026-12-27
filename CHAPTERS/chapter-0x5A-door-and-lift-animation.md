# Lesson 0x5A - Door and Lift Animation

> **Before you start:** [Lesson 0x59 - Sprites in 3D](chapter-0x59-sprites-in-3d.md)
>
> **Goal:** animate a moving height with a real state machine. A door or lift travels between two stops, waits when open, reverses on a new trigger, and answers gameplay questions - how far open, is it blocking. The logic is tested; the demo drives a proximity door and a lift.
>
> **Files:** [`lessons/0x5A-door-and-lift-animation/`](../lessons/0x5A-door-and-lift-animation/)

Controls: `A`/`D` move the player, `Esc` exits. Walk near the door or the lift.

By the end you will be able to explain a mover's phases, why a state machine beats a plain lerp, how triggers interact with running states, and how simulation state stays separate from rendering.

## What you need

- Lesson `0x59` finished
- `clang-format` for the format check

## Moving sectors

In DOOM a door is a sector whose ceiling height rises, and a lift is a floor height that moves. Each is a **thinker**: a small object updated every tick, holding a height, a target, a speed, and a state.

```
door:  ceiling 0 -> 120 -> wait -> 0
lift:  floor  20 -> 140 -> wait -> 20
```

The same data drives both - the lesson calls it a `mover`.

## Four phases

```c
typedef enum {
  MOVE_CLOSED,  // At the low stop.
  MOVE_OPENING, // Rising.
  MOVE_OPEN,    // At the high stop, waiting.
  MOVE_CLOSING, // Falling.
} move_state_t;
```

```
          trigger
CLOSED ------------> OPENING
   ^                     |
   |                     | reached high
   |                     v
CLOSING <-- wait -- OPEN
   ^                     |
   +---- trigger --------+
```

The state decides what each update does:

```c
if (m->state == MOVE_OPENING)
  rise(m, dt);
else if (m->state == MOVE_OPEN)
  hold(m, dt);
else if (m->state == MOVE_CLOSING)
  sink(m, dt);
```

Closed does nothing.

## Transitions

- `rise`: add `speed * dt`, clamp at `high`; on reaching it, become `OPEN` and reset the timer.
- `hold`: count up; after `wait` seconds become `CLOSING`.
- `sink`: subtract, clamp at `low`; on reaching it, become `CLOSED`.

The clamps are essential: without them a large `dt` overshoots the stop and the state check still fires, but the height would be wrong for one frame (and for queries).

## Triggers

```c
void mover_trigger(mover_t *m) {
  if (m->state == MOVE_CLOSED || m->state == MOVE_CLOSING)
    m->state = MOVE_OPENING;
  else if (m->state == MOVE_OPEN)
    m->timer = 0.0f;
}
```

Three behaviors in one function:

- closed or closing: reverse to opening,
- open: restart the wait (so standing in the doorway keeps it open),
- opening: ignored (already heading up).

Reversing mid-close is what makes doors feel responsive when you walk back through.

## Queries

Gameplay should not read the fields directly:

```c
float mover_fraction(const mover_t *m) {   // 0 closed .. 1 open
  float span = m->high - m->low;
  return span > 0.0001f ? (m->height - m->low) / span : 0.0f;
}

bool mover_blocking(const mover_t *m) { return mover_fraction(m) < 0.5f; }
```

The fraction is for rendering (how tall to draw), blocking for collision (can the player pass). Keeping them in the module means the rule lives in one place - and the division guard handles a zero-span mover.

## The demo

A side view with a sliding door on the right and a lift on the left. Approaching the door triggers it; approaching the lift triggers it. Each runs the full cycle: open, wait, close, and reverses if you return. The HUD shows each mover's phase and height.

For the door, the height is the size of the *opening*. The slab hangs from the top and fills the rest: at height 0 it is 120 pixels long and shuts the doorway, at height 30 it is 90, at 120 it is gone.

There is no collision in this demo, so the square walks through the door and the lift; the lesson is about the animation. A real game would block the player while `mover_blocking` is true, which is exactly why that query exists.

## New words

| Word | Meaning |
| --- | --- |
| mover | animated height between two stops |
| state machine | phases with transitions |
| trigger | request to start or reverse |
| stop | low or high height |
| clamp | keep a value within its stops |
| fraction | normalized openness 0..1 |
| blocking | whether the mover still blocks passage |
| thinker | DOOM's name for an updatable map object |
| sector special | a tagged effect like a door or lift |
| hysteresis | avoiding rapid toggling with a threshold |

## The code

```
src/
  main.c      <- entry point
  game.c      <- proximity triggers and drawing
  game.h
  mover.c     <- phases, triggers and queries
  mover.h
tests/
  mover_test.c <- init, rise, wait, close, reverse, retrigger, fraction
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
// src/mover.h
#ifndef MOVER_H
#define MOVER_H

#include <stdbool.h>

/**
 * @brief Phases of a mover
 */
typedef enum {
  MOVE_CLOSED,  // At the low height.
  MOVE_OPENING, // Rising.
  MOVE_OPEN,    // At the high height, waiting.
  MOVE_CLOSING, // Falling.
} move_state_t;

/**
 * @brief A height that moves between two stops
 */
typedef struct {
  float height;       // Current height.
  float low;          // Closed height.
  float high;         // Open height.
  float speed;        // Units per second.
  float wait;         // Seconds to stay open.
  float timer;        // Time in the current phase.
  move_state_t state; // Phase.
} mover_t;

/**
 * @brief Start closed at the low height
 *
 * @param m mover
 * @param low closed height
 * @param high open height
 * @param speed units per second
 * @param wait seconds to stay open
 * @return none
 */
void mover_init(mover_t *m, float low, float high, float speed, float wait);

/**
 * @brief Ask to open, reverse a close, or restart the wait
 *
 * @param m mover
 * @return none
 */
void mover_trigger(mover_t *m);

/**
 * @brief Advance the mover
 *
 * @param m mover
 * @param dt seconds since the last frame
 * @return none
 */
void mover_update(mover_t *m, float dt);

/**
 * @brief How far open, 0 at low and 1 at high
 *
 * @param m mover
 * @return fraction
 */
float mover_fraction(const mover_t *m);

/**
 * @brief Whether the mover blocks a passage, less than half open
 *
 * @param m mover
 * @return true when blocking
 */
bool mover_blocking(const mover_t *m);

/**
 * @brief Name of the current phase
 *
 * @param m mover
 * @return short name
 */
const char *mover_state_name(const mover_t *m);

#endif // MOVER_H
```

```c
// src/mover.c
#include "mover.h"
#include "raymath.h"
#include <math.h>

// Names by phase.
static const char *NAMES[] = {"closed", "opening", "open", "closing"};

void mover_init(mover_t *m, float low, float high, float speed, float wait) {
  m->height = low;
  m->low = low, m->high = high;
  m->speed = speed, m->wait = wait;
  m->timer = 0.0f, m->state = MOVE_CLOSED;
}

void mover_trigger(mover_t *m) {
  if (m->state == MOVE_CLOSED || m->state == MOVE_CLOSING)
    m->state = MOVE_OPENING;
  else if (m->state == MOVE_OPEN)
    m->timer = 0.0f;
}

/**
 * @brief Raise toward the high stop
 *
 * @param m mover
 * @param dt seconds
 * @return none
 */
static void rise(mover_t *m, float dt) {
  m->height = fminf(m->height + m->speed * dt, m->high);
  if (m->height >= m->high)
    m->state = MOVE_OPEN, m->timer = 0.0f;
}

/**
 * @brief Wait at the high stop, then start closing
 *
 * @param m mover
 * @param dt seconds
 * @return none
 */
static void hold(mover_t *m, float dt) {
  m->timer += dt;
  if (m->timer >= m->wait)
    m->state = MOVE_CLOSING;
}

/**
 * @brief Lower toward the low stop
 *
 * @param m mover
 * @param dt seconds
 * @return none
 */
static void sink(mover_t *m, float dt) {
  m->height = fmaxf(m->height - m->speed * dt, m->low);
  if (m->height <= m->low)
    m->state = MOVE_CLOSED;
}

void mover_update(mover_t *m, float dt) {
  if (m->state == MOVE_OPENING)
    rise(m, dt);
  else if (m->state == MOVE_OPEN)
    hold(m, dt);
  else if (m->state == MOVE_CLOSING)
    sink(m, dt);
}

float mover_fraction(const mover_t *m) {
  float span = m->high - m->low;
  return span > 0.0001f ? (m->height - m->low) / span : 0.0f;
}

bool mover_blocking(const mover_t *m) { return mover_fraction(m) < 0.5f; }

const char *mover_state_name(const mover_t *m) { return NAMES[m->state]; }
```

```c
// src/game.c
#include "game.h"
#include "mover.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Door and lift positions on screen.
#define DOOR_X 600
#define LIFT_X 200
// Screen row of the floor line and height of the doorway.
#define FLOOR_Y (SCREEN_H - 28)
#define DOOR_H 120.0f
// Trigger distances.
#define DOOR_NEAR 80.0f
#define LIFT_NEAR 60.0f
// Player speed and size.
#define SPEED 260.0f
#define HALF 12.0f

// The door and lift.
static mover_t door;
static mover_t lift;
// Player center x.
static float player_x = 400.0f;

/**
 * @brief Move the player left and right
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  player_x = Clamp(player_x + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
}

/**
 * @brief Trigger and advance both movers
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_movers(float dt) {
  if (fabsf(player_x - DOOR_X) < DOOR_NEAR)
    mover_trigger(&door);
  if (fabsf(player_x - LIFT_X) < LIFT_NEAR)
    mover_trigger(&lift);
  mover_update(&door, dt);
  mover_update(&lift, dt);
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
  update_movers(dt);
}

/**
 * @brief Draw the lift platform
 *
 * @param none
 * @return none
 */
static void draw_lift(void) {
  int h = (int)lift.height;
  DrawRectangle(LIFT_X - 40, FLOOR_Y - h, 80, h, DARKBLUE);
}

/**
 * @brief Draw the sliding door
 *
 * @param none
 * @return none
 */
static void draw_door(void) {
  int top = FLOOR_Y - (int)DOOR_H;
  int slab = (int)(DOOR_H * (1.0f - mover_fraction(&door)));
  DrawRectangle(DOOR_X - 15, top, 30, slab, MAROON);
  DrawRectangleLines(DOOR_X - 15, top, 30, (int)DOOR_H, DARKGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(player_x - HALF), FLOOR_Y - 24, (int)(2 * HALF),
                (int)(2 * HALF), ORANGE);
}

/**
 * @brief Draw the floor, movers and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLine(0, FLOOR_Y, SCREEN_W, FLOOR_Y, LIGHTGRAY);
  draw_lift();
  draw_door();
  draw_player();
}

/**
 * @brief Draw the mover states and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("door %s %.0f", mover_state_name(&door), door.height), 10,
           10, 16, DARKGRAY);
  DrawText(TextFormat("lift %s %.0f", mover_state_name(&lift), lift.height), 10,
           30, 16, DARKGRAY);
  DrawText("A/D move   Esc quit", 10, 50, 16, GRAY);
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
  draw_scene();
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
 * @brief Configure the movers and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  mover_init(&door, 0.0f, DOOR_H, 200.0f, 1.5f);
  mover_init(&lift, 20.0f, 140.0f, 100.0f, 0.5f);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5A: Doors and Lifts");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x5A-door-and-lift-animation
make run
```

Walk right (`D`) toward the door: it rises, waits, and slides back down. Walk back while it is closing and it reverses. The lift on the left behaves the same with its own numbers.

## Line by line

### `move_state_t` and `mover_t`

Four phases and the data they need: current height, the two stops, speed, wait, timer and the phase. One struct covers doors, lifts and any other vertical mover.

### `mover_init`

Closed at the low stop, with the stops and timing stored.

### `mover_trigger`

The three-way rule: reverse a close (or start from closed), restart the wait when open, ignore an opener. This is the whole interactive behavior of a door.

### `rise`

Move and clamp. Reaching the high stop switches to `OPEN` and zeroes the timer so the wait starts exactly at the top.

### `hold`

Accumulate time, then start closing at the end of the wait. The state changes but the height does not move this frame - the next update sinks.

### `sink`

Mirror of `rise`: clamp at the low stop and become `CLOSED`.

### `mover_update`

Dispatch on the phase. `CLOSED` falls through and does nothing - an idle mover is free.

### `mover_fraction` and `mover_blocking`

Normalized openness with a zero-span guard, and the gameplay threshold. Half open is a policy: a passage is usable once it is wider than the player.

### `mover_state_name`

Table lookup for the HUD (and safe because the state is always valid).

### The game

`update_player` moves and clamps the square; `update_movers` triggers by proximity each frame - re-triggering restarts the wait, which is exactly what keeps a door open while you stand in it - and advances both. `draw_door` turns the fraction into the slab length: `120 * (1 - 0.25) = 90` pixels at a quarter open. The gray outline shows the doorway. `draw_lift` draws the platform as a block from the floor up to its height.

## Under the hood

- **DOOM's thinkers.** Doors and lifts are objects in a list updated each tick; a linedef special starts them, and the sector heights move until they hit targets. This lesson is that idea with one height.
- **Simulation versus rendering.** The mover is the simulation; drawing reads `height` and `fraction`. Interpolating for rendering between fixed ticks (`0x0B`) keeps motion smooth.
- **Fixed timestep.** Movers are usually updated in fixed ticks for determinism; `dt` here is variable but the logic is frame-rate independent.
- **Reversal and crushing.** Real doors reverse on obstruction and can crush. `blocking` plus a player position is where that logic would go.
- **One-way and keyed doors.** Extra conditions on the trigger - keys, one-shot flags, tags.
- **Timers versus curves.** Linear movement is simple; easing the start and end looks nicer (`0x57`'s smoothstep) at the cost of a curve per phase.
- **Lifts in 3D.** A moving floor needs the player's height to follow it, and collision with the platform - far more than the animation.
- **Multiple speed phases.** DOOM doors open fast and close slowly; the speed can be per-phase.

## Testing

`make test` runs `tests/mover_test.c` against the real `mover.c`:

- a new mover is closed at the low stop
- triggering starts rising and the height advances partway
- it reaches the top and becomes open
- the wait elapses and it starts closing
- closing reaches the bottom and stops
- triggering while closing reverses it
- triggering while open restarts the wait
- fraction and blocking follow the height

The reversal and re-trigger tests pin the interactive behavior that a plain lerp cannot express.

## Common mistakes

- **No clamp at the stops.** Overshoot with a large `dt`.
- **Restarting the wait only on a fresh trigger.** Standing in the door lets it close.
- **Ignoring a trigger while closing.** The door traps the player.
- **Reading `height` directly for gameplay.** Use the query functions.
- **A zero span.** Divide by zero in the fraction.
- **Updating in draw.** The state advances at the wrong rate.
- **Treating a lift like a door.** A moving floor also moves what stands on it.

## Checkpoint

Before moving on, check that you can say yes to each line:

- At the start the red slab fills the whole gray doorway.
- Walk to the door: the slab slides up in 0.6 seconds (`120 / 200`) and stays up while you stand there.
- Walk away, wait 1.5 seconds, and return while it closes: it turns around at once.
- `make test` passes.

## Exercises

1. Add `mover_reverse` and a crush test.
2. Block the player while `mover_blocking` is true.
3. Add easing to the rise and fall.
4. Make a lift that carries the player's y.
5. Add a keyed door that ignores triggers without the key.
6. Support multiple movers from one trigger (a tag).
7. Add a one-shot door that stays open.
8. Drive the door from a switch rather than proximity.

## Answers

1. `mover_reverse` swaps `MOVE_CLOSING` to `MOVE_OPENING`. Call it when the slab bottom touches the player: `door.height < 24` while the square is inside the doorway.
2. Compute the new `player_x`, and refuse the step when it would overlap `DOOR_X - 15 .. DOOR_X + 15` while `mover_blocking(&door)` is true.
3. Keep a linear progress from 0 to 1, and set `height = low + (high - low) * t * t * (3 - 2 * t)`.
4. While the square is above the platform, draw it at `FLOOR_Y - lift.height - 24`.
5. Add `bool locked` and return at the top of `mover_trigger` while it is set. Picking up the key clears it.
6. Give each mover an `int tag`, and let the trigger loop over all movers and call `mover_trigger` for equal tags.
7. Use a very long wait, such as `INFINITY`. The timer never reaches it.
8. Test for a key press near the switch instead of the distance to the door, and call `mover_trigger` once.

## What you learned

- A door or lift is a height moving between two stops with four phases.
- The state machine handles rising, waiting, falling and idle, with clamps at the stops.
- Triggers reverse a close and restart a wait, which is what makes doors responsive and holdable.
- Queries (`fraction`, `blocking`) keep gameplay rules inside the module.
- Simulation state is separate from rendering.
- Real doors add collision, crushing, keys and tags on top of the same core.

## Next

[Lesson 0x5B - Sector Elevation](chapter-0x5B-sector-elevation.md): variable floor and ceiling heights per sector.
