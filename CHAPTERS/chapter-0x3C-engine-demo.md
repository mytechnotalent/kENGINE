# Lesson 0x3C - Engine Demo

> **Before you start:** [Lesson 0x3B - Small 2D Game](chapter-0x3B-small-2d-game.md)
>
> **Goal:** prove the engine is reusable by building a second, different game on it: Pong. The engine, the systems list, the event queue, the state machine and the particles are the same files as in `0x3B`. Only the game changes, from top-down survival to ball and paddles.
>
> **Files:** [`lessons/0x3C-engine-demo/`](../lessons/0x3C-engine-demo/)

Controls: `W`/`S` move the left paddle, `R` restarts after a win, `Esc` exits.

By the end you can explain the Pong rules, how ball-paddle collision and reflection work, why a bounce needs a direction check, how the AI is kept fair, how a guard ends the match, and what "reuse" means in numbers.

## What you need

- Lesson `0x3B` finished
- `clang-format` for the format check

## The game

- A ball bounces around a field between two paddles.
- The left paddle is yours, the right one is an AI that chases the ball with a speed limit.
- Missing the ball gives the opponent a point; first to five wins, and then the match stops.
- Hitting the ball with the paddle's edge sends it off at an angle, like a real Pong.

## Same engine, different game

```
                 0x3B (survival)            0x3C (Pong)
rules.c          collision, curves, score   ball_hits, paddle_bounce,
                                            wall_bounce, point_scored
state module     world.c                    match.c
game.c           control, world, scene,     control, match, scene,
                 effects, hud               effects, hud
events           EV_COIN, EV_HIT            EV_BOUNCE, EV_POINT
modes            PLAY, OVER                 PLAY, WON
engine files     the same ten files         the same ten files
```

"Reusable" is easy to claim, so check it. This compares the two folders:

```sh
diff -q lessons/0x3B-small-2d-game/src lessons/0x3C-engine-demo/src
```

`engine.c`, `engine.h`, `systems.c`, `systems.h`, `eventq.c`, `fsm.c`, `fsm.h`, `particles.c` and `particles.h` are not in the output: they are identical, byte for byte. `eventq.h` differs only in the names of the events. Together these ten files have 918 of this game's 1,597 lines, so more than half of the second game was already written before it began.

That is what an engine buys.

## The rules

**`ball_hits`** - circle vs rectangle, the closest-point test from `0x3B`:

```c
float cx = Clamp(ball.x, paddle.x, paddle.x + paddle.width);
float cy = Clamp(ball.y, paddle.y, paddle.y + paddle.height);
float dx = ball.x - cx, dy = ball.y - cy;
return dx * dx + dy * dy <= BALL_R * BALL_R;
```

**`paddle_bounce`** - where the ball hit, normalized:

```c
float t = (ball.y - mid) / (paddle.height / 2.0f);
return clamp(t, -1, 1);
```

Top edge gives -1, center 0, bottom +1. The game maps that to the outgoing angle: edge hits deflect steeply, center hits go nearly straight.

**`wall_bounce`** - flip vertical velocity at the top and bottom, but only when the ball is heading outward:

```c
if ((pos.y <= BALL_R && vel.y < 0) || (pos.y >= height - BALL_R && vel.y > 0))
  vel.y = -vel.y;
```

Without the direction check, a ball that overlaps the wall while moving *away* would flip back into it and stick, jittering. The same class of bug as `0x03`'s corner jitter.

**`point_scored`** - whose side the ball left:

```c
if (ball.x < -BALL_R) return 2;   // left missed: right scores
if (ball.x > width + BALL_R) return 1;
return 0;
```

The margin lets the ball fully exit before scoring.

## Ball physics

```c
m->ball = Vector2Add(m->ball, Vector2Scale(m->vel, dt));
m->vel = wall_bounce(m->ball, m->vel, (float)FIELD_H);
hit_paddle(m, &m->left, 1.0f);
hit_paddle(m, &m->right, -1.0f);
score_point(m);
```

On a paddle hit:

- reverse the horizontal velocity and speed it up slightly (a rally gets faster),
- set the vertical velocity from the hit offset,
- **push the ball out** of the paddle, so it does not overlap next frame and bounce again.

The direction guard (`vel.x * dir > 0`) makes the hit happen only when the ball moves toward that paddle - otherwise a ball leaving a paddle would be caught again.

## The AI

```c
float gap = m->ball.y - (m->right.y + m->right.height / 2.0f);
move_paddle(&m->right, Clamp(gap, -AI_SPEED * dt, AI_SPEED * dt));
```

The AI aims at the ball but cannot move faster than `AI_SPEED`. A perfect AI is unbeatable and boring; the speed limit is the difficulty knob.

## Ending the match

The match is over when somebody has five points, and "over" has to mean something: the ball stops, the score stops, and the winner is named. `match_step` begins with that check:

```c
if (match_winner(m) != 0)
  return;
```

If it is missing, the game still *looks* finished, because a message appears. But the ball keeps flying behind it. In a test with nobody at the left paddle for five minutes, that version reached 0 to 130.

The message needs the winner too. `match_winner` returns 0, 1 or 2, and the HUD uses it to pick "YOU WIN" or "AI WINS".

The mode table from `0x34` has one row with a **guard**:

```
PLAY --point, if is_won--> WON
WON  --restart--> PLAY
```

Every point fires `GO_POINT`. For the first four the guard says no and the mode stays `PLAY`. The fifth passes.

## New words

| Word | Meaning |
| --- | --- |
| Pong | the classic two-paddle ball game |
| paddle | the player-controlled rectangle |
| reflection | reversing the velocity component |
| normal | direction perpendicular to a surface |
| hit offset | where on the paddle the ball landed |
| direction guard | only collide when approaching |
| penetration | overlap after a collision |
| AI speed limit | cap that keeps the opponent beatable |
| rally | a sequence of hits |
| win state | the match is over and nothing moves |
| guard | a check that can refuse a transition |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the five systems and the mode table
  game.h
  match.c     <- paddles, ball and scores, one step per frame
  match.h
  rules.c     <- collision and reflection
  rules.h
  engine.c, engine.h, systems.c, systems.h      <- from 0x20
  eventq.c, eventq.h                            <- from 0x2B
  fsm.c, fsm.h                                  <- from 0x34
  particles.c, particles.h                      <- from 0x37
tests/
  rules_test.c <- hits, bounce, wall, points
  match_test.c <- the match ends, the player can win, bounce, paddles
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

// Ball radius in pixels.
#define BALL_R 8.0f

/**
 * @brief Whether the ball overlaps a paddle
 *
 * @param ball ball center
 * @param paddle paddle rectangle
 * @return true on overlap, touching counts
 */
bool ball_hits(Vector2 ball, Rectangle paddle);

/**
 * @brief Vertical bounce factor from where the ball hit the paddle
 *
 * @param ball ball center
 * @param paddle paddle rectangle
 * @return -1 at the top edge, 0 in the middle, 1 at the bottom, clamped
 */
float paddle_bounce(Vector2 ball, Rectangle paddle);

/**
 * @brief Flip vertical velocity when the ball crosses a wall
 *
 * @param pos ball center
 * @param vel ball velocity
 * @param height field height
 * @return adjusted velocity
 */
Vector2 wall_bounce(Vector2 pos, Vector2 vel, float height);

/**
 * @brief Who scored, if anyone
 *
 * @param ball ball center
 * @param width field width
 * @return 0 nobody, 1 left player, 2 right player
 */
int point_scored(Vector2 ball, float width);

#endif // RULES_H
```

```c
// src/rules.c
#include "rules.h"
#include "raymath.h"

bool ball_hits(Vector2 ball, Rectangle paddle) {
  float cx = Clamp(ball.x, paddle.x, paddle.x + paddle.width);
  float cy = Clamp(ball.y, paddle.y, paddle.y + paddle.height);
  float dx = ball.x - cx, dy = ball.y - cy;
  return dx * dx + dy * dy <= BALL_R * BALL_R;
}

float paddle_bounce(Vector2 ball, Rectangle paddle) {
  float mid = paddle.y + paddle.height / 2.0f;
  float t = (ball.y - mid) / (paddle.height / 2.0f);
  return t < -1.0f ? -1.0f : (t > 1.0f ? 1.0f : t);
}

Vector2 wall_bounce(Vector2 pos, Vector2 vel, float height) {
  if ((pos.y <= BALL_R && vel.y < 0.0f) ||
      (pos.y >= height - BALL_R && vel.y > 0.0f))
    vel.y = -vel.y;
  return vel;
}

int point_scored(Vector2 ball, float width) {
  if (ball.x < -BALL_R)
    return 2;
  if (ball.x > width + BALL_R)
    return 1;
  return 0;
}
```

```c
// src/match.h
#ifndef MATCH_H
#define MATCH_H

#include "eventq.h"
#include "raylib.h"

// Field size in pixels.
#define FIELD_W 800
#define FIELD_H 450
// Paddle size in pixels.
#define PADDLE_W 12.0f
#define PADDLE_H 80.0f
// Speeds in pixels per second.
#define PADDLE_SPEED 380.0f
#define AI_SPEED 260.0f
// Points needed to win.
#define WIN_SCORE 5

/**
 * @brief Everything that exists during one match
 */
typedef struct {
  Rectangle left;  // The player's paddle.
  Rectangle right; // The AI's paddle.
  Vector2 ball;    // Ball center.
  Vector2 vel;     // Ball velocity in pixels per second.
  int score_left;  // Points of the player.
  int score_right; // Points of the AI.
  eventq_t events; // What happened, for the rest of the game.
} match_t;

/**
 * @brief Start a new match
 *
 * @param m match
 * @return none
 */
void match_reset(match_t *m);

/**
 * @brief Advance the match by one frame; a finished match stands still
 *
 * Pushes EV_BOUNCE for a paddle hit and EV_POINT for a point.
 *
 * @param m match
 * @param dir player paddle direction: -1 up, 0 still, 1 down
 * @param dt seconds since the last frame
 * @return none
 */
void match_step(match_t *m, float dir, float dt);

/**
 * @brief Who won
 *
 * @param m match
 * @return 0 nobody yet, 1 the player on the left, 2 the AI on the right
 */
int match_winner(const match_t *m);

#endif // MATCH_H
```

```c
// src/match.c
#include "match.h"
#include "raymath.h"
#include "rules.h"

/**
 * @brief Put the ball in the middle, heading one way
 *
 * @param m match
 * @param dir 1 toward the right paddle, -1 toward the left
 * @return none
 */
static void serve(match_t *m, float dir) {
  m->ball = (Vector2){FIELD_W / 2.0f, FIELD_H / 2.0f};
  m->vel = (Vector2){180.0f * dir, 120.0f};
}

void match_reset(match_t *m) {
  float y = (FIELD_H - PADDLE_H) / 2.0f;
  *m = (match_t){.left = {20, y, PADDLE_W, PADDLE_H},
                 .right = {FIELD_W - 32, y, PADDLE_W, PADDLE_H}};
  eventq_init(&m->events);
  serve(m, 1.0f);
}

int match_winner(const match_t *m) {
  if (m->score_left >= WIN_SCORE)
    return 1;
  return m->score_right >= WIN_SCORE ? 2 : 0;
}

/**
 * @brief Move a paddle up or down inside the field
 *
 * @param p paddle
 * @param dy pixels to move
 * @return none
 */
static void move_paddle(Rectangle *p, float dy) {
  p->y = Clamp(p->y + dy, 0.0f, FIELD_H - p->height);
}

/**
 * @brief Move the AI paddle toward the ball, with a speed limit
 *
 * @param m match
 * @param dt seconds since the last frame
 * @return none
 */
static void move_ai(match_t *m, float dt) {
  float gap = m->ball.y - (m->right.y + m->right.height / 2.0f);
  move_paddle(&m->right, Clamp(gap, -AI_SPEED * dt, AI_SPEED * dt));
}

/**
 * @brief Report something that happened to the ball
 *
 * @param m match
 * @param type kind of event
 * @param a who scored, or 0
 * @return none
 */
static void report(match_t *m, event_type_t type, int a) {
  eventq_push(&m->events,
              (event_t){.type = type, .a = a, .x = m->ball.x, .y = m->ball.y});
}

/**
 * @brief Bounce the ball off a paddle it is moving into
 *
 * @param m match
 * @param p paddle
 * @param dir 1 for the left paddle, -1 for the right
 * @return none
 */
static void hit_paddle(match_t *m, const Rectangle *p, float dir) {
  if (!ball_hits(m->ball, *p) || m->vel.x * dir > 0.0f)
    return;
  m->vel.x = -m->vel.x * 1.05f;
  m->vel.y = paddle_bounce(m->ball, *p) * 260.0f + m->vel.y * 0.3f;
  m->ball.x = dir > 0 ? p->x + p->width + BALL_R : p->x - BALL_R;
  report(m, EV_BOUNCE, 0);
}

/**
 * @brief Award a point and serve again when the ball left the field
 *
 * @param m match
 * @return none
 */
static void score_point(match_t *m) {
  int who = point_scored(m->ball, (float)FIELD_W);
  if (who == 0)
    return;
  m->score_left += who == 1, m->score_right += who == 2;
  report(m, EV_POINT, who);
  serve(m, who == 1 ? 1.0f : -1.0f);
}

/**
 * @brief Move the ball, bounce it and score
 *
 * @param m match
 * @param dt seconds since the last frame
 * @return none
 */
static void move_ball(match_t *m, float dt) {
  m->ball = Vector2Add(m->ball, Vector2Scale(m->vel, dt));
  m->vel = wall_bounce(m->ball, m->vel, (float)FIELD_H);
  hit_paddle(m, &m->left, 1.0f);
  hit_paddle(m, &m->right, -1.0f);
  score_point(m);
}

void match_step(match_t *m, float dir, float dt) {
  if (match_winner(m) != 0)
    return;
  move_paddle(&m->left, dir * PADDLE_SPEED * dt);
  move_ai(m, dt);
  move_ball(m, dt);
}
```

```c
// src/game.c
#include "game.h"
#include "engine.h"
#include "eventq.h"
#include "fsm.h"
#include "match.h"
#include "particles.h"
#include "raylib.h"
#include "rules.h"
#include <math.h>
#include <stddef.h>

// Particles in one burst.
#define BURST 16

/**
 * @brief Modes of the game
 */
typedef enum {
  MODE_PLAY, // A match is going on.
  MODE_WON,  // Somebody reached the winning score.
} game_mode_t;

/**
 * @brief Events that change the mode
 */
typedef enum {
  GO_POINT,   // Somebody scored.
  GO_RESTART, // The player pressed R.
} mode_event_t;

// The engine that owns the window and the loop.
static engine_t engine;
// The current match.
static match_t match;
// Playing or won.
static fsm_t mode;
// Particles for bounces and points.
static pool_t sparks;

/**
 * @brief Restart on R, only when the match is won
 *
 * @param dt unused
 * @return none
 */
static void control_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_R) && fsm_fire(&mode, GO_RESTART))
    match_reset(&match);
}

/**
 * @brief Feed the paddle keys to the match
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void match_update(float dt) {
  match_step(&match, (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)), dt);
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
    Vector2 vel = {cosf(a) * 120.0f, sinf(a) * 120.0f};
    pool_spawn(&sparks,
               (particle_t){{e->x, e->y}, vel, 0.4f, 0.4f, 3.0f, color, true});
  }
}

/**
 * @brief The ball left a paddle
 *
 * @param e event
 * @return none
 */
static void on_bounce(const event_t *e) { burst(e, DARKGRAY); }

/**
 * @brief Somebody scored; the guard decides whether the match is won
 *
 * @param e event, a is the scorer
 * @return none
 */
static void on_point(const event_t *e) {
  burst(e, e->a == 1 ? MAROON : BLUE);
  fsm_fire(&mode, GO_POINT);
}

/**
 * @brief React to what happened, then move the particles
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void effects_update(float dt) {
  static const event_handler_t HANDLERS[EV_TYPES] = {[EV_BOUNCE] = on_bounce,
                                                     [EV_POINT] = on_point};
  eventq_dispatch(&match.events, HANDLERS);
  pool_update(&sparks, dt, (Vector2){0, 0}, 1.0f);
}

/**
 * @brief Draw the particles
 *
 * @param none
 * @return none
 */
static void effects_draw(void) { pool_draw(&sparks); }

/**
 * @brief Draw the field border and the center line
 *
 * @param none
 * @return none
 */
static void draw_field(void) {
  DrawRectangleLines(0, 0, SCREEN_W, SCREEN_H, LIGHTGRAY);
  for (int y = 0; y < SCREEN_H; y += 24)
    DrawRectangle(SCREEN_W / 2 - 1, y, 2, 12, LIGHTGRAY);
}

/**
 * @brief Draw the field, the paddles and the ball
 *
 * @param none
 * @return none
 */
static void scene_draw(void) {
  draw_field();
  DrawRectangleRec(match.left, MAROON);
  DrawRectangleRec(match.right, BLUE);
  DrawCircleV(match.ball, BALL_R, DARKGRAY);
}

/**
 * @brief Draw the two scores and the winner
 *
 * @param none
 * @return none
 */
static void hud_draw(void) {
  static const char *WINNER[] = {"", "YOU WIN - press R", "AI WINS - press R"};
  DrawText(TextFormat("%d", match.score_left), 320, 20, 48, DARKGRAY);
  DrawText(TextFormat("%d", match.score_right), 448, 20, 48, DARKGRAY);
  if (fsm_state(&mode) == MODE_WON)
    DrawText(WINNER[match_winner(&match)], 290, 160, 24, MAROON);
}

/**
 * @brief Guard: whether somebody has enough points
 *
 * @param user match
 * @return true when the match is over
 */
static bool is_won(void *user) { return match_winner(user) != 0; }

/**
 * @brief Build the mode table, the pool and the first match
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  fsm_init(&mode, MODE_PLAY, &match);
  fsm_add(&mode, MODE_PLAY, GO_POINT, MODE_WON, is_won);
  fsm_add(&mode, MODE_WON, GO_RESTART, MODE_PLAY, NULL);
  pool_init(&sparks);
  match_reset(&match);
}

/**
 * @brief Register the systems in the order they run
 *
 * @param s systems of the engine
 * @return none
 */
static void game_register(systems_t *s) {
  systems_add(s, &(system_t){"control", control_update, NULL, true});
  systems_add(s, &(system_t){"match", match_update, NULL, true});
  systems_add(s, &(system_t){"scene", NULL, scene_draw, true});
  systems_add(s, &(system_t){"effects", effects_update, effects_draw, true});
  systems_add(s, &(system_t){"hud", NULL, hud_draw, true});
}

int game_run(void) {
  engine_init(&engine, "kENGINE - Lesson 0x3C: Pong", SCREEN_W, SCREEN_H);
  game_init();
  game_register(&engine.systems);
  engine_run(&engine);
  return 0;
}
```

## Build and run

```sh
cd lessons/0x3C-engine-demo
make run
```

Play until five points. The AI is beatable if you aim with the paddle edges.

## Line by line

### `ball_hits`

The closest point on the paddle to the ball, then squared distance against the radius. Correct at the corners, unlike a rectangle overlap.

### `paddle_bounce`

Normalizes the ball's vertical position within the paddle to `-1..1`, clamped. Edge hits produce steep angles when the game multiplies by the deflection speed.

### `wall_bounce`

Flip only when at a wall *and* moving into it. The direction condition prevents the ball from vibrating against a wall.

### `point_scored`

A margin of one radius past the edge, then the side. Returns which player scored, not which side the ball left - the caller's naming.

### `serve`

Center, with a horizontal direction and a fixed initial speed.

### `match_reset`

One assignment places the paddles and clears everything else, then the ball is served - the single reset path, as in `0x3B`. The paddles start at `(450 - 80) / 2 = 185` pixels from the top, which is the middle.

### `move_paddle` and `move_ai`

`move_paddle` keeps any paddle inside the field, so the player and the AI share it. The AI first clamps its step to its speed. At 60 frames per second it may move `260 / 60 = 4.3` pixels per frame, even when the ball is 200 pixels away.

### `hit_paddle`

```c
if (!ball_hits(m->ball, *p) || m->vel.x * dir > 0.0f)
  return;
m->vel.x = -m->vel.x * 1.05f;
m->vel.y = paddle_bounce(m->ball, *p) * 260.0f + m->vel.y * 0.3f;
m->ball.x = dir > 0 ? p->x + p->width + BALL_R : p->x - BALL_R;
report(m, EV_BOUNCE, 0);
```

The guard is two conditions: the ball must touch, and it must be moving *toward* this paddle (`vel.x * dir > 0` means moving away). Reversing x speeds the rally by 5%: a ball arriving at -200 leaves at 210. The new vertical velocity blends the hit position with the old velocity, so edge hits steer and momentum carries. The position line pushes the ball out of the paddle, so it does not start the next frame inside it.

### `score_point`

Add the point, report it, serve toward the player who lost it. The report comes before the serve, because `serve` moves the ball and the burst belongs where the ball left the field.

### `match_step`

Nothing at all once somebody has won. Otherwise the player, the AI and the ball, in that order, so both paddles are in place before the ball is tested against them.

### The systems in `game.c`

The same five as in `0x3B`, with "match" in place of "world". One thing is simpler: `match_step` refuses to move a finished match by itself, so there is no system to switch off. Both ways work. In `0x3B` the engine stops the world, here the match stops itself.

### `is_won`

The guard. `fsm_init` was given `&match` as its context, and the machine hands that pointer to every guard.

### `hud_draw`

Two scores, and the winner's line. `WINNER` is indexed by `match_winner`: 0 is empty, 1 is the player, 2 is the AI.

## Under the hood

- **Discrete collision.** The ball is tested at its new position only. At high speed it can tunnel through a paddle between frames. The fix is a swept test (segment vs rectangle) or substeps - and a speed cap helps.
- **Fixed timestep.** With `0x0B`'s fixed tick the ball moves a bounded step, making tunneling far less likely and the physics deterministic.
- **Position correction.** Pushing the ball out after a hit is a tiny version of depenetration, standard in physics engines.
- **Reflection.** A true reflection is `v - 2(v·n)n` (`0x24`). Pong approximates it with a horizontal flip plus an angle from the hit offset, which feels better than a physical bounce.
- **AI fairness.** Speed-limited tracking is the simplest balance: too fast is unbeatable, too slow is trivial.
- **Determinism and replay.** All state is a few numbers, so recording them per frame gives an exact replay - and the random-free game is fully reproducible already.
- **Game feel.** The 5% speed-up per hit, the angle from the hit position and the paddle speed all make Pong feel alive. None of them are physics; all are tuning.
- **History.** Pong (1972) was one of the first commercially successful video games - a ball, two paddles and a score. Its rules fit in this lesson because the game is genuinely that small.

## Testing

`make test` runs `tests/rules_test.c` against the real `rules.c`:

- the ball overlaps a paddle when close enough and not when far
- the bounce factor is 0 at the center, -1 at the top, +1 at the bottom
- walls flip velocity only when crossed while heading outward
- points go to the correct player when the ball exits either side

The direction-guard case (`moving away at a wall keeps the velocity`) is the one that catches a missing condition.

It also runs `tests/match_test.c` against the real `match.c`:

- with nobody at the left paddle for five minutes, the match ends at five points and names the AI
- the player can win too, and a new match has no winner
- a ball arriving at 200 pixels per second leaves the paddle at 210, and the bounce is reported
- both paddle directions stop at the edge of the field

## Common mistakes

- **Bouncing when moving away.** The ball sticks and jitters.
- **Not pushing the ball out.** Repeated bounces inside the paddle.
- **Comparing squared distance to the radius.** The radius must be squared too.
- **AI without a speed limit.** Unbeatable.
- **Forgetting to clamp paddles.** They leave the field.
- **Scoring before the ball fully exits.** Double points.
- **Not resetting the ball after a point.**
- **Showing "WIN" without stopping the game.** The score keeps climbing behind the message.
- **Variable dt with an uncapped ball speed.** Tunneling.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Miss the ball five times: the ball stops, the score stays at 5, and the screen says AI WINS.
- `R` during a match does nothing; after the match it starts a new one.
- Hit the ball with the edge of the paddle: it flies off steeply. Hit it with the middle: it stays nearly level.
- `cmp lessons/0x3B-small-2d-game/src/engine.c lessons/0x3C-engine-demo/src/engine.c`, run in the main folder, prints nothing: the files are the same.
- `make test` plays five minutes in an instant.

## Exercises

1. Add a ball speed cap and a swept collision test.
2. Add a pause key and a countdown before serving.
3. Make the AI imperfect with a reaction delay.
4. Add a second AI difficulty.
5. Add a particle trail behind the ball.
6. Add sound on paddle and wall hits with `0x09`.
7. Move the game to the fixed timestep of `0x0B`.
8. Record and replay a match from input events.

## Answers

1. Clamp `vel.x` to 900 in `hit_paddle`. For the sweep, test the line from the old to the new position against the paddle grown by the ball's radius. Without either, the ball needs more than 1,680 pixels per second to jump over a paddle: 28 pixels of paddle and ball in 1/60 s. That takes 46 hits in one rally.
2. Add `MODE_PAUSE` with two rows, and switch the "match" system off with `systems_set_active` in that mode. For the countdown keep a timer in `match_t` that `serve` sets to 1 second, and move only the paddles while it runs.
3. Store the last 12 positions of the ball in a ring and let the AI aim at the oldest one. At 60 frames per second it then sees 0.2 seconds into the past, and quick changes near its paddle beat it.
4. Turn `AI_SPEED` into a field of `match_t`: 200 for easy, 260 for normal, 340 for hard. Set it before `match_reset`, or make sure the reset keeps it.
5. Spawn one small particle at the ball's place in `effects_update` each frame, with no speed and a life of 0.3 seconds. About 18 are alive at a time, and the pool has 512.
6. Play a sound in `on_bounce`. Walls send no event yet: add `EV_WALL` and report it in `move_ball` when `wall_bounce` changed the sign of `vel.y`. Give it a lower tone.
7. Collect `dt` in `match_update` and call `match_step` with 1/60 s as often as it fits. The ball then moves the same distance in every step, on every computer.
8. This game uses no random numbers. Save the paddle direction of every fixed step in one byte: a match of two minutes has 7,200 of them. Feed them to `match_step` and the same match happens again.

## What you learned

- A second game reuses the same engine files unchanged; only rules, state and drawing are new.
- A finished match must stop its own simulation, and a guard decides when it is finished.
- Circle-rect collision is the closest-point test; paddle bounce is a normalized hit offset.
- Reflections must check the approach direction and correct penetration.
- An AI needs a speed limit to stay beatable.
- Rules modules make even a fast action game testable without a window.
- Game feel comes from small tunings - speed-up, deflection, paddle response - not from physics accuracy.

## Next

[Lesson 0x3D - Performance Pass](chapter-0x3D-performance-pass.md): profile it, then make it faster.
