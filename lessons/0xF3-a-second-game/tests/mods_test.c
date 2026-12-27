/**
 * @file mods_test.c
 * @brief Tests for files that replace files of the game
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

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "mods.h"
#include "flow.h"
#include "raylib.h"
#include <assert.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#endif

// Folder with the mods of the test, and the file that receives complaints.
#define FOLDER "build/mods"
#define LOG "build/mods.log"

// Run and level for the test with a map.
static flow_t flow;
static sim_t sim;
// Receives complaints.
static FILE *complaints;

/**
 * @brief Copy a file into a mod
 *
 * @param from file
 * @param to name below the folder with the mods
 * @return none
 */
static void copy(const char *from, const char *to) {
  int size;
  char path[256];
  snprintf(path, sizeof(path), "%s/%s", FOLDER, to);
  unsigned char *data = LoadFileData(from, &size);
  assert(data != NULL && MakeDirectory(GetDirectoryPath(path)) == 0);
  assert(SaveFileData(path, data, size)), UnloadFileData(data);
}

/**
 * @brief Write a picture into a mod
 *
 * @param to name below the folder with the mods
 * @param w width
 * @param h height
 * @return none
 */
static void paint(const char *to, int w, int h) {
  Image i = GenImageColor(w, h, RED);
  MakeDirectory(FOLDER "/first/maps"), MakeDirectory(FOLDER "/second");
  assert(ExportImage(i, TextFormat("%s/%s", FOLDER, to))), UnloadImage(i);
}

/**
 * @brief Whether the file for an asset comes from a certain place
 *
 * @param asset file of the game
 * @param from name below the folder with the mods, NULL for the game itself
 * @return true when it does
 */
static bool comes(const char *asset, const char *from) {
  const char *file = mods_file(asset);
  if (from == NULL)
    return file == asset;
  return strcmp(file, TextFormat("%s/%s", FOLDER, from)) == 0;
}

/**
 * @brief Whether the complaints name a reason
 *
 * @param text words to look for
 * @return true when they do
 */
static bool said(const char *text) {
  fflush(complaints);
  char *all = LoadFileText(LOG);
  bool found = all != NULL && strstr(all, text) != NULL;
  return UnloadFileText(all), found;
}

/**
 * @brief Without mods every file is the one of the game
 *
 * @param none
 * @return none
 */
static void test_none(void) {
  assert(mods_open("build/no-such-folder", NULL) == 0);
  assert(comes("assets/tiles.png", NULL) && mods_count() == 0);
  assert(mods_open("", NULL) == 0 && comes("assets/tiles.png", NULL));
}

/**
 * @brief The first mod in the alphabet wins, the second fills the gaps
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  paint("first/tiles.png", 512, 512), paint("second/tiles.png", 512, 512);
  copy("assets/items.png", "second/items.png");
  assert(mods_open(FOLDER, complaints) == 2 && comes("assets/boss.png", NULL));
  assert(strcmp(mods_name(0), "first") == 0);
  assert(comes("assets/tiles.png", "first/tiles.png"));
  assert(comes("assets/items.png", "second/items.png"));
}

/**
 * @brief Pictures that do not fit are refused, the next mod gets its turn
 *
 * @param none
 * @return none
 */
static void test_pictures(void) {
  paint("first/items.png", 64, 64), copy("changes.txt", "first/boss.png");
  assert(comes("assets/items.png", "second/items.png"));
  assert(said("first: items.png must be a PNG of"));
  assert(comes("assets/boss.png", NULL) && said("first: boss.png must be"));
}

/**
 * @brief Sounds and maps that do not fit are refused
 *
 * @param none
 * @return none
 */
static void test_misfits(void) {
  copy("changes.txt", "first/sfx/door.ogg");
  copy("changes.txt", "first/maps/level2.json");
  assert(comes("assets/sfx/door.ogg", NULL) && said("door.ogg is no sound"));
  assert(comes("assets/maps/level2.json", NULL) && said("level2.json missing"));
}

/**
 * @brief A sound and a map of a mod reach the game
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  copy("assets/sfx/boom.ogg", "first/sfx/click.ogg");
  copy("assets/maps/level2.json", "first/maps/level1.json");
  assert(comes("assets/sfx/click.ogg", "first/sfx/click.ogg"));
  assert(flow_enter(&flow, &sim) && sim.level.map.width == 32);
  mods_close();
  assert(flow_enter(&flow, &sim) && sim.level.map.width == 28);
}

/**
 * @brief Nobody can ask for a file outside of a mod
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  copy("assets/tiles.png", "outside.png"), mods_open(FOLDER, complaints);
  assert(FileExists(FOLDER "/first/../outside.png"));
  assert(comes("assets/../outside.png", NULL) && said("not allowed"));
  assert(comes("/etc/passwd", NULL) && comes("changes.txt", NULL));
  assert(mods_count() == 2 && said("outside.png: it is not the right kind"));
}

#ifndef _WIN32
/**
 * @brief Links inside of a mod and a linked mod are refused
 *
 * @param none
 * @return none
 */
static void test_links(void) {
  assert(symlink("../../../assets/grunt.png", FOLDER "/first/grunt.png") == 0);
  assert(symlink("../../assets", FOLDER "/zlinked") == 0);
  assert(FileExists(FOLDER "/first/grunt.png"));
  assert(mods_open(FOLDER, complaints) == 2 && said("zlinked: it is a link"));
  assert(comes("assets/grunt.png", NULL) && said("grunt.png is a link"));
}
#else
/**
 * @brief Making links needs special rights on Windows, so nothing is tested
 *
 * @param none
 * @return none
 */
static void test_links(void) { puts("mods: links NOT TESTED"); }
#endif

/**
 * @brief The report names exactly the files that are replaced
 *
 * @param none
 * @return none
 */
static void test_report(void) {
  assert(mods_open(FOLDER, NULL) == 2);
  assert(mods_report(complaints) == 4);
  assert(said("assets/tiles.png <- first/tiles.png"));
  assert(said("assets/items.png <- second/items.png"));
}

/**
 * @brief Remove what an earlier run has left behind
 *
 * @param none
 * @return none
 */
static void sweep(void) {
  remove(FOLDER "/first/grunt.png"), remove(FOLDER "/zlinked");
  MakeDirectory(FOLDER);
  FilePathList l = LoadDirectoryFilesEx(FOLDER, NULL, true);
  for (unsigned i = 0; i < l.count; ++i)
    remove(l.paths[i]);
  UnloadDirectoryFiles(l);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE), sweep();
  complaints = fopen(LOG, "w"), assert(complaints != NULL);
  test_none(), test_order(), test_pictures(), test_misfits(), test_play();
  test_outside(), test_links(), test_report();
  puts("mods: right files replaced, misfits, outsiders and links refused");
  return fclose(complaints);
}
