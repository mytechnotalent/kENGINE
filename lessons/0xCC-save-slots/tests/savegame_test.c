/**
 * @file savegame_test.c
 * @brief Tests for saving and loading a game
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
#include "codec.h"
#include "savegame.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Files used by the tests.
#define PATH "build/a.sav"
#define OTHER "build/b.sav"
// Steps both games play after loading.
#define STEPS 1800
// Places of numbers in the file, in bytes from the start.
#define AT_VERSION 4
#define AT_WEAPON 60
#define AT_NAME 12
// Kind and sideways speed of the last thing in the file.
#define AT_KIND 25801
#define AT_SPEED 25817
// The floats 1000.0 and 100.0 as whole numbers with the same bits.
#define FAST 0x447A0000
#define LIMIT 0x42C80000

// The game that is saved, the loaded one, and a copy to compare with.
static sim_t sim, copy, before;
// Their runs.
static flow_t flow, copy_flow, before_flow;
// One bot for each game.
static bot_t bot, copy_bot;
// Content of the saved file and of the file under test.
static uint8_t good[SAVE_MAX + 1], bad[SAVE_MAX + 1];
// Size of the saved file.
static size_t size;

/**
 * @brief Let a bot play one step
 *
 * @param b bot
 * @param s simulation
 * @return none
 */
static void play(bot_t *b, sim_t *s) {
  cmd_t c = bot_think(b, s);
  sim_tick(s, &c);
}

/**
 * @brief Start a run on normal difficulty
 *
 * @param none
 * @return none
 */
static void begin(void) {
  flow_new(&flow, 1);
  assert(flow_enter(&flow, &sim));
}

/**
 * @brief Finish level one, then play 15 seconds of level two
 *
 * @param none
 * @return none
 */
static void prepare(void) {
  while (sim.status == SIM_PLAYING)
    play(&bot, &sim);
  assert(flow_finish(&flow, &sim) && flow_enter(&flow, &sim));
  bot = (bot_t){0};
  for (int i = 0; i < 900; ++i)
    play(&bot, &sim);
}

/**
 * @brief Read a file into a buffer
 *
 * @param path file
 * @param out receives the bytes
 * @return number of bytes
 */
static size_t get(const char *path, uint8_t *out) {
  FILE *f = fopen(path, "rb");
  assert(f != NULL);
  size_t n = fread(out, 1, SAVE_MAX + 1, f);
  assert(fclose(f) == 0);
  return n;
}

/**
 * @brief Write the first bytes of the buffer under test to a file
 *
 * @param n number of bytes
 * @return none
 */
static void put(size_t n) {
  FILE *f = fopen(OTHER, "wb");
  assert(f != NULL && fwrite(bad, 1, n, f) == n);
  assert(fclose(f) == 0);
}

/**
 * @brief Expect the file under test to be refused, with nothing changed
 *
 * @param n number of bytes to write
 * @return none
 */
static void refuse(size_t n) {
  put(n);
  assert(!save_read(OTHER, &copy_flow, &copy));
  assert(memcmp(&copy, &before, sizeof(copy)) == 0);
  assert(memcmp(&copy_flow, &before_flow, sizeof(copy_flow)) == 0);
}

/**
 * @brief Save, load, and compare the run
 *
 * @param none
 * @return none
 */
static void test_load(void) {
  assert(save_write(PATH, &flow, &sim));
  size = get(PATH, good);
  assert(memcmp(good, "KENG\x01\x00\x00\x00\x05\x00\x00\x00", 12) == 0);
  assert(save_read(PATH, &copy_flow, &copy));
  assert(copy_flow.level == 1 && copy_flow.carrying && copy.tick == 900);
  assert(copy_flow.total.kills == flow.total.kills);
}

/**
 * @brief Compare the player, the clock and the random numbers of both games
 *
 * @param step step number, for the message
 * @return none
 */
static void compare(int step) {
  Vector2 a = sim.player.pos, b = copy.player.pos;
  if (a.x != b.x || a.y != b.y || sim.rng.state != copy.rng.state)
    printf("only %d steps were the same\n", step - 1);
  assert(a.x == b.x && a.y == b.y && sim.rng.state == copy.rng.state);
  assert(sim.player.health.hp == copy.player.health.hp);
}

/**
 * @brief The loaded game goes on step for step like the original
 *
 * At the end both games are saved, and the files are equal byte for byte.
 *
 * @param none
 * @return none
 */
static void test_same_future(void) {
  copy_bot = bot;
  for (int i = 1; i <= STEPS; ++i)
    play(&bot, &sim), play(&copy_bot, &copy), compare(i);
  assert(save_write(PATH, &flow, &sim) && save_write(OTHER, &copy_flow, &copy));
  assert(get(PATH, good) == size && get(OTHER, bad) == size);
  assert(memcmp(good, bad, size) == 0);
}

/**
 * @brief One wrong bit in every seventh byte, and in the last eight
 *
 * @param none
 * @return none
 */
static void test_damaged(void) {
  before = copy, before_flow = copy_flow;
  memcpy(bad, good, size);
  for (size_t i = 0; i < size; i += i + 8 < size ? 7 : 1) {
    bad[i] ^= (uint8_t)(1u << (i % 8)), refuse(size);
    bad[i] = good[i];
  }
}

/**
 * @brief Files that end too early or too late, and no file at all
 *
 * @param none
 * @return none
 */
static void test_wrong_size(void) {
  memcpy(bad, good, size), bad[size] = 0;
  for (size_t n = 0; n < size; n += n < 16 || n + 16 > size ? 1 : 97)
    refuse(n);
  refuse(size + 1);
  assert(!save_read("build/none.sav", &copy_flow, &copy));
}

/**
 * @brief Put a number into the file under test and correct the checksum
 *
 * @param at position in bytes
 * @param value number to store
 * @return none
 */
static void set(size_t at, int value) {
  codec_t c = {bad, size, at, true, true};
  codec_int(&c, &value);
  uint32_t crc = codec_crc(bad, size - 4);
  c.pos = size - 4, codec_u32(&c, &crc);
}

/**
 * @brief Copy the good file and change one number in it
 *
 * @param at position in bytes
 * @param value number to store
 * @return none
 */
static void forge(size_t at, int value) {
  memcpy(bad, good, size);
  set(at, value);
}

/**
 * @brief A fireball at 1000 units per second is refused, at 100 it may fly
 *
 * @param none
 * @return none
 */
static void test_fast_fireball(void) {
  forge(AT_KIND, K_FIREBALL), set(AT_SPEED, FAST), refuse(size);
  set(AT_SPEED, LIMIT), put(size);
  assert(save_read(OTHER, &copy_flow, &copy));
  assert(copy.ents[ENT_MAX - 1].kind == K_FIREBALL);
  assert(copy.ents[ENT_MAX - 1].vel.x == 100.0f);
  before = copy, before_flow = copy_flow;
}

/**
 * @brief Impossible numbers are refused although the checksum is correct
 *
 * @param none
 * @return none
 */
static void test_forged(void) {
  forge(AT_WEAPON, 99), refuse(size), forge(AT_WEAPON, -1), refuse(size);
  forge(AT_VERSION, 2), refuse(size), forge(AT_NAME, 0), refuse(size);
  forge(AT_WEAPON, WEAPON_PISTOL), put(size);
  assert(save_read(OTHER, &copy_flow, &copy));
  assert(copy.player.weapon == WEAPON_PISTOL);
}

/**
 * @brief A save that fails keeps the old file
 *
 * @param none
 * @return none
 */
static void test_old_file(void) {
  before = sim, before.player.pos.x = NAN;
  assert(!save_write(PATH, &flow, &before));
  assert(!save_write("build/none/a.sav", &flow, &sim));
  assert(get(PATH, bad) == size && memcmp(good, bad, size) == 0);
}

/**
 * @brief When the temporary file cannot be made, the old file stays
 *
 * A folder with the name of the temporary file stands in the way.
 *
 * @param none
 * @return none
 */
static void test_blocked(void) {
  before = sim, before.tick += 1;
  assert(MakeDirectory(PATH ".tmp") == 0);
  assert(!save_write(PATH, &flow, &before));
  assert(remove(PATH ".tmp") == 0);
  assert(get(PATH, bad) == size && memcmp(good, bad, size) == 0);
  assert(save_write(PATH, &flow, &before));
}

int main(void) {
  begin(), prepare(), test_load(), test_same_future();
  printf("savegame: %d steps after loading are the same\n", STEPS);
  test_damaged(), test_wrong_size(), test_fast_fireball();
  test_forged(), test_old_file(), test_blocked();
  printf("savegame: %zu bytes, damaged and forged files refused: ok\n", size);
  return 0;
}
