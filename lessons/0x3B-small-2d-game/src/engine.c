/**
 * @file engine.c
 * @brief The engine loop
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

#include "engine.h"
#include "raylib.h"

void engine_init(engine_t *e, const char *title, int width, int height) {
  e->title = title, e->width = width, e->height = height;
  systems_init(&e->systems);
}

/**
 * @brief Run one frame: update, then draw
 *
 * @param e engine
 * @return none
 */
static void frame(engine_t *e) {
  float dt = GetFrameTime();
  systems_update(&e->systems, dt);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  systems_draw(&e->systems);
  EndDrawing();
}

void engine_run(engine_t *e) {
  InitWindow(e->width, e->height, e->title);
  SetTargetFPS(60);
  while (!WindowShouldClose())
    frame(e);
  CloseWindow();
}
