# Lesson 0x91 - Three Enemy Types

> **Before you start:** [Lesson 0x90 - Enemy AI States](chapter-0x90-enemy-ai-states.md)
>
> **Goal:** one machine, three behaviors. Grunt, imp and demon share the same update shape but carry different stats - health, speed, sight, range, damage, cooldown and color. The stats table, the per-kind behavior and the damage difference are all tested. The demo puts one of each in the arena.
>
> **Files:** [`lessons/0x91-three-enemy-types/`](../lessons/0x91-three-enemy-types/)

Controls: `WASD` moves the player, `Space` hurts the nearest enemy, `R` resets, `Esc` exits.

By the end you will be able to explain data-driven enemies, why the stats live in a table, how one update function serves every kind, and why changing a number changes the feel without changing the code.

## What you need

- Lessons `0x8D` (enemy FSM) and `0x90` (AI states) finished
- `clang-format` for the format check

## One machine, many kinds

```c
typedef struct {
  float hp;         // Health.
  float speed;      // Chase speed.
  float sight;      // Sight radius.
  float range;      // Attack range.
  float damage;     // Damage per hit.
  float cooldown;   // Seconds between attacks.
  Color color;      // Tint.
} type_stats_t;
```

Every number that makes an enemy *feel* different lives in this struct. The code never says "grunt" or "demon" - it reads `stats.speed`, `stats.range`, `stats.damage`. The kind is an index into a table:

```c
const type_stats_t TYPE_STATS[TYPE_COUNT] = {
    {80.0f, 50.0f, 160.0f, 24.0f, 8.0f, 1.0f, DARKGREEN},   // grunt
    {30.0f, 110.0f, 220.0f, 180.0f, 4.0f, 0.4f, PURPLE},    // imp
    {150.0f, 70.0f, 120.0f, 30.0f, 15.0f, 1.2f, DARKBROWN}, // demon
};
```

- The grunt is the slowest. It has medium health and hits for 8 once a second.
- The imp is fast, fragile and attacks from far away, often: 4 damage every 0.4 seconds.
- The demon is the bruiser: the most health, the biggest hit (15), and the longest wait.

Damage per second makes them comparable: 8 / 1.0 = 8 for the grunt, 4 / 0.4 = 10 for the imp, and 15 / 1.2 = 12.5 for the demon.

Three rows, three personalities, no `if (kind == ...)` anywhere in the update.

## Copying the stats

```c
static void copy_stats(typed_t *t, type_kind_t kind) {
  t->kind = kind;
  t->stats = TYPE_STATS[kind];
  t->hp = t->stats.hp;
}

void typed_init(typed_t *t, type_kind_t kind, Vector2 pos) {
  t->pos = pos;
  t->vel = (Vector2){0};
  copy_stats(t, kind);
  t->timer = t->stats.cooldown;
  t->alive = true;
}
```

The stats are **copied** into the enemy at spawn. The table is read-only configuration; the enemy carries its own copy so it can be damaged, slowed or buffed without touching the table. That is the same separation as `weapon_t` carrying its own timings.

## One update for every kind

```c
static float decide(typed_t *t, Vector2 player, float dt) {
  if (!sees(t, player))
    return 0.0f;
  if (in_range(t, player))
    return strike(t);
  chase(t, player, dt);
  return 0.0f;
}

float typed_update(typed_t *t, Vector2 player, float dt) {
  if (!t->alive)
    return 0.0f;
  tick(t, dt);
  return decide(t, player, dt);
}
```

- `sees` uses `t->stats.sight`.
- `in_range` uses `t->stats.range`.
- `chase` uses `t->stats.speed`.
- `strike` uses `t->stats.cooldown` and `t->stats.damage`.

The function is the same for all three kinds; the numbers change the behavior. An imp chases from farther away and attacks from farther away because its sight and range are larger. A demon tanks hits because its hp is larger. None of that is code - it is the table.

## Strike

```c
static void tick(typed_t *t, float dt) {
  t->timer = fmaxf(0.0f, t->timer - dt);
}

static float strike(typed_t *t) {
  if (!ready(t))
    return 0.0f;
  t->timer = t->stats.cooldown;
  return t->stats.damage;
}
```

The timer says how long the enemy must still wait. `typed_update` counts it down in **every** update, before anything is decided, so the wait also passes while the enemy walks. If `strike` did the counting itself, behind its own "am I ready?" question, the timer would never move again after the first attack.

The answer of `strike` is the damage dealt, and `typed_update` hands it to the caller. Most updates return 0. The demo passes the number to `health_damage` from `0x8A`; the enemy does not need to know what health is.

The timer starts at one cooldown, so the first attack does not come in the same instant the player enters the range. In 10 seconds an imp attacks 24 or 25 times and a grunt 9 or 10 times.

## Damage

```c
void typed_hurt(typed_t *t, float amount) {
  t->hp -= amount;
  if (t->hp <= 0.0f) {
    t->hp = 0.0f;
    t->alive = false;
  }
}
```

The same shape as `0x8A`'s health, without armor - a simpler enemy. The `0x8A` version slots in when enemies get armor.

## The demo

The player starts in the middle, out of sight of all three: a green grunt at the upper left, a purple imp at the upper right, a brown demon at the bottom. Walk up to one and it comes for you. The top lines show the health of the enemies and yours. `Space` hurts the nearest one for 10. When your health is 0 everything stops until `R`.

## New words

| Word | Meaning |
| --- | --- |
| kind | which type an enemy is |
| stats table | read-only configuration per kind |
| data-driven | behavior comes from data, not code branches |
| copy | giving the enemy its own stats at spawn |
| tint | the color that distinguishes a kind |
| cooldown | seconds between attacks |
| bruiser | a slow, tough, hard-hitting enemy |
| ranged | attacks from far away |

## The code

```
src/
  main.c      <- entry point
  game.c      <- arena and HUD
  game.h
  types.c     <- the stats table and the update
  types.h
  health.c    <- health of the player, reused from 0x8A
  health.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  types_test.c <- init, kinds, chase, imp, demon, hurt, dead, cooldown,
                 repeats, first wait, no overshoot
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
// src/types.h
#ifndef TYPES_H
#define TYPES_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Kinds of enemy
 */
typedef enum {
  TYPE_GRUNT, // Slow, steady melee.
  TYPE_IMP,   // Fast, ranged.
  TYPE_DEMON, // Tough, hits hard.
  TYPE_COUNT, // Number of kinds.
} type_kind_t;

/**
 * @brief Stats for one kind
 */
typedef struct {
  float hp;       // Health.
  float speed;    // Chase speed.
  float sight;    // Sight radius.
  float range;    // Attack range.
  float damage;   // Damage per hit.
  float cooldown; // Seconds between attacks.
  Color color;    // Tint.
} type_stats_t;

/**
 * @brief An enemy with a kind
 */
typedef struct {
  Vector2 pos;        // Position.
  Vector2 vel;        // Velocity.
  type_kind_t kind;   // Which kind.
  type_stats_t stats; // Copied stats.
  float hp;           // Health left.
  float timer;        // Seconds until ready.
  bool alive;         // Still alive.
} typed_t;

/**
 * @brief Stats table for all kinds
 */
extern const type_stats_t TYPE_STATS[TYPE_COUNT];

/**
 * @brief Start an enemy of a kind
 *
 * @param t enemy
 * @param kind kind
 * @param pos position
 * @return none
 */
void typed_init(typed_t *t, type_kind_t kind, Vector2 pos);

/**
 * @brief Distance between two points
 *
 * @param a first
 * @param b second
 * @return distance
 */
float typed_dist(Vector2 a, Vector2 b);

/**
 * @brief Update the enemy against a player
 *
 * @param t enemy
 * @param player player position
 * @param dt seconds since the last update
 * @return damage dealt to the player in this update, 0 when none
 */
float typed_update(typed_t *t, Vector2 player, float dt);

/**
 * @brief Whether the enemy is dead
 *
 * @param t enemy
 * @return true at zero health
 */
bool typed_dead(const typed_t *t);

/**
 * @brief Damage the enemy
 *
 * @param t enemy
 * @param amount damage
 * @return none
 */
void typed_hurt(typed_t *t, float amount);

#endif // TYPES_H
```

```c
// src/types.c
#include "types.h"
#include "raymath.h"
#include <math.h>

// Stats table: hp, speed, sight, range, damage, cooldown, color.
const type_stats_t TYPE_STATS[TYPE_COUNT] = {
    {80.0f, 50.0f, 160.0f, 24.0f, 8.0f, 1.0f, DARKGREEN},
    {30.0f, 110.0f, 220.0f, 180.0f, 4.0f, 0.4f, PURPLE},
    {150.0f, 70.0f, 120.0f, 30.0f, 15.0f, 1.2f, DARKBROWN},
};

/**
 * @brief Give an enemy its own copy of a table row
 *
 * @param t enemy
 * @param kind which row
 * @return none
 */
static void copy_stats(typed_t *t, type_kind_t kind) {
  t->kind = kind;
  t->stats = TYPE_STATS[kind];
  t->hp = t->stats.hp;
}

void typed_init(typed_t *t, type_kind_t kind, Vector2 pos) {
  t->pos = pos;
  t->vel = (Vector2){0};
  copy_stats(t, kind);
  t->timer = t->stats.cooldown;
  t->alive = true;
}

float typed_dist(Vector2 a, Vector2 b) { return Vector2Distance(a, b); }

/**
 * @brief Move toward the player without passing it
 *
 * @param t enemy
 * @param player player position
 * @param dt seconds
 * @return none
 */
static void chase(typed_t *t, Vector2 player, float dt) {
  Vector2 d = Vector2Subtract(player, t->pos);
  float len = Vector2Length(d);
  if (len < 0.001f)
    return;
  t->vel = Vector2Scale(d, t->stats.speed / len);
  t->pos = Vector2MoveTowards(t->pos, player, t->stats.speed * dt);
}

/**
 * @brief Whether the player is in sight
 *
 * @param t enemy
 * @param player player position
 * @return true within sight
 */
static bool sees(const typed_t *t, Vector2 player) {
  return typed_dist(t->pos, player) <= t->stats.sight;
}

/**
 * @brief Whether the player is in attack range
 *
 * @param t enemy
 * @param player player position
 * @return true in range
 */
static bool in_range(const typed_t *t, Vector2 player) {
  return typed_dist(t->pos, player) <= t->stats.range;
}

/**
 * @brief Whether the enemy can fire this frame
 *
 * @param t enemy
 * @return true when the timer is up
 */
static bool ready(const typed_t *t) { return t->timer <= 0.0f; }

/**
 * @brief Count the cooldown down to zero
 *
 * @param t enemy
 * @param dt seconds
 * @return none
 */
static void tick(typed_t *t, float dt) {
  t->timer = fmaxf(0.0f, t->timer - dt);
}

/**
 * @brief Attack when the cooldown is over
 *
 * @param t enemy
 * @return damage dealt, 0 while cooling down
 */
static float strike(typed_t *t) {
  if (!ready(t))
    return 0.0f;
  t->timer = t->stats.cooldown;
  return t->stats.damage;
}

/**
 * @brief Strike in range, chase in sight, otherwise stand
 *
 * @param t enemy
 * @param player player position
 * @param dt seconds
 * @return damage dealt
 */
static float decide(typed_t *t, Vector2 player, float dt) {
  if (!sees(t, player))
    return 0.0f;
  if (in_range(t, player))
    return strike(t);
  chase(t, player, dt);
  return 0.0f;
}

float typed_update(typed_t *t, Vector2 player, float dt) {
  if (!t->alive)
    return 0.0f;
  tick(t, dt);
  return decide(t, player, dt);
}

void typed_hurt(typed_t *t, float amount) {
  t->hp -= amount;
  if (t->hp <= 0.0f) {
    t->hp = 0.0f;
    t->alive = false;
  }
}

bool typed_dead(const typed_t *t) { return !t->alive; }
```

```c
// src/game.c
#include "game.h"
#include "health.h"
#include "types.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Number of enemies.
#define N 3

// The enemies and the player.
static typed_t enemies[N];
static Vector2 player;
static health_t health;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Place one enemy of a kind
 *
 * @param i index
 * @param kind kind
 * @param pos position
 * @return none
 */
static void place(int i, type_kind_t kind, Vector2 pos) {
  typed_init(&enemies[i], kind, pos);
}

/**
 * @brief Place the player in the middle of three enemies
 *
 * @param none
 * @return none
 */
static void place_all(void) {
  player = (Vector2){400, 225};
  health_init(&health, 100.0f, 0.0f, 0.0f);
  place(0, TYPE_GRUNT, (Vector2){150, 120});
  place(1, TYPE_IMP, (Vector2){700, 120});
  place(2, TYPE_DEMON, (Vector2){400, 400});
}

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
 * @brief Distance from the player to an enemy
 *
 * @param i enemy index
 * @return pixels
 */
static float enemy_dist(int i) { return typed_dist(enemies[i].pos, player); }

/**
 * @brief The nearest living enemy
 *
 * @param none
 * @return index, -1 when all are dead
 */
static int find_nearest(void) {
  int best = -1;
  float best_d = 1e9f;
  for (int i = 0; i < N; ++i)
    if (enemies[i].alive && enemy_dist(i) < best_d)
      best = i, best_d = enemy_dist(i);
  return best;
}

/**
 * @brief Hurt the nearest living enemy
 *
 * @param none
 * @return none
 */
static void hurt_nearest(void) {
  int best = find_nearest();
  if (best >= 0)
    typed_hurt(&enemies[best], 10.0f);
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    hurt_nearest();
  if (IsKeyPressed(KEY_R))
    place_all();
}

/**
 * @brief Move the player and collect the damage of one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  if (health_dead(&health))
    return;
  move_player();
  for (int i = 0; i < N; ++i)
    health_damage(&health, typed_update(&enemies[i], player, TICK_DT));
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
 * @brief Color of an enemy by kind
 *
 * @param k kind
 * @return color
 */
static Color kind_color(type_kind_t k) { return TYPE_STATS[k].color; }

/**
 * @brief Draw one enemy
 *
 * @param i index
 * @return none
 */
static void draw_enemy(int i) {
  if (!enemies[i].alive)
    return;
  Color c = kind_color(enemies[i].kind);
  DrawCircleV(enemies[i].pos, 12.0f, c);
  DrawCircleLines((int)enemies[i].pos.x, (int)enemies[i].pos.y,
                  (int)enemies[i].stats.sight, LIGHTGRAY);
}

/**
 * @brief Draw the enemies
 *
 * @param none
 * @return none
 */
static void draw_enemies(void) {
  for (int i = 0; i < N; ++i)
    draw_enemy(i);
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
 * @brief Draw the enemy health line
 *
 * @param none
 * @return none
 */
static void draw_enemy_hp(void) {
  DrawText(TextFormat("grunt hp %.0f  imp hp %.0f  demon hp %.0f",
                      enemies[0].hp, enemies[1].hp, enemies[2].hp),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *end = health_dead(&health) ? "  dead, press R" : "";
  draw_enemy_hp();
  DrawText("WASD move  Space: hurt nearest  R: reset  Esc quit", 10, 30, 16,
           GRAY);
  DrawText(TextFormat("your hp %.0f%s", health.hp, end), 10, 50, 16, MAROON);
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
  draw_player();
  draw_enemies();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x91: Three Types");
  place_all();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x91-three-enemy-types
make run
```

Three enemies: a green grunt, a purple imp and a brown demon, each with different speed and range. Walk toward one and watch it chase. Stay in range and your health falls by its damage, at its rhythm. `Space` hurts the nearest one.

## Line by line

### `type_stats_t`

Every number that distinguishes a kind.

### `TYPE_STATS`

The three rows. Read them as a spreadsheet of personalities.

### `typed_t`

Position, velocity, kind, copied stats, health, timer, alive flag.

### `typed_init`

Compound literal plus `copy_stats`.

### `copy_stats`

Kind and stats and health.

### `typed_dist`

`Vector2Distance`.

### `chase`

Aim at the player and move by `stats.speed`, without passing the player.

### `sees` and `in_range`

The two radii from `stats`.

### `ready` and `tick`

Is the wait over, and count it down.

### `strike`

When ready, start the next wait and return the damage; otherwise return 0.

### `decide`

Nothing out of sight, a strike in range, a step otherwise.

### `typed_update`

A dead enemy does nothing. Otherwise tick, then decide.

### `typed_hurt` and `typed_dead`

Damage and death.

### The demo

`place` and `place_all` spawn the three, `find_nearest` and `hurt_nearest` target the closest, `tick` adds the damage of all three to the player's `health_t`, `kind_color` reads the table, and the HUD prints the health.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Data-driven design.** New enemy kinds are new rows, not new code - the table is the design document.
- **Copying versus referencing.** The enemy copies its stats so buffs and damage do not mutate the table. A variant that references the table saves memory but needs care.
- **Balance.** The table is where difficulty lives; tuning is editing numbers, not code.
- **Animation.** The kind's color and stats can drive the sprite and the animation tag.
- **Loot.** Different kinds drop different pickups - a table column.
- **Projectiles.** An imp that shoots is `0x89`'s projectile spawned from `strike`.
- **Pathfinding.** The chase uses straight-line movement; `0x8E`'s BFS gives wall-aware pursuit.
- **Bosses.** A boss is a kind with more states and bigger numbers - or a separate machine.

## Testing

`make test` runs `tests/types_test.c` against the real `types.c`:

- init copies the stats for a kind
- the three kinds differ in health, speed and damage
- a grunt chases a visible player
- an imp has long range and a fast cooldown
- a demon is slow and tough
- damage reduces health and kills at zero
- a dead enemy does not move
- an attack sets the cooldown
- in 10 seconds an imp attacks 23 to 25 times and a grunt 9 or 10 times
- the first attack waits one cooldown and returns the damage of the kind
- a long step stops at the player

The kinds test is the core: it pins the table's ordering, so swapping two rows breaks it loudly.

## Common mistakes

- **Hard-coding stats in the update.** The table is the point.
- **Referencing the table instead of copying.** A buff mutates every enemy of that kind.
- **Forgetting to copy `hp` from stats.** The enemy starts at zero.
- **Using `==` on kinds in the update.** The function must be kind-agnostic.
- **No guard in `chase`.** The enemy sits on the player.
- **Damage without the death check.** The enemy keeps acting at zero health.
- **Cooldown starting at zero.** The first attack is instant.
- **Counting the cooldown only when ready.** It never reaches zero again, and every enemy attacks once in its life.
- **Color hard-coded.** The table's color is the tint.

## Checkpoint

Before moving on, check that you can say yes to each line:

- At the start nobody moves.
- The imp hurts you from far away, in many small steps.
- The demon hurts you only up close, in large steps.
- `R` restores your health, your place and all three enemies.

## Exercises

1. Add a fourth kind: a healer that buffs others.
2. Make the imp shoot a projectile from `0x89`.
3. Add a per-kind loot drop.
4. Add armor to the demon using `0x8A`.
5. Make the grunt call for help when hurt.
6. Load the stats table from a file.
7. Add a boss with more states and bigger numbers.
8. Tune the table for difficulty and measure the time to kill.

## Answers

1. Add a row and a `heal` column. In the game loop, a healer near a hurt enemy adds `heal * dt` to its `hp`, up to `stats.hp`.
2. When `typed_update` of an imp returns more than 0, launch a projectile toward the player instead of applying the damage at once.
3. Add a `pick_kind_t loot` column and place that pickup when `typed_dead` becomes true.
4. Give `typed_t` a `health_t` and call `health_damage` in `typed_hurt`. The table gets an `armor` column.
5. In `typed_hurt`, raise `stats.sight` of every grunt nearby for a few seconds. Each has its own copy, so the table stays as it is.
6. Read one line per kind with `sscanf`, and refuse the file when a number is missing or below 0. `0xB0` begins this work.
7. `0x92` is the answer: a table with one row per phase.
8. With 10 damage per press, the grunt needs 8 presses, the imp 3 and the demon 15.

## What you learned

- Data-driven enemies: one update, many kinds, all from a table.
- Copying stats at spawn keeps the table read-only.
- Stats determine behavior: speed, range, damage, cooldown.
- Changing a number changes the feel without changing code.
- The same shape as weapons - data drives the machine.
- Tests pin the table's ordering and each kind's identity.

## Next

[Lesson 0x92 - Boss Fight](chapter-0x92-boss-fight.md): one enemy, many phases - the boss with a phase machine and telegraphed attacks.
