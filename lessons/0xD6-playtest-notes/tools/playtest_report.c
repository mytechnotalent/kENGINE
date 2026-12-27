/**
 * @file playtest_report.c
 * @brief Record a playtest and sum it up from the file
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

#include "playlog.h"
#include <stdio.h>

// File between recording and reading.
#define LOG_FILE "build/playtest.csv"

// The log, once recorded and once read back.
static playlog_t playlog;

/**
 * @brief Print the summary of one level
 *
 * @param level level number from 1
 * @return none
 */
static void print_level(int level) {
  log_summary_t u = playlog_sum(&playlog, level);
  printf("%5d%8.1f%6d%6d%6d%6d%8.0f%9.1f", level, u.seconds, u.events[LOG_SHOT],
         u.events[LOG_KILL], u.events[LOG_HURT], u.events[LOG_PICKUP], u.low,
         u.silence);
  printf("%8.0f at %4.1f,%4.1f\n", u.hurt_most, u.hurt_x, u.hurt_y);
}

/**
 * @brief Print what the file holds
 *
 * @param none
 * @return none
 */
static void print_log(void) {
  printf("%s: %d rows, %d dropped\n", LOG_FILE, playlog.count, playlog.dropped);
  printf("level seconds shots kills  hurt items  lowest  silence  worst hit\n");
  for (int i = 1; i <= CAMPAIGN_COUNT; ++i)
    print_level(i);
}

int main(void) {
  bool done = playlog_record(&playlog, 2);
  if (!playlog_write(&playlog, LOG_FILE) || !playlog_read(&playlog, LOG_FILE))
    return 1;
  print_log(), printf("Hard, %s\n", done ? "finished" : "lost");
  return 0;
}
