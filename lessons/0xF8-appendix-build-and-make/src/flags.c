/**
 * @file flags.c
 * @brief Explains and counts compiler flags and make targets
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

#include "flags.h"
#include "repo.h"
#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

// Length of a table.
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Flags of the compiler and the linker; a longer name stands before a shorter.
static const entry_t FLAGS[] = {
    {"-std=", "which edition of the C language to use"},
    {"-O", "how hard to optimize: 0 not at all, 2 is the usual choice"},
    {"-Wpedantic", "warn about everything outside the C standard"},
    {"-Wextra", "more warnings, such as an unused parameter"},
    {"-Wall", "the usual warnings, such as an unused variable"},
    {"-Werror", "treat every warning as an error"},
    {"-Wswitch", "warn when a switch forgets an enum value"},
    {"-Wformat", "check the arguments of printf"},
    {"-Wl,", "hand the rest to the linker"},
    {"-g", "write debug information for lldb"},
    {"-fsanitize=", "build checks for bad memory or undefined behavior in"},
    {"-fno-sanitize-recover", "stop at the first problem a sanitizer finds"},
    {"-framework", "link a framework of macOS, named by the next word"},
    {"-mmacosx-version-min", "oldest macOS the program must run on"},
    {"-arch", "kind of processor to build for, named by the next word"},
    {"-D", "define a name for the preprocessor"},
    {"-I", "folder to search for header files"},
    {"-L", "folder to search for libraries"},
    {"-l", "library to link, without lib and its ending"},
    {"-c", "compile only, do not link"},
    {"-o", "name of the output file, given by the next word"},
};
// Targets a reader types after make.
static const entry_t TARGETS[] = {
    {"all", "build the program, the target of a bare make"},
    {"run", "build and start the program"},
    {"test", "build and run every test, no window"},
    {"clean", "delete everything that was built"},
    {"report", "build and run every tool in tools/"},
    {"art", "draw the pictures again with Aseprite"},
    {"build", "make the folder for tests and tools"},
    {"bundle", "put the program into an .app folder"},
    {"app", "make the bundle and open it"},
    {"debug", "run the example in lldb"},
    {"leaks", "look for memory that is never given back"},
    {"refresh", "write measured tables into the chapter"},
};

const entry_t *flag_find(const char *flag) {
  for (int i = 0; i < COUNT(FLAGS); ++i)
    if (strncmp(flag, FLAGS[i].name, strlen(FLAGS[i].name)) == 0)
      return &FLAGS[i];
  return NULL;
}

const entry_t *target_find(const char *name) {
  for (int i = 0; i < COUNT(TARGETS); ++i)
    if (strcmp(name, TARGETS[i].name) == 0)
      return &TARGETS[i];
  return NULL;
}

/**
 * @brief Whether a line gives words to the compiler
 *
 * @param line line of a Makefile
 * @return true for a flag variable and for a recipe that calls the compiler
 */
static bool compiles(const char *line) {
  return line[0] != '#' &&
         (strstr(line, "$(CC)") != NULL || strstr(line, "FLAGS") != NULL ||
          strstr(line, "INCLUDES") != NULL);
}

/**
 * @brief Count every flag of one line
 *
 * Two dashes start an option of another program, such as pkg-config.
 *
 * @param t tally
 * @param line line, cut into words by the search
 * @param lesson lesson number
 * @return none
 */
static void scan_line(tally_t *t, char *line, int lesson) {
  for (char *w = strtok(line, " \t,"); w != NULL; w = strtok(NULL, " \t,")) {
    const entry_t *e = flag_find(w);
    if (w[0] == '-' && isalpha((unsigned char)w[1]))
      tally_add(t, e ? e->name : w, lesson);
  }
}

void flags_scan(tally_t *t, char *text, int lesson) {
  for (char *line = text_next_line(&text); line != NULL;
       line = text_next_line(&text))
    if (compiles(line))
      scan_line(t, line, lesson);
}

/**
 * @brief Length of the target name a line starts with
 *
 * @param line line of a Makefile
 * @return letters before the colon, 0 when the line names no simple target
 */
static size_t target_length(const char *line) {
  size_t n = strspn(line, "abcdefghijklmnopqrstuvwxyz-");
  return line[n] == ':' && line[n + 1] != '=' ? n : 0;
}

void targets_scan(tally_t *t, char *text, int lesson) {
  for (char *line = text_next_line(&text); line != NULL;
       line = text_next_line(&text)) {
    size_t n = target_length(line);
    if (n > 0)
      line[n] = '\0', tally_add(t, line, lesson);
  }
}
