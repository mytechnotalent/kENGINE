/**
 * @file version_test.c
 * @brief Tests of the version number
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

#include "codec.h"
#include "notes.h"
#include "savegame.h"
#include "version.h"
#include <assert.h>
#include <string.h>

// Save file of the test, and the place of the version in it.
#define SAVE_FILE "build/version.sav"
#define VERSION_AT 4

// Run, level, and the bytes of the file.
static flow_t flow;
static sim_t sim;
static unsigned char bytes[SAVE_MAX];

/**
 * @brief The text is made of the three numbers, and the title of the text
 *
 * @param none
 * @return none
 */
static void test_text(void) {
  char want[32], title[48];
  snprintf(want, sizeof(want), "%d.%d.%d", VERSION_MAJOR, VERSION_MINOR,
           VERSION_PATCH);
  snprintf(title, sizeof(title), "kENGINE %s", want);
  assert(strcmp(VERSION_TEXT, want) == 0);
  assert(strcmp(VERSION_TITLE, title) == 0);
}

/**
 * @brief The newest release notes belong to this version
 *
 * @param none
 * @return none
 */
static void test_notes(void) {
  static notes_t n;
  assert(notes_load(&n, "changes.txt"));
  assert(strcmp(n.versions[0], VERSION_TEXT) == 0);
}

/**
 * @brief Read the save file into the buffer
 *
 * @param none
 * @return number of bytes
 */
static size_t take(void) {
  FILE *f = fopen(SAVE_FILE, "rb");
  assert(f != NULL);
  size_t n = fread(bytes, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Write the buffer to the save file
 *
 * @param n number of bytes
 * @return none
 */
static void put(size_t n) {
  FILE *f = fopen(SAVE_FILE, "wb");
  assert(f != NULL && fwrite(bytes, 1, n, f) == n && fclose(f) == 0);
}

/**
 * @brief Whether a save file of another version can be loaded
 *
 * The checksum is made to fit, so that only the version can be the reason.
 *
 * @param version version of the format to write into the file
 * @return true when the game loads it
 */
static bool loads(unsigned char version) {
  size_t n = take();
  bytes[VERSION_AT] = version;
  codec_t end = {bytes, n, n - 4, true, true};
  uint32_t crc = codec_crc(bytes, n - 4);
  codec_u32(&end, &crc), put(n);
  return save_read(SAVE_FILE, &flow, &sim);
}

/**
 * @brief A new save is loaded, one that only claims another version is not
 *
 * @param none
 * @return none
 */
static void test_save(void) {
  flow_new(&flow, 1);
  assert(flow_enter(&flow, &sim) && save_write(SAVE_FILE, &flow, &sim));
  assert(take() > 8 && bytes[VERSION_AT] == SAVE_VERSION);
  assert(!loads(SAVE_VERSION + 1) && !loads(0) && !loads(1));
  assert(loads(SAVE_VERSION));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_text(), test_notes(), test_save();
  puts("version: title, notes and saves are fine in " VERSION_TEXT);
  return 0;
}
