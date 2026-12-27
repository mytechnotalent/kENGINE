/**
 * @file setup.c
 * @brief Checks that the tools of the book are installed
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

#include "setup.h"
#include "raylib.h"
#include "version.h"
#include <stdio.h>

// Output kept from a version command.
#define OUTPUT_MAX 1024
// Folder of a macOS app.
#define APP(name) "/Applications/" name ".app/Contents/MacOS/"

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#else
FILE *popen(const char *command, const char *mode);
int pclose(FILE *f);
#endif

// Every tool, the needed ones first.
static const tool_t TOOLS[] = {
    {"clang", "clang --version", "21.0.0", true, "compiler"},
    {"make", "make --version", "3.81", true, "runs the Makefile"},
    {"python3", "python3 --version", "3.15.2", false, "gate.py"},
    {"clang-format", "clang-format --version", "22.1.8", false,
     "layout of code"},
    {"lldb", "lldb --version", "2103.0.34.407", false, "debugger"},
    {"git", "git --version", "2.48.1", false, "history"},
    {"sox", "sox --version", "-", false, "sounds"},
#ifdef __APPLE__
    {"Aseprite", APP("Aseprite") "aseprite --version", "1.3.18.6", false,
     "pictures"},
    {"Tiled", APP("Tiled") "Tiled --version", "1.12.2", false, "maps"},
#else
    {"Aseprite", "aseprite --version", "1.3.18.6", false, "pictures"},
    {"Tiled", "tiled --version", "1.12.2", false, "maps"},
#endif
};
// Words for verdict_t.
static const char *const WORDS[] = {"ok", "newer", "older", "runs", "MISSING"};

verdict_t setup_judge(const tool_t *t, const char *output, char *found) {
  bool any = output != NULL && version_find(output, found);
  int diff = any ? version_compare(found, t->tested) : 0;
  if (!any)
    return found[0] = '\0', output ? SETUP_RUNS : SETUP_MISSING;
  return diff == 0 ? SETUP_OK : diff > 0 ? SETUP_NEWER : SETUP_OLDER;
}

/**
 * @brief Run a command and keep the start of its output
 *
 * @param command command
 * @param out receives the text
 * @return out, or NULL when the command failed
 */
static const char *run_command(const char *command, char out[OUTPUT_MAX]) {
  FILE *f = popen(TextFormat("%s 2>&1", command), "r");
  if (f == NULL)
    return NULL;
  size_t n = fread(out, 1, OUTPUT_MAX - 1, f);
  out[n] = '\0';
  return pclose(f) == 0 ? out : NULL;
}

/**
 * @brief Check one tool and write its row
 *
 * @param p page
 * @param t tool
 * @return 1 when it is needed and missing, 0 otherwise
 */
static int check_tool(page_t *p, const tool_t *t) {
  char output[OUTPUT_MAX], found[VERSION_TEXT];
  verdict_t v = setup_judge(t, run_command(t->command, output), found);
  page_add(p, "%-13s %-8s %-14s %-14s %-8s %s\n", t->name,
           t->needed ? "needed" : "optional", t->tested, found, WORDS[v],
           t->use);
  return t->needed && v == SETUP_MISSING;
}

int setup_check(page_t *p) {
  int missing = 0, count = (int)(sizeof(TOOLS) / sizeof(TOOLS[0]));
  page_add(p, "%-13s %-8s %-14s %-14s %-8s %s\n", "tool", "", "tested with",
           "found", "verdict", "use");
  for (int i = 0; i < count; ++i)
    missing += check_tool(p, &TOOLS[i]);
  return missing;
}
