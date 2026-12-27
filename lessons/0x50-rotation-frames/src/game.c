/**
 * @file game.c
 * @brief Viewing one actor from every rotation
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "game.h"
#include "rotation.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Frames in the generated sheet.
#define FRAMES 16
// Cell size in pixels.
#define CELL 32
// Size of the actor on screen, three times the cell.
#define SHOWN 96.0f
// The actor's position.
static const Vector2 ACTOR = {400, 225};

// The sprite sheet.
static Texture2D sheet;
// Current rotation frame.
static int frame;
// Rotation frames in use.
static int rotations = 8;

/**
 * @brief Draw one arrow frame into the sheet
 *
 * @param img sheet image
 * @param i frame index
 * @return none
 */
static void draw_frame(Image *img, int i) {
  int x = i * CELL;
  float a = (float)i * (2.0f * PI / (float)FRAMES);
  ImageDrawCircle(img, x + CELL / 2, CELL / 2, 10, MAROON);
  ImageDrawLine(img, x + CELL / 2, CELL / 2,
                x + CELL / 2 + (int)(10.0f * sinf(a)),
                CELL / 2 + (int)(10.0f * cosf(a)), DARKGRAY);
}

/**
 * @brief Build the 16-frame sheet image
 *
 * @param none
 * @return image
 */
static Image sheet_image(void) {
  Image img = GenImageColor(FRAMES * CELL, CELL, BLANK);
  for (int i = 0; i < FRAMES; ++i)
    draw_frame(&img, i);
  return img;
}

/**
 * @brief Load the sheet texture
 *
 * @param none
 * @return texture
 */
static Texture2D load_sheet(void) {
  Image img = sheet_image();
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Draw the actor with the current frame, mirrored when needed
 *
 * @param none
 * @return none
 */
static void draw_actor(void) {
  int stored = rotation_stored(frame, rotations) * (FRAMES / rotations);
  bool flip = rotation_mirror(frame, rotations);
  Rectangle dst = {ACTOR.x, ACTOR.y, SHOWN, SHOWN};
  DrawTexturePro(sheet, rotation_source(stored, CELL, flip), dst,
                 (Vector2){SHOWN / 2, SHOWN / 2}, 0.0f, WHITE);
}

/**
 * @brief Draw the whole sheet with the current cell outlined
 *
 * @param none
 * @return none
 */
static void draw_sheet(void) {
  DrawTextureEx(sheet, (Vector2){20, 390}, 0.0f, 1.0f, LIGHTGRAY);
  Rectangle r = {20 + (frame * (FRAMES / rotations)) * CELL, 390, CELL, CELL};
  DrawRectangleLinesEx(r, 2.0f, MAROON);
}

/**
 * @brief Draw the rotation and frame line
 *
 * @param none
 * @return none
 */
static void draw_rot_line(void) {
  const char *mirror = rotation_mirror(frame, rotations) ? "  (mirror)" : "";
  DrawText(TextFormat("rotations %d   frame %d   stored %d%s", rotations, frame,
                      rotation_stored(frame, rotations), mirror),
           10, 10, 20, DARKGRAY);
}

/**
 * @brief Draw the frame values and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Vector2 m = GetMousePosition();
  float a = atan2f(m.x - ACTOR.x, m.y - ACTOR.y) * RAD2DEG;
  draw_rot_line();
  DrawText(TextFormat("angle %.0f deg", a), 10, 40, 16, GRAY);
  DrawText("1/2/3: 4, 8, 16 rotations   Esc quit", 10, 60, 16, GRAY);
}

/**
 * @brief Read the rotation count keys
 *
 * @param none
 * @return none
 */
static void read_rotations(void) {
  if (IsKeyPressed(KEY_ONE))
    rotations = 4;
  if (IsKeyPressed(KEY_TWO))
    rotations = 8;
  if (IsKeyPressed(KEY_THREE))
    rotations = 16;
}

/**
 * @brief Read the mouse and the rotation count keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_rotations();
  frame = rotation_frame(GetMousePosition(), ACTOR, rotations);
}

/**
 * @brief Draw the eye line, the actor and the sheet
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLineV(ACTOR, GetMousePosition(), LIGHTGRAY);
  DrawCircleV(ACTOR, 4.0f, DARKGRAY);
  draw_actor();
  draw_sheet();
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
  draw_scene();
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
 * @brief Open the window and load the sheet
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x50: Rotation Frames");
  sheet = load_sheet();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(sheet);
  CloseWindow();
  return 0;
}
