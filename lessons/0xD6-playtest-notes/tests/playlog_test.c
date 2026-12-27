/**
 * @file playlog_test.c
 * @brief Tests for the playtest log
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
#include "textfile.h"
#include <assert.h>
#include <math.h>
#include <string.h>

// File used by the tests, and the heading of every log.
#define PATH "build/test.csv"
#define HEADING "level,tick,event,x,y,health,armor\n"

// Three good rows, and one good row before eight bad ones.
static const char HAND[] = HEADING "1,60,shot,2.0,3.0,100,0\n"
                                   "1,120,hurt,4.0,5.0,91,0\n"
                                   "1,300,hurt,6.0,7.0,70,0\n";
static const char BAD[] = HEADING "1,60,shot,2,3,100,0\n"
                                  "1,60,shot,2,3,100\n"
                                  "1,60,shot,2,3,100,0,9\n"
                                  "1,60,dance,2,3,100,0\n"
                                  "9,60,shot,2,3,100,0\n"
                                  "1,-5,shot,2,3,100,0\n"
                                  "1,60,shot,nan,3,100,0\n"
                                  "1,60,shot,2,3,900,0\nhello\n";
// Enemies in each level.
static const int ENEMIES[CAMPAIGN_COUNT] = {8, 13, 16, 16, 20, 4};
// A recorded log and the same log read back.
static playlog_t out, in;

/**
 * @brief Whether a row survived the file
 *
 * The file keeps two digits of the place and one digit of the health.
 *
 * @param a row before
 * @param b row after
 * @return true when equal up to the rounding
 */
static bool same_row(const log_row_t *a, const log_row_t *b) {
  return a->level == b->level && a->tick == b->tick && a->event == b->event &&
         fabsf(a->x - b->x) < 0.006f && fabsf(a->y - b->y) < 0.006f &&
         fabsf(a->health - b->health) < 0.051f &&
         fabsf(a->armor - b->armor) < 0.051f;
}

/**
 * @brief A whole campaign goes into the file and comes back
 *
 * @param none
 * @return none
 */
static void test_round_trip(void) {
  assert(playlog_record(&out, 1) && out.count > 100 && out.dropped == 0);
  assert(playlog_write(&out, PATH) && playlog_read(&in, PATH));
  assert(in.count == out.count && in.dropped == 0);
  for (int i = 0; i < in.count; ++i)
    assert(same_row(&out.rows[i], &in.rows[i]));
}

/**
 * @brief The summary agrees with what the campaign contains
 *
 * @param none
 * @return none
 */
static void test_summary(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    log_summary_t u = playlog_sum(&in, i + 1);
    assert(u.events[LOG_KILL] > 0 && u.events[LOG_KILL] <= ENEMIES[i]);
    assert(u.events[LOG_START] == 1 && u.events[LOG_EXIT] == 1);
    assert(u.low > 0.0f && u.silence < u.seconds);
  }
}

/**
 * @brief Three rows written by hand, summed up by hand
 *
 * @param none
 * @return none
 */
static void test_by_hand(void) {
  assert(file_write(PATH, HAND) && playlog_read(&in, PATH) && in.count == 3);
  log_summary_t u = playlog_sum(&in, 1);
  assert(u.events[LOG_HURT] == 2 && u.low == 70.0f && u.hurt_most == 21.0f);
  assert(u.hurt_x == 6.0f && u.hurt_y == 7.0f);
  assert(playlog_sum(&in, 2).seconds == 0.0f);
  assert(fabsf(u.silence - 3.0f) < 0.001f && fabsf(u.seconds - 5) < 0.001f);
}

/**
 * @brief Rows without sense are counted and left out
 *
 * @param none
 * @return none
 */
static void test_bad_rows(void) {
  assert(file_write(PATH, BAD));
  assert(playlog_read(&in, PATH) && in.count == 1 && in.dropped == 8);
}

/**
 * @brief Files that are no log are refused
 *
 * @param none
 * @return none
 */
static void test_bad_files(void) {
  assert(!playlog_read(&in, "build/nothing.csv") && in.count == 0);
  assert(file_write(PATH, "") && !playlog_read(&in, PATH));
  assert(file_write(PATH, "name,score\n") && !playlog_read(&in, PATH));
  assert(!playlog_write(&out, "build/no/folder.csv"));
}

/**
 * @brief A full log counts what it cannot keep
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  static sim_t s;
  s.tick = 2, s.events = EV_SHOT | EV_KILL, memset(&out, 0, sizeof(out));
  while (out.dropped < LOG_MAX)
    playlog_note(&out, 1, &s);
  assert(playlog_write(&out, PATH) && playlog_read(&in, PATH));
  assert(in.count == LOG_MAX && in.dropped == 0);
}

/**
 * @brief Events have names, other numbers a question mark
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(strcmp(playlog_name(LOG_HURT), "hurt") == 0);
  assert(strcmp(playlog_name(-1), "?") == 0);
  assert(strcmp(playlog_name(LOG_COUNT), "?") == 0);
}

int main(void) {
  test_round_trip(), test_summary(), test_by_hand();
  test_bad_rows(), test_bad_files(), test_full(), test_names();
  return 0;
}
