/**
 * @file playlog.c
 * @brief The playtest log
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
#include "bot.h"
#include "flow.h"
#include "textfile.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Longest try for one level in steps: ten minutes.
#define LEVEL_STEPS 36000
// Most characters in one row, and the largest log file in bytes.
#define ROW_MAX 80
#define FILE_MAX ((LOG_MAX + 2) * ROW_MAX)
// First line of every log file.
#define HEADING "level,tick,event,x,y,health,armor"

// Words in the file, in the order of log_event_t.
static const char *const NAMES[LOG_COUNT] = {
    "start",  "shot",   "empty",  "kill", "hurt",
    "pickup", "secret", "denied", "exit", "death"};
// Bits of the simulation behind the events, 0 for the ones it does not send.
static const unsigned BITS[LOG_COUNT] = {
    0,         EV_SHOT,   EV_EMPTY,  EV_KILL, EV_HURT,
    EV_PICKUP, EV_SECRET, EV_DENIED, 0,       0};
// The level in play and its player.
static sim_t sim;
static bot_t bot;
// Text and lines of a file.
static char text[FILE_MAX];
static char *lines[LOG_MAX + 2];

const char *playlog_name(int e) {
  return e >= 0 && e < LOG_COUNT ? NAMES[e] : "?";
}

/**
 * @brief Append one row, or count it as dropped
 *
 * @param g log
 * @param r row
 * @return none
 */
static void append(playlog_t *g, log_row_t r) {
  if (g->count < LOG_MAX)
    g->rows[g->count++] = r;
  else
    ++g->dropped;
}

/**
 * @brief Whether an event happened in the last step
 *
 * @param s simulation after the step
 * @param e event
 * @return true when it belongs in the log
 */
static bool happened(const sim_t *s, log_event_t e) {
  if (e == LOG_START)
    return s->tick == 1;
  if (e == LOG_EXIT || e == LOG_DEATH)
    return s->status == (e == LOG_EXIT ? SIM_DONE : SIM_DEAD);
  return (s->events & BITS[e]) != 0;
}

void playlog_note(playlog_t *g, int level, const sim_t *s) {
  const player_t *p = &s->player;
  log_row_t r = {level,    s->tick,      LOG_START,      p->pos.x,
                 p->pos.y, p->health.hp, p->health.armor};
  for (int e = 0; e < LOG_COUNT; ++e)
    if (r.event = (log_event_t)e, happened(s, r.event))
      append(g, r);
}

/**
 * @brief Let the bot play the loaded level and log every step
 *
 * @param g log
 * @param level level number from 1
 * @return true when the exit was reached
 */
static bool play(playlog_t *g, int level) {
  memset(&bot, 0, sizeof(bot));
  while (sim.status == SIM_PLAYING && sim.tick < LEVEL_STEPS) {
    cmd_t c = bot_think(&bot, &sim);
    sim_tick(&sim, &c), playlog_note(g, level, &sim);
  }
  return sim.status == SIM_DONE;
}

bool playlog_record(playlog_t *g, int skill) {
  flow_t f;
  memset(g, 0, sizeof(*g)), flow_new(&f, skill);
  while (flow_enter(&f, &sim) && play(g, f.level + 1))
    flow_finish(&f, &sim);
  return f.level == CAMPAIGN_COUNT;
}

/**
 * @brief Write one row into the text
 *
 * @param at first free character, with room for ROW_MAX
 * @param r row
 * @return characters written
 */
static int print_row(char *at, const log_row_t *r) {
  int n =
      snprintf(at, ROW_MAX, "%d,%d,%s,%.2f,%.2f,%.1f,%.1f\n", r->level, r->tick,
               playlog_name(r->event), r->x, r->y, r->health, r->armor);
  return n < ROW_MAX ? n : ROW_MAX - 1;
}

bool playlog_write(const playlog_t *g, const char *path) {
  int n = snprintf(text, sizeof(text), "%s\n", HEADING);
  for (int i = 0; i < g->count; ++i)
    n += print_row(text + n, &g->rows[i]);
  return file_write(path, text);
}

/**
 * @brief Find an event by its word
 *
 * @param word word from the file
 * @return event, LOG_COUNT when unknown
 */
static log_event_t find_event(const char *word) {
  int e = 0;
  while (e < LOG_COUNT && strcmp(word, NAMES[e]) != 0)
    ++e;
  return (log_event_t)e;
}

/**
 * @brief Whether the numbers of a row are possible
 *
 * @param r row
 * @return false for a level, a step or an amount outside the game
 */
static bool sane(const log_row_t *r) {
  return r->level >= 1 && r->level <= CAMPAIGN_COUNT && r->tick >= 0 &&
         r->event < LOG_COUNT && r->health >= 0.0f && r->health <= HEALTH_MAX &&
         r->armor >= 0.0f && r->armor <= ARMOR_MAX && isfinite(r->x) &&
         isfinite(r->y);
}

/**
 * @brief Read one line of the file
 *
 * @param line text
 * @param r receives the row
 * @return false when a value is missing, too many, or impossible
 */
static bool parse(const char *line, log_row_t *r) {
  char word[12], more;
  int n = sscanf(line, "%d,%d,%11[a-z],%f,%f,%f,%f%c", &r->level, &r->tick,
                 word, &r->x, &r->y, &r->health, &r->armor, &more);
  r->event = n == 7 ? find_event(word) : LOG_COUNT;
  return n == 7 && sane(r);
}

/**
 * @brief Read a file and cut it into lines
 *
 * @param path file
 * @return number of lines, 0 when it is no log or too large
 */
static int read_lines(const char *path) {
  int size = file_read(path, text, FILE_MAX);
  bool whole = size > 0 && size < FILE_MAX - 1;
  int n = whole ? text_lines(text, lines, LOG_MAX + 2) : 0;
  return n > 0 && strcmp(lines[0], HEADING) == 0 ? n : 0;
}

bool playlog_read(playlog_t *g, const char *path) {
  log_row_t r;
  int n = read_lines(path);
  memset(g, 0, sizeof(*g));
  for (int i = 1; i < n; ++i)
    parse(lines[i], &r) ? append(g, r) : (void)++g->dropped;
  return n > 0;
}

/**
 * @brief Note the place when a step cost more health than any before
 *
 * @param u summary
 * @param r row of a hurt event
 * @param lost health lost since the row before
 * @return none
 */
static void note_hurt(log_summary_t *u, const log_row_t *r, float lost) {
  if (r->event == LOG_HURT && lost > u->hurt_most)
    u->hurt_most = lost, u->hurt_x = r->x, u->hurt_y = r->y;
}

/**
 * @brief Add one row to a summary
 *
 * @param u summary
 * @param r row
 * @param last row before it in the same level, or r itself
 * @return none
 */
static void add(log_summary_t *u, const log_row_t *r, const log_row_t *last) {
  float gap = (float)(r->tick - last->tick) * SIM_DT;
  u->low = r == last ? r->health : fminf(u->low, r->health);
  u->silence = fmaxf(u->silence, gap);
  u->seconds = (float)r->tick * SIM_DT, ++u->events[r->event];
  note_hurt(u, r, last->health - r->health);
}

log_summary_t playlog_sum(const playlog_t *g, int level) {
  log_summary_t u = {0};
  const log_row_t *last = NULL;
  for (const log_row_t *r = g->rows; r < g->rows + g->count; ++r)
    if (r->level == level)
      add(&u, r, last != NULL ? last : r), last = r;
  return u;
}
