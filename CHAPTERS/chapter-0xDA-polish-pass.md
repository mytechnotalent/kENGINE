# Lesson 0xDA - Polish Pass

> **Before you start:** [Lesson 0xD9 - Bug Log](chapter-0xD9-bug-log.md)
>
> **Goal:** the rules of our game are finished, but it feels a little dry. Now the screen shakes when a rocket explodes, flashes red when you are hurt and white when you pick something up. Sparks fly where shots land, and you hear your own feet. By the end you will be able to add such effects without changing the game itself, and you can prove that nothing changed.
>
> **Files:** [`lessons/0xDA-polish-pass/`](../lessons/0xDA-polish-pass/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses.

## What you need

- Lessons `0xC0` to `0xD9` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| polish | small improvements that make finished work feel good |
| game feel | how a game reacts to the player: light, sound, movement |
| event | something that happened in this step, such as a shot or a pickup |
| listener | code that is told what happened and never answers back |
| spark | a small glowing dot that flies, falls and goes out |
| fade | become weaker little by little |
| stride | the way between two footsteps |

## Effects may look but not touch

Our simulation has a promise: the same seed and the same commands give the same game. Saves, recordings and all tests stand on it. An effect that breaks this promise is expensive, however nice it looks.

So the effects get a strict rule. They are **listeners**. In every step the simulation moves first. Then the effects look at it and decide what to show:

```text
commands -> sim_tick -> sim  -> polish_step -> shake, flashes, sparks, feet
                        ^                          |
                        +------ no way back -------+
```

The compiler helps. `polish_step` takes a `const sim_t *`, and `const` means "read only". A line that writes into the simulation does not compile.

One trap is left, and it is the random numbers. Sparks fly in random directions. If they took their numbers from the generator of the game, the next enemy would get another number than before and would miss where it used to hit. So the effects have their own generator with its own seed.

## Strengths that fade

A flash is one number between 0 and 1. Damage raises it, and every step lowers it. 30 points of damage or more give the full strength. Suppose an enemy takes 15 points from you:

```text
strength     15 / 30           = 0.5
fade         1.6 per second    = 0.0267 per step
after 10 steps   0.5 - 0.267   = 0.233
gone after       0.5 / 1.6     = 0.31 seconds
```

The red never covers the whole picture. It is drawn with 0.45 of its strength, so 0.5 becomes 0.225. You see that you were hurt, and you still see who did it.

Damage counts health and armor together. If armor takes a part of the hit, you still felt all of it.

## Finding the pellets again

The simulation tells us "there was a shot". It does not tell us where the pellets landed, and we do not want to change it for a few sparks. But we can work it out. A pellet leaves the eye and is turned sideways by a random angle. The same random numbers give the same angles! So the game keeps a copy of the generator from **before** the step:

```c
rng_t chance = sim.rng;
sim_tick(&sim, &pending), polish_step(&polish, &sim, chance);
```

`rng_t` is a small struct, and `=` copies it. The effects turn this copy, get the seven angles of the shotgun, and follow each pellet to a wall or an enemy. The generator of the game is not touched.

## Footsteps

One footstep belongs to every two units of way. The player walks 5 units per second, so that makes 2.5 steps per second. The leftover is kept: after 2.05 units a foot comes down, and 0.05 are already counted for the next one. Falling makes no steps. A teleporter moves you far in one instant, and that is no walking either.

## The code

```text
src/
  polish.h, polish.c             <- new: what the effects are
  polish_draw.h, polish_draw.c   <- new: draws and plays them
  game.c                         <- changed: calls both
assets/sfx/
  step.ogg                       <- new: one footstep
  build.sh                       <- changed: one line more
tests/
  polish_test.c                  <- new
```

The footstep is made like all our sounds, with a line in `assets/sfx/build.sh`. It is a noise of 0.08 seconds without its high part:

```sh
one step 0.08 brownnoise fade l 0 0.08 0.07 lowpass 700 gain -n -14
```

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `shell.h`, `shell.c` | the table of all menus | `0xCE` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

```c
// src/polish.h
#ifndef POLISH_H
#define POLISH_H

#include "sim.h"

// Most sparks in the air. A new one replaces the oldest.
#define SPARK_MAX 64
// Seconds a spark lives.
#define SPARK_TIME 0.35f
// Distance between two footsteps in units.
#define STRIDE 2.0f

/**
 * @brief One glowing dot
 */
typedef struct {
  Vector3 pos; // Place, y is height.
  Vector3 vel; // Units per second.
  float life;  // Seconds left, 0 when unused.
} spark_t;

/**
 * @brief Everything the effects remember between steps
 */
typedef struct {
  float shake;               // Strength of the shaking, 0 to 1.
  float red;                 // Strength of the red flash, 0 to 1.
  float white;               // Strength of the white flash, 0 to 1.
  float walked;              // Units since the last footstep.
  bool footstep;             // A foot touched the floor in the last step.
  Vector2 last;              // Place of the player one step earlier.
  float body;                // Health plus armor one step earlier.
  bool rocket[ENT_MAX];      // Slots that held a rocket one step earlier.
  spark_t sparks[SPARK_MAX]; // Sparks.
  int next;                  // Slot of the next spark.
  int clock;                 // Steps, moves the shaking.
  rng_t rng;                 // Chance for the effects only.
} polish_t;

/**
 * @brief Forget every effect, at the start of a level and after loading
 *
 * @param p effects
 * @param s simulation
 * @return none
 */
void polish_reset(polish_t *p, const sim_t *s);

/**
 * @brief Listen to one step of the simulation
 *
 * The simulation is read and never changed.
 *
 * @param p effects
 * @param s simulation after the step
 * @param chance copy of s->rng from before the step, to find the pellets again
 * @return none
 */
void polish_step(polish_t *p, const sim_t *s, rng_t chance);

/**
 * @brief Move a camera a little while the screen shakes
 *
 * @param p effects
 * @param c camera
 * @return the same camera when nothing shakes
 */
Camera3D polish_camera(const polish_t *p, Camera3D c);

#endif // POLISH_H
```

```c
// src/polish.c
#include "polish.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

// How much of each effect is lost per second.
#define SHAKE_FADE 2.5f
#define RED_FADE 1.6f
#define WHITE_FADE 1.8f
// Damage that gives the full effect.
#define FULL_DAMAGE 30.0f
// Strength of the flash for an item.
#define PICKUP_FLASH 0.35f
// Distance at which an explosion no longer shakes the screen.
#define BOOM_RANGE 14.0f
// Longest shot, the same as in shot.c.
#define SHOT_RANGE 40.0f
// Sparks for one pellet and for one explosion.
#define PELLET_SPARKS 3
#define BOOM_SPARKS 24
// Speed of sparks, and how fast they fall.
#define SPARK_SPEED 2.5f
#define SPARK_GRAVITY 9.0f
// Largest shift of the camera in units.
#define SHAKE_SIZE 0.08f
// Seed of the effects.
#define POLISH_SEED 64738u

/**
 * @brief Remember what the next step is compared with
 *
 * @param p effects
 * @param s simulation
 * @return none
 */
static void remember(polish_t *p, const sim_t *s) {
  p->last = s->player.pos;
  p->body = s->player.health.hp + s->player.health.armor;
  for (int i = 0; i < ENT_MAX; ++i)
    p->rocket[i] = s->ents[i].kind == K_ROCKET;
}

void polish_reset(polish_t *p, const sim_t *s) {
  memset(p, 0, sizeof(*p));
  rng_seed(&p->rng, POLISH_SEED);
  remember(p, s);
}

/**
 * @brief Lower a strength for one step
 *
 * @param v strength
 * @param speed loss per second
 * @return new strength, never below 0
 */
static float fade(float v, float speed) {
  return fmaxf(0.0f, v - speed * SIM_DT);
}

/**
 * @brief Random number between -1 and 1 from the generator of the effects
 *
 * @param p effects
 * @return number
 */
static float wobble(polish_t *p) { return rng_float(&p->rng) * 2.0f - 1.0f; }

/**
 * @brief Throw some sparks into the air
 *
 * @param p effects
 * @param at place
 * @param count number of sparks
 * @return none
 */
static void burst(polish_t *p, Vector3 at, int count) {
  for (int i = 0; i < count; ++i) {
    Vector3 v = {wobble(p), wobble(p), wobble(p)};
    v = Vector3Scale(v, SPARK_SPEED);
    p->sparks[p->next] = (spark_t){at, v, SPARK_TIME};
    p->next = (p->next + 1) % SPARK_MAX;
  }
}

/**
 * @brief Move every spark and let it fall
 *
 * @param p effects
 * @return none
 */
static void fly(polish_t *p) {
  for (spark_t *k = p->sparks; k < p->sparks + SPARK_MAX; ++k) {
    k->pos = Vector3Add(k->pos, Vector3Scale(k->vel, SIM_DT));
    k->vel.y -= SPARK_GRAVITY * SIM_DT;
    k->life = fmaxf(0.0f, k->life - SIM_DT);
  }
}

/**
 * @brief Whether a shot meets one enemy, as shot.c decides it
 *
 * @param e thing
 * @param o origin of the shot
 * @param d unit direction
 * @param t distance at which the shot passes the thing
 * @return true for a hit on a living enemy
 */
static bool meets(const ent_t *e, Vector3 o, Vector3 d, float t) {
  Vector3 at = Vector3Add(o, Vector3Scale(d, t));
  float miss = Vector2Distance(e->pos, (Vector2){at.x, at.z});
  return kind_is_enemy(e->kind) && !e->dead && t > 0.0f && at.y >= e->z &&
         at.y <= e->z + KINDS[e->kind].height && miss <= KINDS[e->kind].radius;
}

/**
 * @brief Distance along a shot to one enemy
 *
 * @param e thing
 * @param o origin of the shot
 * @param d unit direction
 * @return distance, SHOT_RANGE for a miss
 */
static float body_at(const ent_t *e, Vector3 o, Vector3 d) {
  Vector2 flat = {d.x, d.z}, to = {e->pos.x - o.x, e->pos.y - o.z};
  float t = Vector2DotProduct(to, flat) / fmaxf(Vector2LengthSqr(flat), 1e-6f);
  return meets(e, o, d, t) ? t : SHOT_RANGE;
}

/**
 * @brief Distance until a pellet meets a wall or an enemy
 *
 * @param s simulation
 * @param o origin
 * @param d unit direction
 * @return distance
 */
static float landing(const sim_t *s, Vector3 o, Vector3 d) {
  float t = level_trace(&s->level, o, d, SHOT_RANGE);
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    t = fminf(t, body_at(e, o, d));
  return t;
}

/**
 * @brief Direction of the next pellet, turned like in the simulation
 *
 * The same random numbers give the same angles.
 *
 * @param s simulation
 * @param chance random numbers, one is used
 * @param spread largest angle in radians
 * @return unit direction
 */
static Vector3 pellet(const sim_t *s, rng_t *chance, float spread) {
  float a = (rng_float(chance) * 2.0f - 1.0f) * spread;
  return Vector3RotateByAxisAngle(sim_look(s), (Vector3){0, 1, 0}, a);
}

/**
 * @brief Find every pellet of a shot again and throw sparks where it landed
 *
 * @param p effects
 * @param s simulation
 * @param chance random numbers from before the step
 * @return none
 */
static void land_pellets(polish_t *p, const sim_t *s, rng_t chance) {
  const weapon_def_t *w = &WEAPONS[s->player.weapon];
  Vector3 o = sim_eye(s);
  for (int i = 0; w->speed <= 0.0f && i < w->pellets; ++i) {
    Vector3 d = pellet(s, &chance, w->spread);
    burst(p, Vector3Add(o, Vector3Scale(d, landing(s, o, d))), PELLET_SPARKS);
  }
}

/**
 * @brief Shake and throw sparks for one explosion
 *
 * @param p effects
 * @param s simulation
 * @param e slot of the rocket that exploded
 * @return none
 */
static void boom(polish_t *p, const sim_t *s, const ent_t *e) {
  float d = Vector2Distance(e->pos, s->player.pos);
  p->shake = fmaxf(p->shake, 1.0f - d / BOOM_RANGE);
  burst(p, (Vector3){e->pos.x, e->z, e->pos.y}, BOOM_SPARKS);
}

/**
 * @brief Find the rockets that are gone since the last step
 *
 * @param p effects
 * @param s simulation
 * @return none
 */
static void find_booms(polish_t *p, const sim_t *s) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (p->rocket[i] && s->ents[i].kind == K_NONE)
      boom(p, s, &s->ents[i]);
}

/**
 * @brief Flash and shake for damage, flash for an item
 *
 * @param p effects
 * @param s simulation
 * @return none
 */
static void feel(polish_t *p, const sim_t *s) {
  float body = s->player.health.hp + s->player.health.armor;
  float part = Clamp((p->body - body) / FULL_DAMAGE, 0.1f, 1.0f);
  if (s->events & EV_HURT)
    p->red = fmaxf(p->red, part), p->shake = fmaxf(p->shake, part);
  if (s->events & EV_PICKUP)
    p->white = PICKUP_FLASH;
}

/**
 * @brief Count the way and put a foot down after every stride
 *
 * A jump through a teleporter and a fall are no walking.
 *
 * @param p effects
 * @param s simulation
 * @return none
 */
static void walk(polish_t *p, const sim_t *s) {
  bool feet = s->player.vz == 0.0f && !(s->events & EV_TELEPORT);
  p->walked += feet ? Vector2Distance(p->last, s->player.pos) : 0.0f;
  p->footstep = p->walked >= STRIDE;
  p->walked -= p->footstep ? STRIDE : 0.0f;
}

void polish_step(polish_t *p, const sim_t *s, rng_t chance) {
  p->shake = fade(p->shake, SHAKE_FADE), p->red = fade(p->red, RED_FADE);
  p->white = fade(p->white, WHITE_FADE), ++p->clock;
  fly(p), feel(p, s), walk(p, s), find_booms(p, s);
  if (s->events & EV_SHOT)
    land_pellets(p, s, chance);
  remember(p, s);
}

Camera3D polish_camera(const polish_t *p, Camera3D c) {
  float size = p->shake * p->shake * SHAKE_SIZE, t = (float)p->clock;
  Vector3 shift = {sinf(t * 1.9f) * size, sinf(t * 2.7f) * size,
                   cosf(t * 2.3f) * size};
  c.position = Vector3Add(c.position, shift);
  c.target = Vector3Add(c.target, Vector3Scale(shift, 0.5f));
  return c;
}
```

```c
// src/polish_draw.h
#ifndef POLISH_DRAW_H
#define POLISH_DRAW_H

#include "polish.h"

/**
 * @brief Load the footstep, after audio_load has opened the sound device
 *
 * @param none
 * @return true when the file was found
 */
bool polish_load(void);

/**
 * @brief Free the footstep, before audio_unload closes the sound device
 *
 * @param none
 * @return none
 */
void polish_unload(void);

/**
 * @brief Set the volume of the footstep
 *
 * @param volume 0 to 10
 * @return none
 */
void polish_volume(int volume);

/**
 * @brief Play a footstep when one is due
 *
 * @param p effects
 * @return none
 */
void polish_sound(const polish_t *p);

/**
 * @brief Draw the sparks, between BeginMode3D and EndMode3D
 *
 * @param p effects
 * @return none
 */
void polish_sparks(const polish_t *p);

/**
 * @brief Draw the red and the white flash over the whole window
 *
 * @param p effects
 * @return none
 */
void polish_flash(const polish_t *p);

#endif // POLISH_DRAW_H
```

```c
// src/polish_draw.c
#include "polish_draw.h"

// Side of a new spark in units.
#define SPARK_SIZE 0.03f
// The flashes never cover more than this part of the picture.
#define RED_COVER 0.45f
#define WHITE_COVER 0.6f

// Sound of one foot.
static Sound foot;

bool polish_load(void) {
  foot = LoadSound("assets/sfx/step.ogg");
  return IsSoundValid(foot);
}

void polish_unload(void) { UnloadSound(foot); }

void polish_volume(int volume) { SetSoundVolume(foot, (float)volume / 10.0f); }

void polish_sound(const polish_t *p) {
  if (p->footstep)
    PlaySound(foot);
}

void polish_sparks(const polish_t *p) {
  for (const spark_t *k = p->sparks; k < p->sparks + SPARK_MAX; ++k) {
    float part = k->life / SPARK_TIME, size = part * SPARK_SIZE;
    if (part > 0.0f)
      DrawCube(k->pos, size, size, size, ColorLerp(RED, YELLOW, part));
  }
}

void polish_flash(const polish_t *p) {
  int w = GetScreenWidth(), h = GetScreenHeight();
  DrawRectangle(0, 0, w, h, Fade(RED, p->red * RED_COVER));
  DrawRectangle(0, 0, w, h, Fade(WHITE, p->white * WHITE_COVER));
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "binds.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "polish_draw.h"
#include "savegame.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Menus.
static shell_t shell;
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// Story.
static intro_t intro;
// Fixed steps.
static ticker_t ticker;
// Shaking, flashes, sparks and footsteps.
static polish_t polish;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// True while the keys screen waits for a key.
static bool waiting;
// False after the player chose to quit.
static bool running;
// Line below the menus.
static const char *note = "";

/**
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
  polish_volume(settings.value[OPT_VOLUME]);
  if (IsWindowFullscreen() != (settings.value[OPT_FULLSCREEN] == 1))
    ToggleFullscreen();
  settings_save(&settings, SETTINGS_FILE);
}

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT), polish_reset(&polish, &sim);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), note = "";
  shell_go(&shell, SCR_PLAY);
}

/**
 * @brief Load the current level of the run and play it
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  running = flow_enter(&flow, &sim);
  resume();
}

/**
 * @brief Load or save the slot of a row
 *
 * @param command CMD_LOAD or CMD_SAVE
 * @param row slot number
 * @return none
 */
static void use_slot(command_t command, int row) {
  if (command == CMD_SAVE)
    note = save_write(save_path(row), &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(save_path(row), &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Do what a menu row asks for when it concerns the level in play
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  if (command == CMD_RETRY)
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, row);
}

/**
 * @brief Do what a menu row asks for when it concerns the program
 *
 * @param command command
 * @param row row it belongs to
 * @param step direction of a change
 * @return none
 */
static void execute(command_t command, int row, int step) {
  if (command == CMD_NEW)
    flow_new(&flow, row), intro = (intro_t){0};
  if (command == CMD_CHANGE && row < OPT_COUNT)
    settings_change(&settings, (option_t)row, step), apply_settings();
  waiting = command == CMD_BIND, running = running && command != CMD_QUIT;
}

/**
 * @brief Read the menu keys
 *
 * @param none
 * @return keys pressed on this frame
 */
static press_t read_press(void) {
  return (press_t){IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP),
                   IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT),
                   IsKeyPressed(KEY_ENTER), IsKeyPressed(KEY_ESCAPE)};
}

/**
 * @brief Give the picked action the next key that goes down
 *
 * @param none
 * @return none
 */
static void update_binding(void) {
  int key = GetKeyPressed();
  if (key == 0)
    return;
  if (key != KEY_ESCAPE)
    binds_set(&binds, (action_t)shell.pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update a menu screen
 *
 * @param none
 * @return none
 */
static void update_menu(void) {
  int row;
  press_t p = read_press();
  command_t command = shell_input(&shell, p, &row);
  if (p.move != 0 || p.step != 0 || p.enter || p.back)
    audio_click(), note = "";
  execute(command, row, p.step), execute_level(command, row);
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = binds_read(&binds, settings.value[OPT_SENSITIVITY], GetFrameTime());
  c.turn += pending.turn, c.tilt += pending.tilt;
  c.use = c.use || pending.use;
  c.weapon = c.weapon != 0 ? c.weapon : pending.weapon;
  pending = c;
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  rng_t chance = sim.rng;
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending), polish_step(&polish, &sim, chance);
  audio_events(sim.events, sim.player.weapon), polish_sound(&polish);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Leave the level when it is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_DEAD)
    shell_go(&shell, SCR_DEAD);
  if (sim.status == SIM_DONE)
    shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
}

/**
 * @brief Update the running game
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  if (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())
    shell_go(&shell, SCR_PAUSE);
  check_end();
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  bool next = IsKeyPressed(KEY_ENTER);
  if (shell.screen == SCR_INTRO)
    next = intro_tick(&intro, next, GetFrameTime());
  if (next)
    shell.screen == SCR_ENDING ? shell_go(&shell, SCR_TITLE) : enter_level();
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (shell.screen < SCR_INTRO)
    waiting ? update_binding() : update_menu();
  else
    shell.screen == SCR_PLAY ? update_play() : update_pages();
}

/**
 * @brief Text on the right side of a menu row
 *
 * @param row row number
 * @return value, empty for rows without one
 */
static const char *row_value(int row) {
  if (shell.screen == SCR_OPTIONS && row < OPT_COUNT)
    return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
  if (shell.screen == SCR_KEYS)
    return waiting && row == shell.pick ? "press a key"
                                        : binds_key(binds.key[row]);
  return "";
}

/**
 * @brief Draw a menu
 *
 * @param none
 * @return none
 */
static void draw_menu(void) {
  int count;
  const row_t *rows = shell_rows(shell.screen, &count);
  menu_title(shell_title(shell.screen));
  for (int i = 0; i < count; ++i)
    menu_row(i, rows[i].text, row_value(i), i == shell.pick);
  menu_note(0.92f, note);
}

/**
 * @brief Draw the results of a level
 *
 * @param none
 * @return none
 */
static void draw_tally(void) {
  ending_draw(CAMPAIGN[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", CAMPAIGN[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  ending_draw("The keep is dark again", &flow.total, flow.ticks);
  menu_note(0.8f, TextFormat("Rank: %s", ending_rank(&flow.total)));
}

/**
 * @brief Draw the level, the sparks, the HUD and the flashes
 *
 * @param c camera that already shakes
 * @return none
 */
static void draw_level(Camera3D c) {
  BeginMode3D(c);
  world_draw(&sim.level, c.position), sprites_draw(&sim, c.position);
  polish_sparks(&polish);
  EndMode3D();
  hud_draw(&sim);
  polish_flash(&polish);
}

/**
 * @brief Draw the level behind the menus while a run is going on
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = shell.screen == SCR_PLAY ? ticker_alpha(&ticker) : 1.0f;
  Camera3D c = view_camera(&sim, last_eye, alpha, angle);
  if (sim.tick > 0 && (shell.playing || shell.screen == SCR_DEAD))
    draw_level(polish_camera(&polish, c));
}

/**
 * @brief Draw the menu, story or results of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (shell.screen < SCR_INTRO)
    draw_menu();
  if (shell.screen == SCR_INTRO)
    intro_draw(&intro);
  if (shell.screen > SCR_PLAY)
    shell.screen == SCR_ENDING ? draw_ending() : draw_tally();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_game();
  draw_screen();
  EndDrawing();
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = shell.screen == SCR_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Read the options and keys, or use the start values
 *
 * @param none
 * @return none
 */
static void load_options(void) {
  settings_reset(&settings), settings_load(&settings, SETTINGS_FILE);
  binds_reset(&binds), binds_load(&binds, KEYS_FILE);
  apply_settings();
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, "kENGINE"), SetExitKey(KEY_NULL);
  bool ok = audio_load();
  ok = polish_load() && ok;
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  return load_options(), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload();
  polish_unload(), audio_unload();
  CloseWindow();
}

int game_run(void) {
  bool ok = running = start();
  shell_go(&shell, SCR_TITLE);
  while (running && !WindowShouldClose())
    update(), update_cursor(), draw();
  stop();
  return ok ? 0 : 1;
}
```

```c
// tests/polish_test.c
#include "bot.h"
#include "polish.h"
#include "raymath.h"
#include "savegame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Steps between two comparisons of the whole state.
#define CHECK_EVERY 60

// Sideways distance at which a shot meets the edge of a grunt, in units.
#define EDGE 0.35f
// A level with effects, the same level without them, bot, run and effects.
static sim_t with, plain;
static bot_t bot;
static flow_t flow;
static polish_t fx;
// Contents of two save files.
static unsigned char first[SAVE_MAX], second[SAVE_MAX];

/**
 * @brief Save a level and read the bytes of the file
 *
 * @param s level
 * @param to buffer of SAVE_MAX bytes
 * @return number of bytes
 */
static size_t freeze(const sim_t *s, unsigned char *to) {
  assert(save_write("build/polish.sav", &flow, s));
  FILE *f = fopen("build/polish.sav", "rb");
  assert(f != NULL);
  size_t n = fread(to, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Whether both levels are equal, byte for byte
 *
 * @param none
 * @return true when nothing differs
 */
static bool same(void) {
  size_t n = freeze(&with, first);
  return n == freeze(&plain, second) && memcmp(first, second, n) == 0;
}

/**
 * @brief One step in both levels, with effects in only one of them
 *
 * @param c command
 * @return none
 */
static void step_both(const cmd_t *c) {
  rng_t chance = with.rng;
  sim_tick(&with, c), polish_step(&fx, &with, chance);
  polish_camera(&fx, (Camera3D){0});
  sim_tick(&plain, c);
  assert(with.events == plain.events && with.rng.state == plain.rng.state);
}

/**
 * @brief Start one level twice
 *
 * @param level level from 0
 * @return none
 */
static void begin(int level) {
  flow_new(&flow, 1), flow.level = level, memset(&bot, 0, sizeof(bot));
  assert(flow_enter(&flow, &with) && flow_enter(&flow, &plain));
  polish_reset(&fx, &with);
}

/**
 * @brief Let the bot play one step in both levels
 *
 * @param none
 * @return none
 */
static void play_both(void) {
  cmd_t c = bot_think(&bot, &with);
  step_both(&c);
  assert(with.tick % CHECK_EVERY != 0 || same());
}

/**
 * @brief A level with effects ends exactly like one without
 *
 * @param level level from 0
 * @return number of steps
 */
static int compare_level(int level) {
  begin(level);
  while (with.status == SIM_PLAYING)
    play_both();
  assert(same() && with.status == SIM_DONE);
  return with.tick;
}

/**
 * @brief The effects never change the game, in all levels
 *
 * @param none
 * @return none
 */
static void test_same_game(void) {
  int steps = 0;
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    steps += compare_level(level);
  printf("polish: %d steps are the same with and without effects\n", steps);
}

/**
 * @brief One step with effects
 *
 * @param c command
 * @return none
 */
static void step(const cmd_t *c) {
  rng_t chance = with.rng;
  sim_tick(&with, c), polish_step(&fx, &with, chance);
}

/**
 * @brief Number of sparks in the air
 *
 * @param none
 * @return count
 */
static int alive(void) {
  int n = 0;
  for (int i = 0; i < SPARK_MAX; ++i)
    n += fx.sparks[i].life > 0.0f;
  return n;
}

/**
 * @brief Run the effects on a made-up step
 *
 * @param events event_t bits
 * @return none
 */
static void pretend(unsigned events) {
  with.events = events;
  polish_step(&fx, &with, with.rng);
}

/**
 * @brief Whether a spark flew where the weapon of the player aims
 *
 * @param k spark
 * @return true when angle and distance fit
 */
static bool on_target(const spark_t *k) {
  Vector3 eye = sim_eye(&with), look = sim_look(&with);
  Vector3 to = Vector3Subtract(k->pos, eye);
  float far = level_trace(&with.level, eye, look, 40.0f);
  return fabsf(Vector3Length(to) - far) < 0.2f &&
         Vector3Angle(to, look) <= WEAPONS[with.player.weapon].spread + 0.001f;
}

/**
 * @brief A pistol shot throws three sparks at the wall it meets
 *
 * @param none
 * @return none
 */
static void test_shot(void) {
  cmd_t fire = {.fire = true};
  begin(0), step(&fire);
  assert(with.events & EV_SHOT && alive() == 3);
  for (int i = 0; i < 3; ++i)
    assert(on_target(&fx.sparks[i]));
}

/**
 * @brief The seven pellets of the shotgun are found by their random numbers
 *
 * @param none
 * @return none
 */
static void test_pellets(void) {
  player_t *p = &with.player;
  begin(0), p->ammo[AMMO_SHELLS] = 1, p->weapon = WEAPON_SHOTGUN;
  step(&(cmd_t){.fire = true});
  assert(alive() == 7 * 3);
  Vector3 a = fx.sparks[0].pos, b = fx.sparks[20].pos;
  assert(Vector3Distance(a, b) > 0.05f);
}

/**
 * @brief Put a living grunt one unit in front of the player
 *
 * @param none
 * @return none
 */
static void place_grunt(void) {
  Vector3 look = sim_look(&with);
  Vector2 at = {with.player.pos.x + look.x, with.player.pos.y + look.z};
  with.ents[ENT_MAX - 1] =
      (ent_t){.kind = K_GRUNT, .hp = 90, .pos = at, .z = with.player.z};
}

/**
 * @brief Sparks fly from the enemy in the way, not from the wall behind
 *
 * @param none
 * @return none
 */
static void test_enemy(void) {
  begin(0), place_grunt(), step(&(cmd_t){.fire = true});
  assert(with.events & EV_HIT);
  assert(Vector3Distance(fx.sparks[0].pos, sim_eye(&with)) < 1.1f);
}

/**
 * @brief Put a tough grunt where only its edge is in the line of fire
 *
 * @param none
 * @return none
 */
static void place_edge(void) {
  Vector3 look = sim_look(&with);
  ent_t *e = &with.ents[ENT_MAX - 1];
  place_grunt(), e->hp = 9000.0f;
  e->pos.x -= look.z * EDGE, e->pos.y += look.x * EDGE;
}

/**
 * @brief Fire the shotgun at it, about half of the pellets fly past
 *
 * @param none
 * @return pellets that hit, counted by the damage of the simulation
 */
static int graze(void) {
  player_t *p = &with.player;
  p->ammo[AMMO_SHELLS] = 1, p->weapon = WEAPON_SHOTGUN, p->cooldown = 0.0f;
  polish_reset(&fx, &with), place_edge();
  step(&(cmd_t){.fire = true});
  float damage = 9000.0f - with.ents[ENT_MAX - 1].hp;
  return (int)roundf(damage / WEAPONS[WEAPON_SHOTGUN].damage);
}

/**
 * @brief Number of sparks close to the player
 *
 * @param none
 * @return count
 */
static int near_sparks(void) {
  int n = 0;
  for (int i = 0; i < SPARK_MAX; ++i)
    n += fx.sparks[i].life > 0.0f &&
         Vector3Distance(fx.sparks[i].pos, sim_eye(&with)) < 1.5f;
  return n;
}

/**
 * @brief The sparks show exactly the pellets that hit in the simulation
 *
 * @param none
 * @return none
 */
static void test_truth(void) {
  int hits = (begin(0), 0);
  for (int i = 0, n; i < 20; ++i, hits += n)
    n = graze(), assert(near_sparks() == n * 3);
  printf("polish: %d of 140 pellets hit, sparks agree\n", hits);
  assert(hits > 20 && hits < 120);
}

/**
 * @brief Sparks fall and are gone after their time
 *
 * @param none
 * @return none
 */
static void test_sparks(void) {
  float speed = (test_shot(), fx.sparks[0].vel.y);
  pretend(0);
  assert(fx.sparks[0].vel.y < speed && alive() == 3);
  for (int i = 0; i < 21; ++i)
    pretend(0);
  assert(alive() == 0);
}

/**
 * @brief Take health from the player and pretend it happened in a step
 *
 * @param damage health to take
 * @return none
 */
static void hurt(float damage) {
  with.player.health.hp -= damage;
  pretend(EV_HURT);
}

/**
 * @brief Damage turns the screen red and shakes it, more damage does it more
 *
 * @param none
 * @return none
 */
static void test_hurt(void) {
  begin(0), hurt(15.0f);
  assert(fabsf(fx.red - 0.5f) < 0.001f && fx.shake == fx.red);
  pretend(0);
  assert(fx.red < 0.5f && fx.red > 0.4f);
  hurt(60.0f);
  assert(fx.red == 1.0f && fx.white == 0.0f);
}

/**
 * @brief An item gives a white flash and nothing else
 *
 * @param none
 * @return none
 */
static void test_pickup(void) {
  begin(0), pretend(EV_PICKUP);
  assert(fx.white > 0.3f && fx.red == 0.0f && fx.shake == 0.0f);
  for (int i = 0; i < 30; ++i)
    pretend(0);
  assert(fx.white == 0.0f);
}

/**
 * @brief A rocket that is gone shakes the screen, less from far away
 *
 * @param none
 * @return none
 */
static void test_boom(void) {
  begin(0);
  Vector2 at = {with.player.pos.x + 7.0f, with.player.pos.y};
  with.ents[ENT_MAX - 1] = (ent_t){.kind = K_ROCKET, .pos = at}, pretend(0);
  assert(fx.shake == 0.0f && alive() == 0);
  with.ents[ENT_MAX - 1].kind = K_NONE, pretend(EV_BOOM);
  assert(fabsf(fx.shake - 0.5f) < 0.001f && alive() == 24);
}

/**
 * @brief Count the footsteps while walking a distance
 *
 * @param units distance
 * @return footsteps
 */
static int feet(float units) {
  int n = 0;
  begin(0);
  for (int i = 0; i < 60; ++i)
    with.player.pos.x += units / 60.0f, pretend(0), n += fx.footstep;
  return n;
}

/**
 * @brief One footstep for every two units, none for standing or teleporting
 *
 * @param none
 * @return none
 */
static void test_feet(void) {
  assert(feet(5.0f) == 2 && feet(0.0f) == 0);
  with.player.pos.x += 9.0f, pretend(EV_TELEPORT);
  assert(!fx.footstep && fx.walked == 0.0f);
  with.player.pos.x += 9.0f, with.player.vz = -1.0f, pretend(0);
  assert(!fx.footstep && fx.walked == 0.0f);
}

/**
 * @brief A quiet camera stays where it is, a shaking one stays close
 *
 * @param none
 * @return none
 */
static void test_camera(void) {
  Camera3D c = {.position = {3, 2, 1}, .target = {3, 2, 0}};
  begin(0);
  assert(Vector3Equals(polish_camera(&fx, c).position, c.position));
  for (fx.shake = 1.0f, fx.clock = 0; fx.clock < 600; ++fx.clock)
    assert(Vector3Distance(polish_camera(&fx, c).position, c.position) < 0.15f);
  assert(!Vector3Equals(polish_camera(&fx, c).position, c.position));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_same_game(), test_truth(), test_sparks(), test_pellets(), test_enemy();
  test_hurt(), test_pickup(), test_boom(), test_feet(), test_camera();
  puts("polish: every test passed");
  return 0;
}
```

## Build and run

```sh
make run
make test
```

Fire at a wall and look for the sparks. Let a grunt hit you. Walk, stop, and listen. `make test` says:

```text
polish: 23014 steps are the same with and without effects
polish: 79 of 140 pellets hit, sparks agree
polish: every test passed
```

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c
```

## Line by line

### `remember` and `polish_reset`

To notice a change you must know how it was before. `remember` stores the place of the player, health plus armor, and which slots held a rocket. `polish_reset` clears everything, sets the seed 64738 and remembers the start. The game calls it when a level begins and after loading. Without that call the first step after loading could look like a huge loss of health.

### `fade` and `wobble`

`fade` takes `speed * SIM_DT` away and stops at 0. With a speed of 2.5 a shake of 1.0 is gone after 0.4 seconds. `wobble` turns a random number from 0 to 1 into one from -1 to 1: 0.75 times 2 minus 1 is 0.5.

### `burst` and `fly`

`burst` throws sparks. `next` walks through the 64 slots and starts again at 0, because 64 % 64 is 0. So a new spark replaces the oldest one, and no memory is ever asked for. `fly` moves every spark by its speed times 1/60 of a second and pulls it down by 9 / 60 = 0.15 units per second in every step. After 0.35 seconds, 21 steps, its life is over.

### `meets`, `body_at` and `landing`

`body_at` finds the point of the shot that is closest to an enemy. `meets` asks three things there: is the enemy alive, is the shot between feet and head, and is it closer than the radius? `landing` starts with the distance to the wall and takes the smallest distance. A wall at 8 units and a grunt at 3 give 3.

### `pellet` and `land_pellets`

`pellet` makes the angle. With the shotgun, 0.09 is the largest one. A random number of 0.25 gives (0.5 - 1) times 0.09, that is -0.045 radians, about 2.6 degrees to one side. `land_pellets` does this for each pellet and throws three sparks at its end. The launcher is skipped: its `speed` is above 0, so it shoots a rocket and no pellets.

### `boom` and `find_booms`

A slot that held a rocket and is empty now means that a rocket exploded. Its last place is still in the slot. `boom` shakes less with distance. At 7 units it is 1 - 7 / 14 = 0.5, and from 14 units on nothing shakes. `fmaxf` keeps the stronger of two shakes, so many small ones do not add up.

### `feel` and `walk`

`feel` turns lost health into red and shaking. `Clamp` keeps the strength between 0.1 and 1.0. An item gives a white flash of 0.35. `walk` adds the way since the last step while the feet are on the floor.

### `polish_step` and `polish_camera`

`polish_step` fades first and then listens, so a new flash is seen at its full strength. `polish_camera` moves the camera along three sine waves with different speeds, which never look like a simple swing. The shake is squared: 1.0 stays 1.0, but 0.5 becomes 0.25, and small hits only tremble. At full strength each direction moves by at most 0.08 units. The camera is a copy, so aiming is not disturbed.

### `polish_load`, `polish_unload`, `polish_volume`, `polish_sound`

They load, free, adjust and play the footstep. A volume of 7 is a loudness of 0.7.

### `polish_sparks` and `polish_flash`

A spark is a small cube. It shrinks from 0.03 units to nothing and turns from yellow to red. `polish_flash` draws two see-through rectangles over the window. At strength 0 they are invisible.

### Changes in `game.c`

`enter_level` and loading reset the effects. The step of the game keeps `chance`, runs the effects, and plays the footstep. The new `draw_level` draws world, things, sparks, status bar and flash in this order. Sparks belong between `BeginMode3D` and `EndMode3D`, so a wall can hide them. The flash comes last and covers everything. While a menu is open the simulation does not step, so the effects stand still as well.

## Under the hood

- **Two files for one topic.** `polish.c` opens no window and plays no sound, so the tests can use it. `polish_draw.c` needs both.
- **The copy costs nothing.** The generator is a few bytes.
- **A small lie.** An enemy that dies from this very shot is already down when the effects look. The sparks of that shot fly at the wall behind it.
- **Flashes can hurt.** Quick, strong flashes are dangerous for some people. Ours fade softly and never cover everything. An option to turn them off is a good idea, see the exercises.

### What no test could see

Our first sparks were 0.12 units wide. Every test passed, and from ten units away they looked fine. Then we took pictures of the running game, with the player close to a wall. The sparks were yellow blocks, as big as the head of an enemy. A thing at half a unit fills twenty times as much of the picture's width as the same thing at ten units.

Now they are 0.03 units wide. Tests can check that sparks fly from the right place. Whether they look like sparks, only an eye can say. So look at your effects from far away and from close by.

## Testing

The most important test plays every level twice at the same time, once with effects and once without. The bot sends the same commands to both. After every step the events and the random numbers must agree, and every 60 steps both games are saved and the files are compared byte for byte. 23014 steps, no difference.

The second test asks if the sparks tell the truth. A grunt stands so that only its edge is in the line of fire. Twenty shots of seven pellets are fired, and the damage in the simulation says how many hit. The sparks near the grunt must say the same number.

That second test exists because of a broken version. I gave the effects the random numbers from **after** the step, and all my first tests still passed. The sparks flew somewhere near the right place, and nobody asked for more. With the new test this version fails, and so does one that takes a random number from the game.

What no test can say is whether it looks good. Play it.

## Common mistakes

- **Using the random numbers of the game.** Every recording and every test changes.
- **Forgetting to reset.** The first picture after loading flashes red.
- **Moving the player to shake the screen.** Move only the camera that draws.
- **Too much.** If you notice the effect instead of the hit, make it weaker.
- **Adding shakes together.** Take the strongest one.

## Checkpoint

Before moving on, check that you can say yes to each line:

- A shot at a wall makes sparks, and they fall.
- You hear 2 to 3 footsteps per second, and none while you stand.
- `make test` reports 23014 equal steps.
- You can explain what `chance` is and why it is taken before the step.

## Exercises

1. How red is the screen right after 12 points of damage, in parts of 1?
2. How many footsteps do you hear while walking 11 units from the start of a level?
3. Give the player one more small shake when a door starts to move. The event is called `EV_DOOR`.
4. Add an option "Effects" with "on" and "off" that turns off shaking and flashes.

## Answers

1. 12 / 30 = 0.4, and 0.4 times 0.45 is 0.18.
2. 11 / 2 is 5.5, so five.
3. In `feel`: `if (s->events & EV_DOOR) p->shake = fmaxf(p->shake, 0.3f);`. The test for equal games must still pass.
4. Add a row to the options like in `0xCA`, and pass a cleared `polish_t` to `polish_camera` and `polish_flash` when it is off. Never skip `polish_step` halfway through a level, or it compares with an old step later.

## What you learned

- Effects listen to the game and never change it.
- `const` lets the compiler guard that rule.
- Effects need random numbers of their own.
- A strength that jumps up and fades down is enough for many effects.
- Test that effects tell the truth, not only that they exist.

## Next

[Lesson 0xDB - Release Checklist](chapter-0xDB-release-checklist.md): is everything in the folder that belongs there, and nothing else? A program checks before we give the game away.
