# Lesson 0x90 - Enemy AI States

> **Before you start:** [Lesson 0x8F - Combat and Items Milestone](chapter-0x8F-combat-and-items-milestone.md)
>
> **Goal:** richer enemies. Five states - patrol, alert, chase, search, attack - driven by sight and hearing, with timers and a patrol route. The transitions, pursuit, search expiry and alert behavior are all tested. The demo shows one enemy patrolling waypoints, chasing when seen, searching when the player hides, and alerting when heard.
>
> **Files:** [`lessons/0x90-enemy-ai-states/`](../lessons/0x90-enemy-ai-states/)

Controls: `WASD` moves the player, `Esc` exits.

By the end you will be able to explain a transition table with five states, why hearing and sight are separate senses, how a search remembers the last known position, and why patrol advances only when close to a waypoint.

## What you need

- Lessons `0x8D` (enemy FSM) and `0x8E` (pathfinding) finished
- `clang-format` for the format check

## Five states

```
any state --sees, far--> CHASE    any state --sees, near--> ATTACK

PATROL --hears--> ALERT --0.6 s, still hears--> SEARCH (at the noise)
ALERT --0.6 s, silence--> PATROL
CHASE --loses sight--> SEARCH (at the last known place)
SEARCH --2 s over--> PATROL
ATTACK --0.4 s over--> CHASE
```

Each state has one job:

- **Patrol** walks the waypoints.
- **Alert** heard something - stops and listens for a moment.
- **Chase** pursues the player at full speed, 90 pixels per second.
- **Search** moves to the last known position, then gives up.
- **Attack** swings on a timer, then chases again.

The transition function asks one question first: is the player in sight?

```c
static void transition(ai_t *a, Vector2 player, bool seen) {
  if (seen)
    on_seen(a, player);
  else
    on_lost(a, player);
}
```

Splitting "seen" and "not seen" into two helpers keeps each under the house limit and makes the two senses readable.

## Sight and hearing

```c
static bool seen(void) { return ai_dist(ai.pos, player) <= AI_SIGHT; }

/**
 * @brief Move the player and update the AI one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  ai_update(&ai, player, seen(), TICK_DT);
}

static bool hears(const ai_t *a, Vector2 player) {
  return ai_dist(a->pos, player) <= AI_HEAR;
}
```

Two radii, sight (150 pixels) smaller than hearing (220). A player 180 pixels away is heard but not seen, so the enemy stops and listens instead of chasing. The order of the two numbers matters: if hearing were the smaller one, everybody who is heard would already be seen, and the alert state could never happen.

After 0.6 seconds the alert ends. If the noise is still there, the enemy walks to it and looks around. If not, it goes back to its route:

```c
static void check_alert(ai_t *a, Vector2 player) {
  if (a->state != AI_ALERT || a->timer > 0.0f)
    return;
  if (hears(a, player))
    start_search(a, player);
  else
    a->state = AI_PATROL;
}
```

## The last known position

```c
static void start_search(ai_t *a, Vector2 place) {
  a->last = place;
  a->state = AI_SEARCH, a->timer = SEARCH_TIME;
}
```

`last` is one vector and the whole memory of the enemy. While the player is seen, `on_seen` keeps it up to date. When the player disappears, the enemy walks to `last` at patrol speed for `SEARCH_TIME`, 2 seconds, and then gives up. A noise uses the same function with the place it came from.

The enemy never looks at the real position of a hidden player: `act` only knows `last`.

## Patrol

```c
static void advance_patrol(ai_t *a) {
  if (a->state != AI_PATROL)
    return;
  if (ai_dist(a->pos, a->pts[a->patrol]) < 4.0f)
    a->patrol = (a->patrol + 1) % a->npts;
}
```

The index advances only when the enemy is close to the current waypoint, so the route is walked in order and wraps. The modulo makes the route a loop.

## The demo

Four waypoints forming a rectangle, and two circles around the enemy: the inner one is sight, the outer one is hearing. Stay between the circles and it stops, listens and then comes to look. Step into the inner circle and it chases. Outrun it, and it searches the last spot before it goes back to its route. The HUD names the state, the timer and the patrol index.

## New words

| Word | Meaning |
| --- | --- |
| patrol | walk a fixed route |
| alert | heard something, listening |
| search | look where the player was last seen |
| last known | the last position the player was seen at |
| hearing | reacting to proximity without sight |
| waypoint | a point on a patrol route |
| hysteresis | different thresholds for entering and leaving a state |

## The code

```
src/
  main.c      <- entry point
  game.c      <- route, player and HUD
  game.h
  ai.c        <- the five-state machine
  ai.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  ai_test.c   <- init, chase, attack, search, search ends, alert hear,
                 alert patrol, patrol, alert search, alert ends,
                 search time, attack ends, no points, senses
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
// src/ai.h
#ifndef AI_H
#define AI_H

#include "raylib.h"
#include <stdbool.h>

// States of the AI.
#define AI_STATES 5
// Sight radius in pixels.
#define AI_SIGHT 150.0f
// Hearing radius in pixels, larger than sight.
#define AI_HEAR 220.0f

/**
 * @brief AI states
 */
typedef enum {
  AI_PATROL, // Walking a route.
  AI_ALERT,  // Heard something.
  AI_CHASE,  // Pursuing the player.
  AI_SEARCH, // Lost the player, looking around.
  AI_ATTACK, // Close enough to hit.
} ai_state_t;

/**
 * @brief An AI enemy
 */
typedef struct {
  Vector2 pos;      // Position.
  Vector2 vel;      // Velocity.
  ai_state_t state; // Current state.
  float timer;      // State timer.
  Vector2 last;     // Last known player position.
  int patrol;       // Index of the next waypoint.
  Vector2 pts[4];   // Patrol waypoints.
  int npts;         // Number of waypoints.
} ai_t;

/**
 * @brief Start patrolling a route
 *
 * @param a ai
 * @param pos start
 * @param pts waypoints
 * @param npts number of waypoints
 * @return none
 */
void ai_init(ai_t *a, Vector2 pos, const Vector2 *pts, int npts);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float ai_dist(Vector2 a, Vector2 b);

/**
 * @brief Update the AI against a player position and sight test
 *
 * @param a ai
 * @param player player position
 * @param seen whether the player is visible this frame
 * @param dt seconds since the last frame
 * @return none
 */
void ai_update(ai_t *a, Vector2 player, bool seen, float dt);

/**
 * @brief Whether the AI is chasing or attacking
 *
 * @param a ai
 * @return true when in pursuit
 */
bool ai_pursuing(const ai_t *a);

#endif // AI_H
```

```c
// src/ai.c
#include "ai.h"
#include "raymath.h"
#include <math.h>

// Speeds and timers.
#define PATROL_SPEED 40.0f
#define CHASE_SPEED 90.0f
#define ALERT_TIME 0.6f
#define SEARCH_TIME 2.0f
#define ATTACK_RANGE 24.0f
#define ATTACK_TIME 0.4f

/**
 * @brief Copy the patrol points, standing still when there are none
 *
 * @param a AI
 * @param pts waypoints
 * @param npts number of waypoints, at most 4 are used
 * @return none
 */
static void copy_pts(ai_t *a, const Vector2 *pts, int npts) {
  a->npts = npts < 4 ? npts : 4;
  for (int i = 0; i < a->npts; ++i)
    a->pts[i] = pts[i];
  if (a->npts < 1)
    a->npts = 1, a->pts[0] = a->pos;
}

void ai_init(ai_t *a, Vector2 pos, const Vector2 *pts, int npts) {
  *a = (ai_t){pos, {0}, AI_PATROL, 0.0f, pos, 0, {{0}}, 0};
  copy_pts(a, pts, npts);
}

float ai_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Move toward a point without passing it
 *
 * @param a AI
 * @param target point
 * @param speed pixels per second
 * @param dt seconds
 * @return none
 */
static void move_to(ai_t *a, Vector2 target, float speed, float dt) {
  Vector2 d = Vector2Subtract(target, a->pos);
  float len = Vector2Length(d);
  if (len < 0.001f)
    return;
  a->vel = Vector2Scale(d, speed / len);
  a->pos = Vector2MoveTowards(a->pos, target, speed * dt);
}

/**
 * @brief Whether the player is within hearing range
 *
 * @param a ai
 * @param player player position
 * @return true when close enough to hear
 */
static bool hears(const ai_t *a, Vector2 player) {
  return ai_dist(a->pos, player) <= AI_HEAR;
}

/**
 * @brief Whether the player is close enough to attack
 *
 * @param a ai
 * @param player player position
 * @return true in range
 */
static bool in_range(const ai_t *a, Vector2 player) {
  return ai_dist(a->pos, player) <= ATTACK_RANGE;
}

/**
 * @brief Count the state timer down to zero
 *
 * @param a AI
 * @param dt seconds
 * @return none
 */
static void tick(ai_t *a, float dt) { a->timer = fmaxf(0.0f, a->timer - dt); }

/**
 * @brief Start a swing, unless one is already running
 *
 * @param a AI
 * @return none
 */
static void start_swing(ai_t *a) {
  if (a->state == AI_ATTACK)
    return;
  a->state = AI_ATTACK, a->timer = ATTACK_TIME;
}

/**
 * @brief React to a player in sight
 *
 * @param a AI
 * @param player player position
 * @return none
 */
static void on_seen(ai_t *a, Vector2 player) {
  a->last = player;
  if (in_range(a, player))
    start_swing(a);
  else
    a->state = AI_CHASE;
}

/**
 * @brief Walk to a place and look around there
 *
 * @param a AI
 * @param place where to look
 * @return none
 */
static void start_search(ai_t *a, Vector2 place) {
  a->last = place;
  a->state = AI_SEARCH, a->timer = SEARCH_TIME;
}

/**
 * @brief End an alert: investigate the noise or walk on
 *
 * @param a AI
 * @param player player position
 * @return none
 */
static void check_alert(ai_t *a, Vector2 player) {
  if (a->state != AI_ALERT || a->timer > 0.0f)
    return;
  if (hears(a, player))
    start_search(a, player);
  else
    a->state = AI_PATROL;
}

/**
 * @brief Give up a search when its time is over
 *
 * @param a AI
 * @return none
 */
static void check_search(ai_t *a) {
  if (a->state == AI_SEARCH && a->timer <= 0.0f)
    a->state = AI_PATROL;
}

/**
 * @brief Stop and listen when a patrolling enemy hears the player
 *
 * @param a AI
 * @param player player position
 * @return none
 */
static void check_patrol(ai_t *a, Vector2 player) {
  if (a->state == AI_PATROL && hears(a, player))
    a->state = AI_ALERT, a->timer = ALERT_TIME;
}

/**
 * @brief React to a player out of sight
 *
 * @param a AI
 * @param player player position, used for hearing only
 * @return none
 */
static void on_lost(ai_t *a, Vector2 player) {
  if (a->state == AI_CHASE)
    start_search(a, a->last);
  check_alert(a, player);
  check_search(a);
  check_patrol(a, player);
}

/**
 * @brief Pick the next state from the two senses
 *
 * @param a AI
 * @param player player position
 * @param seen true when the player is in sight
 * @return none
 */
static void transition(ai_t *a, Vector2 player, bool seen) {
  if (seen)
    on_seen(a, player);
  else
    on_lost(a, player);
}

/**
 * @brief Move for the current state, alert and attack stand still
 *
 * @param a AI
 * @param dt seconds
 * @return none
 */
static void act(ai_t *a, float dt) {
  if (a->state == AI_PATROL)
    move_to(a, a->pts[a->patrol], PATROL_SPEED, dt);
  else if (a->state == AI_CHASE)
    move_to(a, a->last, CHASE_SPEED, dt);
  else if (a->state == AI_SEARCH)
    move_to(a, a->last, PATROL_SPEED, dt);
}

/**
 * @brief Head for the next waypoint when this one is reached
 *
 * @param a AI
 * @return none
 */
static void advance_patrol(ai_t *a) {
  if (a->state != AI_PATROL)
    return;
  if (ai_dist(a->pos, a->pts[a->patrol]) < 4.0f)
    a->patrol = (a->patrol + 1) % a->npts;
}

void ai_update(ai_t *a, Vector2 player, bool seen, float dt) {
  transition(a, player, seen);
  act(a, dt);
  advance_patrol(a);
  tick(a, dt);
  if (a->state == AI_ATTACK && a->timer <= 0.0f)
    a->state = AI_CHASE;
}

bool ai_pursuing(const ai_t *a) {
  return a->state == AI_CHASE || a->state == AI_ATTACK;
}
```

```c
// src/game.c
#include "game.h"
#include "ai.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f

// The AI and the player.
static ai_t ai;
static Vector2 player = {400, 225};
// Patrol route.
static const Vector2 PTS[] = {{120, 120}, {680, 120}, {680, 330}, {120, 330}};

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
 * @brief Whether the player is in the AI's sight
 *
 * @param none
 * @return true when close enough
 */
static bool seen(void) { return ai_dist(ai.pos, player) <= AI_SIGHT; }

/**
 * @brief Move the player and update the AI one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  ai_update(&ai, player, seen(), TICK_DT);
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Color of the AI by state
 *
 * @param s state
 * @return color
 */
static Color state_color(ai_state_t s) {
  return s == AI_CHASE    ? MAROON
         : s == AI_ATTACK ? RED
         : s == AI_ALERT  ? ORANGE
         : s == AI_SEARCH ? SKYBLUE
                          : GRAY;
}

/**
 * @brief Draw the AI disc, its sight ring and its target line
 *
 * @param a ai
 * @return none
 */
static void draw_ai(const ai_t *a) {
  DrawCircleV(a->pos, 14.0f, state_color(a->state));
  DrawCircleLines((int)a->pos.x, (int)a->pos.y, AI_SIGHT, LIGHTGRAY);
  DrawCircleLines((int)a->pos.x, (int)a->pos.y, AI_HEAR, Fade(ORANGE, 0.5f));
  if (a->state == AI_CHASE || a->state == AI_ATTACK)
    DrawLineV(a->pos, player, MAROON);
}

/**
 * @brief Draw the waypoints
 *
 * @param none
 * @return none
 */
static void draw_waypoints(void) {
  for (int i = 0; i < 4; ++i)
    DrawCircleLines((int)PTS[i].x, (int)PTS[i].y, 6.0f, GRAY);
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
 * @brief Draw the scene
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_waypoints();
  draw_ai(&ai);
  draw_player();
}

/**
 * @brief Draw the state readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"patrol", "alert", "chase", "search", "attack"};
  DrawText(TextFormat("state %s  timer %.2f  patrol %d", names[ai.state],
                      ai.timer, ai.patrol),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move   Esc quit", 10, 30, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x90: AI States");
  ai_init(&ai, (Vector2){120, 120}, PTS, 4);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x90-enemy-ai-states
make run
```

Watch the enemy walk its rectangle. Step into the outer circle and stand still: it stops for 0.6 seconds, then walks to you. Step into the inner circle: it chases. Run away: it searches the last spot, then patrols again.

## Line by line

### `ai_t`

Position, velocity, state, timer, last known, patrol index, waypoints and count.

### `ai_init`

Compound literal plus `copy_pts`.

### `copy_pts`

Copy at most four points. With none, the enemy gets one point, its own place, and stands guard. Without this rule `advance_patrol` would divide by zero in the modulo.

### `ai_dist`

`Vector2Distance`.

### `move_to`

Aim at the target and step toward it without passing it.

### `hears` and `in_range`

The hearing radius and the attack radius.

### `tick`

Count the timer down and stop at zero. It runs in one place, once per update; counting in two places would halve every wait.

### `start_swing`

Enter the attack state and arm its timer, but only when not already there.

### `on_seen`

Remember the player; swing if in range, else chase.

### `start_search`

Remember a place, and give the search its time.

### `check_alert`, `check_search`, `check_patrol`

The expiry and hearing rules.

### `on_lost`

A chase becomes a search, then the checks.

### `transition`

Seen or not seen: the two senses.

### `act`

Walk the route, chase, or walk to the remembered place. Alert and attack stand still.

### `advance_patrol`

Advance the index near a waypoint.

### `ai_update`

Transition, act, advance, tick, attack expiry.

### `ai_pursuing`

Chase or attack.

### The demo

`move_player` integrates the player, `seen` is the sight test, `state_color` and `draw_ai` render the state, and the HUD names it.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Senses as predicates.** Sight and hearing are two radii; adding smell or a third sense is one more predicate and one more transition.
- **Hysteresis.** A single threshold makes the enemy flicker between alert and patrol at the boundary; real games use a larger hear range than lose-hear range.
- **Line of sight.** `seen` is a radius; a real version casts a ray (`0x88`) and checks walls.
- **Memory.** `last` is one vector; a smarter enemy remembers a short history of positions.
- **Patrol as a loop.** The modulo makes the route endless; a non-looping route would clamp at the last index.
- **Timers drive everything.** Alert, search and attack are all "wait, then decide" - the same countdown-plus-transition as weapons and doors.
- **Multiple enemies.** An array of `ai_t` with one update per slot.
- **Animation.** The state drives the sprite tag, as in `0x86`.

## Testing

`make test` runs `tests/ai_test.c` against the real `ai.c`:

- init starts patrolling at the first waypoint
- a seen player starts a chase and moves the enemy
- a close seen player attacks
- losing sight after a chase starts a search
- a search ends back in patrol
- an alert enemy is created when heard but not seen
- an alert that goes on becomes a search at the noise, and one that stops becomes a patrol
- a search lasts its full 2 seconds
- an attack ends after its time, again and again
- without waypoints the enemy stands still
- hearing reaches farther than sight
- patrol advances to the next waypoint

The search test is the one that pins the memory: the enemy moves toward `last` and gives up after the timer.

## Common mistakes

- **One radius for sight and hearing.** No stealth.
- **No last-known position.** The enemy stops dead when the player hides.
- **Forgetting the modulo on patrol.** The route stops at the last waypoint.
- **Advancing patrol every frame.** The index races ahead of the enemy.
- **Transition after act.** The new state does not run this frame.
- **No timer expiry.** Alert or search lasts forever.
- **`hears` without a guard for zero distance.** The enemy hears itself.
- **Forgetting to set `last` on hearing.** The search goes to an old place, or to the spawn point.
- **Making hearing the smaller radius.** The alert state can never happen.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Between the two circles the state goes from patrol to alert and then to search.
- Inside the small circle the state is chase, and next to the enemy attack.
- After losing you, the enemy searches for 2 seconds and then patrols.
- `make test` ends without an assertion message.

## Exercises

1. Add a hysteresis radius for losing sight and hearing.
2. Add a line-of-sight ray test with `0x88`.
3. Add a third sense - smell - with its own radius and state.
4. Make the patrol route non-looping.
5. Add a flee state when health is low.
6. Add a call-for-help that alerts nearby enemies.
7. Drive the enemy sprite's animation from the state.
8. Add a boss with more states and transitions.

## Answers

1. Use the larger radius while the enemy already chases or listens, for example 150 to notice and 190 to lose.
2. Pass `seen` as "within `AI_SIGHT` and nothing hit on the line". `ai_update` does not change, because it only gets the bool.
3. Add `AI_SMELL` with a radius of 60 and a state that walks slowly to the place. Test it after sight and before hearing.
4. Replace the modulo with a stop at `npts - 1`, or keep a direction of +1 or -1 and turn it around at both ends.
5. When `hp` is low, call `move_to` with the point `pos + (pos - player)`. It lies on the far side of the enemy.
6. When one enemy enters chase, call `start_search` with the player position for all others within 200 pixels. The function must become public for that.
7. Use the state as the row and a frame counter as the column of the sheet.
8. `0x92` is that lesson: health decides the phase, and each phase has its own attack.

## What you learned

- A richer AI is a transition table: states, guards and timers.
- Sight and hearing are separate predicates with separate radii.
- The last known position is the memory of the chase.
- Patrol advances only near a waypoint, and wraps with modulo.
- Timers drive every transition, as in weapons and doors.
- The same enum-plus-update shape scales from one state to five.

## Next

[Lesson 0x91 - Three Enemy Types](chapter-0x91-three-enemy-types.md): grunt, imp and demon - different stats, speeds and attacks, same machine.
