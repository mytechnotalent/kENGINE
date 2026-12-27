# Lesson 0x97 - Gameplay Milestone

> **Before you start:** [Lesson 0x96 - Difficulty Settings](chapter-0x96-difficulty-settings.md)
>
> **Goal:** one playable game out of the last thirteen lessons. Health, enemies, boss, HUD, screens, lives and difficulty are finished modules; this lesson connects them. You pick a difficulty, clear three enemies, wake the boss, and win or run out of lives.
>
> **Files:** [`lessons/0x97-gameplay-milestone/`](../lessons/0x97-gameplay-milestone/)

Controls: `Left`/`Right` difficulty and `Enter` play on the title; `WASD` move, `Space` fire, `Enter` back to the title at the end, `Esc` quit.

By the end you will be able to explain how one struct can own a whole run, why a milestone should call old modules instead of copying their rules, what happens in which order during one frame, and how a test can play the game without a window.

## What you need

- Lessons `0x8A` and `0x91` through `0x96` finished
- `clang-format` for the format check

## Parts and glue

Think of a bicycle workshop. Wheels, brakes and chain are already built and tested. Today nobody makes a wheel; today someone bolts the parts to a frame. The frame is a struct:

```c
typedef struct {
  Vector2 player;           // Player center.
  health_t health;          // Health and armor, from 0x8A.
  life_t life;              // Lives and the game-over flag, from 0x95.
  difficulty_t diff;        // Difficulty of this run, from 0x96.
  int ammo;                 // Shells.
  int score;                // Points.
  typed_t enemies[ENEMIES]; // Grunt, imp and demon, from 0x91.
  boss_t boss;              // The boss, from 0x92.
  bool boss_awake;          // The boss has joined the fight.
  Vector2 items[ITEMS];     // Medkit, armor and crate positions.
  bool item_taken[ITEMS];   // Pickups already used.
  bool won;                 // The boss is dead.
} gamestate_t;
```

Four members are structs from other lessons. This file does not know how armor absorbs damage. It calls `health_damage` and lets `0x8A` answer. If a bug in the armor rule is fixed there, the game is fixed too. Code that connects modules without repeating their rules is called **glue**.

## The arena

The world is the window: 800 by 450 pixels, seen from above.

```
        (400,60) crate                     (600,120) grunt
  (200,120) medkit
(100,225) player        (400,225) demon             (700,225) boss, asleep
  (200,330) armor
                                           (600,330) imp
```

The boss is gray and harmless until the other three are dead. Then `boss_awake` becomes true, it turns maroon and attacks.

## Difficulty reaches every number

`0x96` made a table of multipliers. Here they are used. An enemy starts with the numbers from `0x91`, then three of them are multiplied:

```c
static void place_enemy(gamestate_t *g, int i) {
  typed_t *e = &g->enemies[i];
  typed_init(e, (type_kind_t)i, ENEMY_HOME[i]);
  e->hp *= scale(g)->enemy_hp;
  e->stats.speed *= scale(g)->enemy_speed;
  e->stats.damage *= scale(g)->enemy_damage;
}
```

One shell does 25 damage. That gives the number of shells a perfect run needs:

| Target | Easy (x0.6) | Normal (x1.0) | Hard (x1.4) |
| --- | --- | --- | --- |
| grunt, 80 hp | 48 hp, 2 shells | 80 hp, 4 shells | 112 hp, 5 shells |
| imp, 30 hp | 18 hp, 1 shell | 30 hp, 2 shells | 42 hp, 2 shells |
| demon, 150 hp | 90 hp, 4 shells | 150 hp, 6 shells | 210 hp, 9 shells |
| boss, 200 hp | 120 hp, 5 shells | 200 hp, 8 shells | 280 hp, 12 shells |
| **total** | **12** | **20** | **28** |

A run starts with 30 shells, so even hard can be won without the crate. That is not luck: the test `test_win` checks these three totals. If somebody later changes the grunt to 200 hp, the test fails and points at the balance.

## Who gets hit

`gamestate_fire` picks the nearest living enemy within 200 pixels, called `REACH`. If nobody is in reach, the shot is refused and no shell is spent. The awake boss is only a target when no other enemy is in reach.

## Dying is not starting over

When health reaches 0 the player loses a life. What should come back?

| | after losing a life | after a restart |
| --- | --- | --- |
| health and armor | full | full |
| positions | home | home |
| dead enemies | stay dead | alive again |
| score, shells, used pickups | kept | reset |
| lives | one fewer | full |

So there are two functions: `revive` for a lost life, `gamestate_restart` for a new run. An earlier draft of this game used one function for both, and dying gave back every enemy and took all points: three lives were three separate games.

## The order of one frame

```c
void gamestate_update(gamestate_t *g, float dt) {
  if (!running(g))
    return;
  update_items(g);
  update_enemies(g, dt);
  boss_step(g, dt);
  handle_death(g);
}
```

Pickups come first, so a medkit touched in the same frame as a hit can still save you. Death comes last, so every hit of this frame is already counted when it is checked.

## New words

| Word | Meaning |
| --- | --- |
| milestone | a lesson that joins earlier work into something playable |
| glue | code that connects modules without repeating their rules |
| run | one game from the first step to victory or defeat |
| reach | the longest distance a shot can cover |
| asleep | present in the world but not acting yet |
| revive | bring the player back and keep the progress |
| dps | damage per second |
| balance | choosing numbers so the game is neither trivial nor impossible |

## The code

```
src/
  main.c        <- entry point
  game.c        <- screens, keys and the loop
  game.h
  gamestate.c   <- the run: all rules that connect the modules
  gamestate.h
  scene.c       <- draws a run
  scene.h
  boss, diff, health, hud, life, screen, types (.c and .h) <- earlier lessons
tests/
  gamestate_test.c <- plays whole runs without a window
```

These files are copied without a change from earlier lessons, where every line is explained. Only the names are listed here:

| Files | From |
| --- | --- |
| `src/health.h`, `src/health.c` | `0x8A`: health, armor, damage |
| `src/types.h`, `src/types.c` | `0x91`: grunt, imp and demon |
| `src/boss.h`, `src/boss.c` | `0x92`: the boss and its phases |
| `src/hud.h`, `src/hud.c` | `0x93`: bars and tint |
| `src/life.h`, `src/life.c` | `0x95`: lives |
| `src/diff.h`, `src/diff.c` | `0x96`: difficulty table |
| `src/screen.h`, `src/screen.c` | `0x94`: the screen stack |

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
// src/gamestate.h
#ifndef GAMESTATE_H
#define GAMESTATE_H

#include "boss.h"
#include "diff.h"
#include "health.h"
#include "life.h"
#include "raylib.h"
#include "types.h"
#include <stdbool.h>

// One enemy of each kind, and one pickup of each kind.
#define ENEMIES 3
#define ITEMS 3
// Size of the arena in pixels.
#define WORLD_W 800.0f
#define WORLD_H 450.0f
// Shells at the start of a run and the most the player can carry.
#define AMMO_START 30
#define AMMO_MAX 60

/**
 * @brief Everything that belongs to one run
 */
typedef struct {
  Vector2 player;           // Player center.
  health_t health;          // Health and armor, from 0x8A.
  life_t life;              // Lives and the game-over flag, from 0x95.
  difficulty_t diff;        // Difficulty of this run, from 0x96.
  int ammo;                 // Shells.
  int score;                // Points.
  typed_t enemies[ENEMIES]; // Grunt, imp and demon, from 0x91.
  boss_t boss;              // The boss, from 0x92.
  bool boss_awake;          // The boss has joined the fight.
  Vector2 items[ITEMS];     // Medkit, armor and crate positions.
  bool item_taken[ITEMS];   // Pickups already used.
  bool won;                 // The boss is dead.
} gamestate_t;

/**
 * @brief Start a fresh run
 *
 * @param g state
 * @param level difficulty
 * @return none
 */
void gamestate_init(gamestate_t *g, diff_t level);

/**
 * @brief Start again at the same difficulty
 *
 * @param g state
 * @return none
 */
void gamestate_restart(gamestate_t *g);

/**
 * @brief Walk, staying inside the arena
 *
 * @param g state
 * @param dir wanted direction, any length
 * @param dt seconds
 * @return none
 */
void gamestate_move(gamestate_t *g, Vector2 dir, float dt);

/**
 * @brief Fire one shell at the nearest living target in reach
 *
 * @param g state
 * @return true when a shell was spent
 */
bool gamestate_fire(gamestate_t *g);

/**
 * @brief Advance pickups, enemies, the boss and death
 *
 * @param g state
 * @param dt seconds
 * @return none
 */
void gamestate_update(gamestate_t *g, float dt);

/**
 * @brief Whether the run has ended
 *
 * @param g state
 * @return true when won or out of lives
 */
bool gamestate_over(const gamestate_t *g);

#endif // GAMESTATE_H
```

```c
// src/gamestate.c
#include "gamestate.h"
#include "raymath.h"

// Player speed in pixels per second.
#define SPEED 200.0f
// Damage of one shell and how far it reaches in pixels.
#define HIT 25.0f
#define REACH 200.0f
// Pickup radius in pixels and what the pickups give.
#define TOUCH 14.0f
#define MED 20.0f
#define PLATES 25.0f
#define MED_SHELLS 4
#define CRATE_SHELLS 12
// Boss health, melee range in pixels and damage per second.
#define BOSS_HP 200.0f
#define BOSS_RANGE 40.0f
#define BOSS_DPS 20.0f
// Points for a kill.
#define KILL_POINTS 100
#define BOSS_POINTS 500

// Where everything starts.
static const Vector2 PLAYER_HOME = {100, 225};
static const Vector2 BOSS_HOME = {700, 225};
static const Vector2 ENEMY_HOME[ENEMIES] = {{600, 120}, {600, 330}, {400, 225}};
static const Vector2 ITEM_HOME[ITEMS] = {{200, 120}, {200, 330}, {400, 60}};

/**
 * @brief Multipliers for this run
 *
 * @param g state
 * @return stats row
 */
static const diff_stats_t *scale(const gamestate_t *g) {
  return diff_stats(&g->diff);
}

/**
 * @brief Place one enemy, scaled by the difficulty
 *
 * @param g state
 * @param i index, also the kind
 * @return none
 */
static void place_enemy(gamestate_t *g, int i) {
  typed_t *e = &g->enemies[i];
  typed_init(e, (type_kind_t)i, ENEMY_HOME[i]);
  e->hp *= scale(g)->enemy_hp;
  e->stats.speed *= scale(g)->enemy_speed;
  e->stats.damage *= scale(g)->enemy_damage;
}

/**
 * @brief Place the enemies, the boss and the pickups
 *
 * @param g state
 * @return none
 */
static void place_all(gamestate_t *g) {
  for (int i = 0; i < ENEMIES; ++i)
    place_enemy(g, i);
  for (int i = 0; i < ITEMS; ++i)
    g->items[i] = ITEM_HOME[i];
  boss_init(&g->boss, BOSS_HOME, BOSS_HP * scale(g)->enemy_hp);
}

/**
 * @brief Put the player back at the start with full health
 *
 * @param g state
 * @return none
 */
static void reset_player(gamestate_t *g) {
  g->player = PLAYER_HOME;
  health_init(&g->health, 100.0f, 50.0f, 0.5f);
}

void gamestate_init(gamestate_t *g, diff_t level) {
  *g = (gamestate_t){0};
  diff_set(&g->diff, level);
  life_init(&g->life, scale(g)->lives);
  g->ammo = AMMO_START;
  reset_player(g);
  place_all(g);
}

void gamestate_restart(gamestate_t *g) {
  gamestate_init(g, diff_level(&g->diff));
}

bool gamestate_over(const gamestate_t *g) {
  return g->won || life_over(&g->life);
}

/**
 * @brief Whether the run accepts moves, shots and time
 *
 * @param g state
 * @return true while it is being played
 */
static bool running(const gamestate_t *g) { return !gamestate_over(g); }

void gamestate_move(gamestate_t *g, Vector2 dir, float dt) {
  if (!running(g))
    return;
  Vector2 step = Vector2Scale(Vector2Normalize(dir), SPEED * dt);
  g->player.x = Clamp(g->player.x + step.x, 0.0f, WORLD_W);
  g->player.y = Clamp(g->player.y + step.y, 0.0f, WORLD_H);
}

/**
 * @brief Whether an enemy is alive and closer than the best so far
 *
 * @param g state
 * @param i index
 * @param best_d best distance so far
 * @return true when it is the better target
 */
static bool closer(const gamestate_t *g, int i, float best_d) {
  const typed_t *e = &g->enemies[i];
  return !typed_dead(e) && typed_dist(e->pos, g->player) <= best_d;
}

/**
 * @brief Index of the nearest living enemy in reach
 *
 * @param g state
 * @return index, or -1 when none is close enough
 */
static int nearest(const gamestate_t *g) {
  int best = -1;
  float best_d = REACH;
  for (int i = 0; i < ENEMIES; ++i)
    if (closer(g, i, best_d))
      best = i, best_d = typed_dist(g->enemies[i].pos, g->player);
  return best;
}

/**
 * @brief Wake the boss once every enemy is dead
 *
 * @param g state
 * @return none
 */
static void wake_boss(gamestate_t *g) {
  g->boss_awake = true;
  for (int i = 0; i < ENEMIES; ++i)
    if (!typed_dead(&g->enemies[i]))
      g->boss_awake = false;
}

/**
 * @brief Spend a shell on an enemy
 *
 * @param g state
 * @param i index
 * @return true
 */
static bool shoot_enemy(gamestate_t *g, int i) {
  g->ammo--;
  typed_hurt(&g->enemies[i], HIT);
  if (typed_dead(&g->enemies[i]))
    g->score += KILL_POINTS, wake_boss(g);
  return true;
}

/**
 * @brief Whether the boss can be hit
 *
 * @param g state
 * @return true when awake and in reach
 */
static bool boss_in_reach(const gamestate_t *g) {
  return g->boss_awake && boss_dist(g->boss.pos, g->player) <= REACH;
}

/**
 * @brief Spend a shell on the boss
 *
 * @param g state
 * @return true
 */
static bool shoot_boss(gamestate_t *g) {
  g->ammo--;
  boss_hurt(&g->boss, HIT);
  if (boss_dead(&g->boss))
    g->score += BOSS_POINTS, g->won = true;
  return true;
}

bool gamestate_fire(gamestate_t *g) {
  if (!running(g) || g->ammo <= 0)
    return false;
  int i = nearest(g);
  if (i >= 0)
    return shoot_enemy(g, i);
  return boss_in_reach(g) && shoot_boss(g);
}

/**
 * @brief Add shells, scaled by the difficulty and capped
 *
 * @param g state
 * @param shells amount on normal
 * @return none
 */
static void add_ammo(gamestate_t *g, int shells) {
  g->ammo += (int)((float)shells * scale(g)->ammo + 0.5f);
  if (g->ammo > AMMO_MAX)
    g->ammo = AMMO_MAX;
}

/**
 * @brief Apply one pickup
 *
 * @param g state
 * @param i 0 medkit, 1 armor, 2 crate
 * @return none
 */
static void apply_item(gamestate_t *g, int i) {
  if (i == 0)
    health_heal(&g->health, MED), add_ammo(g, MED_SHELLS);
  else if (i == 1)
    health_add_armor(&g->health, PLATES);
  else
    add_ammo(g, CRATE_SHELLS);
}

/**
 * @brief Collect every pickup the player touches, once each
 *
 * @param g state
 * @return none
 */
static void update_items(gamestate_t *g) {
  for (int i = 0; i < ITEMS; ++i)
    if (!g->item_taken[i] && Vector2Distance(g->player, g->items[i]) <= TOUCH) {
      apply_item(g, i);
      g->item_taken[i] = true;
    }
}

/**
 * @brief Hurt the player at a steady rate, armor first
 *
 * @param g state
 * @param dps damage per second
 * @param dt seconds
 * @return none
 */
static void hurt(gamestate_t *g, float dps, float dt) {
  health_damage(&g->health, dps * dt / scale(g)->player_hp);
}

/**
 * @brief Advance one enemy
 *
 * @param g state
 * @param e enemy
 * @param dt seconds
 * @return none
 */
static void enemy_step(gamestate_t *g, typed_t *e, float dt) {
  if (typed_dead(e))
    return;
  typed_update(e, g->player, dt);
  if (typed_dist(e->pos, g->player) <= e->stats.range)
    hurt(g, e->stats.damage / e->stats.cooldown, dt);
}

/**
 * @brief Advance every enemy
 *
 * @param g state
 * @param dt seconds
 * @return none
 */
static void update_enemies(gamestate_t *g, float dt) {
  for (int i = 0; i < ENEMIES; ++i)
    enemy_step(g, &g->enemies[i], dt);
}

/**
 * @brief Advance the boss once it is awake
 *
 * @param g state
 * @param dt seconds
 * @return none
 */
static void boss_step(gamestate_t *g, float dt) {
  if (!g->boss_awake)
    return;
  boss_update(&g->boss, g->player, dt * scale(g)->enemy_speed);
  if (boss_dist(g->boss.pos, g->player) <= BOSS_RANGE)
    hurt(g, BOSS_DPS * scale(g)->enemy_damage, dt);
}

/**
 * @brief Put the player and every survivor back at their starting places
 *
 * @param g state
 * @return none
 */
static void revive(gamestate_t *g) {
  reset_player(g);
  g->boss.pos = BOSS_HOME;
  for (int i = 0; i < ENEMIES; ++i)
    g->enemies[i].pos = ENEMY_HOME[i];
}

/**
 * @brief Spend a life when health runs out
 *
 * @param g state
 * @return none
 */
static void handle_death(gamestate_t *g) {
  if (!health_dead(&g->health))
    return;
  life_lose(&g->life);
  if (!life_over(&g->life))
    revive(g);
}

void gamestate_update(gamestate_t *g, float dt) {
  if (!running(g))
    return;
  update_items(g);
  update_enemies(g, dt);
  boss_step(g, dt);
  handle_death(g);
}
```

```c
// src/scene.h
#ifndef SCENE_H
#define SCENE_H

#include "gamestate.h"

/**
 * @brief Draw a run: world, pickups, enemies, player and HUD
 *
 * @param g state
 * @return none
 */
void scene_draw(const gamestate_t *g);

#endif // SCENE_H
```

```c
// src/scene.c
#include "scene.h"
#include "hud.h"

// Half the side of a pickup square in pixels.
#define ITEM_HALF 8

/**
 * @brief Draw one pickup as a square
 *
 * @param p center
 * @param c color
 * @return none
 */
static void draw_item(Vector2 p, Color c) {
  DrawRectangle((int)p.x - ITEM_HALF, (int)p.y - ITEM_HALF, 2 * ITEM_HALF,
                2 * ITEM_HALF, c);
}

/**
 * @brief Draw the pickups that are left
 *
 * @param g state
 * @return none
 */
static void draw_items(const gamestate_t *g) {
  static const Color COLORS[ITEMS] = {MAROON, DARKBLUE, GOLD};
  for (int i = 0; i < ITEMS; ++i)
    if (!g->item_taken[i])
      draw_item(g->items[i], COLORS[i]);
}

/**
 * @brief Draw one enemy, red when one more shell kills it
 *
 * @param e enemy
 * @return none
 */
static void draw_enemy(const typed_t *e) {
  if (!typed_dead(e))
    DrawCircleV(e->pos, 12.0f, e->hp <= 25.0f ? RED : e->stats.color);
}

/**
 * @brief Draw the boss: gray asleep, maroon awake, ringed before an attack
 *
 * @param g state
 * @return none
 */
static void draw_boss(const gamestate_t *g) {
  if (boss_dead(&g->boss))
    return;
  DrawCircleV(g->boss.pos, 24.0f, g->boss_awake ? MAROON : GRAY);
  if (g->boss_awake && boss_telegraph(&g->boss))
    DrawCircleLines((int)g->boss.pos.x, (int)g->boss.pos.y, 30.0f, ORANGE);
}

/**
 * @brief Draw the score, the lives and the difficulty
 *
 * @param g state
 * @return none
 */
static void draw_score(const gamestate_t *g) {
  const char *level = diff_name(diff_level(&g->diff));
  DrawText(TextFormat("score %d   lives %d   %s", g->score,
                      life_count(&g->life), level),
           10, 10, 16, MAROON);
}

/**
 * @brief Draw the status bar and the score line
 *
 * @param g state
 * @return none
 */
static void draw_hud(const gamestate_t *g) {
  status_t s = {g->health.hp, g->health.armor, g->ammo, AMMO_MAX};
  hud_status(&s, 10, (int)WORLD_H - HUD_HH - 10);
  draw_score(g);
}

/**
 * @brief Draw every actor
 *
 * @param g state
 * @return none
 */
static void draw_actors(const gamestate_t *g) {
  for (int i = 0; i < ENEMIES; ++i)
    draw_enemy(&g->enemies[i]);
  draw_boss(g);
  DrawRectangle((int)g->player.x - 6, (int)g->player.y - 6, 12, 12, DARKBLUE);
}

void scene_draw(const gamestate_t *g) {
  ClearBackground(hud_shade(RAYWHITE, hud_health_tint(g->health.hp)));
  draw_items(g);
  draw_actors(g);
  draw_hud(g);
}
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include "scene.h"
#include "screen.h"

// The run being played.
static gamestate_t g;
// Which screen is showing, from 0x94.
static screens_t screens;
// Difficulty picked on the title screen.
static difficulty_t choice;

/**
 * @brief Read the movement keys
 *
 * @param none
 * @return direction, -1 to 1 per axis
 */
static Vector2 read_dir(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Start a run at the chosen difficulty
 *
 * @param none
 * @return none
 */
static void start_run(void) {
  gamestate_init(&g, diff_level(&choice));
  screen_replace(&screens, SCREEN_PLAY);
}

/**
 * @brief Move the difficulty choice, wrapping at both ends
 *
 * @param step 1 for the next level, DIFF_COUNT - 1 for the previous
 * @return none
 */
static void choose(int step) {
  int level = ((int)diff_level(&choice) + step) % DIFF_COUNT;
  diff_set(&choice, (diff_t)level);
}

/**
 * @brief Choose a difficulty and start a run
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  if (IsKeyPressed(KEY_RIGHT))
    choose(1);
  if (IsKeyPressed(KEY_LEFT))
    choose(DIFF_COUNT - 1);
  if (IsKeyPressed(KEY_ENTER))
    start_run();
}

/**
 * @brief Play one frame and leave when the run ends
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  gamestate_move(&g, read_dir(), GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    gamestate_fire(&g);
  gamestate_update(&g, GetFrameTime());
  if (gamestate_over(&g))
    screen_replace(&screens, SCREEN_GAMEOVER);
}

/**
 * @brief Go back to the title screen
 *
 * @param none
 * @return none
 */
static void update_gameover(void) {
  if (IsKeyPressed(KEY_ENTER))
    screen_home(&screens);
}

/**
 * @brief Update only the screen on top
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (screen_top(&screens) == SCREEN_TITLE)
    update_title();
  else if (screen_top(&screens) == SCREEN_PLAY)
    update_play();
  else
    update_gameover();
}

/**
 * @brief Draw the title screen with the chosen difficulty
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  DrawText("kENGINE", 300, 120, 48, MAROON);
  DrawText(TextFormat("< %s >", diff_name(diff_level(&choice))), 345, 200, 24,
           DARKBLUE);
  DrawText("Left/Right difficulty   Enter play   Esc quit", 210, 260, 18, GRAY);
}

/**
 * @brief Draw how the run ended
 *
 * @param none
 * @return none
 */
static void draw_gameover(void) {
  DrawText(g.won ? "YOU WON" : "GAME OVER", 280, 160, 48, MAROON);
  DrawText("Enter: title", 340, 230, 20, DARKGRAY);
}

/**
 * @brief Draw the screen on top
 *
 * @param none
 * @return none
 */
static void draw_top(void) {
  if (screen_top(&screens) == SCREEN_TITLE)
    draw_title();
  else
    scene_draw(&g);
  if (screen_top(&screens) == SCREEN_GAMEOVER)
    draw_gameover();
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
  draw_top();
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
 * @brief Show the title screen with normal selected
 *
 * @param none
 * @return none
 */
static void setup(void) {
  screen_init(&screens);
  diff_init(&choice);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x97: Gameplay");
  setup();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x97-gameplay-milestone
make run
```

Choose a difficulty with `Left` and `Right`, press `Enter`, and walk toward the demon in the middle. Stay about 190 pixels away: your shots reach 200. When all three enemies are gone, the gray circle on the right turns maroon. That is the boss.

## Line by line

### `scale`

```c
static const diff_stats_t *scale(const gamestate_t *g) {
  return diff_stats(&g->diff);
}
```

Returns the row of the difficulty table for this run. Every other function writes `scale(g)->enemy_hp` and never asks "is this hard?".

### `place_enemy` and `place_all`

The loop counter is also the kind: enemy 0 is a grunt, 1 an imp, 2 a demon, because the enum in `0x91` has that order. `typed_init` fills in the normal numbers and three lines scale them. `place_all` does this for all three, puts the pickups down and creates the boss with `200 * enemy_hp` health.

### `reset_player`

Back to the start position with 100 health, 50 armor and an absorb share of 0.5: armor takes half of each hit.

### `gamestate_init` and `gamestate_restart`

`*g = (gamestate_t){0}` sets every member to zero or false first, so no value from an old run can survive. The difficulty comes next, because the lives and the enemies depend on it. `gamestate_restart` reads the old difficulty and calls `gamestate_init` with it: a new run at the same level.

### `gamestate_over` and `running`

A run is over when it is won or when `life_over` says so. `running` is the opposite. Move, fire and update all start with this question, so a finished run cannot change any more. Without it you could keep shooting at the game-over screen and your score would grow.

### `gamestate_move`

`Vector2Normalize` makes the direction one pixel long. Pressing `D` and `S` together gives (1, 1), which is 1.41 long; normalized it is (0.71, 0.71). At 200 pixels per second for half a second the player moves 70.7 pixels on each axis, 100 pixels in total, the same as walking straight. `Clamp` keeps the player in the arena.

### `closer` and `nearest`

`nearest` starts with "nobody" (-1) and a best distance of 200. Each living enemy that is closer replaces the best one. If no enemy is within 200 pixels, the answer stays -1.

### `shoot_enemy`, `shoot_boss` and `gamestate_fire`

Each hit costs one shell and calls `typed_hurt` or `boss_hurt`. A kill is worth 100 points, the boss 500, so a full run scores `3 * 100 + 500 = 800`. `gamestate_fire` returns whether a shot was fired; a caller can use that to play a sound.

### `wake_boss`

Sets the flag to true and takes it back if any enemy is still alive. It runs after each kill.

### `add_ammo`, `apply_item` and `update_items`

The crate holds 12 shells. On hard the ammo multiplier is 0.7: `12 * 0.7 = 8.4`, plus 0.5 is 8.9, and the cast to `int` cuts that to 8. Adding 0.5 before the cast rounds to the nearest whole number. A pickup works when the player is within 14 pixels, and `item_taken` makes sure it works once.

### `hurt`

```c
health_damage(&g->health, dps * dt / scale(g)->player_hp);
```

Damage is given per second and multiplied by the length of the frame, so 30 or 120 frames per second hurt the same. Dividing by `player_hp` makes the player tougher on easy (divide by 1.2) and weaker on hard (divide by 0.8) while the bar still runs from 0 to 100.

### `enemy_step` and `boss_step`

`typed_update` and `boss_update` move the actor; that logic lives in the older lessons. The glue only checks the distance and calls `hurt`. An enemy with 15 damage and a cooldown of 1.2 seconds does `15 / 1.2 = 12.5` damage per second. Armor takes half, so one second next to the demon costs 6.25 health and 6.25 armor.

### `handle_death` and `revive`

At 0 health one life is lost. If lives remain, the player is healed and everyone goes home, so you do not wake up with a demon on top of you.

### `scene.c`

`scene_draw` takes a `const gamestate_t *`: it may look and not touch. It clears the background with the tint from `0x93`, then draws pickups, actors and the HUD, in that order, so the HUD is on top.

### `game.c`

Three screens of the `0x94` stack are used: title, play and game over. `update_title` changes `choice`; `start_run` starts a run with it. `choose(DIFF_COUNT - 1)` steps back by adding 2 modulo 3, which avoids a negative number. `update_play` moves, fires, updates, and changes the screen when the run is over.

## Under the hood

- **Copies, not pointers.** `health_t`, `life_t` and `boss_t` lie inside `gamestate_t` itself. The whole run is one block of memory: copy it with `=` and you have a second, independent run.
- **No window in the rules.** `gamestate.c` never reads a key. The direction comes in as a parameter, which is why the test can play.
- **Damage per second.** `0x91` counts single hits with a cooldown. Here the same damage is spread evenly over time. The sum is equal and no timer has to be kept per enemy.
- **One data flow.** Keys go into `gamestate_t`, `gamestate_t` goes into `scene_draw`. Nothing flows back from the drawing.
- **Cost.** Three enemies, one boss and three pickups need a few dozen distance checks per frame. Lists become worth optimizing at thousands of actors, as in `0x33`.

## Testing

`make test` runs `tests/gamestate_test.c`. It links the real modules, not stand-ins:

- a new run has 100 health, 50 armor, 30 shells and 3 lives on normal
- easy and hard change enemy health, speed, damage, the boss and the lives
- diagonal steps are as long as straight ones, and the arena has walls
- a shot without a target or without shells is refused and costs nothing
- the boss cannot be hit while it sleeps, and wakes on the third kill
- a perfect run needs exactly 12, 20 and 28 shells and scores 800
- one second beside the demon costs 6.25 health and 6.25 armor
- each pickup works once, and shells stop at 60
- a lost life keeps score, shells and kills
- after the last life nothing can be fired and the score stands still
- a restart keeps the difficulty and resets the rest

## Common mistakes

- **Copying rules into the glue.** Two versions of the armor rule will disagree one day.
- **One reset for death and restart.** Dying then wipes the progress.
- **No check for a finished run.** The score keeps growing on the end screen.
- **Forgetting the difficulty in one place.** Hard enemies with an easy boss feel wrong; the table must reach every actor.
- **Damage per frame instead of per second.** The game becomes harder on faster computers.
- **Reading keys inside the rules.** Then no test can play the game.
- **Checking death first.** A hit in the same frame is noticed one frame late.

## Checkpoint

Before moving on, check that you can say yes to each line:

- On normal, the demon needs six shots and the shell counter drops by six.
- Shooting from the start position does nothing and costs no shell, because everybody is more than 200 pixels away.
- After you die once, the enemies you killed are still gone and your score is still there.
- `make test` prints no assertion message. Change `HIT` to 30 and it fails in `test_fire_hits`; change it back.

## Exercises

1. Add a second grunt.
2. Give every kind its own points.
3. Show how many shells hit.
4. Drop the difficulty after three deaths in a row.
5. Make the boss heal when it falls asleep again.
6. Add a door that opens on the third kill.
7. Write a test for the edge of the reach.
8. Print the time of a run.

## Answers

1. Set `ENEMIES` to 4 and add a home position. The kind can no longer be the loop counter, so add a table `static const type_kind_t KINDS[ENEMIES]` and use it in `place_enemy`. The shell totals in the test rise to 14, 24 and 33.
2. Add a table `{100, 50, 250}` and add `POINTS[i]` in `shoot_enemy`.
3. Count successful and refused calls of `gamestate_fire` in two members and print `hits * 100 / shots`.
4. Count deaths outside the run. When it reaches 3 and the level is above easy, start the next run one level lower.
5. In `revive`, call `boss_init` with the scaled health if the boss is awake. Then a lost life makes the last fight start over.
6. A door is a rectangle and a flag. Set the flag in `wake_boss`, and in `gamestate_move` refuse a step into the rectangle while it is closed.
7. Put the player exactly 200 pixels left of the imp: the shot must hit, because the comparison is `<=`. At 201 pixels it must be refused.
8. Add `float seconds` to the state, add `dt` in `gamestate_update`, and show it with `%d:%02d`. Because the update stops at the end, so does the clock.

## What you learned

- A milestone connects finished modules and adds as few new rules as possible.
- One struct owns a run; init, restart and copy become one-liners.
- Difficulty is applied where the numbers are used, through one table.
- Losing a life and starting over are two different operations.
- The order inside a frame is a rule of the game, not a detail.
- Rules without keys and windows can be played by a test.

## Next

[Lesson 0x98 - Victory Screen](chapter-0x98-victory-screen.md): what the player sees when the run is over, and how a small copy of the result outlives it.
