/**
 * @file doctor.c
 * @brief Puts the three parts of the setup check together
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#include "doctor.h"
#include "page.h"
#include "raylib.h"
#include "setup.h"
#include <stdio.h>

// Said when the window does not open.
#define NO_WINDOW "did not open; is the display asleep?"

// The report.
static page_t page;

/**
 * @brief Add the language version and the raylib version
 *
 * Both numbers come from the compiler, so this file proves that raylib.h was
 * found.
 *
 * @param p page
 * @return none
 */
static void add_library(page_t *p) {
  page_add(p, "\nC standard    %ld\n", (long)__STDC_VERSION__);
  page_add(p, "raylib.h      %s, the book was tested with 6.2\n",
           RAYLIB_VERSION);
}

/**
 * @brief Open a window that is never shown
 *
 * @param p page
 * @return 0 when it opened, 1 otherwise
 */
static int add_window(page_t *p) {
  SetConfigFlags(FLAG_WINDOW_HIDDEN), InitWindow(320, 180, "doctor");
  bool open = IsWindowReady();
  page_add(p, "window        %s\n", open ? "opened and closed" : NO_WINDOW);
  if (open)
    CloseWindow();
  return !open;
}

int doctor_run(void) {
  SetTraceLogLevel(LOG_NONE);
  int problems = setup_check(&page);
  add_library(&page);
  problems += add_window(&page);
  page_add(&page, "\n%s\n", problems ? "Not ready, see above." : "Ready.");
  return page_show(&page, NULL, "") && problems == 0 ? 0 : 1;
}
