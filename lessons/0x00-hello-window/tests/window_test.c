/**
 * @file window_test.c
 * @brief Tests for the window loop using fake raylib functions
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

#include "window.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Frames requested from the fake window.
static int g_frames;
// FPS requested from the fake window.
static int g_fps;
// Frames drawn.
static int g_drawn;
// Times the window was closed.
static int g_closed;
// Title the window was opened with.
static char g_title[64];

void InitWindow(int width, int height, const char *title) {
  assert(width == WINDOW_WIDTH);
  assert(height == WINDOW_HEIGHT);
  snprintf(g_title, sizeof(g_title), "%s", title);
}

void SetTargetFPS(int fps) { g_fps = fps; }

bool WindowShouldClose(void) { return g_frames++ >= 3; }

void BeginDrawing(void) {}

void ClearBackground(Color color) { (void)color; }

void DrawText(const char *text, int x, int y, int size, Color color) {
  (void)text, (void)x, (void)y, (void)size, (void)color;
  ++g_drawn;
}

void EndDrawing(void) {}

void CloseWindow(void) { ++g_closed; }

/**
 * @brief The loop draws three frames, closes once and returns 0
 *
 * @param none
 * @return none
 */
static void test_lifecycle(void) {
  assert(window_run() == 0);
  assert(g_fps == 60);
  assert(g_drawn == 3);
  assert(g_closed == 1);
  assert(strcmp(g_title, "kENGINE - Lesson 0x00: Hello, Window") == 0);
}

int main(void) {
  test_lifecycle();
  return 0;
}
