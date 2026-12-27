# Lesson 0x99 - Pause Menu

> **Before you start:** [Lesson 0x98 - Victory Screen](chapter-0x98-victory-screen.md)
>
> **Goal:** stop time. `P` freezes the run, a menu appears over it, and everything continues exactly where it was. While paused, nothing can move, shoot or be hurt, but restart and quit still work.
>
> **Files:** [`lessons/0x99-pause-menu/`](../lessons/0x99-pause-menu/)

Controls: as in `0x97`; `P` pause and resume, `R` restart (also while paused), `Q` to the title while paused, `Esc` quit.

By the end you will be able to explain how one flag stops a whole game, why the check belongs in the rules and not in the key code, which keys must keep working during a pause, and how to draw a menu over a frozen picture.

## What you need

- Lesson `0x98` (victory screen) finished
- `clang-format` for the format check

## One flag

A game moves because `gamestate_update` is called 60 times per second. To stop time, that function must do nothing. One `bool` is enough:

```c
static bool running(const gamestate_t *g) {
  return !gamestate_over(g) && !g->paused;
}
```

`gamestate_move`, `gamestate_fire` and `gamestate_update` already begin with `if (!running(g)) return` since `0x97`. One changed line in `running` therefore freezes all three.

Think of a film. Pausing does not take the film out of the machine and put it back later. It stands still, and "play" goes on with the next picture. No value is saved or restored, so none can be forgotten.

## Why in the rules?

The check could also stand in `game.c`: "if not paused, call update". Then every caller has to remember it, for walking, shooting and updating, in every program that uses the module. One forgotten place, and `Space` kills enemies while the menu is open. With the check inside `gamestate_fire` nobody can forget.

The opposite mistake is as easy to make. An earlier version of this demo ignored *every* key except `P` during a pause, while the menu on the screen offered "R restart". Pressing `R` did nothing. So make a list of what must stop and what must not:

| while paused | allowed? | who decides |
| --- | --- | --- |
| walk, shoot | no | `running` in `gamestate.c` |
| enemies move and hit | no | `running` in `gamestate.c` |
| `P` resume | yes | `read_pause_keys` |
| `R` restart | yes | `read_pause_keys` |
| `Q` title | yes | `read_menu`, only during a pause |

## Toggle

```c
void gamestate_toggle(gamestate_t *g) { g->paused = !g->paused; }
```

`!` turns true into false and false into true. The same key opens and closes the menu. `IsKeyPressed` reports a key only in the frame it goes down; with `IsKeyDown` the pause would flicker on and off 60 times per second while the key is held.

## Flag or screen stack?

`0x94` paused by pushing a screen. Here a flag is used. Both work. The stack knows *what is drawn*, the flag guarantees *that nothing moves*. A flag inside the state also travels with it: if you save a paused run, it is still paused after loading. `0x9E` uses both together.

## New words

| Word | Meaning |
| --- | --- |
| pause | time stands still, the state stays |
| resume | time runs on |
| freeze | no value changes |
| toggle | switch between two states |
| overlay | a picture drawn over another one |
| guard | a check at the start of a function that may leave at once |

## The code

```
src/
  main.c        <- entry point
  game.c        <- keys, pause menu, drawing
  game.h
  gamestate.c   <- the run, now with a pause flag
  gamestate.h
  scene (.c and .h) <- 0x97
  result (.c and .h) <- 0x98
  boss, diff, health, hud, life, screen, types (.c and .h) <- earlier lessons
tests/
  pause_test.c  <- freeze, locked keys, restart from a pause
```

These files are copied without a change from earlier lessons, where every line is explained. Only the names are listed here:

| Files | From |
| --- | --- |
| `src/scene.h`, `src/scene.c` | `0x97`: drawing a run |
| `src/result.h`, `src/result.c` | `0x98`: the end of a run |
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
  bool paused;              // Time is stopped.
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

/**
 * @brief Stop time
 *
 * @param g state
 * @return none
 */
void gamestate_pause(gamestate_t *g);

/**
 * @brief Let time run again
 *
 * @param g state
 * @return none
 */
void gamestate_resume(gamestate_t *g);

/**
 * @brief Switch between paused and running
 *
 * @param g state
 * @return none
 */
void gamestate_toggle(gamestate_t *g);

/**
 * @brief Whether time is stopped
 *
 * @param g state
 * @return true when paused
 */
bool gamestate_paused(const gamestate_t *g);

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
static bool running(const gamestate_t *g) {
  return !gamestate_over(g) && !g->paused;
}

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

void gamestate_pause(gamestate_t *g) { g->paused = true; }

void gamestate_resume(gamestate_t *g) { g->paused = false; }

void gamestate_toggle(gamestate_t *g) { g->paused = !g->paused; }

bool gamestate_paused(const gamestate_t *g) { return g->paused; }
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include "result.h"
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
 * @brief Advance the run by one frame
 *
 * @param none
 * @return none
 */
static void step_run(void) {
  gamestate_move(&g, read_dir(), GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    gamestate_fire(&g);
  gamestate_update(&g, GetFrameTime());
  if (gamestate_over(&g))
    screen_replace(&screens, SCREEN_GAMEOVER);
}

/**
 * @brief Read the keys of the pause menu
 *
 * @param none
 * @return none
 */
static void read_menu(void) {
  if (IsKeyPressed(KEY_Q))
    screen_home(&screens);
}

/**
 * @brief Read P and R, which work whether the run is paused or not
 *
 * @param none
 * @return none
 */
static void read_pause_keys(void) {
  if (IsKeyPressed(KEY_P))
    gamestate_toggle(&g);
  if (IsKeyPressed(KEY_R))
    gamestate_restart(&g);
}

/**
 * @brief Advance the run, or read the menu while it is paused
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  read_pause_keys();
  if (gamestate_paused(&g))
    read_menu();
  else
    step_run();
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
 * @brief Draw the end screen from the result
 *
 * @param none
 * @return none
 */
static void draw_gameover(void) {
  result_t r = result_from(&g);
  DrawText(result_title(r), 310, 140, 48, MAROON);
  DrawText(TextFormat("score %d", result_score(r)), 345, 210, 24, DARKGRAY);
  DrawText("Enter: title", 345, 260, 18, GRAY);
}

/**
 * @brief Dim the frozen scene and draw the pause menu
 *
 * @param none
 * @return none
 */
static void draw_pause(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.5f));
  DrawText("Paused", 330, 160, 36, RAYWHITE);
  DrawText("P resume   R restart   Q title   Esc quit", 220, 220, 18, RAYWHITE);
}

/**
 * @brief Draw whatever lies on top of the scene
 *
 * @param top screen on top of the stack
 * @return none
 */
static void draw_overlay(screen_kind_t top) {
  if (top == SCREEN_GAMEOVER)
    draw_gameover();
  else if (gamestate_paused(&g))
    draw_pause();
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
    scene_draw(&g), draw_overlay(screen_top(&screens));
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x99: Pause");
  setup();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x99-pause-menu
make run
```

Start a run, let the demon come close and press `P`. The picture darkens and stands still. Hold `D` and press `Space`: nothing happens. Press `P` again and the fight goes on.

## Line by line

Only the parts that differ from `0x97` are explained here.

### `paused` in `gamestate_t`

One more `bool`. `gamestate_init` sets the whole struct to zero first, so every new run starts unpaused. That is also why `R` during a pause leads straight into a running game.

### `running`

Two questions joined with `&&`: not over, and not paused. Only when both are true may anything change.

### `gamestate_pause`, `gamestate_resume`, `gamestate_toggle`, `gamestate_paused`

Set, clear, flip, ask. Pausing twice is the same as pausing once, because the first two write a fixed value.

### `read_pause_keys`

`P` toggles, `R` restarts. It is called in every frame of the play screen, paused or not. If it were called only while running, there would be no way out of the pause.

### `read_menu`

`Q` goes to the title. It is read only during a pause, so a slip of the finger in a fight does not end the run.

### `update_play` and `step_run`

First the pause keys, then a choice: the menu, or one frame of the game. `step_run` is `update_play` from `0x97` under a new name.

### `draw_pause` and `draw_overlay`

The scene is drawn as always. Then a black rectangle with an alpha of 0.5 covers it: a white pixel (255) becomes about 127, half as bright, and the picture under it stays readable. The text comes last. `draw_overlay` picks the end screen, the pause menu or nothing.

## Under the hood

- **`dt` after a pause.** `GetFrameTime` measures the last frame only. The game keeps drawing 60 frames per second during a pause, so there is no jump of five minutes afterwards.
- **When the window loses the focus.** Many games pause by themselves: `if (!IsWindowFocused()) gamestate_pause(&g);`.
- **Sound.** Paused games stop their music with `PauseMusicStream`; the flag does not do that for you.
- **Real time.** A multiplayer game cannot stop time for one player. There the pause is only a menu.
- **Alpha blending.** The overlay computes `new = old * (1 - 0.5) + 0 * 0.5` for red, green and blue of every pixel.

## Testing

`make test` runs `tests/pause_test.c`:

- a new run is not paused; pause, resume and toggle set the flag
- half a second of paused time does not move the demon, and half a second of running time does
- while paused, neither a step nor a shot changes anything, and no shell is spent
- a restart during a pause gives a fresh, running game at the same difficulty

## Common mistakes

- **Checking the flag only in the main loop.** The fire key gets through.
- **Ignoring all keys during a pause.** Then `P` cannot end it.
- **`IsKeyDown` for a toggle.** The menu flickers.
- **Copying the state to save it.** Nothing has to be saved; it is still there.
- **Not drawing the scene.** A pause on an empty screen looks like a crash.
- **Leaving the flag set on restart.** The new run stands still and looks broken.

## Checkpoint

Before moving on, check that you can say yes to each line:

- During a pause, `Space` next to an enemy costs no shell.
- `R` during a pause starts a new run that moves at once.
- `Q` works only while the menu is open.
- Remove `&& !g->paused` from `running`: `make test` fails. Put it back.

## Exercises

1. Pause when the window loses the focus.
2. Resume with a countdown of three seconds.
3. Make a menu with a moving cursor.
4. Show the score in the pause menu.
5. Ask before quitting to the title.
6. Slow time down instead of stopping it.
7. Freeze only the enemies.
8. Prove that `dt` does not jump.

## Answers

1. Add `if (!IsWindowFocused()) gamestate_pause(&g);` to `read_pause_keys`.
2. Set a timer to 3 when `P` is pressed during a pause, count it down, draw `(int)timer + 1`, and call `gamestate_resume` at 0.
3. Keep `int choice`, change it with `Up` and `Down` modulo 3, draw the chosen line in another color, and run it on `Enter`.
4. Draw `TextFormat("score %d", g.score)` in `draw_pause`.
5. Add a flag `asking`. The first `Q` sets it and shows "Q again to quit"; any other key clears it.
6. Call `gamestate_update(&g, dt * 0.25f)`. The enemies move at a quarter of their speed; that is bullet time.
7. Move the check from `running` into `enemy_step` and `boss_step`. That is a "freeze" power-up.
8. Print `GetFrameTime()` in the first frame after a pause: at 60 frames per second it stays near 0.0167.

## What you learned

- One flag stops the game when every rule asks the same question.
- Guards belong in the rules, where no caller can forget them.
- A pause saves nothing, because nothing changes.
- The keys that end a pause must work during it.
- An overlay is the old picture plus a half-transparent rectangle.
- Tests can stop time and check that it stands still.

## Next

[Lesson 0x9A - Options Menu](chapter-0x9A-options-menu.md): volume, mouse sensitivity, difficulty and fullscreen, kept in one place.
