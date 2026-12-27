/**
 * @file config_test.c
 * @brief Tests for the settings table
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

#include "config.h"
#include "textfile.h"
#include <assert.h>

/**
 * @brief Defaults are the documented values
 *
 * @param none
 * @return none
 */
static void test_defaults(void) {
  config_t c = config_default();
  assert(c.width == 800 && c.height == 450);
  assert(c.fps == 60 && c.speed == 240.0f);
}

/**
 * @brief Known keys are applied
 *
 * @param none
 * @return none
 */
static void test_set(void) {
  config_t c = config_default();
  assert(config_set(&c, "width", "1024"));
  assert(config_set(&c, "speed", "312.5"));
  assert(c.width == 1024 && c.speed == 312.5f);
}

/**
 * @brief Out-of-range values are clamped
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  config_t c = config_default();
  assert(config_set(&c, "width", "99999"));
  assert(config_set(&c, "fps", "1"));
  assert(c.width == 3840 && c.fps == 10);
}

/**
 * @brief Numbers too big for an int still clamp to the right end
 *
 * @param none
 * @return none
 */
static void test_huge(void) {
  config_t c = config_default();
  assert(config_set(&c, "width", "4294967297"));
  assert(c.width == 3840);
  assert(config_set(&c, "width", "-4294967296000"));
  assert(c.width == 320);
}

/**
 * @brief Words that strtof reads as a number are refused
 *
 * @param none
 * @return none
 */
static void test_not_finite(void) {
  config_t c = config_default();
  assert(!config_set(&c, "speed", "nan"));
  assert(!config_set(&c, "speed", "inf"));
  assert(!config_set(&c, "speed", "1e999"));
  assert(c.speed == 240.0f);
}

/**
 * @brief Bad values and unknown keys change nothing
 *
 * @param none
 * @return none
 */
static void test_invalid(void) {
  config_t c = config_default();
  assert(!config_set(&c, "width", "abc"));
  assert(!config_set(&c, "nope", "1"));
  assert(c.width == 800);
}

/**
 * @brief A key = value file is loaded, comments and spaces included
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  config_t c = config_default();
  assert(file_write("build/cfg.txt", "width = 1000\n# comment\nspeed=90\n"));
  config_load(&c, "build/cfg.txt");
  assert(c.width == 1000 && c.speed == 90.0f);
}

/**
 * @brief --key value pairs are applied
 *
 * @param none
 * @return none
 */
static void test_args(void) {
  config_t c = config_default();
  char *argv[] = {"game", "--width", "1200", "--speed", "480"};
  config_args(&c, 5, argv);
  assert(c.width == 1200 && c.speed == 480.0f);
}

/**
 * @brief A stray word or a bad pair does not hide the pairs after it
 *
 * @param none
 * @return none
 */
static void test_stray(void) {
  config_t c = config_default();
  char *argv[] = {"game", "oops",  "--width", "1200", "--nope",
                  "5",    "--fps", "--speed", "480",  "--height"};
  config_args(&c, 10, argv);
  assert(c.width == 1200 && c.speed == 480.0f);
  assert(c.fps == 60 && c.height == 450);
}

/**
 * @brief Arguments override the file
 *
 * @param none
 * @return none
 */
static void test_precedence(void) {
  config_t c = config_default();
  file_write("build/pre.txt", "width = 1000\n");
  config_load(&c, "build/pre.txt");
  char *argv[] = {"game", "--width", "555"};
  config_args(&c, 3, argv);
  assert(c.width == 555);
}

int main(void) {
  test_defaults(), test_set(), test_clamp(), test_huge();
  test_not_finite(), test_invalid(), test_load(), test_args();
  test_stray(), test_precedence();
  return 0;
}
