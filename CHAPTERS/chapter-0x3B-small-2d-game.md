# Lesson 0x3B - Small 2D Game

> **Before you start:** [Lesson 0x3A - Unit Testing](chapter-0x3A-unit-testing.md)
>
> **Goal:** build a playable game on the engine you made: move, collect coins, dodge enemies that chase you, watch the difficulty ramp, die, restart. The engine from `0x20` runs the loop, and the event queue, the state machine and the particle pool from this part do their jobs inside it.
>
> **Files:** [`lessons/0x3B-small-2d-game/`](../lessons/0x3B-small-2d-game/)

Controls: `WASD` move, `R` restarts after game over, `Esc` exits.

By the end you will have a complete small game, and you will be able to explain how a game plugs into an engine as systems, how events connect its parts, how circle and rectangle collision works, how difficulty curves are capped, and what a game needs beyond mechanics.

## What you need

- Lesson `0x3A` finished
- `clang-format` for the format check

## The game

- You are a square. Eight coins sit in the arena.
- Touching a coin counts it and moves it elsewhere, with a burst of gold.
- Enemies appear on a timer, never close to you, and chase you. The interval shrinks and their speed grows with your coin count.
- Touching an enemy ends the run. `R` restarts.
- The score is coins times ten plus seconds survived. Three coins in 12 seconds make `3 * 10 + 12 = 42` points.

It is small enough to read in one sitting and complete enough to have a beginning, a difficulty curve and an end.

## Architecture

This is the first game in the book that is *built on* the engine instead of next to it. Five modules are copied from earlier lessons:

| Files | From | Job here |
| --- | --- | --- |
| `engine.c`, `engine.h` | [0x20](chapter-0x20-engine-skeleton.md) | opens the window and runs the loop |
| `systems.c`, `systems.h` | [0x20](chapter-0x20-engine-skeleton.md) | calls the game's systems in order |
| `eventq.c`, `eventq.h` | [0x2B](chapter-0x2B-event-queue.md) | carries "coin" and "hit" from the rules to the effects |
| `fsm.c`, `fsm.h` | [0x34](chapter-0x34-state-machine.md) | switches between playing and game over |
| `particles.c`, `particles.h` | [0x37](chapter-0x37-particles.md) | bursts when something happens |

Nine of the ten files are used exactly as they were. The tenth, `eventq.h`, has a different list of event names, because every game has its own events.

Three modules are new, and they are the game:

```
rules.c   pure functions: collision, speed, spawn interval, score   (tested)
world.c   the player, coins and enemies, one step at a time         (tested)
game.c    five systems: keys, world, scene, effects, hud
```

`world.c` knows nothing about keys, windows or colors. It takes a direction and a time step, so a test can play the game without a screen.

One frame, from left to right:

```
engine:  control -> world -> effects  |  scene -> effects -> hud
         \______ update phase _____/     \______ draw phase ____/
```

`game.c` has no loop of its own. It registers the five systems and calls `engine_run`, which is the inversion of control from `0x20`.

## Collision

Two shapes cover everything here.

**Circle vs circle** (two round things):

```
distance² <= (ra + rb)²
```

Squared distance avoids a square root and compares correctly (`0x33`). Touching counts as a hit, so `<=`.

**Circle vs rectangle** (coins and enemies against the player's square):

```
closest = clamp(center, box.min, box.max)
distance²(center, closest) <= r²
```

The closest point on the rectangle to the circle's center: clamp each coordinate into the box's range. If that point is within the radius, they overlap. This handles the corners correctly, unlike a naive bounding-box test.

Use the shape you *draw*. The player is a square with half-side 12, so its corner is `sqrt(12² + 12²) = 17` pixels from the center. If the test treated the player as a circle of radius 12, the four corners would not count, and an enemy could overlap a corner without a hit. Put an enemy of radius 10 at 18 pixels right and 18 down from the center:

- as circles: the distance is `sqrt(18² + 18²) = 25.5`, more than `12 + 10 = 22`: no hit, although they overlap on the screen
- circle against square: the closest point is the corner (12, 12), and `sqrt(6² + 6²) = 8.5` is less than 10: hit

Both functions are pure, take plain values and return bool - ideal test subjects.

## Difficulty curves

```c
float rules_enemy_speed(int coins) {
  return fminf(80.0f + (float)coins * 2.0f, RULES_MAX_SPEED);
}

float rules_spawn_every(int coins) {
  return fmaxf(1.2f - (float)coins * 0.02f, RULES_MIN_SPAWN);
}
```

Linear growth with a hard cap. At 0 coins an enemy moves 80 pixels per second and a new one comes every 1.2 seconds. At 20 coins it is 120 pixels and 0.8 seconds. At 90 coins the speed reaches its cap of 260, exactly your own speed.

 Without the cap, speed explodes and the game becomes impossible rather than harder; without growth, it never gets interesting. The caps are balance constants, tuned by playing.

Score composes two rewards - coins and survival - so both collecting and staying alive matter.

## Modes and events

A run is either going on or over. That is a state machine with two states, so the game uses the one from `0x34`:

```
PLAY --hit--> OVER
OVER --restart--> PLAY
```

Pressing `R` always fires `GO_RESTART`, but the table has a row for it only in `OVER`. Pressing `R` during a run does nothing, with no `if` to write.

When the mode is `OVER`, the world must stand still while the particles keep flying. The engine can already do that: `systems_set_active` switches the "world" system off and leaves the others running. This is why moving and drawing are two systems, "world" and "scene". If they were one, switching it off would also make the picture vanish.

**Events.** `world.c` decides that a coin was collected, but it should not know about particles. So it pushes an event with the place where it happened, and goes on. Later in the same frame the "effects" system takes the events out and reacts:

```
world:    push {EV_COIN, x 200, y 90}
effects:  pop  -> on_coin -> 24 gold particles at (200, 90)
```

To add a sound you would add a line to `on_coin`. `world.c` would not change.

## Entities as arrays

```c
Vector2 coins[COINS];
Vector2 enemies[ENEMIES];
int enemy_count;
```

Fixed capacity, a count, no allocation - the pattern from `0x03` through `0x31`. Eight coins are always in the world; enemies accumulate up to 32. These arrays live inside `world_t`, so starting a new run is one assignment that clears everything at once.

## What the game still needs

A finished game needs more than mechanics:

- art and animation (`0x38`)
- sound effects and music (`0x09`, `0x1C`)
- menus and pause (`0x15`, `0x27`)
- more juice: screen shake, hit flash
- a high-score save (`0x17`)
- balance and playtesting

The exercises add some of them.

## New words

| Word | Meaning |
| --- | --- |
| collision | shapes overlapping in space |
| system | a named update and draw function the engine calls |
| circle-circle test | compare center distance to summed radii |
| circle-rect test | closest point on the rectangle |
| difficulty curve | how challenge grows with progress |
| cap | upper or lower bound on a tuning value |
| spawner | code that creates entities over time |
| game over | the run-ended state |
| restart | reset the state for a new run |
| juice | feedback effects that make actions feel good |
| balance | tuning values until the game is fair and fun |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the five systems and the mode table
  game.h
  world.c     <- player, coins, enemies, one step per frame
  world.h
  rules.c     <- collision, curves and score
  rules.h
  engine.c, engine.h, systems.c, systems.h      <- from 0x20
  eventq.c, eventq.h                            <- from 0x2B
  fsm.c, fsm.h                                  <- from 0x34
  particles.c, particles.h                      <- from 0x37
tests/
  rules_test.c <- circle-rect, circle-circle, speed, spawn, score
  world_test.c <- diagonal speed, safe spawns, hits, coins, spawner
```

The copied files are printed in their own lessons. The new ones are here.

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
// src/rules.h
#ifndef RULES_H
#define RULES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum enemy speed in pixels per second.
#define RULES_MAX_SPEED 260.0f
// Smallest enemy spawn interval in seconds.
#define RULES_MIN_SPAWN 0.3f

/**
 * @brief Whether a circle overlaps a rectangle
 *
 * @param c circle center
 * @param r radius
 * @param box rectangle
 * @return true on overlap, touching counts
 */
bool rules_circle_rect(Vector2 c, float r, Rectangle box);

/**
 * @brief Whether two circles overlap
 *
 * @param a first center
 * @param ra first radius
 * @param b second center
 * @param rb second radius
 * @return true on overlap, touching counts
 */
bool rules_circle_circle(Vector2 a, float ra, Vector2 b, float rb);

/**
 * @brief Enemy speed for a number of coins
 *
 * @param coins coins collected
 * @return speed in pixels per second, capped
 */
float rules_enemy_speed(int coins);

/**
 * @brief Seconds between enemy spawns for a number of coins
 *
 * @param coins coins collected
 * @return interval in seconds, floored
 */
float rules_spawn_every(int coins);

/**
 * @brief Score from collected coins and survival time
 *
 * @param coins coins collected
 * @param time seconds survived
 * @return points
 */
int rules_score(int coins, float time);

#endif // RULES_H
```

```c
// src/rules.c
#include "rules.h"
#include "raymath.h"
#include <math.h>

bool rules_circle_rect(Vector2 c, float r, Rectangle box) {
  float cx = Clamp(c.x, box.x, box.x + box.width);
  float cy = Clamp(c.y, box.y, box.y + box.height);
  float dx = c.x - cx, dy = c.y - cy;
  return dx * dx + dy * dy <= r * r;
}

bool rules_circle_circle(Vector2 a, float ra, Vector2 b, float rb) {
  float dx = a.x - b.x, dy = a.y - b.y, rr = ra + rb;
  return dx * dx + dy * dy <= rr * rr;
}

float rules_enemy_speed(int coins) {
  return fminf(80.0f + (float)coins * 2.0f, RULES_MAX_SPEED);
}

float rules_spawn_every(int coins) {
  return fmaxf(1.2f - (float)coins * 0.02f, RULES_MIN_SPAWN);
}

int rules_score(int coins, float time) { return coins * 10 + (int)time; }
```

```c
// src/world.h
#ifndef WORLD_H
#define WORLD_H

#include "eventq.h"
#include "raylib.h"

// Arena size in pixels.
#define ARENA_W 800
#define ARENA_H 450
// Player square side in pixels.
#define PLAYER_SIZE 24.0f
// Coin and enemy radii in pixels.
#define COIN_R 7.0f
#define ENEMY_R 10.0f
// Player speed in pixels per second.
#define PLAYER_SPEED 260.0f
// Enemies never appear closer to the player than this many pixels.
#define SAFE_DISTANCE 150.0f
// Coins kept in the world and enemies allowed.
#define COINS 8
#define ENEMIES 32

/**
 * @brief Everything that exists during one run
 */
typedef struct {
  Vector2 player;           // Player center.
  Vector2 coins[COINS];     // Coin centers.
  Vector2 enemies[ENEMIES]; // Enemy centers.
  int enemy_count;          // Enemies in use.
  int coin_count;           // Coins collected.
  float elapsed;            // Seconds survived.
  float spawn_timer;        // Seconds since the last spawn.
  eventq_t events;          // What happened, for the rest of the game.
} world_t;

/**
 * @brief Start a new run
 *
 * @param w world
 * @return none
 */
void world_reset(world_t *w);

/**
 * @brief Advance the run by one frame
 *
 * Pushes EV_COIN for every coin collected and one EV_HIT when an enemy
 * touches the player.
 *
 * @param w world
 * @param dir direction keys, each axis -1, 0 or 1
 * @param dt seconds since the last frame
 * @return none
 */
void world_step(world_t *w, Vector2 dir, float dt);

/**
 * @brief The player's square, for drawing and for collisions
 *
 * @param w world
 * @return rectangle in pixels
 */
Rectangle world_player_box(const world_t *w);

/**
 * @brief A random spot where an enemy may appear
 *
 * @param w world
 * @return point at least SAFE_DISTANCE from the player
 */
Vector2 world_spawn_spot(const world_t *w);

#endif // WORLD_H
```

```c
// src/world.c
#include "world.h"
#include "raymath.h"
#include "rules.h"

// Half the player square.
#define HALF (PLAYER_SIZE / 2.0f)

/**
 * @brief A random point at least margin away from the arena edge
 *
 * @param margin pixels
 * @return point
 */
static Vector2 random_spot(int margin) {
  return (Vector2){(float)GetRandomValue(margin, ARENA_W - margin),
                   (float)GetRandomValue(margin, ARENA_H - margin)};
}

void world_reset(world_t *w) {
  *w = (world_t){.player = {ARENA_W / 2.0f, ARENA_H / 2.0f}};
  for (int i = 0; i < COINS; ++i)
    w->coins[i] = random_spot(30);
  eventq_init(&w->events);
}

Rectangle world_player_box(const world_t *w) {
  return (Rectangle){w->player.x - HALF, w->player.y - HALF, PLAYER_SIZE,
                     PLAYER_SIZE};
}

Vector2 world_spawn_spot(const world_t *w) {
  Vector2 spot = random_spot(20);
  while (Vector2Distance(spot, w->player) < SAFE_DISTANCE)
    spot = random_spot(20);
  return spot;
}

/**
 * @brief Move the player inside the arena, equally fast in every direction
 *
 * @param w world
 * @param dir direction keys
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(world_t *w, Vector2 dir, float dt) {
  Vector2 step = Vector2Scale(Vector2Normalize(dir), PLAYER_SPEED * dt);
  w->player.x = Clamp(w->player.x + step.x, HALF, ARENA_W - HALF);
  w->player.y = Clamp(w->player.y + step.y, HALF, ARENA_H - HALF);
}

/**
 * @brief Report something that happened at a point
 *
 * @param w world
 * @param type kind of event
 * @param at where it happened
 * @return none
 */
static void report(world_t *w, event_type_t type, Vector2 at) {
  eventq_push(&w->events, (event_t){.type = type, .x = at.x, .y = at.y});
}

/**
 * @brief Collect the coins the player touches
 *
 * @param w world
 * @return none
 */
static void collect(world_t *w) {
  for (int i = 0; i < COINS; ++i)
    if (rules_circle_rect(w->coins[i], COIN_R, world_player_box(w))) {
      report(w, EV_COIN, w->coins[i]);
      w->coins[i] = random_spot(30), ++w->coin_count;
    }
}

/**
 * @brief Move one enemy toward the player
 *
 * @param w world
 * @param enemy enemy center to move
 * @param step pixels it may move
 * @return true when it touches the player
 */
static bool chase_one(const world_t *w, Vector2 *enemy, float step) {
  *enemy = Vector2MoveTowards(*enemy, w->player, step);
  return rules_circle_rect(*enemy, ENEMY_R, world_player_box(w));
}

/**
 * @brief Move every enemy toward the player
 *
 * @param w world
 * @param dt seconds since the last frame
 * @return true when at least one touches the player
 */
static bool chase(world_t *w, float dt) {
  float step = rules_enemy_speed(w->coin_count) * dt;
  bool hit = false;
  for (int i = 0; i < w->enemy_count; ++i)
    hit |= chase_one(w, &w->enemies[i], step);
  return hit;
}

/**
 * @brief Add enemies on a shrinking interval
 *
 * @param w world
 * @param dt seconds since the last frame
 * @return none
 */
static void spawn(world_t *w, float dt) {
  w->spawn_timer += dt;
  if (w->spawn_timer < rules_spawn_every(w->coin_count))
    return;
  w->spawn_timer = 0.0f;
  if (w->enemy_count < ENEMIES)
    w->enemies[w->enemy_count++] = world_spawn_spot(w);
}

void world_step(world_t *w, Vector2 dir, float dt) {
  w->elapsed += dt;
  move_player(w, dir, dt);
  collect(w);
  if (chase(w, dt))
    report(w, EV_HIT, w->player);
  spawn(w, dt);
}
```

```c
// src/game.c
#include "game.h"
#include "engine.h"
#include "eventq.h"
#include "fsm.h"
#include "particles.h"
#include "raylib.h"
#include "rules.h"
#include "world.h"
#include <math.h>
#include <stddef.h>

// Particles in one burst.
#define BURST 24

/**
 * @brief Modes of the game
 */
typedef enum {
  MODE_PLAY, // A run is going on.
  MODE_OVER, // The player was hit.
} game_mode_t;

/**
 * @brief Events that change the mode
 */
typedef enum {
  GO_HIT,     // An enemy touched the player.
  GO_RESTART, // The player pressed R.
} mode_event_t;

// The engine that owns the window and the loop.
static engine_t engine;
// The current run.
static world_t world;
// Play or game over.
static fsm_t mode;
// Particles for coins and hits.
static pool_t sparks;

/**
 * @brief Restart on R, and freeze the world while the game is over
 *
 * @param dt unused
 * @return none
 */
static void control_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_R) && fsm_fire(&mode, GO_RESTART))
    world_reset(&world);
  systems_set_active(&engine.systems, "world", fsm_state(&mode) == MODE_PLAY);
}

/**
 * @brief Feed the direction keys to the world
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void world_update(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  world_step(&world, (Vector2){dx, dy}, dt);
}

/**
 * @brief Throw a ring of particles from the place of an event
 *
 * @param e event with a position
 * @param color particle color
 * @return none
 */
static void burst(const event_t *e, Color color) {
  for (int i = 0; i < BURST; ++i) {
    float a = 2.0f * PI * (float)i / BURST;
    Vector2 vel = {cosf(a) * 160.0f, sinf(a) * 160.0f};
    pool_spawn(&sparks,
               (particle_t){{e->x, e->y}, vel, 0.5f, 0.5f, 4.0f, color, true});
  }
}

/**
 * @brief A coin was collected
 *
 * @param e event
 * @return none
 */
static void on_coin(const event_t *e) { burst(e, GOLD); }

/**
 * @brief The player was hit: the game is over
 *
 * @param e event
 * @return none
 */
static void on_hit(const event_t *e) {
  burst(e, MAROON);
  fsm_fire(&mode, GO_HIT);
}

/**
 * @brief React to what happened, then move the particles
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void effects_update(float dt) {
  static const event_handler_t HANDLERS[EV_TYPES] = {[EV_COIN] = on_coin,
                                                     [EV_HIT] = on_hit};
  eventq_dispatch(&world.events, HANDLERS);
  pool_update(&sparks, dt, (Vector2){0, 200}, 1.0f);
}

/**
 * @brief Draw the particles
 *
 * @param none
 * @return none
 */
static void effects_draw(void) { pool_draw(&sparks); }

/**
 * @brief Draw the coins, the enemies and the player
 *
 * @param none
 * @return none
 */
static void scene_draw(void) {
  for (int i = 0; i < COINS; ++i)
    DrawCircleV(world.coins[i], COIN_R, GOLD);
  for (int i = 0; i < world.enemy_count; ++i)
    DrawCircleV(world.enemies[i], ENEMY_R, RED);
  DrawRectangleRec(world_player_box(&world), MAROON);
}

/**
 * @brief Draw the score line
 *
 * @param none
 * @return none
 */
static void draw_score(void) {
  int score = rules_score(world.coin_count, world.elapsed);
  DrawText(TextFormat("score %d   coins %d   time %.1f   enemies %d", score,
                      world.coin_count, world.elapsed, world.enemy_count),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the score, the hints and the game over message
 *
 * @param none
 * @return none
 */
static void hud_draw(void) {
  draw_score();
  DrawText("WASD move   R restart when over   Esc quit", 10, 30, 16, GRAY);
  if (fsm_state(&mode) == MODE_OVER)
    DrawText("GAME OVER - press R", SCREEN_W / 2 - 130, SCREEN_H / 2 - 60, 24,
             RED);
}

/**
 * @brief Build the mode table, the pool and the first run
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fsm_init(&mode, MODE_PLAY, NULL);
  fsm_add(&mode, MODE_PLAY, GO_HIT, MODE_OVER, NULL);
  fsm_add(&mode, MODE_OVER, GO_RESTART, MODE_PLAY, NULL);
  pool_init(&sparks);
  world_reset(&world);
}

/**
 * @brief Register the systems in the order they run
 *
 * @param s systems of the engine
 * @return none
 */
static void game_register(systems_t *s) {
  systems_add(s, &(system_t){"control", control_update, NULL, true});
  systems_add(s, &(system_t){"world", world_update, NULL, true});
  systems_add(s, &(system_t){"scene", NULL, scene_draw, true});
  systems_add(s, &(system_t){"effects", effects_update, effects_draw, true});
  systems_add(s, &(system_t){"hud", NULL, hud_draw, true});
}

int game_run(void) {
  engine_init(&engine, "kENGINE - Lesson 0x3B: Small Game", SCREEN_W, SCREEN_H);
  game_init();
  game_register(&engine.systems);
  engine_run(&engine);
  return 0;
}
```

## Build and run

```sh
cd lessons/0x3B-small-2d-game
make run
```

Move with `WASD`, collect coins, dodge the red circles. When they catch you, press `R`. If you do not move at all, the run lasts about three seconds.

## Line by line

### `rules_circle_rect`

Clamp gives the closest point inside the rectangle (the center itself when it is inside). The vector from that point to the center has length zero when inside, or the distance to the nearest edge or corner. Compare squared.

### `rules_circle_circle`

Squared center distance against the squared sum of radii. No square root, exact ordering. The player is a square, so this game does not need it; it is here for round players, and exercise 7 can use it.

### The curves

`fminf` and `fmaxf` enforce the caps. Linear growth is easy to tune and reason about; the constants are balance knobs.

### `rules_score`

Coins and time in one number. The cast `(int)time` drops the part after the point, so 12.9 seconds count as 12.

### `world_reset`

One assignment with `{.player = ...}` sets the player to the center and every other field to zero. Then the coins are placed. This is the only reset path, used at startup and on restart, so no counter can be forgotten.

### `random_spot` and `world_spawn_spot`

`random_spot` picks a point with a margin, so nothing appears half off-screen. `world_spawn_spot` keeps rolling until the point is at least 150 pixels from the player. The loop always ends quickly: a circle of radius 150 covers `3.14 * 150 * 150 = 70,650` pixels, and the arena has 360,000, so at most one roll in five fails.

Without the check, about 6 enemies in 1,000 would appear on top of you and end the run with no warning. A player can accept losing to an enemy, but not to a dice roll.

### `move_player`

Holding `D` and `S` gives the direction (1, 1), whose length is 1.41. Moving by that would be 41% faster than walking straight. `Vector2Normalize` shrinks it to (0.71, 0.71), with length 1. A direction of (0, 0) stays (0, 0).

### `report` and `collect`

`collect` tests each coin against the player's square. On a hit it reports the place *first* and then moves the coin; the other way around, the burst would appear where the coin went. The coin is never removed, so the array never has gaps.

### `chase_one` and `chase`

`chase_one` moves one enemy and answers whether it touches the player. `chase` collects the answers with `|=`: once `hit` is true it stays true. Three enemies touching you in one frame give one `EV_HIT`, not three.

### `spawn`

Accumulate time, compare with the interval, reset, and add an enemy if there is room. The accumulator pattern again.

### `world_step`

The order matters: time, player, coins with the new position, then enemies, then new enemies. A new enemy cannot hit in the frame it appears.

### The systems in `game.c`

- `control_update` runs first. It handles `R` and switches the world on or off to match the mode.
- `world_update` turns four keys into a direction. `IsKeyDown` gives 1 or 0, so `D` minus `A` is 1, 0 or -1, and holding both cancels out.
- `effects_update` dispatches the events through a table with one handler per event type, then moves the particles.
- `scene_draw`, `effects_draw` and `hud_draw` draw in that order, so the text is always on top.

### `burst`

24 particles on a circle: number `i` leaves at the angle `2 * PI * i / 24`, which is 15 degrees further than the one before.

### `game_register` and `game_run`

Registration order is run order. `game_run` fills in the engine, registers the systems and hands over control. When `engine_run` returns, the player has closed the window.

## Under the hood

- **Collision shapes.** Circles are cheap and rotation-free; rectangles need the closest-point test. Rotated boxes would need separating axes - a later topic.
- **Broad phase.** With 32 enemies, testing all is trivial. Hundreds would want `0x33`'s spatial hash before the exact tests.
- **Fixed vs variable timestep.** This game uses variable `dt`. Fast-moving enemies could tunnel at low FPS; `0x0B`'s fixed tick would guarantee the step size.
- **Determinism.** `GetRandomValue` and frame timing make runs differ. Seeding the RNG (`0x0E`) and a fixed tick would make replays possible.
- **The game loop** is the same input-update-render cycle from `0x00`, but now it lives in `engine.c` and this game never sees it.
- **State machine.** The mode table has two rows. A menu, a pause and a high-score screen are more rows and more systems, not more `if`s in the loop.
- **Juice.** The particle bursts, a hit flash and screen shake change how the same mechanics feel. That is the difference between a prototype and a game.
- **Difficulty design.** Two capped curves - speed up, interval down - give a ramp that ends in a plateau. Playtesting decides the constants.
- **Fairness.** Enemies keep 150 pixels away when they appear. At the starting speed of 80 pixels per second that gives you almost two seconds to react.
- **Copying versus a library.** The modules are copied into this lesson so that every folder builds alone. A real project would compile the engine once and link it into both games.
- **Testing the world, not the window.** The tests cover the rules and whole steps of the world; keys, colors and the feel of it are checked by playing.

## Testing

`make test` runs `tests/rules_test.c` against the real `rules.c`:

- a circle overlaps a rectangle when close enough, and the corner case distinguishes the correct closest-point test from a naive box test
- circles overlap within the radii sum, touching included
- speed rises with score and caps
- spawn interval shrinks and floors
- score combines coins and time

The collision corner case is the one that catches a wrong distance formula.

It also runs `tests/world_test.c` against the real `world.c`:

- a diagonal step is exactly as long as a straight one
- 20,000 random spawns all keep their distance from the player
- an enemy at the corner of the player's square hits, one slightly further away does not, and three at once report one hit
- a collected coin is counted and reported at the place where it lay
- the first enemy comes after 1.2 seconds, and never more than 32 fit

## Common mistakes

- **Comparing distances without squaring the radius.**
- **Using `<` instead of `<=`.** Touching should count.
- **A bounding-box approximation for circle-rect.** Corners are wrong.
- **Uncapped difficulty.** The game becomes impossible, not harder.
- **Updating enemies before the player moves.** Collisions use a stale position.
- **Not resetting every counter on restart.**
- **Removing coins from the array.** Compaction bugs; respawn instead.
- **No game-over gate.** The world keeps running behind the message.
- **Switching off the system that draws.** Keep moving and drawing in separate systems.
- **Calling effects from the rules.** Then the rules cannot be tested without a window. Push an event.
- **No sound or feedback.** The mechanics work but feel dead.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Stand still: the first enemy comes after 1.2 seconds and reaches you about two seconds later.
- Collect a coin: gold sparks fly from the place where it lay, and the score goes up by 10.
- After GAME OVER nothing moves except the sparks. `R` starts again, and during a run `R` does nothing.
- Hold `D` and `S`: you are not faster than with `D` alone.
- `make test` plays the game without a window.

## Exercises

1. Add a third event, `EV_SPAWN`, with a small red burst where an enemy appears.
2. Add a hit flash and screen shake on game over.
3. Add sound effects with `0x09` or an LMMS export.
4. Add a high-score save with `0x17`.
5. Add a pause mode on `P` with two more rows in the mode table.
6. Spawn enemies only at the screen edges.
7. Add different enemy types with different speeds and sizes.
8. Add power-ups: temporary invulnerability or a speed boost.
9. Move to a fixed timestep with `0x0B`.
10. Playtest and tune the difficulty constants.

## Answers

1. Add `EV_SPAWN` before `EV_TYPES`, call `report` in `spawn` with the new enemy's place, and write `on_spawn`, which calls `burst` with `RED`. Add it to `HANDLERS`. Nothing else changes, which is the point of the queue.
2. Set a timer to 0.3 seconds in `on_hit`. While it runs, draw a white rectangle over the window with falling alpha. For the shake, move everything the scene draws by a random offset that shrinks to 0; do not move the positions in `world_t`.
3. Load two sounds after the window is open and play them in `on_coin` and `on_hit`. The engine opens the window inside `engine_run`, so load on the first call of a system, or add a start function to the engine.
4. In `on_hit` compare the score with the stored one and save when it is higher. Load it in `game_init`. A missing file is not an error; it means the best score is 0.
5. Add `MODE_PAUSE` and `GO_PAUSE`, one row from play to pause and one back. `control_update` fires `GO_PAUSE` on `P`. The world stops by itself, because it runs only in `MODE_PLAY`.
6. Pick one of the four sides, then a random place along it. Keep the check for the distance: a player at the edge can still be too close.
7. Replace the `Vector2` array by a struct with position, speed factor and radius. Use the factor in `chase_one` and the radius in the collision and in the drawing, so that what you see is what hits you.
8. Give the world a timer that counts down. While it is above 0, `world_step` does not report hits, or multiplies the player's speed. Blink the player during the last second so the end is no surprise.
9. Collect `dt` in `world_update` and call `world_step` with 1/60 s as often as it fits. Two runs with the same keys and the same random seed then give the same result, which you can test.
10. Change one number at a time and play five runs each. Write down the scores. If all runs end at nearly the same time, the ramp is too steep; if they never end, it is too flat.

## What you learned

- A game plugs into the engine as an ordered list of systems; the engine owns the loop.
- Events let the rules report what happened without knowing who listens.
- Pure rules - collision, curves, scoring - belong in a tested module separate from the window.
- Circle-circle and circle-rect collision reduce to squared distances.
- Difficulty curves need growth and caps, tuned by play.
- The update order and a mode table keep the frame coherent.
- Fixed arrays with counts handle the entities without allocation.
- Mechanics are the skeleton; art, sound, menus and juice make the game.

## Next

[Lesson 0x3C - Engine Demo](chapter-0x3C-engine-demo.md): the same engine files driving a second, different game to prove they are reusable.
