/**
 * @file mapcheck_test.c
 * @brief Tests for the check of a map from somebody else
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

#include "campaign.h"
#include "mapcheck.h"
#include "raylib.h"
#include "tiledmap.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Good map that the tests damage, and the damaged copy.
#define GOOD "assets/packs/annex/store.json"
#define BAD "build/bad.json"
// Maps with one random letter.
#define CHANGES 400

// A number among the properties of an object, as Tiled writes it.
#define PROP(name, value)                                                      \
  "\"name\": \"" name "\",\n       \"type\": \"int\",\n"                       \
  "       \"value\": " value "\n"
// The kind of a thing.
#define TYPE(name) "\"type\": \"" name "\""
// The place of the start.
#define START "\"x\": 192.0,\n     \"y\": 192.0"

// Explanation of the last check.
static char why[MAPCHECK_TEXT];

/**
 * @brief One change to a good map and the explanation it must cause
 */
typedef struct {
  const char *from; // Text in the good map, its first place is changed.
  const char *to;   // New text.
  const char *why;  // Part of the explanation.
} damage_t;

// Every rule of the check, broken once.
static const damage_t DAMAGE[] = {
    {"{", "[", "not JSON"},
    {"schema_version", "other_version", "schema_version"},
    {"\"tilewidth\": 128,\n \"type\"", "\"tilewidth\": 1e-9,\n \"type\"",
     "bad map size"},
    {"\"walls\"", "\"wells\"", "tile layer"},
    {TYPE("player_start"), TYPE("item_armor"), "no player_start"},
    {TYPE("enemy_grunt"), TYPE("ghost"), "thing at 9,2: unknown type ghost"},
    {START, "\"x\": 64.0, \"y\": 192.0", "player_start at 0,1: no room"},
    {"\"x\": 1088.0", "\"x\": 99999.0", "at 781,4: not on a floor"},
    {"\"x\": 1088.0", "\"x\": -500.0", "at -4,4: not on a floor"},
    {"\"value\": 3.0", "\"value\": -3.0", "sector 1: floor 0 and ceiling -3"},
    {"\"value\": 3.0", "\"value\": 9e8", "sector 1: floor 0 and ceiling 9e"},
    {"    1,1,1", "    1,99,1", "cell 1,0: there is no picture 99"},
    {PROP("special", "1"), PROP("special", "77"), "unknown special 77"},
    {PROP("tag", "1"), PROP("tag", "9"), "no sector has the tag 1"},
    {TYPE("key_red"), TYPE("item_armor"), "no way from the start"},
    {PROP("special", "3"), PROP("special", "0"), "no way from the start"},
};

/**
 * @brief Write a copy of a map with one text exchanged
 *
 * @param d change
 * @return none
 */
static void spoil(const damage_t *d) {
  char *text = LoadFileText(GOOD), *at = strstr(text, d->from);
  FILE *f = fopen(BAD, "wb");
  assert(at != NULL && f != NULL);
  fwrite(text, 1, (size_t)(at - text), f), fputs(d->to, f);
  fputs(at + strlen(d->from), f), UnloadFileText(text);
  assert(fclose(f) == 0);
}

/**
 * @brief Every map of the game passes
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  assert(mapcheck_file(GOOD, why) && why[0] == '\0');
  assert(!mapcheck_file("build/none.json", why));
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(mapcheck_file(CAMPAIGN[i].file, why));
}

/**
 * @brief Every rule finds its damage and explains it
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  for (size_t i = 0; i < sizeof(DAMAGE) / sizeof(DAMAGE[0]); ++i) {
    spoil(&DAMAGE[i]);
    bool ok = mapcheck_file(BAD, why);
    printf("  %s\n", why);
    assert(!ok && strstr(why, DAMAGE[i].why) != NULL);
  }
}

/**
 * @brief Names from the file cannot send commands to the terminal
 *
 * @param none
 * @return none
 */
static void test_escape(void) {
  spoil(&(damage_t){TYPE("enemy_grunt"), TYPE("\x1b[2J"), ""});
  assert(!mapcheck_file(BAD, why));
  assert(strstr(why, "unknown type ?[2J") != NULL);
}

/**
 * @brief Change one letter, check the map and change it back
 *
 * @param data bytes of the good map
 * @param size number of bytes
 * @return 1 when the map is still fine, 0 otherwise
 */
static int change_one(unsigned char *data, int size) {
  int at = rand() % size;
  unsigned char old = data[at];
  data[at] = (unsigned char)(32 + rand() % 95);
  assert(SaveFileData(BAD, data, size));
  data[at] = old;
  return mapcheck_file(BAD, why);
}

/**
 * @brief Random letters never break the check
 *
 * @param none
 * @return none
 */
static void test_noise(void) {
  int size, fine = 0;
  unsigned char *data = LoadFileData(GOOD, &size);
  for (int i = 0; i < CHANGES; ++i)
    fine += change_one(data, size);
  printf("mapcheck: %d letters changed, %d maps still fine\n", CHANGES, fine);
  UnloadFileData(data);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_good(), test_damage(), test_escape(), test_noise();
  puts("mapcheck: good maps pass, every damage is explained");
  return 0;
}
