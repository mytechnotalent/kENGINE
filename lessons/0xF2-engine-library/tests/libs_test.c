/**
 * @file libs_test.c
 * @brief Tests for the library check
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

#include "libs.h"
#include "raylib.h"
#include <assert.h>
#include <string.h>

// Files the test writes.
#define IN "build/libs_in.txt"
#define OUT "build/libs_out.txt"

// Text of otool -L for a program with raylib outside, and one with it inside.
static const char OUTSIDE[] =
    "kengine:\n"
    "\t/opt/homebrew/opt/raylib/lib/libraylib.620.dylib "
    "(compatibility version 620.0.0, current version 6.2.0)\n"
    "\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0)\n";
static const char INSIDE[] =
    "kengine:\n"
    "\t/System/Library/Frameworks/Cocoa.framework/Versions/A/Cocoa "
    "(compatibility version 1.0.0)\n"
    "\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0)\n";

/**
 * @brief Let the check read a text
 *
 * @param text text of otool -L
 * @return result of the check
 */
static int judge(const char *text) {
  FILE *f = fopen(IN, "w");
  assert(f != NULL && fputs(text, f) >= 0 && fclose(f) == 0);
  FILE *in = fopen(IN, "r"), *out = fopen(OUT, "w");
  assert(in != NULL && out != NULL);
  int n = libs_foreign(in, out);
  return fclose(in), fclose(out), n;
}

/**
 * @brief Only two folders belong to macOS
 *
 * @param none
 * @return none
 */
static void test_system(void) {
  assert(libs_system("/usr/lib/libSystem.B.dylib"));
  assert(libs_system("/System/Library/Frameworks/IOKit.framework/IOKit"));
  assert(!libs_system("/usr/local/lib/libraylib.dylib"));
  assert(!libs_system("/opt/homebrew/lib/libraylib.dylib"));
  assert(!libs_system("@rpath/libraylib.dylib"));
}

/**
 * @brief The foreign library is counted and named
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  assert(judge(OUTSIDE) == 1);
  char *text = LoadFileText(OUT);
  assert(strstr(text, "libraylib.620.dylib") && !strstr(text, "libSystem"));
  UnloadFileText(text);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_system(), test_outside();
  assert(judge(INSIDE) == 0);
  assert(judge("") == -1 && judge("kengine: is not an object file\n") == -1);
  puts("libs: a library from Homebrew is found, those of macOS are fine");
  return 0;
}
