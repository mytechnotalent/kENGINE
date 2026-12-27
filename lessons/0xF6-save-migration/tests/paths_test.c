/**
 * @file paths_test.c
 * @brief Tests for finding folders and replacing files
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

#include "paths.h"
#include "raylib.h"
#include "savegame.h"
#include "selfcheck.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Folder of the lesson, with a slash at the end.
static char lesson[1024];
// Values of the three variables in the pretended environment.
static const char *home, *xdg, *appdata;
// Number of renames that still work, for a disk that fails.
static int luck;
// Level for the save files.
static flow_t flow;
static sim_t sim;

/**
 * @brief Look up a variable in the pretended environment
 *
 * @param name name
 * @return value, NULL when it is not set
 */
static const char *fake_env(const char *name) {
  if (strcmp(name, "HOME") == 0)
    return home;
  return strcmp(name, "APPDATA") == 0 ? appdata : xdg;
}

/**
 * @brief Ask for the user folder of a system
 *
 * @param os system
 * @return folder, empty when there is none
 */
static const char *folder(os_t os) {
  static char out[PATHS_MAX];
  return paths_user_folder(os, fake_env, out, sizeof(out)) ? out : "";
}

/**
 * @brief Whether a system uses a folder
 *
 * @param os system
 * @param want expected folder
 * @return true when it does
 */
static bool uses(os_t os, const char *want) {
  return strcmp(folder(os), want) == 0;
}

/**
 * @brief Every system has its own place
 *
 * @param none
 * @return none
 */
static void test_systems(void) {
  home = "/home/ana", xdg = "/data/ana", appdata = "C:\\Users\\Ana";
  assert(uses(OS_LINUX, "/data/ana/kENGINE"));
  assert(uses(OS_WINDOWS, "C:\\Users\\Ana\\kENGINE"));
  assert(uses(OS_MACOS, "/home/ana/Library/Application Support/kENGINE"));
  xdg = NULL;
  assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
}

/**
 * @brief Empty and incomplete values are not used
 *
 * @param none
 * @return none
 */
static void test_bad_values(void) {
  home = "/home/ana", xdg = "", appdata = "Roaming";
  assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
  xdg = "data", assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
  assert(uses(OS_WINDOWS, ""));
  appdata = "\\\\server\\ana";
  assert(uses(OS_WINDOWS, "\\\\server\\ana\\kENGINE"));
}

/**
 * @brief Without any variable there is no folder
 *
 * @param none
 * @return none
 */
static void test_no_values(void) {
  home = xdg = appdata = NULL;
  assert(uses(OS_MACOS, "") && uses(OS_LINUX, "") && uses(OS_WINDOWS, ""));
}

/**
 * @brief A name that does not fit is refused instead of cut
 *
 * @param none
 * @return none
 */
static void test_long(void) {
  char out[18];
  xdg = "/data/ana";
  assert(paths_user_folder(OS_LINUX, fake_env, out, 18));
  assert(!paths_user_folder(OS_LINUX, fake_env, out, 17));
}

/**
 * @brief Start with the user folder inside build/
 *
 * @param program folder of the program
 * @return true when the assets were found
 */
static bool begin(const char *program) {
  static char data[1100];
  snprintf(data, sizeof(data), "%sbuild/data dir", lesson), xdg = data;
  return paths_begin(OS_LINUX, fake_env, program);
}

/**
 * @brief Without a place for files the game still starts, but cannot save
 *
 * @param none
 * @return none
 */
static void test_no_folder(void) {
  home = xdg = NULL;
  assert(paths_begin(OS_LINUX, fake_env, lesson));
  assert(paths_user("slot1.sav")[0] == '\0' && !selfcheck_saves());
  assert(!FileExists(".tmp"));
}

/**
 * @brief From the folder "/" the assets next to the program are found
 *
 * @param none
 * @return none
 */
static void test_beside(void) {
  assert(ChangeDirectory("/") == 0 && !begin("/nowhere/"));
  assert(begin(lesson) && FileExists("assets/tiles.png"));
  assert(strstr(paths_user("slot1.sav"), "/data dir/kENGINE/slot1.sav"));
  assert(DirectoryExists(TextFormat("%sbuild/data dir/kENGINE", lesson)));
  assert(selfcheck_saves() && !FileExists(paths_user("check.sav")));
}

/**
 * @brief Make a small app with one picture in build/
 *
 * @param none
 * @return none
 */
static void make_app(void) {
  assert(MakeDirectory("build/t.app/Contents/MacOS") == 0);
  assert(MakeDirectory("build/t.app/Contents/Resources/assets") == 0);
  FileCopy("assets/tiles.png",
           "build/t.app/Contents/Resources/assets/tiles.png");
}

/**
 * @brief Starting alone creates no folder
 *
 * @param none
 * @return none
 */
static void test_late(void) {
  char data[1100];
  snprintf(data, sizeof(data), "%sbuild/never", lesson), xdg = data;
  assert(paths_begin(OS_LINUX, fake_env, lesson));
  assert(!DirectoryExists("build/never"));
}

/**
 * @brief Inside an app the assets in Resources are found first
 *
 * @param none
 * @return none
 */
static void test_bundle(void) {
  make_app();
  assert(begin(TextFormat("%sbuild/t.app/Contents/MacOS/", lesson)));
  assert(strstr(GetWorkingDirectory(), "/t.app/Contents/Resources") != NULL);
  assert(ChangeDirectory(lesson) == 0);
}

/**
 * @brief Rename as Windows does it: an existing file is never replaced
 *
 * @param from old name
 * @param to new name
 * @return 0 on success
 */
static int windows_rename(const char *from, const char *to) {
  return FileExists(to) || luck-- <= 0 ? -1 : rename(from, to);
}

/**
 * @brief Write a word into two files and replace the second by the first
 *
 * @param renames number of renames that work
 * @return true when the replacement says it worked
 */
static bool replace(int renames) {
  luck = renames;
  SaveFileText("build/r.tmp", "new"), SaveFileText("build/r.sav", "old");
  return paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav");
}

/**
 * @brief Whether the saved file has a text, and no old file lies around
 *
 * @param text expected text
 * @return true when both are right
 */
static bool holds(const char *text) {
  char *have = LoadFileText("build/r.sav");
  bool ok = have != NULL && strcmp(have, text) == 0;
  UnloadFileText(have);
  return ok && !FileExists("build/r.sav.old");
}

/**
 * @brief The old file is replaced, or kept when something goes wrong
 *
 * @param none
 * @return none
 */
static void test_replace(void) {
  assert(replace(9) && holds("new") && !FileExists("build/r.tmp"));
  assert(!replace(0) && holds("old"));
  assert(!FileExists("build/r.sav.old") && FileExists("build/r.tmp"));
}

/**
 * @brief A missing new file changes nothing, a missing old one is no problem
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  replace(0), remove("build/r.tmp"), luck = 9;
  assert(!paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav"));
  assert(holds("old"));
  SaveFileText("build/r.tmp", "new"), remove("build/r.sav");
  assert(paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav"));
  assert(holds("new"));
}

/**
 * @brief Saving twice into the same slot works and leaves one file
 *
 * @param none
 * @return none
 */
static void test_save(void) {
  assert(begin(lesson) && flow_enter(&flow, &sim));
  const char *path = paths_user(save_path(0));
  assert(save_write(path, &flow, &sim) && save_write(path, &flow, &sim));
  assert(save_read(path, &flow, &sim));
  assert(!FileExists(TextFormat("%s.tmp", path)));
  assert(!FileExists(TextFormat("%s.old", path)));
}

/**
 * @brief Everything about the name of the user folder
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  test_systems(), test_bad_values(), test_no_values(), test_long();
}

int main(void) {
  SetTraceLogLevel(LOG_NONE), paths_app("kENGINE", "assets/tiles.png");
  snprintf(lesson, sizeof(lesson), "%s/", GetWorkingDirectory());
  test_names(), test_no_folder(), test_beside(), test_late();
  test_bundle(), test_replace(), test_missing(), test_save();
  puts("paths: three systems, assets from anywhere, files replaced safely");
  return 0;
}
