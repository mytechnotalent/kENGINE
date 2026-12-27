/**
 * @file game.c
 * @brief The Lesson 0xC2 game: walk, collect and open doors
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
#include "campaign.h"
#include "sim.h"
#include "raymath.h"
#include "sprites.h"
#include "ticker.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Levels so far. The game starts with the last one.
#define LEVELS 2
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Text at the exit.
#define DONE_TEXT                                                              \
  "%s: %.1f s, items %d of %d, secrets %d of %d. R: again  N: next map"

// Level in play.
static sim_t sim;
// Its place in the campaign, from 0.
static int level = LEVELS - 1;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;

/**
 * @brief Load the level and start the clock
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool enter_level(void) {
  bool ok = sim_load(&sim, CAMPAIGN[level].file, 1);
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim);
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
  pending.use = pending.use || IsKeyPressed(KEY_E);
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false;
}

/**
 * @brief Start again on R, and go to the next map on N
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool read_keys(void) {
  bool next = IsKeyPressed(KEY_N);
  if (next)
    level = (level + 1) % LEVELS;
  return (!next && !IsKeyPressed(KEY_R)) || enter_level();
}

/**
 * @brief Run the steps this frame owes
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool update(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  return read_keys();
}

/**
 * @brief Camera at the player's eyes, between the last two steps
 *
 * @param none
 * @return camera
 */
static Camera3D camera(void) {
  Vector3 eye = Vector3Lerp(last_eye, sim_eye(&sim), ticker_alpha(&ticker));
  return (Camera3D){.position = eye,
                    .target = Vector3Add(eye, sim_look(&sim)),
                    .up = {0.0f, 1.0f, 0.0f},
                    .fovy = VIEW_ANGLE,
                    .projection = CAMERA_PERSPECTIVE};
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
 * @brief Draw what the player carries in one line at the bottom
 *
 * @param p player
 * @return none
 */
static void draw_status(const player_t *p) {
  const char *text = TextFormat(
      "health %d  armor %d  bullets %d  shells %d  rockets %d  keys %s%s%s",
      (int)p->health.hp, (int)p->health.armor, p->ammo[AMMO_BULLETS],
      p->ammo[AMMO_SHELLS], p->ammo[AMMO_ROCKETS], p->keys[0] ? "red " : "",
      p->keys[1] ? "blue " : "", p->keys[2] ? "yellow" : "");
  DrawText(text, 20, HEIGHT - 36, 22, RAYWHITE);
}

/**
 * @brief Draw the result at the exit
 *
 * @param none
 * @return none
 */
static void draw_done(void) {
  const tally_t *t = &sim.tally;
  const char *text =
      TextFormat(DONE_TEXT, CAMPAIGN[level].name, (float)sim.tick * SIM_DT,
                 t->items, t->item_total, t->secrets, t->secret_total);
  draw_center(HEIGHT / 2, text, RAYWHITE);
}

/**
 * @brief Draw the message, and the result at the exit
 *
 * @param none
 * @return none
 */
static void draw_text(void) {
  if (sim.message_time > 0.0f)
    draw_center(26, sim.message, GOLD);
  if (sim.status == SIM_DONE)
    draw_done();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  Camera3D c = camera();
  BeginDrawing(), ClearBackground(BLACK);
  BeginMode3D(c), world_draw(&sim.level, c.position);
  sprites_draw(&sim, c.position), EndMode3D();
  draw_text(), draw_status(&sim.player);
  EndDrawing();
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
  return world_load() && sprites_load() && enter_level();
}

int game_run(void) {
  bool ok = start();
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  sprites_unload(), world_unload(), CloseWindow();
  return ok ? 0 : 1;
}
