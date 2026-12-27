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
#include "binds.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "savegame.h"
#include "settings.h"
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
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

/**
 * @brief Screens
 */
typedef enum {
  ON_TITLE,   // First menu.
  ON_LOAD,    // Slots to load.
  ON_SAVE,    // Slots to save.
  ON_OPTIONS, // Options.
  ON_KEYS,    // Keys.
  ON_INTRO,   // Story.
  ON_PLAY,    // The game.
  ON_TALLY,   // Results of a level.
  ON_DEAD,    // The player lost.
  ON_END,     // Results of the run.
  ON_COUNT,   // Number of screens.
} screen_t;

// Rows of the title menu.
enum { ROW_NEW, ROW_LOAD, ROW_SAVE, ROW_OPTIONS, ROW_QUIT, TITLE_ROWS };
// Texts of these rows.
static const char *const TITLE_TEXT[TITLE_ROWS] = {
    "New game", "Load game", "Save game", "Options", "Quit"};

// Screens these rows open.
static const screen_t TITLE_TO[TITLE_ROWS] = {ON_INTRO, ON_LOAD, ON_SAVE,
                                              ON_OPTIONS, ON_TITLE};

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
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// True while the keys screen waits for a key.
static bool waiting;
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
// Line below the menus.
static const char *note = "";

/**
 * @brief Go to a screen and pick its first row
 *
 * @param to screen
 * @return none
 */
static void open_screen(screen_t to) { screen = to, pick = 0, note = ""; }

/**
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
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
 * @brief Move the pick with the up and down keys
 *
 * @param count rows of the menu
 * @return none
 */
static void move_pick(int count) {
  int step = pressed(KEY_DOWN) - pressed(KEY_UP);
  pick = menu_move(pick, count, step);
  note = step != 0 ? "" : note;
}

/**
 * @brief Do what the picked row of the title menu says
 *
 * @param none
 * @return none
 */
static void choose_title(void) {
  int row = pick;
  running = row != ROW_QUIT;
  if (row == ROW_NEW)
    new_game();
  else if (row != ROW_SAVE || playing)
    open_screen(TITLE_TO[row]);
}

/**
 * @brief Update the title menu, where Escape goes back to a waiting level
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  move_pick(TITLE_ROWS);
  if (pressed(KEY_ENTER))
    choose_title();
  else if (pressed(KEY_ESCAPE) && playing)
    resume();
}

/**
 * @brief Load the picked slot and play it
 *
 * @param none
 * @return none
 */
static void load_slot(void) {
  if (save_read(save_path(pick), &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Save to the picked slot
 *
 * @param none
 * @return none
 */
static void save_slot(void) {
  bool ok = save_write(save_path(pick), &flow, &sim);
  note = ok ? "Saved" : "Not saved!";
}

/**
 * @brief Update the slots to load or to save
 *
 * @param none
 * @return none
 */
static void update_slots(void) {
  move_pick(SAVE_SLOTS);
  if (pressed(KEY_ENTER))
    screen == ON_SAVE ? save_slot() : load_slot();
  else if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
}

/**
 * @brief Change the picked option with the left and right keys
 *
 * @param none
 * @return none
 */
static void change_option(void) {
  int step = pressed(KEY_RIGHT) - pressed(KEY_LEFT);
  if (step != 0)
    settings_change(&settings, (option_t)pick, step), apply_settings();
}

/**
 * @brief Do what the picked row of the options says
 *
 * @param none
 * @return none
 */
static void use_option(void) {
  if (pick < OPT_COUNT)
    change_option();
  else if (pressed(KEY_ENTER))
    open_screen(ON_KEYS);
}

/**
 * @brief Update the options
 *
 * @param none
 * @return none
 */
static void update_options(void) {
  move_pick(OPT_COUNT + 1);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
  else
    use_option();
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
    binds_set(&binds, (action_t)pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update the keys screen
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  move_pick(ACT_COUNT);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_OPTIONS);
  else
    waiting = pressed(KEY_ENTER);
}

/**
 * @brief Update the keys screen, or wait for the new key
 *
 * @param none
 * @return none
 */
static void update_binds(void) { waiting ? update_binding() : update_keys(); }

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

// Function that updates or draws one screen.
typedef void (*screen_fn)(void);

// What updates every screen.
static const screen_fn UPDATE[ON_COUNT] = {
    [ON_TITLE] = update_title, [ON_LOAD] = update_slots,
    [ON_SAVE] = update_slots,  [ON_OPTIONS] = update_options,
    [ON_KEYS] = update_binds,  [ON_INTRO] = update_pages,
    [ON_PLAY] = update_play,   [ON_TALLY] = update_pages,
    [ON_DEAD] = update_pages,  [ON_END] = update_pages};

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
 * @brief Draw the slots
 *
 * @param none
 * @return none
 */
static void draw_slots(void) {
  menu_title(screen == ON_SAVE ? "Save game" : "Load game");
  for (int i = 0; i < SAVE_SLOTS; ++i)
    menu_row(i, TextFormat("Slot %d", i + 1), "", i == pick);
  menu_note(0.92f, note);
}

/**
 * @brief Text on the right side of an option
 *
 * @param row option number
 * @return value, the view in degrees
 */
static const char *option_value(int row) {
  return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
}

/**
 * @brief Draw the options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  menu_title("Options");
  for (int i = 0; i < OPT_COUNT; ++i)
    menu_row(i, OPTIONS[i].name, option_value(i), i == pick);
  menu_row(OPT_COUNT, "keys", "", pick == OPT_COUNT);
}

/**
 * @brief Text on the right side of an action
 *
 * @param row action number
 * @return name of its key
 */
static const char *key_value(int row) {
  bool wanted = waiting && row == pick;
  return wanted ? "press a key" : binds_key(binds.key[row]);
}

/**
 * @brief Draw the keys
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  menu_title("Keys");
  for (int i = 0; i < ACT_COUNT; ++i)
    menu_row(i, binds_action((action_t)i), key_value(i), i == pick);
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
 * @brief Draw the page after a defeat
 *
 * @param none
 * @return none
 */
static void draw_dead(void) {
  menu_title("You died");
  menu_note(0.8f, "Enter: try again");
}

/**
 * @brief Draw the story
 *
 * @param none
 * @return none
 */
static void draw_intro(void) { intro_draw(&intro); }

/**
 * @brief Draw no menu, for the running game
 *
 * @param none
 * @return none
 */
static void draw_nothing(void) {}

// What draws every screen over the level.
static const screen_fn DRAW[ON_COUNT] = {
    [ON_TITLE] = draw_title,  [ON_LOAD] = draw_slots,
    [ON_SAVE] = draw_slots,   [ON_OPTIONS] = draw_options,
    [ON_KEYS] = draw_keys,    [ON_INTRO] = draw_intro,
    [ON_PLAY] = draw_nothing, [ON_TALLY] = draw_tally,
    [ON_DEAD] = draw_dead,    [ON_END] = draw_ending};

/**
 * @brief Draw the level, also behind the menus
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = screen == ON_PLAY ? ticker_alpha(&ticker) : 1.0f;
  if (playing || screen == ON_DEAD)
    view_draw(&sim, view_camera(&sim, last_eye, alpha, angle));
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
  DRAW[screen]();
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
  hud_unload(), sprites_unload(), world_unload(), audio_unload();
  CloseWindow();
}

int game_run(void) {
  bool ok = running = start();
  open_screen(ON_TITLE);
  while (running && !WindowShouldClose())
    UPDATE[screen](), update_cursor(), draw();
  stop();
  return ok ? 0 : 1;
}
