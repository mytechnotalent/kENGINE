/**
 * @file textfile_test.c
 * @brief Tests for the bounded file and string helpers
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

#include "textfile.h"
#include <assert.h>
#include <string.h>
#ifdef __APPLE__
#include <signal.h>
#include <sys/resource.h>
#endif

/**
 * @brief What is written is what is read
 *
 * @param none
 * @return none
 */
static void test_roundtrip(void) {
  char buf[64];
  assert(file_write("build/t.txt", "hello\nworld\n"));
  assert(file_read("build/t.txt", buf, sizeof(buf)) == 12);
  assert(strcmp(buf, "hello\nworld\n") == 0);
}

/**
 * @brief A missing file reports failure and leaves the buffer alone
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  char buf[8] = "x";
  assert(file_read("build/missing.txt", buf, sizeof(buf)) == -1);
  assert(buf[0] == 'x');
}

/**
 * @brief Reading into a small buffer truncates and terminates
 *
 * @param none
 * @return none
 */
static void test_truncate(void) {
  char buf[5];
  assert(file_write("build/long.txt", "abcdefghij"));
  assert(file_read("build/long.txt", buf, sizeof(buf)) == 4);
  assert(strcmp(buf, "abcd") == 0);
}

/**
 * @brief An empty file reads as zero bytes and an empty string
 *
 * @param none
 * @return none
 */
static void test_empty(void) {
  char buf[8] = "x";
  assert(file_write("build/empty.txt", ""));
  assert(file_read("build/empty.txt", buf, sizeof(buf)) == 0);
  assert(buf[0] == '\0');
}

/**
 * @brief Lines are split and trimmed, blank lines included
 *
 * @param none
 * @return none
 */
static void test_lines(void) {
  char t[] = " a \n b \n\nc";
  char *ls[8];
  int n = text_lines(t, ls, 8);
  assert(n == 4);
  assert(strcmp(ls[0], "a") == 0 && strcmp(ls[3], "c") == 0);
}

/**
 * @brief The line count is capped by max
 *
 * @param none
 * @return none
 */
static void test_max(void) {
  char t[] = "a\nb\nc";
  char *ls[8];
  assert(text_lines(t, ls, 2) == 2);
}

/**
 * @brief Trim removes surrounding whitespace and nothing else
 *
 * @param none
 * @return none
 */
static void test_trim(void) {
  char s[] = "  hi \t\n";
  text_trim(s);
  assert(strcmp(s, "hi") == 0);
  char t[] = "hi";
  text_trim(t);
  assert(strcmp(t, "hi") == 0);
}

/**
 * @brief A buffer with no room is refused
 *
 * @param none
 * @return none
 */
static void test_no_room(void) {
  char buf[1] = {'x'};
  assert(file_write("build/t.txt", "hello"));
  assert(file_read("build/t.txt", buf, 0) == -1);
  assert(buf[0] == 'x');
}

#ifdef __APPLE__
/**
 * @brief Limit how large a written file may grow
 *
 * @param bytes new limit
 * @return previous limit, or -1 when it cannot be set
 */
static long limit_files(long bytes) {
  struct rlimit r;
  signal(SIGXFSZ, SIG_IGN), getrlimit(RLIMIT_FSIZE, &r);
  long old = (long)r.rlim_cur;
  r.rlim_cur = (rlim_t)bytes;
  return setrlimit(RLIMIT_FSIZE, &r) == 0 ? old : -1;
}
#else
/**
 * @brief Stand-in where no limit can be set
 *
 * @param bytes unused
 * @return always -1
 */
static long limit_files(long bytes) { return (void)bytes, -1; }
#endif

/**
 * @brief A write that cannot reach the disk reports failure
 *
 * @param none
 * @return none
 */
static void test_disk_full(void) {
  long old = limit_files(0);
  bool ok = file_write("build/full.txt", "hello");
  limit_files(old);
  assert(old < 0 || !ok);
}

int main(void) {
  test_roundtrip(), test_missing(), test_truncate();
  test_empty(), test_lines(), test_max(), test_trim();
  test_no_room(), test_disk_full();
  return 0;
}
