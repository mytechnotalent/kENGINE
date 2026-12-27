/**
 * @file tool.c
 * @brief The asset checker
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

#include "tool.h"
#include "assets.h"
#include <stdio.h>

// Exit code when every path is fine.
#define OK 0
// Exit code when a path fails.
#define BAD 1

/**
 * @brief Print the usage line
 *
 * @param none
 * @return the failure exit code
 */
static int usage(void) {
  printf("usage: assetcheck <path>...\n");
  return BAD;
}

/**
 * @brief Check and print one path
 *
 * @param path file path
 * @return OK or BAD
 */
static int check(const char *path) {
  asset_kind_t kind = asset_kind(path);
  bool ok = asset_name_ok(path);
  printf("%s %-6s %s\n", ok ? "ok " : "BAD", asset_kind_name(kind), path);
  return ok ? OK : BAD;
}

int tool_run(int argc, char **argv) {
  int result = OK;
  if (argc < 2)
    return usage();
  for (int i = 1; i < argc; ++i)
    result |= check(argv[i]);
  return result;
}
