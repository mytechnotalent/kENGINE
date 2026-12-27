/**
 * @file migrate_test.c
 * @brief Tests old saves, and saves that were changed by hand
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
#include "migrate.h"
#include "raylib.h"
#include "sane.h"
#include "savegame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A real save, written by version 1.0.0 of the game in lesson 0xEF.
#define OLD "tests/data/slot-v1.sav"
// Files of the test.
#define SLOT "build/slot.sav"
#define KEPT "build/slot.sav.v1"
#define EDIT "build/edit.sav"
// Steps between two saves of the bot, and random changes to each of them.
#define PACE 1200
#define CHANGES 15

// Runs and levels.
static flow_t flow, other;
static sim_t sim, back;
static bot_t bot;
static rng_t chance = {2026u};
// Forged copies, and how many of them were loaded.
static int forged, loaded;

/**
 * @brief Copy a file
 *
 * @param from file
 * @param to name of the copy
 * @return none
 */
static void copy(const char *from, const char *to) {
  int size;
  unsigned char *data = LoadFileData(from, &size);
  assert(data && SaveFileData(to, data, size)), UnloadFileData(data);
}

/**
 * @brief Whether two files hold the same bytes
 *
 * @param a first file
 * @param b second file
 * @return true when they do
 */
static bool equal(const char *a, const char *b) {
  int n, m;
  unsigned char *x = LoadFileData(a, &n), *y = LoadFileData(b, &m);
  bool same = x && y && n == m && memcmp(x, y, (size_t)n) == 0;
  return UnloadFileData(x), UnloadFileData(y), same;
}

/**
 * @brief Version of a file
 *
 * @param path file
 * @return the byte behind the four letters
 */
static int version_of(const char *path) {
  int size, version;
  unsigned char *data = LoadFileData(path, &size);
  assert(data && size > 4), version = data[4];
  return UnloadFileData(data), version;
}

/**
 * @brief The old save is loaded with everything that was in it
 *
 * @param none
 * @return none
 */
static void test_old(void) {
  remove(KEPT), copy(OLD, SLOT), assert(version_of(SLOT) == 1);
  assert(save_read(SLOT, &flow, &sim) && save_problem()[0] == '\0');
  assert(flow.level == 1 && flow.carrying && flow.ticks == 1728);
  assert(sim.tick == 1500 && sim.tally.kills == 9 && sim.tally.score == 1475);
  assert(sim.player.health.hp == 100.0f);
}

/**
 * @brief The slot is new now, the old file is kept, and both are the same game
 *
 * @param none
 * @return none
 */
static void test_kept(void) {
  assert(equal(OLD, KEPT) && version_of(SLOT) == SAVE_VERSION);
  assert(save_read(SLOT, &other, &back) && save_sum(&back) == save_sum(&sim));
  assert(memcmp(&other.total, &flow.total, sizeof(flow.total)) == 0);
}

/**
 * @brief A file that was kept is never replaced
 *
 * @param none
 * @return none
 */
static void test_keeper(void) {
  assert(SaveFileText(KEPT, (char[]){"mine"})), copy(OLD, SLOT);
  assert(save_read(SLOT, &other, &back) && save_sum(&back) == save_sum(&sim));
  assert(GetFileLength(KEPT) == 4 && equal(OLD, SLOT)), remove(KEPT);
}

/**
 * @brief Let the bot play one step
 *
 * @param none
 * @return true while the level goes on
 */
static bool play_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
  return sim.status == SIM_PLAYING;
}

/**
 * @brief The bot finishes the level that began with version 1.0.0
 *
 * @param none
 * @return none
 */
static void test_go_on(void) {
  bot = (bot_t){0};
  while (play_step())
    ;
  assert(sim.status == SIM_DONE);
  printf("migrate: the old save is finished after %d steps\n", sim.tick);
}

/**
 * @brief Pretended step: one more letter and the next version
 *
 * @param b file
 * @param letter letter that tells which step it was
 * @return true
 */
static bool pretend(blob_t *b, char letter) {
  b->data[b->size++] = (uint8_t)letter;
  return migrate_stamp(b, migrate_version(b) + 1), true;
}

/**
 * @brief Pretended step from version 1 to 2
 *
 * @param b file
 * @return true
 */
static bool step_a(blob_t *b) { return pretend(b, 'a'); }

/**
 * @brief Pretended step from version 2 to 3
 *
 * @param b file
 * @return true
 */
static bool step_b(blob_t *b) { return pretend(b, 'b'); }

/**
 * @brief Pretended step that forgets to write the new version
 *
 * @param b file
 * @return true
 */
static bool forgets(blob_t *b) { return b->size > 0; }

/**
 * @brief Every step runs once and in order, from whatever version
 *
 * @param none
 * @return none
 */
static void test_chain(void) {
  const migrate_fn good[] = {step_a, step_b};
  uint8_t data[20] = {0, 0, 0, 0, 1};
  blob_t b = {data, 12, 20};
  assert(migrate_chain(&b, good, 2) && memcmp(data + 12, "ab", 3) == 0);
  b.size = 12, migrate_stamp(&b, 2), migrate_chain(&b, good, 2);
  assert(b.size == 13 && data[12] == 'b' && migrate_version(&b) == 3);
}

/**
 * @brief New files stay as they are, unknown ones and bad steps are refused
 *
 * @param none
 * @return none
 */
static void test_refuse(void) {
  const migrate_fn good[] = {step_a, step_b}, bad[] = {forgets};
  uint8_t data[20] = {0};
  blob_t b = {data, 12, 20};
  migrate_stamp(&b, 3), assert(migrate_chain(&b, good, 2) && b.size == 12);
  assert(!migrate_chain(&b, good, 1)), migrate_stamp(&b, 1);
  assert(!migrate_chain(&b, bad, 1) && migrate_version(&(blob_t){0}) == 0);
}

/**
 * @brief Try the first bytes of an old file, in memory that ends with them
 *
 * @param old bytes of the file
 * @param n number of bytes
 * @param more room behind them
 * @return true when they were converted
 */
static bool converts(const unsigned char *old, size_t n, size_t more) {
  unsigned char *part = memcpy(MemAlloc((unsigned)(n + more)), old, n);
  bool ok = migrate_save(&(blob_t){part, n, n + more});
  return MemFree(part), ok;
}

/**
 * @brief An old file that is cut off before the end of WRLD is refused
 *
 * @param none
 * @return none
 */
static void test_cut(void) {
  int size;
  unsigned char *old = LoadFileData(OLD, &size);
  for (size_t n = 0; n < 8000; ++n)
    assert(!converts(old, n, MIGRATE_WRLD));
  assert(!converts(old, (size_t)size - 4, MIGRATE_WRLD - 1));
  assert(converts(old, (size_t)size - 4, MIGRATE_WRLD)), UnloadFileData(old);
}

/**
 * @brief Write a checksum that fits to the bytes before it
 *
 * @param data bytes of a file
 * @param size number of bytes
 * @return none
 */
static void sign(unsigned char *data, size_t size) {
  uint32_t sum = codec_crc(data, size - 4);
  codec_t c = {data, size, size - 4, true, true};
  codec_u32(&c, &sum);
}

/**
 * @brief Change some bits of a new save and make the checksum fit
 *
 * @param at place
 * @param mask bits to change
 * @return true when the game loads the file
 */
static bool loads(int at, int mask) {
  int size;
  unsigned char *data = LoadFileData(SLOT, &size);
  data[at] ^= (unsigned char)mask, sign(data, (size_t)size);
  assert(SaveFileData(EDIT, data, size)), UnloadFileData(data);
  return save_read(EDIT, &other, &back);
}

/**
 * @brief Spoil one thing in a level, and expect a certain rule to notice
 *
 * @param say text of the rule
 * @return none
 */
static void broken(const char *say) {
  assert(save_write(SLOT, &flow, &sim) && !save_read(SLOT, &other, &back));
  assert(strcmp(sane_level(&sim), say) == 0);
  assert(strstr(save_problem(), "cannot come from the game"));
  assert(flow_enter(&flow, &sim) && !sane_level(&sim));
}

/**
 * @brief Rules about the player
 *
 * @param none
 * @return none
 */
static void test_player(void) {
  flow_new(&flow, 1), assert(flow_enter(&flow, &sim));
  sim.player.weapon = 3, broken("the player has what nobody can have");
  sim.player.health.hp = 0.0f, broken("the player is dead");
  sim.player.cooldown = 1e6f, broken("the player falls or waits too long");
  sim.player.pos = (Vector2){0.5f, 0.5f}, broken("the player is in a wall");
  sim.player.z = -5.0f, broken("the player is squeezed");
}

/**
 * @brief Find an enemy
 *
 * @param none
 * @return the first one in the level
 */
static ent_t *enemy(void) {
  ent_t *e = sim.ents;
  while (!kind_is_enemy(e->kind))
    ++e;
  return e;
}

/**
 * @brief Rules about enemies
 *
 * @param none
 * @return none
 */
static void test_enemy(void) {
  enemy()->timer = 1e6f, broken("a thing cannot exist");
  enemy()->hp = 9999.0f, broken("an enemy is half dead or in a wall");
  enemy()->dead = true, broken("an enemy is half dead or in a wall");
  enemy()->kind = K_NONE, broken("the counters do not add up");
}

/**
 * @brief Rules about sectors and counters
 *
 * @param none
 * @return none
 */
static void test_level(void) {
  sim.level.live[1].floor -= 1.0f, broken("a sector is not in its place");
  sim.level.movers[1].state = MOVE_WAIT, broken("a sector is not in its place");
  sim.tally.items = 1, broken("the counters do not add up");
  sim.tally.secrets = 9, broken("the counters do not add up");
}

/**
 * @brief Save and load, then try copies with a wrong bit and a good checksum
 *
 * @param none
 * @return none
 */
static void spoil(void) {
  assert(save_write(SLOT, &flow, &sim) && save_read(SLOT, &other, &back));
  assert(save_sum(&back) == save_sum(&sim));
  for (int i = 0; i < CHANGES; ++i, ++forged) {
    int at = rng_range(&chance, 0, GetFileLength(SLOT) - 5);
    loaded += loads(at, 1 << rng_range(&chance, 0, 7));
  }
}

/**
 * @brief Play the current level and save it again and again
 *
 * @param none
 * @return none
 */
static void play_level(void) {
  bot = (bot_t){0}, assert(flow_enter(&flow, &sim));
  do
    if (sim.tick % PACE == 0)
      spoil();
  while (play_step());
}

/**
 * @brief No save of a real game is refused, whenever it is written
 *
 * @param none
 * @return none
 */
static void test_real(void) {
  flow_new(&flow, 1), play_level();
  while (flow_finish(&flow, &sim))
    play_level();
  assert(loaded < forged);
  printf("migrate: %d real saves are fine, and %d of %d forged ones\n",
         forged / CHANGES, loaded, forged);
}

/**
 * @brief Try the save while another campaign is chosen
 *
 * @param c campaign
 * @return none
 */
static void other_map(const campaign_t *c) {
  campaign_use(c), assert(!loads(0, 0)), campaign_use(NULL);
  assert(strcmp(save_problem(), "The map of this save was changed") == 0);
}

/**
 * @brief A save fits to one map of one campaign only
 *
 * @param none
 * @return none
 */
static void test_map(void) {
  flow_new(&flow, 1), assert(flow_enter(&flow, &sim));
  assert(save_write(SLOT, &flow, &sim) && loads(0, 0));
  other_map(&(campaign_t){"", "Changed", CAMPAIGN + 1, 5});
  other_map(&(campaign_t){"else", "Renamed", CAMPAIGN, 6});
}

/**
 * @brief The other reasons to refuse a file
 *
 * @param none
 * @return none
 */
static void test_reasons(void) {
  assert(!loads(0, 1) && strstr(save_problem(), "damaged"));
  assert(!loads(4, 2 ^ 1) && strstr(save_problem(), "damaged"));
  assert(!loads(4, 2 ^ 7) && strstr(save_problem(), "newer game"));
  assert(!save_read("build/none.sav", &other, &back));
  assert(strcmp(save_problem(), "This slot is empty") == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_old(), test_kept(), test_keeper(), test_go_on();
  test_chain(), test_refuse(), test_cut(), test_player();
  test_enemy(), test_level(), test_real(), test_map(), test_reasons();
  printf("migrate: every test passed\n");
  return 0;
}
