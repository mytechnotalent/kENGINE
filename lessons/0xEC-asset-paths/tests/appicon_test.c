/**
 * @file appicon_test.c
 * @brief Test for the icon picture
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

#include "appicon.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>

/**
 * @brief The picture has the right size, and the yellow K is in it
 *
 * @param none
 * @return none
 */
static void test_picture(void) {
  Image icon = LoadImage("assets/icon.png");
  assert(IsImageValid(icon) && icon.width == 256 && icon.height == 256);
  assert(GetImageColor(icon, 122, 170).r > 200);
  UnloadImage(icon);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_picture();
  assert(!appicon_set("assets/no-icon.png"));
  puts("appicon: the picture is right, a missing one is refused");
  return 0;
}
