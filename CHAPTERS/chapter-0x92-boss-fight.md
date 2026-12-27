# Lesson 0x92 - Boss Fight

> **Before you start:** [Lesson 0x91 - Three Enemy Types](chapter-0x91-three-enemy-types.md)
>
> **Goal:** one enemy, three fights. A boss is a state machine like `0x8D`'s, but health moves it forward: phase one above 66 percent, phase two above 33 percent, phase three below, and dead at zero. Each phase has its own speed, reach and attack: one shot, a fan of three shots, or a melee hit. Every attack is announced by a warning, the telegraph, and the warning gets shorter with each phase. The phases, the attack cycle, the dodge and the shots are tested.
>
> **Files:** [`lessons/0x92-boss-fight/`](../lessons/0x92-boss-fight/)

Controls: `WASD` moves the player, `Space` hurts the boss for 5, `R` resets, `Esc` exits.

By the end you will be able to explain phases as health fractions, the cycle of warning, strike and cooldown, why a warning makes a fight fair, and how a table keeps the three phases in one update function.

## What you need

- Lessons `0x89` (projectiles), `0x8A` (damage and armor) and `0x91` (three enemy types) finished
- `clang-format` for the format check

## Phases as health fractions

```c
static phase_t phase_for(float frac) {
  if (frac > P2)
    return PHASE_ONE;
  if (frac > P3)
    return PHASE_TWO;
  return PHASE_THREE;
}
```

`frac` is `hp / max_hp`, so the limits work for a boss of any size. With 100 health the second phase begins at 66 or less; with 200 it begins at 132 or less.

## Forward only

```c
static void advance_phase(boss_t *b) {
  phase_t next = b->hp > 0.0f ? phase_for(b->hp / b->max_hp) : PHASE_DEAD;
  if (next > b->phase)
    enter_phase(b, next);
}

static void enter_phase(boss_t *b, phase_t next) {
  b->phase = next;
  b->stagger = STAGGER;
  b->cooldown = 0.0f;
  b->telegraph = false;
}
```

The enum values grow from one to three to dead, so `next > b->phase` means "later". A boss that heals does not fall back into an easier phase, and a dead boss stays dead, because nothing is later than `PHASE_DEAD`. One big hit may skip a phase: from 100 to 30 health the boss goes straight to phase three.

Entering a phase drops the attack in progress and sets `stagger`. For one second the boss stands still. That gives you a moment to see that something has changed.

## A table for three fights

```c
const phase_stats_t PHASE_STATS[PHASE_DEAD] = {
    {40.0f, 350.0f, 0.9f, 1.5f, STRIKE_SHOT},
    {70.0f, 300.0f, 0.6f, 1.2f, STRIKE_FAN},
    {130.0f, 70.0f, 0.4f, 0.6f, STRIKE_MELEE},
};
```

The columns are speed, reach, wind-up, cooldown and strike. As in `0x91`, a row is data and the update never asks which phase it is in. Phase one shoots from up to 350 pixels. Phase three must come within 70, but it runs at 130 pixels per second.

## Warning, strike, cooldown

```c
static void hunt(boss_t *b, Vector2 player, float dt) {
  const phase_stats_t *s = &PHASE_STATS[b->phase];
  b->cooldown = fmaxf(0.0f, b->cooldown - dt);
  if (boss_dist(b->pos, player) > s->reach)
    b->pos = Vector2MoveTowards(b->pos, player, s->speed * dt);
  else if (b->cooldown <= 0.0f)
    start_windup(b);
}

static void start_windup(boss_t *b) {
  b->telegraph = true;
  b->windup = PHASE_STATS[b->phase].windup;
}

static strike_t land(boss_t *b, Vector2 player) {
  const phase_stats_t *s = &PHASE_STATS[b->phase];
  b->telegraph = false;
  b->cooldown = s->cooldown;
  bool missed = boss_dist(b->pos, player) > s->reach;
  return s->strike == STRIKE_MELEE && missed ? STRIKE_NONE : s->strike;
}
```

One attack is a cycle:

1. **Approach.** Walk until the player is in reach.
2. **Wind-up.** Stand still with `telegraph` set. The demo draws a red ring.
3. **Strike.** The wind-up is over, and `boss_update` returns what happened, once.
4. **Cooldown.** The boss may walk but not start an attack.

In phase one the strike comes 0.9 seconds after the warning starts, and the next one 1.5 + 0.9 = 2.4 seconds later.

## Why warn at all

An attack without a warning cannot be dodged, only suffered. The warning is what makes the fight fair, and its length is the difficulty: 0.9 seconds in phase one, 0.6 in phase two, 0.4 in phase three. You move at 200 pixels per second, so in 0.4 seconds you walk 80 pixels. Standing next to the boss in phase three, you can still leave its reach of 70, but only if you react quickly.

`land` measures the distance again at the moment of the melee strike. If you are out of reach, the answer is `STRIKE_NONE`: you have dodged.

## Shots in flight

```c
void volley_fire(volley_t *v, Vector2 from, Vector2 at, int count) {
  Vector2 dir = Vector2Normalize(Vector2Subtract(at, from));
  float first = -VOLLEY_GAP * (float)(count - 1) / 2.0f;
  for (int i = 0; i < count; ++i)
    launch(v, from, Vector2Rotate(dir, first + VOLLEY_GAP * (float)i));
}

static bool fly(proj_t *p, const hs_box_t *box, float dt) {
  proj_world_t world = {box, 1, {0, 0, 0}};
  hs_hit_t hit;
  return proj_update(p, dt, &world, &hit);
}
```

A volley is a small pool of the projectiles from `0x89`. Three shots with a gap of 0.25 radians start at -0.25, so they fly at -0.25, 0 and +0.25 around the direction to the player. The middle one is aimed at you. At 200 pixels its neighbors pass about 50 pixels beside you, so a sidestep has to be small or large.

The player is a box for the sweep, and a shot that hits is spent.

## The demo

The boss starts on the right, you on the left with 100 health. A shot costs you 8, a melee hit 20. The bar at the top is the health of the boss. `Space` stands in for your weapon, so you can look at each phase in your own time. The fight stops when one of you is dead.

## New words

| Word | Meaning |
| --- | --- |
| phase | a part of a boss fight with its own rules |
| threshold | the health at which the next phase begins |
| telegraph | the visible warning before an attack |
| wind-up | the time between the warning and the strike |
| strike | the moment an attack takes effect |
| stagger | a short time in which the boss does nothing |
| volley | shots that belong to one attack or one shooter |
| fan | several shots with equal angles between them |
| fair | leaving the player enough time to react |

## The code

```
src/
  main.c        <- entry point
  game.c        <- the fight and drawing
  game.h
  boss.c        <- phases and the attack cycle
  boss.h
  volley.c      <- the boss shots in flight
  volley.h
  projectile.c  <- flight and sweep, reused from 0x89
  projectile.h
  hitscan.c     <- the slab test, reused from 0x88
  hitscan.h
  health.c      <- health of the player, reused from 0x8A
  health.h
  ticker.c      <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  boss_test.c   <- phases, death, telegraph, cycle, dodge, stagger, volley
```

The reused modules are printed in their own lessons and are not repeated here.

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
// src/boss.h
#ifndef BOSS_H
#define BOSS_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Phases of the boss
 */
typedef enum {
  PHASE_ONE,   // Slow, single shot.
  PHASE_TWO,   // Fast, three shots.
  PHASE_THREE, // Enraged, melee.
  PHASE_DEAD,  // Defeated.
  PHASE_COUNT, // Number of phases.
} phase_t;

/**
 * @brief What the boss did in one update
 */
typedef enum {
  STRIKE_NONE,  // Nothing landed.
  STRIKE_SHOT,  // One shot fired.
  STRIKE_FAN,   // Three shots fired.
  STRIKE_MELEE, // A close hit landed.
} strike_t;

/**
 * @brief The numbers and the attack of one phase
 */
typedef struct {
  float speed;     // Pixels per second.
  float reach;     // Distance at which an attack starts.
  float windup;    // Seconds of warning before the strike.
  float cooldown;  // Seconds between two attacks.
  strike_t strike; // What the attack does.
} phase_stats_t;

/**
 * @brief A boss with phases
 */
typedef struct {
  Vector2 pos;    // Position.
  float hp;       // Health.
  float max_hp;   // Starting health.
  phase_t phase;  // Current phase.
  float stagger;  // Seconds left standing after a phase change.
  float cooldown; // Seconds until the next attack may start.
  float windup;   // Seconds of warning left.
  bool telegraph; // Warning of an attack right now.
} boss_t;

/**
 * @brief One row per living phase
 */
extern const phase_stats_t PHASE_STATS[PHASE_DEAD];

/**
 * @brief Start the boss at phase one
 *
 * @param b boss
 * @param pos position
 * @param hp starting health
 * @return none
 */
void boss_init(boss_t *b, Vector2 pos, float hp);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float boss_dist(Vector2 a, Vector2 b);

/**
 * @brief Damage the boss and advance the phase
 *
 * @param b boss
 * @param amount damage, ignored unless positive
 * @return none
 */
void boss_hurt(boss_t *b, float amount);

/**
 * @brief Advance the boss: stagger, warn, strike or walk
 *
 * @param b boss
 * @param player player position
 * @param dt seconds since the last update
 * @return the strike that landed in this update
 */
strike_t boss_update(boss_t *b, Vector2 player, float dt);

/**
 * @brief Whether the boss is dead
 *
 * @param b boss
 * @return true when dead
 */
bool boss_dead(const boss_t *b);

/**
 * @brief Whether the boss is warning of an attack
 *
 * @param b boss
 * @return true during the wind-up
 */
bool boss_telegraph(const boss_t *b);

#endif // BOSS_H
```

```c
// src/boss.c
#include "boss.h"
#include "raymath.h"
#include <math.h>

// Phase thresholds as fractions of max health.
#define P2 0.66f
#define P3 0.33f
// Seconds the boss stands still after a phase change.
#define STAGGER 1.0f

// Phase table: speed, reach, wind-up, cooldown, strike.
const phase_stats_t PHASE_STATS[PHASE_DEAD] = {
    {40.0f, 350.0f, 0.9f, 1.5f, STRIKE_SHOT},
    {70.0f, 300.0f, 0.6f, 1.2f, STRIKE_FAN},
    {130.0f, 70.0f, 0.4f, 0.6f, STRIKE_MELEE},
};

void boss_init(boss_t *b, Vector2 pos, float hp) {
  *b = (boss_t){pos, hp, hp, PHASE_ONE, 0.0f, 0.0f, 0.0f, false};
}

float boss_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Phase for a health fraction
 *
 * @param frac health over max health
 * @return phase
 */
static phase_t phase_for(float frac) {
  if (frac > P2)
    return PHASE_ONE;
  if (frac > P3)
    return PHASE_TWO;
  return PHASE_THREE;
}

/**
 * @brief Enter a phase, dropping any attack in progress
 *
 * @param b boss
 * @param next phase to enter
 * @return none
 */
static void enter_phase(boss_t *b, phase_t next) {
  b->phase = next;
  b->stagger = STAGGER;
  b->cooldown = 0.0f;
  b->telegraph = false;
}

/**
 * @brief Move to a later phase when health crossed a threshold
 *
 * @param b boss
 * @return none
 */
static void advance_phase(boss_t *b) {
  phase_t next = b->hp > 0.0f ? phase_for(b->hp / b->max_hp) : PHASE_DEAD;
  if (next > b->phase)
    enter_phase(b, next);
}

void boss_hurt(boss_t *b, float amount) {
  if (b->phase == PHASE_DEAD || amount <= 0.0f)
    return;
  b->hp = fmaxf(0.0f, b->hp - amount);
  advance_phase(b);
}

/**
 * @brief Start the warning before an attack
 *
 * @param b boss
 * @return none
 */
static void start_windup(boss_t *b) {
  b->telegraph = true;
  b->windup = PHASE_STATS[b->phase].windup;
}

/**
 * @brief Finish the attack once the warning is over
 *
 * @param b boss
 * @param player player position
 * @return the strike, none when a melee swing misses
 */
static strike_t land(boss_t *b, Vector2 player) {
  const phase_stats_t *s = &PHASE_STATS[b->phase];
  b->telegraph = false;
  b->cooldown = s->cooldown;
  bool missed = boss_dist(b->pos, player) > s->reach;
  return s->strike == STRIKE_MELEE && missed ? STRIKE_NONE : s->strike;
}

/**
 * @brief Count down the warning
 *
 * @param b boss
 * @param player player position
 * @param dt seconds
 * @return the strike when the warning ends
 */
static strike_t wind_up(boss_t *b, Vector2 player, float dt) {
  b->windup -= dt;
  return b->windup <= 0.0f ? land(b, player) : STRIKE_NONE;
}

/**
 * @brief Walk closer, or start an attack in reach
 *
 * @param b boss
 * @param player player position
 * @param dt seconds
 * @return none
 */
static void hunt(boss_t *b, Vector2 player, float dt) {
  const phase_stats_t *s = &PHASE_STATS[b->phase];
  b->cooldown = fmaxf(0.0f, b->cooldown - dt);
  if (boss_dist(b->pos, player) > s->reach)
    b->pos = Vector2MoveTowards(b->pos, player, s->speed * dt);
  else if (b->cooldown <= 0.0f)
    start_windup(b);
}

/**
 * @brief Whether the boss is dead or still staggering
 *
 * @param b boss
 * @param dt seconds
 * @return true when it does nothing in this update
 */
static bool held(boss_t *b, float dt) {
  if (b->phase == PHASE_DEAD)
    return true;
  b->stagger = fmaxf(0.0f, b->stagger - dt);
  return b->stagger > 0.0f;
}

strike_t boss_update(boss_t *b, Vector2 player, float dt) {
  if (held(b, dt))
    return STRIKE_NONE;
  if (b->telegraph)
    return wind_up(b, player, dt);
  hunt(b, player, dt);
  return STRIKE_NONE;
}

bool boss_dead(const boss_t *b) { return b->phase == PHASE_DEAD; }

bool boss_telegraph(const boss_t *b) { return b->telegraph; }
```

```c
// src/volley.h
#ifndef VOLLEY_H
#define VOLLEY_H

#include "projectile.h"
#include "raylib.h"

// Shots that can fly at once.
#define VOLLEY_MAX 8
// Shot speed in pixels per second.
#define VOLLEY_SPEED 260.0f
// Angle between neighboring shots in radians.
#define VOLLEY_GAP 0.25f
// Half the side of the player's hit box in pixels.
#define VOLLEY_BODY 8.0f

/**
 * @brief Every boss shot in flight
 */
typedef struct {
  proj_t shots[VOLLEY_MAX]; // Pool of projectiles.
} volley_t;

/**
 * @brief Remove every shot
 *
 * @param v volley
 * @return none
 */
void volley_init(volley_t *v);

/**
 * @brief Fire a fan of shots centered on a target
 *
 * @param v volley
 * @param from start point
 * @param at target point
 * @param count shots in the fan, extra ones are dropped when the pool is full
 * @return none
 */
void volley_fire(volley_t *v, Vector2 from, Vector2 at, int count);

/**
 * @brief Fly every shot against the player's box
 *
 * @param v volley
 * @param player player position
 * @param dt seconds
 * @return shots that hit in this update
 */
int volley_update(volley_t *v, Vector2 player, float dt);

#endif // VOLLEY_H
```

```c
// src/volley.c
#include "volley.h"
#include "raymath.h"
#include <stddef.h>

void volley_init(volley_t *v) { *v = (volley_t){0}; }

/**
 * @brief A shot slot that is not flying
 *
 * @param v volley
 * @return slot, NULL when the pool is full
 */
static proj_t *free_shot(volley_t *v) {
  for (int i = 0; i < VOLLEY_MAX; ++i)
    if (!v->shots[i].alive)
      return &v->shots[i];
  return NULL;
}

/**
 * @brief Launch one shot in a direction
 *
 * @param v volley
 * @param from start point
 * @param dir unit direction
 * @return none
 */
static void launch(volley_t *v, Vector2 from, Vector2 dir) {
  proj_t *p = free_shot(v);
  Vector3 vel = {dir.x * VOLLEY_SPEED, dir.y * VOLLEY_SPEED, 0};
  if (p)
    proj_init(p, (Vector3){from.x, from.y, 0}, vel);
}

void volley_fire(volley_t *v, Vector2 from, Vector2 at, int count) {
  Vector2 dir = Vector2Normalize(Vector2Subtract(at, from));
  float first = -VOLLEY_GAP * (float)(count - 1) / 2.0f;
  for (int i = 0; i < count; ++i)
    launch(v, from, Vector2Rotate(dir, first + VOLLEY_GAP * (float)i));
}

/**
 * @brief The player as a box for the sweep
 *
 * @param p player position
 * @return box
 */
static hs_box_t body(Vector2 p) {
  float r = VOLLEY_BODY;
  return (hs_box_t){{p.x - r, p.y - r, -1}, {p.x + r, p.y + r, 1}, 0};
}

/**
 * @brief Fly one shot against a box
 *
 * @param p shot
 * @param box box to hit
 * @param dt seconds
 * @return true when it hit
 */
static bool fly(proj_t *p, const hs_box_t *box, float dt) {
  proj_world_t world = {box, 1, {0, 0, 0}};
  hs_hit_t hit;
  return proj_update(p, dt, &world, &hit);
}

int volley_update(volley_t *v, Vector2 player, float dt) {
  hs_box_t box = body(player);
  int hits = 0;
  for (int i = 0; i < VOLLEY_MAX; ++i)
    hits += fly(&v->shots[i], &box, dt);
  return hits;
}
```

```c
// src/game.c
#include "game.h"
#include "boss.h"
#include "health.h"
#include "volley.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Damage of one boss shot and of one melee hit.
#define SHOT_DAMAGE 8.0f
#define MELEE_DAMAGE 20.0f

// The boss and the player.
static boss_t boss;
static Vector2 player;
static health_t health;
// The boss shots in flight.
static volley_t volley;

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
 * @brief Start the fight from the beginning
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){150, 225};
  health_init(&health, 100.0f, 0.0f, 0.0f);
  boss_init(&boss, (Vector2){650, 225}, 100.0f);
  volley_init(&volley);
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE) && !health_dead(&health))
    boss_hurt(&boss, 5.0f);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Turn a boss strike into shots or damage
 *
 * @param s strike
 * @return none
 */
static void apply_strike(strike_t s) {
  if (s == STRIKE_SHOT)
    volley_fire(&volley, boss.pos, player, 1);
  else if (s == STRIKE_FAN)
    volley_fire(&volley, boss.pos, player, 3);
  else if (s == STRIKE_MELEE)
    health_damage(&health, MELEE_DAMAGE);
}

/**
 * @brief Advance the fight one step until somebody is dead
 *
 * @param none
 * @return none
 */
static void tick(void) {
  if (health_dead(&health) || boss_dead(&boss))
    return;
  move_player();
  apply_strike(boss_update(&boss, player, TICK_DT));
  int hits = volley_update(&volley, player, TICK_DT);
  health_damage(&health, SHOT_DAMAGE * (float)hits);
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
 * @brief Color of the boss by phase
 *
 * @param p phase
 * @return color
 */
static Color phase_color(phase_t p) {
  if (p == PHASE_ONE)
    return MAROON;
  if (p == PHASE_TWO)
    return ORANGE;
  return p == PHASE_THREE ? RED : GRAY;
}

/**
 * @brief Draw the boss disc and its telegraph
 *
 * @param b boss
 * @return none
 */
static void draw_boss(const boss_t *b) {
  DrawCircleV(b->pos, 30.0f, phase_color(b->phase));
  if (boss_telegraph(b))
    DrawCircleLines((int)b->pos.x, (int)b->pos.y, 50.0f, RED);
}

/**
 * @brief Draw the boss shots in flight
 *
 * @param none
 * @return none
 */
static void draw_shots(void) {
  for (int i = 0; i < VOLLEY_MAX; ++i)
    if (volley.shots[i].alive)
      DrawCircle((int)volley.shots[i].pos.x, (int)volley.shots[i].pos.y, 5.0f,
                 BLACK);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 half = {VOLLEY_BODY, VOLLEY_BODY};
  Vector2 corner = Vector2Subtract(player, half);
  DrawRectangleV(corner, Vector2Scale(half, 2.0f), DARKBLUE);
}

/**
 * @brief Draw the health bar
 *
 * @param none
 * @return none
 */
static void draw_bar(void) {
  float frac = boss.hp / boss.max_hp;
  DrawRectangle(300, 400, (int)(200 * frac), 12, MAROON);
  DrawRectangleLines(300, 400, 200, 12, DARKGRAY);
}

/**
 * @brief What to say when the fight is over
 *
 * @param none
 * @return message, empty while fighting
 */
static const char *verdict(void) {
  if (boss_dead(&boss))
    return "  YOU WIN";
  return health_dead(&health) ? "  YOU DIED, press R" : "";
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"one", "two", "three", "dead"};
  DrawText(TextFormat("phase %s  boss %.0f / %.0f  you %.0f%s",
                      names[boss.phase], boss.hp, boss.max_hp, health.hp,
                      verdict()),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  Space: hurt 5  R: reset  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_boss(&boss);
  draw_shots();
  draw_player();
  draw_bar();
  draw_hud();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x92: Boss");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x92-boss-fight
make run
```

Watch the red ring: it comes before every attack. In phase one, step aside when the shot leaves the boss. Press `Space` until the phase changes, and meet the fan. In phase three keep moving, or step away as soon as the ring appears. `R` starts again.

## Line by line

### `strike_t`

What one update did: nothing, one shot, a fan or a melee hit. The boss decides when; the game decides what it costs.

### `phase_stats_t` and `PHASE_STATS`

One row per living phase. `PHASE_DEAD` is the number of living phases, so it is also the size of the table.

### `boss_init`

Full health, phase one, all timers at zero.

### `phase_for`, `enter_phase`, `advance_phase`

Fraction to phase, the change itself, and the rule that it only goes forward.

### `boss_hurt`

Ignore a dead boss and amounts that are not positive, subtract, stop at zero, and look for the next phase.

### `start_windup`, `wind_up`, `land`

Begin the warning, count it down, and finish the attack.

### `hunt`

Count the cooldown down, then walk or begin the warning.

### `held`

True while the boss is dead or staggering.

### `boss_update`

Held, winding up, or hunting: exactly one of the three.

### `boss_dead` and `boss_telegraph`

The two questions the drawing asks.

### `volley_fire`, `free_shot`, `launch`

Turn the direction once per shot and put each one into a free slot. When all 8 slots are flying, the extra shots are dropped.

### `volley_update`

Fly every shot against the player's box and count the hits.

### The demo

`reset` starts the fight, `apply_strike` turns a strike into shots or damage, `tick` runs one step, and `verdict` names the end.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Health instead of sight.** `0x90` changes its state by what it senses. The boss changes by what has happened to it. The shape of the code is the same.
- **The warning as a difficulty knob.** Shorter warnings are harder, and nothing else has to change. An always visible warning would say nothing.
- **Dropping the attack on a phase change.** Otherwise the first thing a new phase does would be the attack of the old one.
- **Safe spots.** With an odd number of shots, standing still is punished. With an even number the middle is empty. Designers use both.
- **Arena.** A trigger from `0x6D` can close the doors when the fight begins.
- **Reward.** `boss_dead` is the place to open the exit and drop an item from `0x8B`.

## Testing

`make test` runs `tests/boss_test.c` against the real `boss.c` and `volley.c` (with `projectile.c` and `hitscan.c`):

- the fight starts in phase one, and a small hit keeps it there
- crossing 66 and 33 percent moves on, and a negative amount changes nothing
- zero health kills, and a dead boss neither moves nor warns
- in reach the boss warns before anything lands; phase three warns only within melee reach
- out of reach it walks toward the player, 4 pixels in 0.1 seconds
- the three phases land a shot, a fan and a melee hit
- the first strike comes after 0.9 seconds, the next one 2.4 seconds later
- stepping away during the warning dodges the melee
- a phase change holds the boss for a second
- a shot hits its target once, a fan hits with one of three, and a player who stands aside is missed

The cycle test is the core: a boss whose timers count but trigger nothing would pass every phase test and never attack.

## Common mistakes

- **Limits as fixed numbers.** They fit one boss only; use fractions.
- **A warning without a strike.** A ring that means nothing teaches the player to ignore it.
- **A longer warning in later phases.** The fight gets easier as it goes on.
- **Forgetting the warning on death.** The red ring stays around a dead boss.
- **Measuring the melee only at the start.** Nobody can dodge.
- **Starting the cooldown before the strike.** The pause gets shorter by the wind-up.
- **Reporting a strike in every frame.** One attack then hits sixty times a second.

## Checkpoint

Before moving on, check that you can say yes to each line:

- A red ring comes before every attack, and it is shorter in each phase.
- Phase two sends three shots, and the middle one is aimed at you.
- In phase three you can avoid the hit by walking away when the ring appears.
- After each phase change the boss stands still for a second.
- No ring is left around the dead boss.

## Exercises

1. Add a fourth phase below 10 percent.
2. Give phase one a second attack that is chosen at random.
3. Let the ring shrink while the wind-up runs, so that the player sees the time.
4. Let the boss call two enemies from `0x91` in phase two.
5. Close the arena when the fight starts and open it when the boss is dead.
6. Replace `Space` with the pistol from `0x82` and the ray from `0x88`.
7. Give each boss its own table and its own limits.
8. Write a test in which a player who circles the boss at 200 pixels per second is never hit in phase one.

## Answers

1. Add `PHASE_FOUR` before `PHASE_DEAD`, a row in the table and one more `if` in `phase_for`. The array grows by itself, because `PHASE_DEAD` is its size.
2. Draw the attack in `start_windup` with the generator from `0x0E`, store it in the boss, and return it in `land`.
3. The share left is `windup / PHASE_STATS[phase].windup`. Multiply the radius by it.
4. When the phase changes to two, call `typed_init` twice next to the boss and update both in `tick`.
5. Put a `door_t` at the entrance. Close it when the player enters and open it when `boss_dead` is true.
6. Cast from the player toward the mouse against a box around the boss, and call `boss_hurt` when it is hit.
7. Store a pointer to the table and the two limits in `boss_t`, and pass them to `boss_init`.
8. Move the player on a circle in the test loop, fire one shot per strike with `volley_fire`, and add up the answers of `volley_update`. At 200 pixels a shot flies 0.77 seconds, and the player has moved 154 pixels by then.

## What you learned

- Health fractions divide a fight into phases, and phases only go forward.
- An attack is a cycle: approach, warning, strike, cooldown.
- The warning makes the fight fair, and its length sets the difficulty.
- A table keeps three different fights in one update function.
- The boss reports what it did; the game decides what it costs.

## Next

[Lesson 0x93 - HUD and Status Bar](chapter-0x93-hud-and-status-bar.md): the player's readout - health, armor, ammo and the crosshair, drawn over the world.
