/**
 * @file calls_test.c
 * @brief Tests the reading of headers and the counting of calls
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

#include "calls.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A small raylib.h: two groups, a note, and comments behind the functions.
#define RAY                                                                    \
  "// A note\n\n// Window functions\n// NOTE: x\n"                             \
  "RLAPI void InitWindow(int w);  // Open it\n"                                \
  "RLAPI const char *GetName(void); // Its name\n\n"                           \
  "// Text functions\nRLAPI void DrawText(int x); // Draw\n"
// A small raymath.h: the title behind a dash, the comment above the function.
#define MATH                                                                   \
  "//----\n// Functions Definition - Utils math\n//----\n\n"                   \
  "// Clamp a value - quickly\nRMAPI float Clamp(float v)\n"

// Too large for the stack.
static calls_t calls;
static page_t page;

/**
 * @brief Fill the list from two small headers
 *
 * @param none
 * @return none
 */
static void read_headers(void) {
  static char ray[] = RAY, math[] = MATH;
  api_parse(&calls.api, "raylib.h", ray);
  api_parse(&calls.api, "raymath.h", math);
}

/**
 * @brief Name, signature, comment and group of every function are right
 *
 * @param none
 * @return none
 */
static void test_api(void) {
  const api_t *a = &calls.api;
  assert(a->count == 4 && a->group_count == 3 && api_find(a, "Init") < 0);
  assert(strcmp(a->rows[1].signature, "const char *GetName(void)") == 0);
  assert(strcmp(a->rows[0].about, "Open it") == 0 && a->rows[2].group == 1);
  assert(strcmp(a->rows[3].about, "Clamp a value - quickly") == 0);
  assert(strcmp(a->groups[2], "raymath.h: Utils math") == 0);
}

/**
 * @brief A lesson counts once, and a comment is not a call
 *
 * @param none
 * @return none
 */
static void test_uses(void) {
  char one[] = "// GetName()\nx = Clamp(2); Clamp(3); f(GetName);";
  char two[] = "Clamp(4); DrawText(5);";
  calls_code(&calls, one, 1), calls_code(&calls, two, 2);
  const use_t *u = &calls.uses[api_find(&calls.api, "Clamp")];
  assert(u->lessons == 2 && u->first == 1);
  assert(calls.uses[api_find(&calls.api, "GetName")].lessons == 0);
}

/**
 * @brief The teacher is the first lesson that both calls and names it
 *
 * @param none
 * @return none
 */
static void test_teacher(void) {
  char code[] = "Clamp(1);", none[] = "Clamp, DrawText and GetName.";
  char text[] = "`Clamp` keeps a value in a range.";
  calls_code(&calls, code, 5), calls_prose(&calls, none, 4);
  assert(!calls.uses[3].told);
  calls_prose(&calls, text, 5);
  assert(calls.uses[3].told && calls.uses[3].teacher == 5);
}

/**
 * @brief A listing in a chapter does not explain the function in it
 *
 * @param none
 * @return none
 */
static void test_listing(void) {
  char text[] = "```c\nDrawText(1);\n```\n";
  calls_prose(&calls, text, 2);
  assert(calls.uses[2].lessons == 1 && !calls.uses[2].told);
}

/**
 * @brief Only used functions are written, under the title of their group
 *
 * @param none
 * @return none
 */
static void test_write(void) {
  assert(calls_write(&calls, &page) == 2);
  assert(strstr(page.text, "### raylib.h: Text functions\n") != NULL);
  assert(strstr(page.text, "| Clamp a value - quickly | `0x05` | 3 |\n") !=
         NULL);
  assert(strstr(page.text, "Window") == NULL);
}

int main(void) {
  read_headers();
  test_api(), test_uses();
  test_teacher(), test_listing();
  test_write();
  printf("calls: headers, uses, teacher, listing, tables: ok\n");
  return 0;
}
