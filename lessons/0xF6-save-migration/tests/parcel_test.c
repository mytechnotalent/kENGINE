/**
 * @file parcel_test.c
 * @brief Tests for the name and the checksum of a release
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

#include "parcel.h"
#include "raylib.h"
#include "version.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// File the test writes, and the file with its checksum.
#define DATA "build/parcel.bin"
#define SUMS "build/parcel.bin.sha256"
// Published SHA-256 checksum of the three letters abc.
#define ABC "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"

/**
 * @brief The name has the version, the system and the processor
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  char name[64];
  assert(parcel_name(name, sizeof(name), "macos", "arm64"));
  assert(strcmp(name, "kENGINE-" VERSION_TEXT "-macos-arm64") == 0);
  assert(!parcel_name(name, 10, "macos", "arm64"));
}

/**
 * @brief The checksum is the published one, and one bit changes it
 *
 * @param none
 * @return none
 */
static void test_hash(void) {
  char hash[PARCEL_HASH];
  SaveFileText(DATA, "abc");
  assert(parcel_hash(DATA, hash) && strcmp(hash, ABC) == 0);
  SaveFileText(DATA, "abb");
  assert(parcel_hash(DATA, hash) && strcmp(hash, ABC) != 0);
  assert(!parcel_hash("build/none.bin", hash));
}

/**
 * @brief Write a file and a line about it, then compare them
 *
 * @param text content of the file
 * @param line line of the checksum file
 * @return result of the check
 */
static bool agree(const char *text, const char *line) {
  SaveFileText(DATA, text), SaveFileText(SUMS, line);
  return parcel_check(DATA);
}

/**
 * @brief Only the right checksum with the right name is accepted
 *
 * @param none
 * @return none
 */
static void test_check(void) {
  assert(agree("abc", ABC "  parcel.bin\n"));
  assert(!agree("abd", ABC "  parcel.bin\n"));
  assert(!agree("abc", ABC "  other.bin\n"));
  assert(!agree("abc", "") && !agree("abc", "0" ABC "  parcel.bin\n"));
  remove(SUMS), assert(!parcel_check(DATA));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_name(), test_hash(), test_check();
  puts("parcel: name and checksum are right, a changed file is noticed");
  return 0;
}
