/**
 * @file apidoc_test.c
 * @brief Tests the reading of header comments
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

#include "apidoc.h"
#include <assert.h>
#include <string.h>

// A header with one thing of every kind.
static const char HEADER[] =
    "/**\n * @file x.h\n * @brief The head\n */\n\n#ifndef X_H\n#define X_H\n\n"
    "#include <stdio.h>\n\n"
    "// Two sizes.\n#define WIDE 24\n#define AREA (WIDE * \\\n  2)\n\n"
    "/**\n * @brief A pair; of numbers\n */\n"
    "typedef struct {\n  int a; // First.\n  int b; // Second.\n} pair_t;\n\n"
    "/**\n * @brief A caller\n */\ntypedef int (*call_t)(int x);\n\n"
    "/**\n * @brief Add\n *\n * More words.\n *\n * @param p pair\n"
    " * @param out receives\n * the sum\n * @return true\n */\n"
    "bool add_up(const pair_t *p, int out[2]);\n\n#endif // X_H\n";

// Place in the header, and the thing that was found.
static apidoc_scan_t scan;
static apidoc_t thing;

/**
 * @brief Expect a thing
 *
 * @param kind kind
 * @param name name
 * @param about beginning of its comment
 * @param code words in its declaration
 * @return none
 */
static void expect(apidoc_kind_t kind, const char *name, const char *about,
                   const char *code) {
  char why[APIDOC_WHY];
  assert(apidoc_next(&scan, &thing) && thing.kind == kind);
  assert(strcmp(thing.name, name) == 0 && apidoc_check(&thing, why));
  assert(strncmp(thing.about, about, strlen(about)) == 0);
  assert(strstr(thing.code, code));
}

/**
 * @brief All five things are found, and nothing else
 *
 * @param none
 * @return none
 */
static void test_kinds(void) {
  scan = (apidoc_scan_t){.at = HEADER};
  expect(APIDOC_MACRO, "WIDE", "Two sizes.", "24");
  expect(APIDOC_MACRO, "AREA", "Two sizes.", "2)");
  expect(APIDOC_TYPE, "pair_t", "@brief A pair; of", "int b; // Second.");
  expect(APIDOC_TYPE, "call_t", "@brief A caller", "(int x);");
  expect(APIDOC_FUNCTION, "add_up", "@brief Add\n\nMore", "out[2]);");
}

/**
 * @brief Read a header with one thing and check its comment
 *
 * @param text header
 * @param say expected complaint, "" for none
 * @return none
 */
static void complaint(const char *text, const char *say) {
  char why[APIDOC_WHY] = "";
  scan = (apidoc_scan_t){.at = text};
  assert(apidoc_next(&scan, &thing));
  assert(apidoc_check(&thing, why) == (say[0] == '\0'));
  assert(strcmp(why, say) == 0);
}

/**
 * @brief Every gap in a comment is noticed
 *
 * @param none
 * @return none
 */
static void test_gaps(void) {
  complaint("int f(void);", "f: no comment");
  complaint("/** @brief Far away */\n\nint f(void);", "f: no comment");
  complaint("// Short.\nint f(void);", "f: no @brief");
  complaint("/**\n * @brief A\n * @param none\n */\nint f(void);",
            "f: no @return");
}

// A comment for a function with the parameters a and b.
#define TWO                                                                    \
  "/**\n * @brief A\n * @param a x\n * @param b y\n * @return z\n */\n"

/**
 * @brief The parameters are compared by name, order and number
 *
 * @param none
 * @return none
 */
static void test_params(void) {
  complaint("/**\n * @brief A\n */\nint f(void);", "f: no @param for none");
  complaint(TWO "int f(int a, char b[2][3]);", "");
  complaint(TWO "int f(int (*a)(int, int), int b);", "");
  complaint(TWO "int f(int b, int a);", "f: no @param for b");
  complaint(TWO "int f(int a);", "f: too many @param");
  complaint(TWO "int f(int a, int b, int c);", "f: no @param for c");
}

/**
 * @brief Read a text to its end
 *
 * @param text text
 * @return number of things
 */
static int read_all(const char *text) {
  char why[APIDOC_WHY];
  int n = 0;
  scan = (apidoc_scan_t){.at = text};
  for (; apidoc_next(&scan, &thing); ++n)
    apidoc_check(&thing, why);
  return n;
}

/**
 * @brief The end of the text may come at any place
 *
 * @param none
 * @return none
 */
static void test_cut(void) {
  char text[sizeof(HEADER)];
  assert(read_all(HEADER) == 5 && read_all("") == 0);
  for (size_t n = 0; n < sizeof(HEADER); ++n) {
    memcpy(text, HEADER, n), text[n] = '\0';
    assert(read_all(text) <= 5);
  }
}

/**
 * @brief Read a small file and close it
 *
 * @param f open file
 * @return its text, good until the next call
 */
static const char *read_back(FILE *f) {
  static char text[4096];
  rewind(f), memset(text, 0, sizeof(text));
  assert(fread(text, 1, sizeof(text) - 1, f) > 0 && fclose(f) == 0);
  return text;
}

/**
 * @brief Markdown of the header
 *
 * @param none
 * @return none
 */
static void test_write(void) {
  const char *want = "## x.h\n\nThe head\n\n### `WIDE`\n";
  int count[3] = {0};
  FILE *f = tmpfile();
  assert(f && apidoc_header("x.h", HEADER, f, stderr, count) == 0);
  assert(count[0] == 1 && count[1] == 2 && count[2] == 2);
  assert(strncmp(read_back(f), want, strlen(want)) == 0);
}

/**
 * @brief Markdown of a function: a list of parameters and the result
 *
 * @param none
 * @return none
 */
static void test_list(void) {
  FILE *f = tmpfile();
  scan = (apidoc_scan_t){.at = TWO "int f(int a, int b);"};
  assert(f && apidoc_next(&scan, &thing)), apidoc_write(&thing, f);
  assert(strcmp(read_back(f), "### `f`\n\nA\n- `a`: x\n- `b`: y\n- return z\n"
                              "\n```c\nint f(int a, int b);\n```\n\n") == 0);
}

int main(void) {
  test_kinds(), test_gaps(), test_params(), test_cut(), test_write();
  test_list();
  printf("apidoc: every test passed\n");
  return 0;
}
