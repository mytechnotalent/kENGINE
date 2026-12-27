/**
 * @file packs_test.c
 * @brief Tests for map packs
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

#include "flow.h"
#include "packs.h"
#include "raylib.h"
#include "savegame.h"
#include "selfcheck.h"
#include "shell.h"
#include <assert.h>
#include <string.h>

// Folder with the packs of the test.
#define HOME "build/packs"
#define GOOD_LIST "kengine-pack 1\nname Mine\nlevel a.json 30 First\n"

// Pack that is being read.
static pack_t pack;

/**
 * @brief A list and what must be said about it
 */
typedef struct {
  const char *list; // Content of pack.cfg.
  const char *why;  // Part of the explanation, empty for a good list.
} example_t;

// Lists somebody could send us.
static const example_t LISTS[] = {
    {GOOD_LIST, ""},
    {"kengine-pack 1\n\n# hello\nname A\r\nlevel a.json 30 First\r\n", ""},
    {"", "line 1: must be kengine-pack 1"},
    {"kengine-pack 2\nname Mine\nlevel a.json 30 First\n", "line 1"},
    {"kengine-pack 1\nlevel a.json 30 First\n", "no line with the name"},
    {"kengine-pack 1\nname Mine\n", "has no level"},
    {"kengine-pack 1\nname Mine\nrun a.sh\n", "line 3: unknown word"},
    {"kengine-pack 1\nname 0123456789012345678901234567890123\n", "bad name"},
    {"kengine-pack 1\nname \x1b[2J\n", "line 2: bad name"},
    {"kengine-pack 1\nname Mine\nlevel a.json First\n", "line 3: write"},
    {"kengine-pack 1\nname Mine\nlevel a.json 0 First\n", "bad time"},
    {"kengine-pack 1\nname Mine\nlevel a.json 99999999999 First\n", "line 3"},
    {"kengine-pack 1\nname Mine\nlevel a.json 30\n", "line 3"},
    {"kengine-pack 1\nname Mine\nlevel b.json 30 B\n", "level is missing"},
    {"kengine-pack 1\nname Mine\nlevel ../a.json 30 A\n", "not allowed"},
    {"kengine-pack 1\nname Mine\nlevel /etc/passwd 30 A\n", "not allowed"},
    {"kengine-pack 1\nname Mine\nlevel pack.cfg 30 A\n", "pack.cfg: missing"},
};

/**
 * @brief Write the list of the pack "mine" and read it
 *
 * @param list content of pack.cfg
 * @return true when the pack can be played
 */
static bool read(const char *list) {
  FILE *f = fopen(HOME "/mine/pack.cfg", "wb");
  assert(f != NULL && fwrite(list, 1, strlen(list), f) == strlen(list));
  assert(fclose(f) == 0);
  return pack_load(&pack, HOME, "mine");
}

/**
 * @brief Every example is read or refused with the right words
 *
 * @param none
 * @return none
 */
static void test_lists(void) {
  for (size_t i = 0; i < sizeof(LISTS) / sizeof(LISTS[0]); ++i) {
    bool ok = read(LISTS[i].list);
    printf("  %s\n", ok ? "fine" : pack.why);
    assert(ok == (LISTS[i].why[0] == '\0'));
    assert(strstr(pack.why, LISTS[i].why) != NULL);
  }
}

/**
 * @brief Eight levels fit, nine do not
 *
 * @param none
 * @return none
 */
static void test_levels(void) {
  static char list[1024] = "kengine-pack 1\nname Mine\n";
  for (int i = 0; i < PACK_LEVELS; ++i)
    strcat(list, "level a.json 30 Again\n");
  assert(read(list) && pack.campaign.count == PACK_LEVELS);
  assert(!read(strcat(list, "level a.json 30 Again\n")));
}

/**
 * @brief A huge list is refused
 *
 * @param none
 * @return none
 */
static void test_huge(void) {
  static char list[3001];
  memset(list, '#', 3000), memcpy(list, "kengine-pack 1\n", 15);
  assert(!read(list) && strstr(pack.why, "too large") != NULL);
}

/**
 * @brief Folder names become part of file names, so they must be harmless
 *
 * @param none
 * @return none
 */
static void test_ids(void) {
  const char *bad[] = {
      "", "..", "a/b", "Annex", "a b", "/etc", "0123456789012345678901234"};
  for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i)
    assert(!pack_load(&pack, HOME, bad[i]) && pack.why[0] != '\0');
  assert(!pack_load(&pack, HOME, "none"));
  assert(strcmp(pack.why, "the folder is missing") == 0);
}

/**
 * @brief Packs of the game come first, a second one with the name is refused
 *
 * @param none
 * @return none
 */
static void test_open(void) {
  assert(read(GOOD_LIST) && packs_open(PACKS_SHIPPED, HOME) == 3);
  assert(strcmp(packs_get(0)->id, "annex") == 0 && packs_get(3) == NULL);
  assert(packs_get(0)->why[0] == '\0' && packs_get(-1) == NULL);
  assert(strcmp(packs_get(1)->why, "another pack has the same name") == 0);
  assert(strcmp(packs_get(2)->id, "mine") == 0);
  assert(packs_report(stdout) == 1);
}

/**
 * @brief A pack has save files of its own
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(strcmp(save_path(0), "slot1.sav") == 0);
  campaign_use(&packs_get(0)->campaign);
  assert(strcmp(save_path(0), "annex-slot1.sav") == 0);
}

/**
 * @brief A pack is played from its first to its last level
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  static flow_t f;
  static sim_t s;
  flow_new(&f, 1), assert(flow_enter(&f, &s) && s.level.map.width == 20);
  assert(flow_finish(&f, &s) && flow_enter(&f, &s) && !flow_finish(&f, &s));
}

/**
 * @brief The bot finishes the pack of the game
 *
 * @param none
 * @return none
 */
static void test_bot(void) {
  assert(selfcheck_play(&packs_get(0)->campaign) == 2);
  assert(strcmp(campaign_now()->id, "") == 0);
}

/**
 * @brief The menu has a row for the main campaign and for every pack
 *
 * @param none
 * @return none
 */
static void test_menu(void) {
  press_t down = {1, 0, true, false}, back = {0, 0, false, true};
  shell_t s = {SCR_PACKS, 0, false};
  int count, row;
  shell_rows(SCR_PACKS, &count), assert(count == 1 + PACKS_MAX);
  assert(shell_input(&s, down, &row) == CMD_PACK && row == 1);
  assert(shell_input(&s, back, &row) == CMD_NONE && s.screen == SCR_TITLE);
}

/**
 * @brief Make the folders of the test
 *
 * @param none
 * @return none
 */
static void build(void) {
  int size;
  MakeDirectory(HOME "/mine"), MakeDirectory(HOME "/annex");
  unsigned char *map = LoadFileData("assets/packs/annex/store.json", &size);
  assert(SaveFileData(HOME "/mine/a.json", map, size)), UnloadFileData(map);
  assert(SaveFileText(HOME "/annex/pack.cfg", GOOD_LIST));
  assert(FileCopy(HOME "/mine/a.json", HOME "/annex/a.json") == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  build(), test_lists(), test_levels(), test_huge(), test_ids(), test_open();
  test_names();
  test_play(), test_bot(), test_menu();
  puts("packs: lists checked, own save files, and the bot wins");
  return 0;
}
