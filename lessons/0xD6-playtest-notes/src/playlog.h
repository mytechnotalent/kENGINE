/**
 * @file playlog.h
 * @brief Header for the playtest log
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

#ifndef PLAYLOG_H
#define PLAYLOG_H

#include "campaign.h"
#include "sim.h"

// Most rows in one log.
#define LOG_MAX 8192

/**
 * @brief Events worth a row, in the order of their names
 */
typedef enum {
  LOG_START,  // A level begins.
  LOG_SHOT,   // The player fired.
  LOG_EMPTY,  // The trigger clicked without a round.
  LOG_KILL,   // An enemy died.
  LOG_HURT,   // The player was hurt.
  LOG_PICKUP, // An item was taken.
  LOG_SECRET, // A secret was found.
  LOG_DENIED, // A door or the exit refused.
  LOG_EXIT,   // The level was finished.
  LOG_DEATH,  // The player died.
  LOG_COUNT,  // Number of events.
} log_event_t;

/**
 * @brief One row: what happened, when, where, and how the player was
 */
typedef struct {
  int level;         // Level number from 1.
  int tick;          // Step in the level, 60 per second.
  log_event_t event; // What happened.
  float x, y;        // Place of the player.
  float health;      // Health after the step.
  float armor;       // Armor after the step.
} log_row_t;

/**
 * @brief A whole playtest
 */
typedef struct {
  log_row_t rows[LOG_MAX]; // Rows in the order they happened.
  int count;               // Rows stored.
  int dropped;             // Rows that did not fit or could not be read.
} playlog_t;

/**
 * @brief One level as the log tells it
 */
typedef struct {
  int events[LOG_COUNT]; // How often each event happened.
  float seconds;         // Time of the last row.
  float low;             // Lowest health in any row.
  float silence;         // Longest time between two rows.
  float hurt_x, hurt_y;  // Place where one step cost the most health.
  float hurt_most;       // Health lost there since the row before.
} log_summary_t;

/**
 * @brief Name of an event in the file
 *
 * @param e event
 * @return lowercase word, "?" when out of range
 */
const char *playlog_name(int e);

/**
 * @brief Add the rows of one step
 *
 * Call it after every sim_tick, for a bot or for a person.
 *
 * @param g log
 * @param level level number from 1
 * @param s simulation after the step
 * @return none
 */
void playlog_note(playlog_t *g, int level, const sim_t *s);

/**
 * @brief Let the bot play the campaign and log it
 *
 * @param g log, emptied first
 * @param skill 0 easy, 1 normal, 2 hard
 * @return true when the campaign was finished
 */
bool playlog_record(playlog_t *g, int skill);

/**
 * @brief Write the log as a table with commas
 *
 * @param g log
 * @param path file
 * @return false when the file cannot be written
 */
bool playlog_write(const playlog_t *g, const char *path);

/**
 * @brief Read a log back
 *
 * A row that makes no sense is counted in dropped and left out.
 *
 * @param g log, emptied first
 * @param path file
 * @return false when the file is missing, too large, or has another heading
 */
bool playlog_read(playlog_t *g, const char *path);

/**
 * @brief Sum up the rows of one level
 *
 * @param g log
 * @param level level number from 1
 * @return summary, all zero when the level has no rows
 */
log_summary_t playlog_sum(const playlog_t *g, int level);

#endif // PLAYLOG_H
