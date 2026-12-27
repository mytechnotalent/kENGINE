/**
 * @file game.c
 * @brief A procedurally drawn sprite sheet and its walk cycle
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
#include "anim.h"
#include "raylib.h"
#include "raymath.h"

// Sprite frame size in pixels.
#define FRAME_W 32
#define FRAME_H 32
// Frames in the walk cycle.
#define FRAMES 4
// Seconds per animation frame.
#define FRAME_TIME 0.12f
// On-screen magnification of one frame.
#define DRAW_SCALE 4
// Drawn sprite size and half of it.
#define DRAW_SIZE (FRAME_W * DRAW_SCALE)
#define HALF (DRAW_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 220.0f

// The walk-cycle animation.
static anim_t walk;
// Sprite sheet on the GPU.
static Texture2D sheet;
// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Draw one frame of the creature into the sheet
 *
 * @param img sheet image
 * @param i frame index
 * @return none
 */
static void draw_frame(Image *img, int i) {
  int x = i * FRAME_W;
  ImageDrawRectangle(img, x + 8, 8, 16, 16, MAROON);
  ImageDrawRectangle(img, x + 8, 24, 6, 4 + (i % 2) * 4, DARKGRAY);
  ImageDrawRectangle(img, x + 18, 24, 6, 8 - (i % 2) * 4, DARKGRAY);
}

/**
 * @brief Build the sprite sheet image
 *
 * @param none
 * @return four frames side by side
 */
static Image sheet_image(void) {
  Image img = GenImageColor(FRAME_W * FRAMES, FRAME_H, BLANK);
  for (int i = 0; i < FRAMES; ++i)
    draw_frame(&img, i);
  return img;
}

/**
 * @brief Upload the sprite sheet and release the CPU copy
 *
 * @param none
 * @return none
 */
static void sheet_load(void) {
  Image img = sheet_image();
  sheet = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Read the movement keys
 *
 * @param none
 * @return direction in {-1, 0, 1} per axis
 */
static Vector2 read_move(void) {
  float x = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  x -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float y = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  y -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  return (Vector2){x, y};
}

/**
 * @brief Play the walk cycle while moving, hold frame 0 while idle
 *
 * @param dt seconds since the last frame
 * @param moving whether the player moved
 * @return none
 */
static void update_anim(float dt, bool moving) {
  if (moving)
    anim_update(&walk, dt);
  else
    anim_start(&walk, FRAMES, FRAME_TIME);
}

/**
 * @brief Move the player inside the window and animate it
 *
 * @param dt seconds since the last frame
 * @param move direction
 * @return none
 */
static void update_player(float dt, Vector2 move) {
  player.x += move.x * SPEED * dt;
  player.y += move.y * SPEED * dt;
  player.x = Clamp(player.x, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y, HALF, SCREEN_H - HALF);
  update_anim(dt, move.x != 0.0f || move.y != 0.0f);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt, read_move());
}

/**
 * @brief Draw the current animation frame at the player position
 *
 * @param none
 * @return none
 */
static void draw_sprite(void) {
  Rectangle src = {(float)(walk.frame * FRAME_W), 0.0f, FRAME_W, FRAME_H};
  Rectangle dst = {player.x - HALF, player.y - HALF, DRAW_SIZE, DRAW_SIZE};
  DrawTexturePro(sheet, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
}

/**
 * @brief Draw the whole sheet with the current frame outlined
 *
 * @param none
 * @return none
 */
static void draw_frames(void) {
  float y = 340.0f, scale = 2.0f;
  DrawTextureEx(sheet, (Vector2){20, y}, 0.0f, scale, LIGHTGRAY);
  Rectangle r = {20 + walk.frame * FRAME_W * scale, y, FRAME_W * scale,
                 FRAME_H * scale};
  DrawRectangleLinesEx(r, 2.0f, MAROON);
}

/**
 * @brief Draw the controls and the frame counter
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("WASD/arrows move - the walk cycle plays while moving", 10, 10, 16,
           GRAY);
  DrawText(TextFormat("frame: %d   fps: %d", walk.frame, GetFPS()), 10, 30, 16,
           DARKGRAY);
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
  draw_sprite();
  draw_frames();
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
 * @brief Set up the player, sheet and animation
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  sheet_load();
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  anim_start(&walk, FRAMES, FRAME_TIME);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x08: Animation");
  SetTargetFPS(60);
  game_init();
  loop();
  UnloadTexture(sheet), CloseWindow();
  return 0;
}
