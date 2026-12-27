/**
 * @file game.c
 * @brief The game loop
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
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "raymath.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Difficulty: 0 easy, 1 normal, 2 hard.
#define SKILL 1
// Sound volume, 0 to 10.
#define VOLUME 7
// View angle in degrees.
#define VIEW_ANGLE 70.0f
// Radians per mouse pixel.
#define MOUSE_SPEED 0.0024f
// Turning speed with keys, in radians per second.
#define KEY_TURN 2.7f

/**
 * @brief Screens
 */
typedef enum {
  ON_TITLE, // First menu.
  ON_INTRO, // Story.
  ON_PLAY,  // The game.
  ON_TALLY, // Results of a level.
  ON_DEAD,  // The player lost.
  ON_END,   // Results of the run.
} screen_t;

// Rows of the title menu.
enum { ROW_NEW, ROW_QUIT, TITLE_ROWS };
// Texts of these rows.
static const char *const TITLE_TEXT[TITLE_ROWS] = {"New game", "Quit"};

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Current screen.
static screen_t screen;
// Current row of a menu.
static int pick;
// True while a level waits behind the menus.
static bool playing;
// Story.
static intro_t intro;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// False after the player chose to quit.
static bool running;

/**
 * @brief Go to a screen and pick its first row
 *
 * @param to screen
 * @return none
 */
static void open_screen(screen_t to) { screen = to, pick = 0; }

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim);
  open_screen(ON_PLAY), playing = true;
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
 * @brief Start a new run with the story
 *
 * @param none
 * @return none
 */
static void new_game(void) {
  flow_new(&flow, SKILL), intro = (intro_t){0};
  open_screen(ON_INTRO), playing = false;
}

/**
 * @brief Whether a menu key went down on this frame, with a click
 *
 * @param key raylib key
 * @return 1 or 0
 */
static int pressed(int key) {
  bool down = IsKeyPressed(key);
  if (down)
    audio_click();
  return down;
}

/**
 * @brief Do what the picked row of the title menu says
 *
 * @param none
 * @return none
 */
static void choose_title(void) {
  running = pick != ROW_QUIT;
  if (pick == ROW_NEW)
    new_game();
}

/**
 * @brief Update the title menu, where Escape goes back to a waiting level
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  pick = menu_move(pick, TITLE_ROWS, pressed(KEY_DOWN) - pressed(KEY_UP));
  if (pressed(KEY_ENTER))
    choose_title();
  else if (pressed(KEY_ESCAPE) && playing)
    resume();
}

/**
 * @brief Difference of two keys as a number
 *
 * @param plus raylib key that counts as 1
 * @param minus raylib key that counts as -1
 * @return -1, 0 or 1
 */
static float axis(int plus, int minus) {
  return (float)(IsKeyDown(plus) - IsKeyDown(minus));
}

/**
 * @brief Number key pressed on this frame
 *
 * @param none
 * @return weapon number from 1, 0 for none
 */
static int weapon_key(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      return i + 1;
  return 0;
}

/**
 * @brief Turn the keys and the mouse into one command
 *
 * @param none
 * @return command, with use and weapon only on the frame the key went down
 */
static cmd_t read_keys(void) {
  Vector2 m = Vector2Scale(GetMouseDelta(), MOUSE_SPEED);
  cmd_t c = {.weapon = weapon_key(), .use = IsKeyPressed(KEY_E)};
  c.forward = axis(KEY_W, KEY_S), c.strafe = axis(KEY_D, KEY_A), c.tilt = -m.y;
  c.turn = axis(KEY_RIGHT, KEY_LEFT) * KEY_TURN * GetFrameTime() + m.x;
  return c.fire = IsKeyDown(KEY_LEFT_CONTROL) || IsMouseButtonDown(0), c;
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = read_keys();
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
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending);
  audio_events(sim.events, sim.player.weapon);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Open the results when the level is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_PLAYING)
    return;
  playing = false, screen = ON_DEAD;
  if (sim.status == SIM_DONE)
    screen = flow_finish(&flow, &sim) ? ON_TALLY : ON_END;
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
    open_screen(ON_TITLE);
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
  if (screen == ON_INTRO)
    next = intro_tick(&intro, next, GetFrameTime());
  if (next)
    screen == ON_END ? open_screen(ON_TITLE) : enter_level();
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (screen == ON_TITLE)
    update_title();
  else
    screen == ON_PLAY ? update_play() : update_pages();
}

/**
 * @brief Draw the title menu
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  menu_title("kENGINE");
  for (int i = 0; i < TITLE_ROWS; ++i)
    menu_row(i, TITLE_TEXT[i], "", i == pick);
}

/**
 * @brief Large text of the results
 *
 * @param none
 * @return text
 */
static const char *headline(void) {
  if (screen == ON_DEAD)
    return "You died";
  if (screen == ON_END)
    return "The keep is dark again";
  return CAMPAIGN[flow.level - 1].name;
}

/**
 * @brief Draw the results in two lines
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  const tally_t *t = screen == ON_END ? &flow.total : &sim.tally;
  menu_title(headline());
  menu_note(0.45f, TextFormat("Kills: %d of %d", t->kills, t->enemies));
  menu_note(0.9f, "Enter");
}

/**
 * @brief Draw the level, also behind the menus
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float alpha = screen == ON_PLAY ? ticker_alpha(&ticker) : 1.0f;
  if (playing || screen == ON_DEAD)
    view_draw(&sim, view_camera(&sim, last_eye, alpha, VIEW_ANGLE));
}

/**
 * @brief Draw the menu, story or results of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (screen == ON_TITLE)
    draw_title();
  if (screen == ON_INTRO)
    intro_draw(&intro);
  if (screen > ON_PLAY)
    draw_page();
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
  bool play = screen == ON_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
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
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  return audio_volume(VOLUME), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload(), audio_unload();
  CloseWindow();
}

int game_run(void) {
  bool ok = running = start();
  open_screen(ON_TITLE);
  while (running && !WindowShouldClose())
    update(), update_cursor(), draw();
  stop();
  return ok ? 0 : 1;
}
