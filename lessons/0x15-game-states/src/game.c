/**
 * @file game.c
 * @brief Title, play, pause and game over as a stack of states
 * @author Kevin Thomas
 * @date 2026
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
#include "states.h"
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 260.0f

/**
 * @brief Callbacks for one state
 */
typedef struct {
  void (*enter)(void);      // Called once after a push.
  void (*update)(float dt); // Called every frame on top.
  void (*draw)(void);       // Called every frame, bottom state first.
} state_def_t;

// Active state stack.
static state_stack_t stack;
// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Center the player on screen
 *
 * @param none
 * @return none
 */
static void reset_player(void) {
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
}

/**
 * @brief Replace the top state
 *
 * @param id new state
 * @return none
 */
static void go(state_id_t id) {
  states_pop(&stack);
  states_push(&stack, id);
}

/**
 * @brief Title screen: wait for Enter
 *
 * @param dt seconds since the last frame, unused
 * @return none
 */
static void title_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_ENTER))
    go(STATE_PLAY);
}

/**
 * @brief Draw the title screen
 *
 * @param none
 * @return none
 */
static void title_draw(void) {
  DrawText("kENGINE", 300, 140, 60, MAROON);
  DrawText("press Enter to play", 300, 220, 20, DARKGRAY);
}

/**
 * @brief Enter the play state with a fresh player
 *
 * @param none
 * @return none
 */
static void play_enter(void) { reset_player(); }

/**
 * @brief Move the player with the keys, inside the window
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  player.x = Clamp(player.x + dx * SPEED * dt, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y + dy * SPEED * dt, HALF, SCREEN_H - HALF);
}

/**
 * @brief Playing: move, pause or die
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void play_update(float dt) {
  move_player(dt);
  if (IsKeyPressed(KEY_P))
    states_push(&stack, STATE_PAUSE);
  else if (IsKeyPressed(KEY_K))
    go(STATE_OVER);
}

/**
 * @brief Draw the play state
 *
 * @param none
 * @return none
 */
static void play_draw(void) {
  DrawRectangle((int)(player.x - HALF), (int)(player.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
  DrawText("WASD move   P pause   K die", 10, 10, 16, GRAY);
}

/**
 * @brief Paused: wait for P
 *
 * @param dt seconds since the last frame, unused
 * @return none
 */
static void pause_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_P))
    states_pop(&stack);
}

/**
 * @brief Draw the pause overlay
 *
 * @param none
 * @return none
 */
static void pause_draw(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){255, 255, 255, 200});
  DrawText("PAUSED", 340, 200, 40, MAROON);
  DrawText("press P to resume", 310, 250, 20, DARKGRAY);
}

/**
 * @brief Game over: wait for Enter
 *
 * @param dt seconds since the last frame, unused
 * @return none
 */
static void over_update(float dt) {
  (void)dt;
  if (IsKeyPressed(KEY_ENTER))
    go(STATE_TITLE);
}

/**
 * @brief Draw the game over screen
 *
 * @param none
 * @return none
 */
static void over_draw(void) {
  DrawText("GAME OVER", 300, 180, 50, RED);
  DrawText("press Enter for the title", 290, 250, 20, DARKGRAY);
}

// Behavior of each state, indexed by state_id_t.
static const state_def_t DEFS[STATE_COUNT] = {
    [STATE_TITLE] = {NULL, title_update, title_draw},
    [STATE_PLAY] = {play_enter, play_update, play_draw},
    [STATE_PAUSE] = {NULL, pause_update, pause_draw},
    [STATE_OVER] = {NULL, over_update, over_draw},
};

/**
 * @brief Behavior of the state on top
 *
 * @param none
 * @return definition, or NULL when the stack is empty
 */
static const state_def_t *current(void) {
  int id = states_top(&stack);
  return id >= 0 ? &DEFS[id] : NULL;
}

/**
 * @brief Run the enter callback of a newly pushed state
 *
 * @param none
 * @return none
 */
static void enter_if_new(void) {
  int id = states_entered(&stack);
  if (id >= 0 && DEFS[id].enter)
    DEFS[id].enter();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  const state_def_t *s = current();
  if (s && s->update)
    s->update(GetFrameTime());
  enter_if_new();
}

/**
 * @brief Draw every state on the stack, bottom first
 *
 * @param none
 * @return none
 */
static void draw_states(void) {
  for (int i = 0; i < states_depth(&stack); ++i) {
    const state_def_t *s = &DEFS[stack.ids[i]];
    if (s->draw)
      s->draw();
  }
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
  draw_states();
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
 * @brief Start the title state
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  states_init(&stack);
  states_push(&stack, STATE_TITLE);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x15: States");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
