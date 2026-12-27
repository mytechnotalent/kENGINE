# Lesson 0x8D - Enemy State Machine

> **Before you start:** [Lesson 0x8C - Keys and Locked Doors](chapter-0x8C-keys-and-locked-doors.md)
>
> **Goal:** the first enemy. An enemy is a position, a velocity, health and a state machine with four states - idle, chase, attack, dead - driven by sight and attack range. The transitions, the chase movement, death and the "dead stays dead" rule are all tested. The demo shows one enemy chasing, circling into attack range and dying when hurt.
>
> **Files:** [`lessons/0x8D-enemy-state-machine/`](../lessons/0x8D-enemy-state-machine/)

Controls: `WASD` moves the player, `Space` hurts the enemy, `R` resets, `Esc` exits.

By the end you will be able to explain a transition table, why state and action are separate, how sight and range gate the transitions, and why a dead enemy must never come back.

## What you need

- Lessons `0x80` (player controller) and `0x8A` (damage) finished
- `clang-format` for the format check

## States and transitions

```
IDLE --sees--> CHASE --close--> ATTACK --timer--> CHASE --loses sight--> IDLE
   \--hp<=0--> DEAD (from any state)
```

The state machine has two kinds of thing: **states** (what the enemy is doing) and **transitions** (what changes the state). Keeping them separate is the point - the transition function decides *whether* to change state, and `act` decides *what* to do in the current one:

```c
static void start_swing(enemy_t *e) {
  if (e->state == ES_ATTACK)
    return;
  e->state = ES_ATTACK, e->timer = ATTACK_TIME;
}

static void transition(enemy_t *e, Vector2 player) {
  if (try_idle(e, player))
    return;
  if (close(e, player))
    start_swing(e);
  else
    e->state = ES_CHASE;
}

static void act(enemy_t *e, Vector2 goal, float dt) {
  if (e->state == ES_CHASE)
    chase(e, goal, dt);
  else if (e->state == ES_ATTACK)
    tick(e, dt);
}
```

- `transition` reads sight and range and picks the next state.
- `act` runs the behavior of the current state for this frame.
- the update calls both, in that order: decide, then do.

The order matters - `act` for the new state runs immediately, so a chase that becomes an attack does not chase for one more frame.

## Sight and range as two radii

```c
static bool sees(const enemy_t *e, Vector2 player) {
  return enemy_dist(e->pos, player) <= e->sight;
}

static bool close(const enemy_t *e, Vector2 player) {
  return enemy_dist(e->pos, player) <= e->range;
}
```

Two circles around the enemy, one larger than the other:

- **Sight** is the outer circle: the player must be inside it for the enemy to react at all. Outside it the enemy stays idle, so the player can sneak past by keeping his distance.
- **Range** is the inner circle: inside it, the enemy stops chasing and attacks.

Range is always smaller than sight, so the states form rings from the center outward: attack at the core, chase in the middle, idle outside.

## Chasing

```c
static void chase(enemy_t *e, Vector2 goal, float dt) {
  Vector2 d = Vector2Subtract(goal, e->pos);
  float len = Vector2Length(d);
  if (len < 0.001f)
    return;
  e->vel = Vector2Scale(d, CHASE_SPEED / len);
  e->pos = Vector2MoveTowards(e->pos, goal, CHASE_SPEED * dt);
}
```

The velocity is the direction (`d / len`) times the speed. The step itself uses `Vector2MoveTowards`, which stops at the goal. With a speed of 60 and a step of 1/60 second the enemy moves 1 pixel; if only 0.4 pixels are left, it moves 0.4 and does not jump past and back. The `len < 0.001f` guard avoids dividing by zero when the enemy stands on the goal.

The goal is usually the player. `enemy_update_to` lets the caller give another point, for example the next cell of a path around a wall. Sight and attack still look at the player.

## The attack timer

`ATTACK_TIME` is how long one swing lasts: 0.5 seconds. `start_swing` sets the timer only when the enemy **enters** the attack state. If it did so on every frame in range, the timer would start over 60 times a second and no swing would ever end.

```c
static bool finish_swing(enemy_t *e) {
  if (e->state != ES_ATTACK || e->timer > 0.0f)
    return false;
  e->state = ES_CHASE;
  return true;
}
```

When the timer reaches zero the swing lands: `finish_swing` returns true, once, and the enemy goes back to chase. If the player is still in range, the next update starts the next swing. Standing in range for 10 seconds therefore costs about 19 hits: each swing takes 0.5 seconds plus one step to start again. Walking out of range in time cancels the swing.

`enemy_update` passes that bool to the caller, because the enemy does not know what a hit is worth. The demo counts the hits.

## Death

```c
static void apply_damage(enemy_t *e) {
  if (e->hp <= 0.0f)
    e->hp = 0.0f, e->state = ES_DEAD;
}
```

This runs at the top of the update, before the transition, so a dead enemy never goes back to chase. After it the state is `ES_DEAD` and the update returns at once: no movement, no timer, no recovery. Health is set to exactly 0, so the HUD never shows a negative number.

`enemy_dead` is a query the rest of the game uses to stop drawing, stop colliding and drop loot.

## The demo

One enemy at the right, the player at the center. Walk toward it: it chases. Get close: it attacks, with a swing timer, then chases again. `Space` removes 3 health; at zero it turns gray and stops. `R` resets. The HUD shows the state, health, distance and the number of hits that have landed on you.

## New words

| Word | Meaning |
| --- | --- |
| state machine | states with rules for changing between them |
| transition | a change from one state to another |
| sight radius | how far the enemy can notice the player |
| attack range | how close it must be to hit |
| chase | moving toward the player |
| dead state | a terminal state with no exit |
| terminal | a state nothing leaves |
| guard | a condition that must hold for a transition |
| tick | advance a timer |

## The code

```
src/
  main.c      <- entry point
  game.c      <- enemy, player and HUD
  game.h
  enemy.c     <- the state machine
  enemy.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  enemy_test.c <- init, chase, idle, attack, unseen, death, die after, speed,
                  no overshoot, swings, step back, waypoint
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
// src/enemy.h
#ifndef ENEMY_H
#define ENEMY_H

#include "raylib.h"
#include <stdbool.h>

// States of an enemy.
#define ENEMY_STATES 4

/**
 * @brief Enemy states
 */
typedef enum {
  ES_IDLE,   // Standing still.
  ES_CHASE,  // Moving toward the player.
  ES_ATTACK, // Close enough to hit.
  ES_DEAD,   // Gone.
} enemy_state_t;

/**
 * @brief An enemy
 */
typedef struct {
  Vector2 pos;         // Position.
  Vector2 vel;         // Velocity.
  float hp;            // Health.
  float sight;         // Sight radius.
  float range;         // Attack range.
  enemy_state_t state; // Current state.
  float timer;         // State timer.
} enemy_t;

/**
 * @brief Start an enemy at idle
 *
 * @param e enemy
 * @param pos position
 * @param hp health
 * @param sight sight radius
 * @param range attack range
 * @return none
 */
void enemy_init(enemy_t *e, Vector2 pos, float hp, float sight, float range);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float enemy_dist(Vector2 a, Vector2 b);

/**
 * @brief Update the enemy against a player position
 *
 * @param e enemy
 * @param player player position
 * @param dt seconds since the last update
 * @return true when a swing landed in this update
 */
bool enemy_update(enemy_t *e, Vector2 player, float dt);

/**
 * @brief Update the enemy, walking toward a waypoint instead of the player
 *
 * @param e enemy
 * @param player player position, decides sight and attacks
 * @param goal point to walk toward while chasing
 * @param dt seconds since the last update
 * @return true when a swing landed in this update
 */
bool enemy_update_to(enemy_t *e, Vector2 player, Vector2 goal, float dt);

/**
 * @brief Whether the enemy is in attack range
 *
 * @param e enemy
 * @param player player position
 * @return true when in range
 */
bool enemy_in_range(const enemy_t *e, Vector2 player);

/**
 * @brief Whether the enemy is dead
 *
 * @param e enemy
 * @return true at zero health
 */
bool enemy_dead(const enemy_t *e);

#endif // ENEMY_H
```

```c
// src/enemy.c
#include "enemy.h"
#include "raymath.h"
#include <math.h>

// Speeds for chasing and attacking.
#define CHASE_SPEED 60.0f
#define ATTACK_TIME 0.5f

void enemy_init(enemy_t *e, Vector2 pos, float hp, float sight, float range) {
  *e = (enemy_t){pos, {0}, hp, sight, range, ES_IDLE, 0.0f};
}

float enemy_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Walk toward a point without passing it
 *
 * @param e enemy
 * @param goal point to walk toward
 * @param dt seconds
 * @return none
 */
static void chase(enemy_t *e, Vector2 goal, float dt) {
  Vector2 d = Vector2Subtract(goal, e->pos);
  float len = Vector2Length(d);
  if (len < 0.001f)
    return;
  e->vel = Vector2Scale(d, CHASE_SPEED / len);
  e->pos = Vector2MoveTowards(e->pos, goal, CHASE_SPEED * dt);
}

/**
 * @brief Whether the enemy can see the player
 *
 * @param e enemy
 * @param player player position
 * @return true within sight
 */
static bool sees(const enemy_t *e, Vector2 player) {
  return enemy_dist(e->pos, player) <= e->sight;
}

/**
 * @brief Whether the enemy can hit the player
 *
 * @param e enemy
 * @param player player position
 * @return true within range
 */
static bool close(const enemy_t *e, Vector2 player) {
  return enemy_dist(e->pos, player) <= e->range;
}

/**
 * @brief Advance the state timer
 *
 * @param e enemy
 * @param dt seconds
 * @return none
 */
static void tick(enemy_t *e, float dt) { e->timer -= dt; }

/**
 * @brief Transition based on sight and range
 *
 * @param e enemy
 * @param player player position
 * @return none
 */
/**
 * @brief Enter idle when the player is out of sight
 *
 * @param e enemy
 * @param player player position
 * @return true when handled
 */
static bool try_idle(enemy_t *e, Vector2 player) {
  if (sees(e, player))
    return false;
  e->state = ES_IDLE, e->vel = (Vector2){0};
  return true;
}

/**
 * @brief Start a swing, unless one is already running
 *
 * @param e enemy
 * @return none
 */
static void start_swing(enemy_t *e) {
  if (e->state == ES_ATTACK)
    return;
  e->state = ES_ATTACK, e->timer = ATTACK_TIME;
}

/**
 * @brief Transition based on sight and range
 *
 * @param e enemy
 * @param player player position
 * @return none
 */
static void transition(enemy_t *e, Vector2 player) {
  if (try_idle(e, player))
    return;
  if (close(e, player))
    start_swing(e);
  else
    e->state = ES_CHASE;
}

/**
 * @brief Act for the current state
 *
 * @param e enemy
 * @param goal point to walk toward
 * @param dt seconds
 * @return none
 */
static void act(enemy_t *e, Vector2 goal, float dt) {
  if (e->state == ES_CHASE)
    chase(e, goal, dt);
  else if (e->state == ES_ATTACK)
    tick(e, dt);
}

/**
 * @brief Die when health has run out
 *
 * @param e enemy
 * @return none
 */
static void apply_damage(enemy_t *e) {
  if (e->hp <= 0.0f)
    e->hp = 0.0f, e->state = ES_DEAD;
}

/**
 * @brief End a finished swing
 *
 * @param e enemy
 * @return true when the swing landed
 */
static bool finish_swing(enemy_t *e) {
  if (e->state != ES_ATTACK || e->timer > 0.0f)
    return false;
  e->state = ES_CHASE;
  return true;
}

bool enemy_update_to(enemy_t *e, Vector2 player, Vector2 goal, float dt) {
  apply_damage(e);
  if (e->state == ES_DEAD)
    return false;
  transition(e, player);
  act(e, goal, dt);
  return finish_swing(e);
}

bool enemy_update(enemy_t *e, Vector2 player, float dt) {
  return enemy_update_to(e, player, player, dt);
}

bool enemy_in_range(const enemy_t *e, Vector2 player) {
  return close(e, player) && sees(e, player);
}

bool enemy_dead(const enemy_t *e) { return e->state == ES_DEAD; }
```

```c
// src/game.c
#include "game.h"
#include "enemy.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f

// The enemy and the player's position.
static enemy_t enemy;
static Vector2 player = {400, 225};
// Swings that have landed on the player.
static int hits;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Move the player with the keys, inside the window
 *
 * @param none
 * @return none
 */
static void move_player(void) {
  Vector2 d = {(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
               (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
  player.x = Clamp(player.x + d.x * SPEED * TICK_DT, 0.0f, SCREEN_W);
  player.y = Clamp(player.y + d.y * SPEED * TICK_DT, 0.0f, SCREEN_H);
}

/**
 * @brief Put the enemy and the player back
 *
 * @param none
 * @return none
 */
static void reset(void) {
  enemy_init(&enemy, (Vector2){600, 225}, 10.0f, 180.0f, 30.0f);
  player = (Vector2){400, 225};
  hits = 0;
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    enemy.hp -= 3.0f;
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Move the player and update the enemy one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  hits += enemy_update(&enemy, player, TICK_DT);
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
 * @brief Color of the enemy by state
 *
 * @param s state
 * @return color
 */
static Color state_color(enemy_state_t s) {
  if (s == ES_CHASE)
    return MAROON;
  if (s == ES_ATTACK)
    return RED;
  return s == ES_DEAD ? GRAY : LIGHTGRAY;
}

/**
 * @brief Draw the enemy disc and its name
 *
 * @param e enemy
 * @return none
 */
static void draw_enemy(const enemy_t *e) {
  DrawCircleV(e->pos, 14.0f, state_color(e->state));
  DrawCircleLines((int)e->pos.x, (int)e->pos.y, (int)e->sight, LIGHTGRAY);
  DrawCircleLines((int)e->pos.x, (int)e->pos.y, (int)e->range,
                  state_color(e->state));
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 corner = {player.x - 6.0f, player.y - 6.0f};
  DrawRectangleV(corner, (Vector2){12, 12}, DARKBLUE);
}

/**
 * @brief Draw the player marker, the enemy and its rings
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawCircleLines((int)player.x, (int)player.y, 4.0f, DARKBLUE);
  draw_enemy(&enemy);
  draw_player();
}

/**
 * @brief Draw the state readings
 *
 * @param none
 * @return none
 */
static void draw_state(void) {
  const char *names[] = {"idle", "chase", "attack", "dead"};
  DrawText(TextFormat("state %s  hp %.0f  dist %.0f  hits %d",
                      names[enemy.state], enemy.hp,
                      enemy_dist(enemy.pos, player), hits),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the state readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_state();
  DrawText("WASD move  Space: hurt enemy  R: reset  Esc quit", 10, 30, 16,
           GRAY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8D: Enemy FSM");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x8D-enemy-state-machine
make run
```

Walk toward the enemy: it chases. Get close: it attacks and swings on a timer, then chases again. Walk away out of sight: it goes idle. `Space` removes 3 health; at zero it turns gray and stops moving. `R` resets.

## Line by line

### `enemy_t`

Position, velocity, health, sight, range, state and timer. Everything the enemy knows about itself.

### `enemy_init`

A compound literal setting every field - idle, zero velocity, full timer zero.

### `enemy_dist`

One call to `Vector2Distance`, used by both `sees` and `close`.

### `chase`

Aim at the goal, and step toward it without passing it. The `len` guard avoids the divide-by-zero.

### `sees` and `close`

The two radii as predicates.

### `try_idle`

The guard for the idle transition, returning whether it handled the state.

### `start_swing`

Enter the attack state and arm the timer, but only when not already there.

### `transition`

Unseen goes idle; close starts a swing; otherwise chase.

### `tick`

The attack timer.

### `act`

Chase moves; attack ticks. Nothing else happens.

### `apply_damage`

The death check, before the transition.

### `finish_swing`

End a swing whose time is over and report that it landed.

### `enemy_update_to`

Death, transition, act, finish. The answer is true in the one update in which a swing lands.

### `enemy_update`

The same with the player as the goal.

### `enemy_in_range` and `enemy_dead`

The two queries the rest of the game uses.

### The demo

`move_player` moves the player inside the window, `read_keys` applies damage and reset, `tick` adds up the landed hits, `state_color` and `draw_enemy` render the state, and the HUD names it.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **FSMs everywhere.** Weapons, doors, lifts, enemies, bosses, menus - the enum plus transition plus act shape recurs through the whole game.
- **Guard ordering.** Death is checked first, then sight, then range - the order of `if`s is the priority of rules.
- **Hysteresis.** A single threshold makes an enemy flicker between chase and idle at the boundary; real games use a larger sight than lose-sight radius. The constants here are the place to add it.
- **Line of sight.** `sees` is a radius test; a real version casts a ray (`0x88`) to check walls.
- **Multiple enemies.** An array of `enemy_t` with the same update per slot, like the particle pool.
- **Aggro.** A global "player seen" flag would make one enemy alert the others - a field on the enemy or a shared bit.
- **Animation.** The state drives the sprite tag, the same way `0x86`'s reload pose follows the weapon state.
- **Death and loot.** `enemy_dead` is the hook for dropping pickups (`0x8B`) and playing a sound.

## Testing

`make test` runs `tests/enemy_test.c` against the real `enemy.c`:

- init starts idle with no velocity
- a visible player is chased and the enemy moves
- a distant player is ignored
- a close player attacks
- a player beyond sight is ignored even at zero time
- zero health makes the enemy dead and it stops moving
- dying after chasing stays dead
- one second of chasing covers 60 units, and a long step stops at the player
- 10 seconds in range land 18 to 20 swings
- stepping out of range during a swing cancels it
- with a waypoint, the enemy walks to the waypoint and not to the player

The death test is the one that pins the terminal state: a dead enemy never moves again.

## Common mistakes

- **Checking death after the transition.** A dead enemy can chase for one frame.
- **No guard on divide-by-zero in chase.** The enemy sits on the player and explodes.
- **Forgetting to clear velocity on idle.** The enemy drifts after losing sight.
- **A single threshold for sight.** Flicker at the boundary.
- **Acting before deciding.** The new state does not run this frame.
- **No timer on attack.** The swing lasts forever.
- **Arming the timer on every frame in range.** The swing never ends, and the enemy never hits.
- **Using `hp < 0` instead of `<= 0`.** Zero health is dead.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Outside the sight ring the enemy stands still.
- Next to the enemy the hit counter grows by about two each second.
- Leaving during a swing gives no hit.
- After the health is 0 the enemy stays gray and does not move until `R`.

## Exercises

1. Add a hysteresis radius for losing sight.
2. Add a line-of-sight ray test with `0x88`.
3. Add a second enemy and make them alert each other.
4. Add a patrol state that walks between waypoints.
5. Add a flinch state with a short timer.
6. Drive the enemy sprite's animation from the state.
7. Add a ranged attack that spawns a projectile (`0x89`).
8. Add a boss variant with more states.

## Answers

1. Add `lose_sight`, for example 220 next to a sight of 180. An idle enemy uses 180, any other state uses 220.
2. Cast from the enemy to the player against the walls with `max = 1` and the difference as direction. The player is seen when nothing is hit. `0x8F` does this.
3. Keep an array and update each one. When one leaves idle, set the state of every enemy within 200 pixels to chase.
4. `0x90` adds it: a list of points, an index, and a step to the next index when the point is close.
5. Add `ES_FLINCH`, enter it when health falls, set the timer to 0.2, and go to chase when it ends.
6. Use the state as an index into an array of animation rows, and start at frame 0 when the state changes.
7. When a swing lands, call `proj_init` with a velocity toward the player instead of counting a hit.
8. `0x92` builds it: the health picks the phase, and the phase picks the numbers.

## What you learned

- An enemy is a state machine: states, transitions and timers.
- Sight and range are two radii that gate the transitions.
- Transition and act are separate, and transition runs first.
- A dead state is terminal and checked before everything.
- The same enum-plus-update shape recurs across the whole game.
- Pure values and a single update function make the machine testable.

## Next

[Lesson 0x8E - Enemy Pathfinding](chapter-0x8E-enemy-pathfinding.md): the enemy stops walking through walls - BFS distances from the player, one cell at a time.
