/**
 * @file demo_test.c
 * @brief Tests recorded levels: exact, and strict about its files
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

#include "bot.h"
#include "mods.h"
#include "tape.h"
#include "raylib.h"
#include "savegame.h"
#include <assert.h>
#include <string.h>

// Files of the test.
#define GOOD "build/good.dem"
#define BAD "build/bad.dem"
#define MODS "build/demo_mods"
// Places in a file: format, version, campaign, map, level, first command.
#define AT_FORMAT 4
#define AT_GAME 6
#define AT_CAMPAIGN 54
#define AT_MAP 102
#define AT_LEVEL 106
#define AT_SKILL 110
// Number of damaged copies that are tried.
#define COPIES 300

// Run and level while recording, and while watching.
static flow_t flow;
static sim_t sim, again;
static bot_t bot;
// Checksum of the level after every hundredth step.
static uint32_t marks[400];
// Bytes of the good demo.
static unsigned char *good;
static int good_size;
// A demo that is made by hand.
static demo_t small;

/**
 * @brief Let the bot play one step while the tape records
 *
 * @param none
 * @return none
 */
static void record_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  assert(tape_step(&c)), sim_tick(&sim, &c);
  if (sim.tick % 100 == 0)
    marks[sim.tick / 100] = save_sum(&sim);
}

/**
 * @brief Record the current level of the run
 *
 * @param none
 * @return none
 */
static void record(void) {
  bot = (bot_t){0}, tape_record(&flow);
  assert(flow_enter(&flow, &sim));
  while (sim.status == SIM_PLAYING)
    record_step();
  assert(tape_end(&sim, GOOD)[0] == '\0');
}

/**
 * @brief Watch the whole demo and compare it with the marks on the way
 *
 * @param none
 * @return none
 */
static void replay(void) {
  for (cmd_t c; tape_step(&c);) {
    sim_tick(&again, &c);
    assert(again.tick % 100 || marks[again.tick / 100] == save_sum(&again));
  }
}

/**
 * @brief Watch what was recorded last
 *
 * @param none
 * @return none
 */
static void compare(void) {
  flow_t f;
  assert(tape_watch(GOOD, &f, &again) == DEMO_OK && tape_watching());
  assert(f.level == flow.level && f.skill == flow.skill), replay();
  assert(again.tick == sim.tick && save_sum(&again) == save_sum(&sim));
  assert(strcmp(tape_end(&again, ""), "The demo has ended") == 0);
}

/**
 * @brief Two levels, the second one with weapons from the first
 *
 * @param none
 * @return none
 */
static void test_exact(void) {
  flow_new(&flow, 1);
  for (int i = 0; i < 2; ++i, flow_finish(&flow, &sim)) {
    record(), compare();
    printf("demo: %d steps in %d bytes, the same on every mark\n", sim.tick,
           GetFileLength(GOOD));
  }
}

/**
 * @brief Keep a changed copy of the good demo, with a correct checksum
 *
 * @param at place of the change
 * @param bytes new bytes
 * @param n number of bytes
 * @return none
 */
static void forge(int at, const void *bytes, int n) {
  unsigned char *copy = LoadFileData(GOOD, &good_size);
  memcpy(copy + at, bytes, (size_t)n);
  uint32_t sum = codec_crc(copy, (size_t)good_size - 4);
  codec_t c = {copy, (size_t)good_size, (size_t)good_size - 4, true, true};
  codec_u32(&c, &sum);
  assert(SaveFileData(BAD, copy, good_size)), UnloadFileData(copy);
}

/**
 * @brief Expect that the changed copy is refused, and nothing else changes
 *
 * @param why expected reason
 * @return none
 */
static void refused(demo_state_t why) {
  flow_t f = {.level = 77};
  assert(tape_watch(BAD, &f, &again) == why && !tape_watching());
  assert(campaign_now()->id[0] == '\0' && demo_text(why)[0] != '\0');
}

/**
 * @brief A demo names its format, its game, its campaign and its map
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  forge(AT_FORMAT, "\2", 1), refused(DEMO_OLD);
  forge(AT_GAME, "9", 1), refused(DEMO_GAME);
  forge(AT_CAMPAIGN, "x", 1), refused(DEMO_LEVEL);
  forge(AT_MAP, "\1\2\3\4", 4), refused(DEMO_MAP);
}

/**
 * @brief A level and a difficulty that do not exist are refused
 *
 * @param none
 * @return none
 */
static void test_level(void) {
  const int far = 6, wild = 3;
  forge(AT_LEVEL, &far, 4), refused(DEMO_LEVEL);
  forge(AT_SKILL, &wild, 4), refused(DEMO_DAMAGED);
}

/**
 * @brief Make a mod with a map that has one more line break than the original
 *
 * @param none
 * @return none
 */
static void make_mod(void) {
  char *text = LoadFileText("assets/maps/level2.json");
  assert(text && MakeDirectory(MODS "/a/maps") == 0);
  FILE *f = fopen(MODS "/a/maps/level2.json", "wb");
  assert(f && fputs(text, f) >= 0 && fputs("\n", f) >= 0 && fclose(f) == 0);
  UnloadFileText(text);
}

/**
 * @brief A mod that changes the map makes the demo useless
 *
 * @param none
 * @return none
 */
static void test_mod(void) {
  make_mod(), forge(0, "K", 1);
  assert(mods_open(MODS, NULL) == 1), refused(DEMO_MAP), mods_close();
  assert(tape_watch(BAD, &flow, &again) == DEMO_OK), tape_off();
}

/**
 * @brief Try the good demo with one changed byte, and cut off at one place
 *
 * @param at place
 * @return none
 */
static void damage(int at) {
  good[at] ^= 0x10, SaveFileData(BAD, good, good_size), good[at] ^= 0x10;
  refused(DEMO_DAMAGED);
  SaveFileData(BAD, good, at), refused(DEMO_DAMAGED);
}

/**
 * @brief Every damage is noticed
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  good = LoadFileData(GOOD, &good_size);
  for (int i = 0; i < COPIES; ++i)
    damage((int)((long long)good_size * i / COPIES));
  UnloadFileData(good), remove(BAD), refused(DEMO_MISSING);
  printf("demo: %d damaged copies are refused\n", COPIES * 2);
}

/**
 * @brief Store a demo of the first level with one command
 *
 * @param forward walking of the command
 * @return none
 */
static void one_step(float forward) {
  cmd_t c = {.forward = forward};
  flow_new(&flow, 1), assert(flow_enter(&flow, &sim));
  demo_start(&small, &flow), assert(demo_add(&small, &c));
  assert(demo_save(&small, &sim, BAD));
}

/**
 * @brief Commands that no key can give are refused, others end differently
 *
 * @param none
 * @return none
 */
static void test_commands(void) {
  cmd_t c;
  one_step(9.0f), refused(DEMO_DAMAGED), one_step(-1.0f);
  assert(tape_watch(BAD, &flow, &again) == DEMO_OK && tape_step(&c));
  assert(c.forward == -1.0f), sim_tick(&again, &c), assert(!tape_step(&c));
  assert(strcmp(tape_end(&again, ""), "It ended differently!") == 0);
}

/**
 * @brief Expect that the next command of the small demo is a certain one
 *
 * @param in command
 * @return none
 */
static void expect(const cmd_t *in) {
  cmd_t out;
  assert(demo_next(&small, &out) && out.weapon == in->weapon);
  assert(memcmp(&out, in, 4 * sizeof(float)) == 0);
  assert(out.fire == in->fire && out.use == in->use);
}

/**
 * @brief Every bit of a command comes back, that of -0 too
 *
 * @param none
 * @return none
 */
static void test_bits(void) {
  cmd_t in[] = {{0.5f, -1, 1e-30f, 3, 1, 0, 4}, {-0.0f, 0, 0, 0, 0, 1, 0}, {0}};
  demo_start(&small, &flow);
  for (int i = 0; i < 3; ++i)
    assert(demo_add(&small, &in[i]));
  assert(small.size == 18 + 18 + 6), demo_rewind(&small);
  expect(&in[0]), expect(&in[1]), expect(&in[2]);
}

/**
 * @brief A tape that is full says so, after more than ten minutes
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  cmd_t c = {0};
  int steps = 0;
  for (demo_start(&small, &flow); demo_add(&small, &c); ++steps)
    c.turn = c.tilt = c.forward = (float)(steps % 2);
  assert(steps > 60 * 60 * 10 && steps <= DEMO_STEPS);
  demo_rewind(&small), small.head.steps = 0, assert(!demo_next(&small, &c));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_exact(), test_names(), test_level(), test_mod();
  test_damage(), test_commands(), test_bits(), test_full();
  printf("demo: every test passed\n");
  return 0;
}
