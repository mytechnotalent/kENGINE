/**
 * @file game.c
 * @brief Switching between animation clips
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
#include "animsys.h"
#include "raylib.h"

// Clip names by index.
static const char *NAMES[] = {"idle", "walk", "attack"};
// Actor colors by clip.
static const Color COLORS[] = {GRAY, GREEN, MAROON};

// The actor's animation.
static player_t anim;

/**
 * @brief Draw the actor at the current frame
 *
 * @param none
 * @return none
 */
static void draw_actor(void) {
  int f = anim_frame(&anim);
  Color c = COLORS[anim.current % 3];
  float s = 40.0f + 8.0f * (float)f;
  DrawRectangle((int)(400.0f - s / 2.0f), (int)(225.0f - s / 2.0f), (int)s,
                (int)s, c);
}

/**
 * @brief Draw the clip state, the blend bar and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s  frame %d  %.0f%%", NAMES[anim.current],
                      anim_frame(&anim), anim_progress(&anim) * 100.0f),
           10, 10, 16, DARKGRAY);
  DrawRectangle(10, 40, (int)(anim_blend(&anim) * 200.0f), 8, MAROON);
  DrawText("1 idle  2 walk  3 attack  Esc quit", 10, 60, 16, GRAY);
}

/**
 * @brief Read the clip keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_ONE))
    anim_play(&anim, 0);
  if (IsKeyPressed(KEY_TWO))
    anim_play(&anim, 1);
  if (IsKeyPressed(KEY_THREE))
    anim_play(&anim, 2);
}

/**
 * @brief Advance the animation and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  anim_update(&anim, GetFrameTime());
  update_keys();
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
  draw_actor();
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

/**
 * @brief Open the window and add the clips
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x38: Animation");
  anim_init(&anim);
  anim_add(&anim, (clip_t){4, 6.0f, ANIM_LOOP});
  anim_add(&anim, (clip_t){6, 10.0f, ANIM_LOOP});
  anim_add(&anim, (clip_t){4, 14.0f, ANIM_ONCE});
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
