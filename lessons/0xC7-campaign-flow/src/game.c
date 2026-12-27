/**
 * @file game.c
 * @brief The Lesson 0xC7 game: the whole campaign, level after level
 * @author Kevin Thomas
 * @date December 26, 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "audio.h"
#include "bot.h"
#include "campaign.h"
#include "flow.h"
#include "hud.h"
#include "sim.h"
#include "raymath.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"
#include <math.h>
#include <stddef.h>

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Volume of the sounds, 0 to 10.
#define VOLUME 7
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Texts between the levels.
#define COUNTS "kills %d of %d   items %d of %d   secrets %d of %d"
#define WON_TEXT "The campaign is won. Enter: a new run"
#define DEAD_TEXT "You died. Enter: try this level again"

/**
 * @brief What the window shows
 */
typedef enum {
  PAGE_LEVEL, // The level, alive or dead.
  PAGE_TALLY, // Counters of the level just finished.
  PAGE_END,   // Counters of the whole campaign.
} page_t;

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// What the window shows.
static page_t page;
// The bot, and whether it plays instead of you.
static bot_t bot;
static bool watching;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;

/**
 * @brief Load the current level of the run and start the clock
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool enter_level(void) {
  bool ok = flow_enter(&flow, &sim);
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), bot = (bot_t){0};
  page = PAGE_LEVEL;
  return ok;
}

/**
 * @brief Two keys as one number
 *
 * @param plus key for 1
 * @param minus key for -1
 * @return -1, 0 or 1
 */
static float axis(int plus, int minus) {
  return (float)(IsKeyDown(plus) - IsKeyDown(minus));
}

/**
 * @brief Weapon asked for with the keys 1 to 4
 *
 * @param none
 * @return weapon number from 1, 0 for none
 */
static int read_weapon(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      return i + 1;
  return 0;
}

/**
 * @brief Read the trigger, the weapon keys and the use key
 *
 * @param none
 * @return none
 */
static void collect_hands(void) {
  int weapon = read_weapon();
  pending.fire = IsKeyDown(KEY_LEFT_CONTROL) || IsMouseButtonDown(0);
  pending.use = pending.use || IsKeyPressed(KEY_E);
  pending.weapon = weapon != 0 ? weapon : pending.weapon;
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  Vector2 mouse = Vector2Scale(GetMouseDelta(), MOUSE_TURN);
  float keys = axis(KEY_RIGHT, KEY_LEFT) * KEY_TURN * GetFrameTime();
  pending.forward = axis(KEY_W, KEY_S), pending.strafe = axis(KEY_D, KEY_A);
  pending.turn += keys + mouse.x, pending.tilt -= mouse.y;
  collect_hands();
}

/**
 * @brief Run one simulation step
 *
 * The bot thinks along even while you play, so B hands over at once.
 *
 * @param none
 * @return none
 */
static void step(void) {
  cmd_t c = bot_think(&bot, &sim);
  last_eye = sim_eye(&sim);
  sim_tick(&sim, watching ? &c : &pending);
  audio_events(sim.events, sim.player.weapon);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Start a new run with F1, F2 or F3
 *
 * @param none
 * @return true when one of the keys went down
 */
static bool read_new_run(void) {
  for (int i = 0; i < 3; ++i)
    if (IsKeyPressed(KEY_F1 + i))
      return flow_new(&flow, i), true;
  return false;
}

/**
 * @brief Enter goes on: next level, another try, or a new run at the end
 *
 * @param none
 * @return true when a level has to be loaded
 */
static bool read_enter(void) {
  bool waits = page != PAGE_LEVEL || sim.status == SIM_DEAD;
  if (!waits || !IsKeyPressed(KEY_ENTER))
    return false;
  if (page == PAGE_END)
    flow_new(&flow, flow.skill);
  return true;
}

/**
 * @brief Read the keys that change the run, and B for the bot
 *
 * @param none
 * @return false when a map cannot be read
 */
static bool read_keys(void) {
  bool again = page == PAGE_LEVEL && IsKeyPressed(KEY_R);
  watching = watching != IsKeyPressed(KEY_B);
  return !(read_new_run() || read_enter() || again) || enter_level();
}

/**
 * @brief Count a finished level once and show its results
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (page == PAGE_LEVEL && sim.status == SIM_DONE)
    page = flow_finish(&flow, &sim) ? PAGE_TALLY : PAGE_END;
}

/**
 * @brief Run the steps this frame owes
 *
 * @param none
 * @return false when a map cannot be read
 */
static bool update(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  check_end();
  return read_keys();
}

/**
 * @brief Draw one line of text in the middle
 *
 * @param y distance from the top in pixels
 * @param text text
 * @param c color
 * @return none
 */
static void draw_center(int y, const char *text, Color c) {
  DrawText(text, (WIDTH - MeasureText(text, 26)) / 2, y, 26, c);
}

/**
 * @brief Draw the counters
 *
 * @param t counters
 * @return none
 */
static void draw_counts(const tally_t *t) {
  const char *text = TextFormat(COUNTS, t->kills, t->enemies, t->items,
                                t->item_total, t->secrets, t->secret_total);
  draw_center(HEIGHT / 2 - 10, text, RAYWHITE);
}

/**
 * @brief Draw a headline, a time and counters
 *
 * @param title headline
 * @param t counters
 * @param ticks steps played
 * @return none
 */
static void draw_tally(const char *title, const tally_t *t, int ticks) {
  float seconds = (float)ticks * SIM_DT;
  draw_center(HEIGHT / 2 - 100, title, GOLD);
  draw_center(HEIGHT / 2 - 50,
              TextFormat("time %.1f s   score %d", seconds, t->score),
              RAYWHITE);
  draw_counts(t);
}

/**
 * @brief Draw the results of the level just finished
 *
 * @param none
 * @return none
 */
static void draw_level_end(void) {
  const stage_t *done = &CAMPAIGN[flow.level - 1], *next = done + 1;
  draw_tally(done->name, &sim.tally, sim.tick);
  draw_center(HEIGHT / 2 + 30, TextFormat("par %d s", done->par), RAYWHITE);
  draw_center(HEIGHT / 2 + 90, TextFormat("Enter: on to %s", next->name), GOLD);
}

/**
 * @brief Draw the page that waits for Enter, if there is one
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  if (page == PAGE_TALLY)
    draw_level_end();
  if (page == PAGE_END)
    draw_tally(WON_TEXT, &flow.total, flow.ticks);
  if (sim.status == SIM_DEAD)
    draw_center(HEIGHT / 2, DEAD_TEXT, GOLD);
}

/**
 * @brief The boss, once it has noticed the player
 *
 * @param none
 * @return boss, or NULL when it sleeps, is dead or does not exist
 */
static const ent_t *awake_boss(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (sim.ents[i].kind == K_BOSS && sim.ents[i].awake && !sim.ents[i].dead)
      return &sim.ents[i];
  return NULL;
}

/**
 * @brief Draw the health of the boss as a bar at the top
 *
 * @param e boss, NULL draws nothing
 * @return none
 */
static void draw_boss(const ent_t *e) {
  if (e == NULL)
    return;
  float part = fmaxf(0.0f, e->hp / KINDS[K_BOSS].hp);
  Rectangle bar = {(float)WIDTH * 0.25f, 64.0f, (float)WIDTH * 0.5f, 14.0f};
  DrawRectangleRec(bar, Fade(BLACK, 0.6f));
  bar.width *= part, DrawRectangleRec(bar, part > 0.5f ? ORANGE : RED);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  float alpha = ticker_alpha(&ticker);
  BeginDrawing();
  ClearBackground(BLACK);
  view_draw(&sim, view_camera(&sim, last_eye, alpha, VIEW_ANGLE));
  draw_boss(awake_boss()), draw_result();
  EndDrawing();
}

/**
 * @brief Load the sounds and pictures
 *
 * @param none
 * @return true when every file was found
 */
static bool load_files(void) {
  bool ok = audio_load();
  audio_volume(VOLUME);
  return world_load() && sprites_load() && hud_load() && ok;
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, "kENGINE");
  DisableCursor();
  flow_new(&flow, 1);
  return load_files() && enter_level();
}

int game_run(void) {
  bool ok = start();
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  hud_unload(), sprites_unload(), world_unload(), audio_unload();
  CloseWindow();
  return ok ? 0 : 1;
}
