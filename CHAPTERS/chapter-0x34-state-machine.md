# Lesson 0x34 - State Machine

> **Before you start:** [Lesson 0x33 - Spatial Hash](chapter-0x33-spatial-hash.md)
>
> **Goal:** model behavior as a finite state machine - states, events, transitions and guards - stored in a table instead of a `switch`, and drive an enemy AI that idles, chases, attacks and dies.
>
> **Files:** [`lessons/0x34-state-machine/`](../lessons/0x34-state-machine/)

Controls: `WASD` move the player, `K` kills the enemy, `R` resets, `Esc` exits.

By the end you will be able to explain what an FSM is, the difference between a state stack and a transition table, what a guard is, why the first matching row wins, and how the same machine could be loaded from data.

## What you need

- Lesson `0x33` finished
- `clang-format` for the format check

## What a finite state machine is

A **finite state machine** is a set of states, a set of events, and rules for moving between them:

```
states:  IDLE, CHASE, ATTACK, DEAD
events:  SEE, NEAR, FAR, LOST, DIE

IDLE   --SEE-->   CHASE
CHASE  --NEAR-->  ATTACK
ATTACK --FAR-->   CHASE
CHASE  --LOST-->  IDLE
*      --DIE-->   DEAD
```

At any moment exactly one state is active. An event triggers a transition, optionally only if a **guard** (a condition) allows it. The classic diagram is circles with arrows.

They are everywhere: AI, menus, doors, animation, network protocols, vending machines.

## Stack versus table

`0x15` built a state **stack** for screens: push a pause state over play, pop back. That is about nesting and lifecycle - a history of where you were.

This lesson builds a **transition table**: a flat machine that reacts to events with conditions. No stack, no history beyond the current state - a Markov model with a memory of one. Different tool, different jobs:

| State stack (`0x15`) | Transition table (`0x34`) |
| --- | --- |
| nesting and overlays | reactive behavior |
| push/pop | fire on event |
| callbacks per state | rows of data |
| menus, pause | AI, doors, protocols |

## The transition row

```c
typedef struct {
  int from;       // Source state, -1 matches any.
  int event;      // Trigger.
  int to;         // Destination.
  guard_fn guard; // Optional extra condition.
} transition_t;
```

A row says: *in state `from`, on `event`, if `guard` passes, go to `to`.* A `from` of `-1` is a wildcard - the death transition from any state.

The machine's table:

```c
typedef struct {
  transition_t rows[FSM_TRANSITIONS];
  int count;
  int state;
  void *user;
} fsm_t;
```

`user` is arbitrary context passed to guards - in the demo, a pointer to the world state.

## Firing

```c
bool fsm_fire(fsm_t *f, int event) {
  for (int i = 0; i < f->count; ++i)
    if (row_matches(f, &f->rows[i], event)) {
      f->state = f->rows[i].to;
      return true;
    }
  return false;
}
```

Scan rows in order; the **first match wins**. That makes the machine deterministic even with overlapping rows, and lets you order rows by priority: specific rules first, wildcards last.

`row_matches` checks the state (or wildcard), the event, and the guard:

```c
if (r->event != event || (r->from >= 0 && r->from != f->state))
  return false;
return r->guard == NULL || r->guard(f->user);
```

A missing guard always passes.

## Guards

A guard is a function pointer returning bool:

```c
typedef bool (*guard_fn)(void *user);
```

It reads the world - distance to the player, health, ammo - and decides whether the transition is legal. This separates *what happened* (the event) from *whether it matters now* (the guard).

In the demo, `see_guard` checks the player is within sight, `range_guard` checks attack range, and `dead_guard` checks health. Every frame the AI fires one of `SEE`/`LOST` for sight, one of `NEAR`/`FAR` for attack range, and `DIE` - the table and the guards decide which of those actually transition.

## Events from polling

The AI does not receive events from an event queue (`0x2B`); it computes them from the world each frame:

```c
float d = Vector2Distance(ctx->player, ctx->enemy);
fsm_fire(f, d < ctx->sight ? EV_SEE : EV_LOST);
fsm_fire(f, d < ctx->range ? EV_NEAR : EV_FAR);
fsm_fire(f, EV_DIE);
```

Firing several events in one frame works because each `fsm_fire` either transitions or does nothing: `SEE` moves `IDLE -> CHASE`, then `NEAR` may move `CHASE -> ATTACK` if the guard passes. The state can advance several steps in one frame, which is often what you want for sensors.

There are two circles, sight (220 pixels) and attack range (60 pixels), so there are two separate questions. Follow a player who walks away from an attacking enemy:

| Distance | Sight event | Range event | State |
| --- | --- | --- | --- |
| 50 | `SEE` | `NEAR` | attack |
| 100 | `SEE` | `FAR` | chase |
| 200 | `SEE` | `FAR` | chase |
| 230 | `LOST` | `FAR` | idle |

It is easy to get this wrong by asking one question for both circles - firing `FAR` only when the player leaves *sight*. Then at distances from 60 to 220 no event matches the attack state, and the enemy stands frozen in "attack" with nobody near it.

## Acting on the state

The machine decides *state*; the game decides *behavior*:

```c
int state = fsm_state(f);
if (state == AI_CHASE)
  ctx->enemy = Vector2MoveTowards(ctx->enemy, ctx->player, CHASE_SPEED * dt);
ctx->flash = state == AI_ATTACK ? ctx->flash + dt : 0.0f;
```

A cleaner design attaches entry/exit actions to states or transitions - a callback in the row - but a small `switch` on the state is the honest first version.

## The demo

The enemy idles until the player enters the sight circle, chases, and switches to attack inside the range circle. Killing it (`K`) sends it to `DEAD` from any state through the wildcard row. `R` resets the machine with `fsm_set_state` - the table survives.

The circles show sight (gray) and range (orange), and the enemy's color is the state. While it attacks, the enemy's circle pulses.

## New words

| Word | Meaning |
| --- | --- |
| finite state machine | states, events and transitions between them |
| state | one mode of behavior |
| event | a trigger that may cause a transition |
| transition | a rule from one state to another |
| guard | a condition that must pass for a transition |
| wildcard | a row matching any state |
| first match | the lowest-index matching row wins |
| deterministic | one outcome for a given state and event |
| Mealy machine | actions on transitions |
| Moore machine | actions on states |
| statechart | hierarchical, parallel extended FSM |
| behavior tree | alternative AI structure |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the player, the keys and the drawing
  game.h
  enemy.c     <- the enemy's table, guards, sensing and behavior
  enemy.h
  fsm.c       <- transition table and firing
  fsm.h
tests/
  fsm_test.c  <- init, simple, guard block/pass, wildcard, priority,
                  invalid, full
  enemy_test.c <- approach, back away, act, die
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
// src/fsm.h
#ifndef FSM_H
#define FSM_H

#include <stdbool.h>

// Maximum transitions in one machine.
#define FSM_TRANSITIONS 16

/**
 * @brief Guard deciding whether a transition may run
 */
typedef bool (*guard_fn)(void *user);

/**
 * @brief One transition row
 */
typedef struct {
  int from;       // Source state, -1 matches any.
  int event;      // Trigger.
  int to;         // Destination.
  guard_fn guard; // Optional extra condition.
} transition_t;

/**
 * @brief A state machine with a transition table
 */
typedef struct {
  transition_t rows[FSM_TRANSITIONS]; // Rows in priority order.
  int count;                          // Rows used.
  int state;                          // Current state.
  void *user;                         // Passed to guards.
} fsm_t;

/**
 * @brief Start an empty machine in one state
 *
 * @param f machine
 * @param state initial state
 * @param user context for guards
 * @return none
 */
void fsm_init(fsm_t *f, int state, void *user);

/**
 * @brief Add a transition row
 *
 * @param f machine
 * @param from source state, -1 for any
 * @param event trigger
 * @param to destination
 * @param guard optional guard
 * @return false when the table is full or an id is negative
 */
bool fsm_add(fsm_t *f, int from, int event, int to, guard_fn guard);

/**
 * @brief Current state
 *
 * @param f machine
 * @return state
 */
int fsm_state(const fsm_t *f);

/**
 * @brief Jump directly to a state, ignoring the table
 *
 * @param f machine
 * @param state new state
 * @return none
 */
void fsm_set_state(fsm_t *f, int state);

/**
 * @brief Run the first matching transition
 *
 * @param f machine
 * @param event trigger
 * @return true when a transition fired
 */
bool fsm_fire(fsm_t *f, int event);

#endif // FSM_H
```

```c
// src/fsm.c
#include "fsm.h"
#include <stddef.h>

void fsm_init(fsm_t *f, int state, void *user) {
  f->count = 0;
  f->state = state;
  f->user = user;
}

bool fsm_add(fsm_t *f, int from, int event, int to, guard_fn guard) {
  if (f->count >= FSM_TRANSITIONS || event < 0 || to < 0 || from < -1)
    return false;
  f->rows[f->count++] = (transition_t){from, event, to, guard};
  return true;
}

int fsm_state(const fsm_t *f) { return f->state; }

void fsm_set_state(fsm_t *f, int state) { f->state = state; }

/**
 * @brief Whether a row applies to the current state and event
 *
 * @param f machine
 * @param r row
 * @param event trigger
 * @return true when it matches and its guard passes
 */
static bool row_matches(const fsm_t *f, const transition_t *r, int event) {
  if (r->event != event || (r->from >= 0 && r->from != f->state))
    return false;
  return r->guard == NULL || r->guard(f->user);
}

bool fsm_fire(fsm_t *f, int event) {
  for (int i = 0; i < f->count; ++i)
    if (row_matches(f, &f->rows[i], event)) {
      f->state = f->rows[i].to;
      return true;
    }
  return false;
}
```

```c
// src/enemy.h
#ifndef ENEMY_H
#define ENEMY_H

#include "fsm.h"
#include "raylib.h"

/**
 * @brief Enemy states
 */
typedef enum {
  AI_IDLE,   // Waiting for sight.
  AI_CHASE,  // Moving toward the player.
  AI_ATTACK, // In range.
  AI_DEAD,   // Gone.
  AI_COUNT,  // Number of states.
} ai_state_t;

/**
 * @brief Events computed from the world each frame
 */
typedef enum {
  EV_SEE,   // The player is within sight.
  EV_LOST,  // The player is out of sight.
  EV_NEAR,  // The player is within attack range.
  EV_FAR,   // The player is out of attack range.
  EV_DIE,   // Check whether health reached zero.
  EV_COUNT, // Number of events.
} ai_event_t;

/**
 * @brief What the enemy knows
 */
typedef struct {
  Vector2 player; // Player center.
  Vector2 enemy;  // Enemy center.
  float sight;    // Sight radius.
  float range;    // Attack radius.
  int hp;         // Enemy health.
  float flash;    // Seconds spent attacking.
} ai_ctx_t;

/**
 * @brief Fill a machine with the enemy's transition table
 *
 * @param f machine
 * @param ctx enemy context, borrowed by the guards
 * @return none
 */
void enemy_build(fsm_t *f, ai_ctx_t *ctx);

/**
 * @brief Look at the world once and fire the matching events
 *
 * @param f machine built by enemy_build
 * @param ctx enemy context
 * @return none
 */
void enemy_sense(fsm_t *f, const ai_ctx_t *ctx);

/**
 * @brief Do what the current state says
 *
 * @param f machine
 * @param ctx enemy context
 * @param dt seconds since the last frame
 * @return none
 */
void enemy_act(const fsm_t *f, ai_ctx_t *ctx, float dt);

#endif // ENEMY_H
```

```c
// src/enemy.c
#include "enemy.h"
#include "raymath.h"
#include <stddef.h>

// Chase speed in pixels per second.
#define CHASE_SPEED 140.0f

/**
 * @brief Whether the player is within sight
 *
 * @param user ai context
 * @return true when close enough to see
 */
static bool see_guard(void *user) {
  ai_ctx_t *c = user;
  return Vector2Distance(c->player, c->enemy) < c->sight;
}

/**
 * @brief Whether the player is within attack range
 *
 * @param user ai context
 * @return true when in range
 */
static bool range_guard(void *user) {
  ai_ctx_t *c = user;
  return Vector2Distance(c->player, c->enemy) < c->range;
}

/**
 * @brief Whether the enemy is dead
 *
 * @param user ai context
 * @return true at zero health
 */
static bool dead_guard(void *user) { return ((ai_ctx_t *)user)->hp <= 0; }

void enemy_build(fsm_t *f, ai_ctx_t *ctx) {
  fsm_init(f, AI_IDLE, ctx);
  fsm_add(f, AI_IDLE, EV_SEE, AI_CHASE, see_guard);
  fsm_add(f, AI_CHASE, EV_LOST, AI_IDLE, NULL);
  fsm_add(f, AI_CHASE, EV_NEAR, AI_ATTACK, range_guard);
  fsm_add(f, AI_ATTACK, EV_FAR, AI_CHASE, NULL);
  fsm_add(f, -1, EV_DIE, AI_DEAD, dead_guard);
}

void enemy_sense(fsm_t *f, const ai_ctx_t *ctx) {
  float d = Vector2Distance(ctx->player, ctx->enemy);
  fsm_fire(f, d < ctx->sight ? EV_SEE : EV_LOST);
  fsm_fire(f, d < ctx->range ? EV_NEAR : EV_FAR);
  fsm_fire(f, EV_DIE);
}

void enemy_act(const fsm_t *f, ai_ctx_t *ctx, float dt) {
  int state = fsm_state(f);
  if (state == AI_CHASE)
    ctx->enemy = Vector2MoveTowards(ctx->enemy, ctx->player, CHASE_SPEED * dt);
  ctx->flash = state == AI_ATTACK ? ctx->flash + dt : 0.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "enemy.h"
#include "fsm.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Sight and attack radii in pixels.
#define SIGHT_R 220.0f
#define RANGE_R 60.0f
// Player speed in pixels per second.
#define PLAYER_SPEED 260.0f
// Half the player square.
#define HALF 10.0f

// Display names by state.
static const char *NAMES[] = {"idle", "chase", "attack", "dead"};
// World state.
static ai_ctx_t ctx;
// The AI machine.
static fsm_t fsm;

/**
 * @brief Put the enemy and the machine back to the start
 *
 * @param none
 * @return none
 */
static void reset(void) {
  ctx.enemy = (Vector2){600, 225};
  ctx.hp = 10;
  ctx.flash = 0.0f;
  fsm_set_state(&fsm, AI_IDLE);
}

/**
 * @brief Move the player with the keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  ctx.player.x = Clamp(ctx.player.x + dx * PLAYER_SPEED * dt, HALF,
                       (float)SCREEN_W - HALF);
  ctx.player.y = Clamp(ctx.player.y + dy * PLAYER_SPEED * dt, HALF,
                       (float)SCREEN_H - HALF);
}

/**
 * @brief Read the kill and reset keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_K))
    ctx.hp = 0;
  if (IsKeyPressed(KEY_R))
    reset();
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
  enemy_sense(&fsm, &ctx);
  enemy_act(&fsm, &ctx, dt);
  update_keys();
}

/**
 * @brief Color for the current state
 *
 * @param none
 * @return fill color
 */
static Color state_color(void) {
  static const Color COLORS[] = {GRAY, ORANGE, RED, DARKGRAY};
  return COLORS[fsm_state(&fsm) % AI_COUNT];
}

/**
 * @brief Draw the ranges, the player and the enemy
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawCircleLines((int)ctx.enemy.x, (int)ctx.enemy.y, ctx.sight, LIGHTGRAY);
  DrawCircleLines((int)ctx.enemy.x, (int)ctx.enemy.y, ctx.range,
                  Fade(ORANGE, 0.5f));
  DrawRectangleV((Vector2){ctx.player.x - HALF, ctx.player.y - HALF},
                 (Vector2){HALF * 2, HALF * 2}, BLUE);
  DrawCircleV(ctx.enemy, 14.0f + 3.0f * sinf(ctx.flash * 12.0f), state_color());
}

/**
 * @brief Draw the state, health and key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("state: %s   hp: %d", NAMES[fsm_state(&fsm)], ctx.hp), 10,
           10, 16, DARKGRAY);
  DrawText("WASD move   K kill   R reset   Esc quit", 10, 30, 16, GRAY);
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
 * @brief Open the window and build the machine
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x34: FSM");
  ctx = (ai_ctx_t){{400, 225}, {600, 225}, SIGHT_R, RANGE_R, 10, 0};
  enemy_build(&fsm, &ctx);
  reset();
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
cd lessons/0x34-state-machine
make run
```

Walk the player toward the enemy: the sight circle triggers chase, the orange range circle triggers attack, and backing away returns to chase then idle.

## Line by line

### `transition_t`

Four fields describe a rule completely: source (or wildcard), event, destination and an optional guard. Data, not code.

### `fsm_t`

The rows, how many, the current state, and the guard context. Everything a machine needs is in one struct, so several machines can coexist.

### `fsm_init`

Clears the table, sets the state and the context. Rows are added afterwards.

### `fsm_add`

Capacity and id validation, then append. Negative events and destinations are rejected because they are used as ids; `from >= -1` allows the wildcard.

### `fsm_state` and `fsm_set_state`

The state is only an int. `set_state` bypasses the table deliberately - used for resets.

### `row_matches`

State match (or wildcard), event match, then guard. The guard is optional, and a null guard passes. This predicate is the whole semantics of a row.

### `fsm_fire`

The linear scan with first match. Returning whether something fired lets callers chain events and observe.

### Guards in the demo

Each guard reads the shared context through `void *`. `see_guard` and `range_guard` compare distances, `dead_guard` checks health. They are separate functions so rows can name exactly the condition they need.

### `enemy_build`

The table in eight lines, listed in priority order: specific transitions first, the death wildcard last.

### `enemy_sense` and `enemy_act`

`enemy_sense` measures one distance and fires three events. Sight comes before range so that a player who appears right next to an idle enemy takes it from idle to chase to attack in one frame.

`enemy_act` turns the state into behavior. `flash` counts the seconds spent attacking and drops back to 0 in every other state; the game feeds it to a sine wave to make the circle pulse. Separating "decide" from "do" keeps both small, and because neither function reads the keyboard or draws, both can be tested without a window.

## Under the hood

- **Mealy vs Moore.** A Mealy machine's output depends on the transition (action in the row); a Moore machine's on the state (action per state). The demo is Moore-ish: state decides movement.
- **Entry and exit actions.** Add callbacks to states or rows to run code exactly when entering or leaving. That is how animation transitions work.
- **Determinism.** First-match over ordered rows gives one outcome per (state, event). Without ordering, overlapping rows would be ambiguous.
- **State explosion.** Every combination becomes a state in a flat FSM. Hierarchical statecharts group common behavior and parallel states combine independent machines - the standard cure.
- **FSM vs behavior trees vs GOAP.** FSMs are simple and transparent but hard to scale; behavior trees compose reusable behaviors; goal-oriented planners search for actions. Most games mix them.
- **Data-driven.** Because rows are plain data, the table can be loaded from a file (`0x1B`'s JSON) and edited without recompiling - the ultimate form of this lesson.
- **Performance.** Firing scans at most 16 rows - nanoseconds. Indexing rows by `(from, event)` makes it O(1), relevant only for thousands of agents.
- **Visualization.** Printing the table and the current state (or drawing the graph) is the debugging tool; FSMs are easy to inspect, which is their main advantage.
- **Serialization.** A state is one int - trivial to save with `0x17`.

## Testing

`make test` runs `tests/fsm_test.c` against the real `fsm.c`:

- init stores the state and empties the table
- a matching row changes the state, and the next fire finds nothing
- a blocked guard prevents the transition
- a passing guard allows it
- a wildcard row matches any state
- the first matching row wins
- negative ids are refused
- the table stops at capacity

The guard and priority tests are the important ones: they pin the two behaviors that make the table useful.

It also runs `tests/enemy_test.c` against the real `enemy.c`:

- walking closer gives idle, chase, attack
- backing away gives attack, chase, idle, with the changes at 60 and 220 pixels
- a chasing enemy moves 14 pixels in 0.1 seconds, an attacking one stands still
- zero health means dead at any distance

## Common mistakes

- **Forgetting guards.** The event fires in situations it should not.
- **Ordering wildcards first.** They swallow every specific rule.
- **Firing events in the wrong order.** `NEAR` before `SEE` from idle does nothing.
- **Assuming one transition per frame.** Chained fires can advance several states.
- **No reset path.** The machine sticks in `DEAD`.
- **Using the FSM for data that is not a mode.** It is for behavior, not values.
- **Ignoring the `false` return.** A transition you expected did not happen.
- **Letting the table overflow.** Check `fsm_add`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Walk into the large circle: the enemy chases. Walk into the small one: it attacks and pulses.
- From inside the small circle step back into the large one: it chases again, and does not freeze.
- `K` changes the state to dead from any state, and `R` brings the enemy back.
- `make test` runs two programs, one for the machine and one for the enemy.

## Exercises

1. Add entry and exit actions per state.
2. Load the transition table from a JSON file with `0x1B`.
3. Draw the state graph with nodes and edges.
4. Add a `WANDER` state with a random target.
5. Support hierarchical states (a global `DEAD` super-state).
6. Drive an animation from the AI state (idle/walk/attack sheets).
7. Add a second enemy with its own `fsm_t`.
8. Convert the demo to a behavior tree and compare.

## Answers

1. Keep two function pointers per state. In `fsm_fire`, when a row matches, call the exit function of the old state, change the state, and call the entry function of the new one. A row from a state to itself should call both, so decide whether you want that.
2. Give the states and events names in the file and look them up in a table. Guards are functions, so the file can only name them, and the program maps each name to its function. Refuse unknown names.
3. Put the states on a circle and draw one arrow per row, with the event's name in the middle. Color the current state. A `from` of -1 becomes an arrow from outside the circle.
4. Add `AI_WANDER` and an event for "arrived". Pick a random point when the state is entered, walk there, and fire the event when it is closer than one step. Seeing the player leads to `AI_CHASE` from here too.
5. The wildcard row does this for death already. For a full version give each state a parent, and when no row matches the state, try its parent. `CHASE` and `ATTACK` could share the parent `FIGHT` with a row for "stunned".
6. Keep one clip number per state and call `anim_play` with it every frame. `anim_play` ignores the clip that is already running, so no extra check is needed. Lesson `0x38` has that player.
7. Put `ai_ctx_t` and `fsm_t` together in a struct and make an array of it. `enemy_build` gets the address of each context. The table is then copied for every enemy; sharing one table among all is the next step.
8. The tree checks its conditions in order every frame and needs no rows for going back. The machine shows every state and change explicitly. For 4 states both work; with 15 the table grows faster than the tree.

## What you learned

- A finite state machine is states, events, transitions and optional guards, with exactly one active state.
- A transition table is data: rows describe rules, and first-match makes behavior deterministic and priority-ordered.
- Guards are predicates over the world, passed as function pointers with a context.
- Wildcards handle global transitions such as death.
- Events can be polled from sensors or drawn from a queue.
- The FSM decides the state; separate code acts on it.
- Statecharts, behavior trees and planners extend the idea when it stops scaling.

## Next

[Lesson 0x35 - Behavior Tree](chapter-0x35-behavior-tree.md): composable AI from sequences, selectors and leaves.
