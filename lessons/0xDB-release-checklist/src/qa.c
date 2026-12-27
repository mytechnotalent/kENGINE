/**
 * @file qa.c
 * @brief Quality checklist that runs on the real game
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

#include "qa.h"
#include "binds.h"
#include "bot.h"
#include "qa_rules.h"
#include "raymath.h"
#include "savegame.h"
#include "settings.h"
#include <stdio.h>
#include <string.h>

// Files written by the checks, next to the test programs.
#define SAVE_FILE "build/qa.sav"
#define OPTIONS_FILE "build/qa_settings.cfg"
#define KEYS_FILE "build/qa_keys.cfg"
// Steps before the save that the checks damage.
#define STEPS 600
// Steps between two saves, and how long each loaded game is compared.
#define SAVE_EVERY 97
#define COMPARE 60
// Longest time the bot may need for one level: ten minutes.
#define PATIENCE 36000

// Every picture and sound the game loads.
static const char *const ASSETS[] = {
    "assets/tiles.png",        "assets/grunt.png",
    "assets/hound.png",        "assets/imp.png",
    "assets/gunner.png",       "assets/brute.png",
    "assets/warlock.png",      "assets/boss.png",
    "assets/items.png",        "assets/pistol.png",
    "assets/shotgun.png",      "assets/chaingun.png",
    "assets/launcher.png",     "assets/sfx/pistol.ogg",
    "assets/sfx/shotgun.ogg",  "assets/sfx/chaingun.ogg",
    "assets/sfx/launcher.ogg", "assets/sfx/empty.ogg",
    "assets/sfx/hit.ogg",      "assets/sfx/kill.ogg",
    "assets/sfx/hurt.ogg",     "assets/sfx/pickup.ogg",
    "assets/sfx/door.ogg",     "assets/sfx/denied.ogg",
    "assets/sfx/boom.ogg",     "assets/sfx/secret.ogg",
    "assets/sfx/teleport.ogg", "assets/sfx/click.ogg",
    "assets/sfx/step.ogg"};
#define ASSET_COUNT ((int)(sizeof(ASSETS) / sizeof(ASSETS[0])))

// Run, level, a second copy of the level, and the bot.
static flow_t flow;
static sim_t sim, twin;
static bot_t bot;

bool qa_files(const char *const *files, int count, char *note) {
  for (int i = 0; i < count; ++i)
    if (GetFileLength(files[i]) <= 0)
      return snprintf(note, QA_NOTE, "%s is missing", files[i]), false;
  return snprintf(note, QA_NOTE, "%d files", count), true;
}

/**
 * @brief Whether every picture and sound is there
 *
 * @param note receives the result
 * @return true when all exist
 */
static bool run_assets(char *note) {
  return qa_files(ASSETS, ASSET_COUNT, note);
}

/**
 * @brief Let the bot play the current level for some steps
 *
 * @param steps most steps
 * @return none
 */
static void play(int steps) {
  for (int i = 0; i < steps && sim.status == SIM_PLAYING; ++i) {
    cmd_t c = bot_think(&bot, &sim);
    sim_tick(&sim, &c);
  }
}

/**
 * @brief Let the bot play the current level of the run to its exit
 *
 * @param none
 * @return true when it got there alive and in time
 */
static bool finish_level(void) {
  memset(&bot, 0, sizeof(bot));
  if (!flow_enter(&flow, &sim))
    return false;
  play(PATIENCE);
  return sim.status == SIM_DONE;
}

/**
 * @brief Let the bot play the whole campaign
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @return true when it reached the end
 */
static bool finish_campaign(int skill) {
  flow_new(&flow, skill);
  while (finish_level())
    if (!flow_finish(&flow, &sim))
      return true;
  return false;
}

/**
 * @brief Whether the bot wins on every difficulty
 *
 * @param note receives the time, or the level where it failed
 * @return true when it always wins
 */
static bool run_bot(char *note) {
  int ticks = 0, skill = 0;
  while (skill < 3 && finish_campaign(skill))
    ticks += flow.ticks, ++skill;
  snprintf(note, QA_NOTE, "%d of 3 runs won, %d s of play", skill, ticks / 60);
  return skill == 3;
}

/**
 * @brief Whether every enemy, item and projectile stands at the same place
 *
 * @param none
 * @return true when all agree
 */
static bool same_things(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (sim.ents[i].kind != twin.ents[i].kind ||
        !Vector2Equals(sim.ents[i].pos, twin.ents[i].pos))
      return false;
  return true;
}

/**
 * @brief Whether two levels are in the same state
 *
 * @param none
 * @return true when place, chance, health and all things agree
 */
static bool same(void) {
  return sim.tick == twin.tick && sim.rng.state == twin.rng.state &&
         Vector2Equals(sim.player.pos, twin.player.pos) &&
         sim.player.health.hp == twin.player.health.hp && same_things();
}

/**
 * @brief Play a while and write a save
 *
 * @param none
 * @return true when the file was written
 */
static bool make_save(void) {
  flow_new(&flow, 1), memset(&bot, 0, sizeof(bot));
  if (!flow_enter(&flow, &sim))
    return false;
  play(STEPS);
  return save_write(SAVE_FILE, &flow, &sim);
}

/**
 * @brief Play the original and the loaded game side by side
 *
 * @param none
 * @return true when they stay the same for COMPARE steps
 */
static bool play_both(void) {
  int i = 0;
  for (; i < COMPARE && same(); ++i) {
    cmd_t c = bot_think(&bot, &sim);
    sim_tick(&sim, &c), sim_tick(&twin, &c);
  }
  return i == COMPARE && same();
}

/**
 * @brief Save and load the game, unless the level is over
 *
 * @param none
 * @return true when the loaded game goes on the same
 */
static bool compare_here(void) {
  return sim.status != SIM_PLAYING ||
         (save_write(SAVE_FILE, &flow, &sim) &&
          save_read(SAVE_FILE, &flow, &twin) && play_both());
}

/**
 * @brief Let the bot play for a moment, then save and compare
 *
 * @param saves counts the saves
 * @return true when the loaded game stayed the same
 */
static bool compare_later(int *saves) {
  play(SAVE_EVERY);
  *saves += sim.status == SIM_PLAYING;
  return compare_here();
}

/**
 * @brief Save again and again while the bot plays one level
 *
 * @param level level of the campaign
 * @param saves counts the saves
 * @return true when every loaded game stayed the same
 */
static bool compare_level(int level, int *saves) {
  flow_new(&flow, 1), flow.level = level, memset(&bot, 0, sizeof(bot));
  bool ok = flow_enter(&flow, &sim);
  while (ok && sim.status == SIM_PLAYING && sim.tick < PATIENCE)
    ok = compare_later(saves);
  return ok;
}

/**
 * @brief Whether a loaded game goes on exactly like the original
 *
 * @param note receives the number of saves, or the first bad one
 * @return true when both stay the same
 */
static bool run_save(char *note) {
  int level = 0, saves = 0;
  while (level < CAMPAIGN_COUNT && compare_level(level, &saves))
    ++level;
  snprintf(note, QA_NOTE, "%d saves, %d levels without a difference", saves,
           level);
  return level == CAMPAIGN_COUNT;
}

/**
 * @brief Change one byte of the save file
 *
 * @param at position in the file
 * @return none
 */
static void spoil(long at) {
  FILE *f = fopen(SAVE_FILE, "r+b");
  if (f == NULL)
    return;
  int c = (fseek(f, at, SEEK_SET), fgetc(f));
  fseek(f, at, SEEK_SET), fputc(c ^ 1, f), fclose(f);
}

/**
 * @brief Whether a save with one wrong bit is refused
 *
 * @param note receives the number of damaged files
 * @return true when every one was refused
 */
static bool run_damage(char *note) {
  int tries = 0, taken = make_save() ? 0 : 1;
  for (long at = 0; at < GetFileLength(SAVE_FILE); at += 997, ++tries)
    spoil(at), taken += save_read(SAVE_FILE, &flow, &twin), spoil(at);
  snprintf(note, QA_NOTE, "%d damaged files, %d accepted", tries, taken);
  return tries > 0 && taken == 0;
}

/**
 * @brief Whether a changed option is still there after a restart
 *
 * @param none
 * @return true when it comes back
 */
static bool option_kept(void) {
  settings_t a, b;
  settings_reset(&a), settings_change(&a, OPT_VOLUME, -3), settings_reset(&b);
  return settings_save(&a, OPTIONS_FILE) && settings_load(&b, OPTIONS_FILE) &&
         memcmp(&a, &b, sizeof(a)) == 0;
}

/**
 * @brief Whether a changed key is still there after a restart
 *
 * @param none
 * @return true when it comes back
 */
static bool key_kept(void) {
  binds_t a, b;
  binds_reset(&a), binds_set(&a, ACT_USE, KEY_F), binds_reset(&b);
  return binds_save(&a, KEYS_FILE) && binds_load(&b, KEYS_FILE) &&
         memcmp(&a, &b, sizeof(a)) == 0;
}

/**
 * @brief Whether options and keys are remembered
 *
 * @param note receives which of the two came back
 * @return true when both did
 */
static bool run_options(char *note) {
  bool option = option_kept(), key = key_kept();
  snprintf(note, QA_NOTE, "option %s, key %s", option ? "kept" : "lost",
           key ? "kept" : "lost");
  return option && key;
}

// The checklist.
static const qa_item_t ITEMS[] = {
    {"the player fits at the start", rule_start, NULL},
    {"every locked door has a key", rule_keys, NULL},
    {"every level has an exit", rule_exit, NULL},
    {"every tag leads to a sector", rule_tags, NULL},
    {"nothing is stuck in a wall", rule_things, NULL},
    {"every picture and sound exists", NULL, run_assets},
    {"the bot finishes the campaign", NULL, run_bot},
    {"a loaded game goes on the same", NULL, run_save},
    {"damaged saves are refused", NULL, run_damage},
    {"options and keys are remembered", NULL, run_options}};

int qa_count(void) { return (int)(sizeof(ITEMS) / sizeof(ITEMS[0])); }

const qa_item_t *qa_item(int i) { return &ITEMS[i]; }

/**
 * @brief Try a rule on one map
 *
 * @param rule rule
 * @param stage level of the campaign
 * @param note receives the reason of a failure
 * @return true when the map loads and keeps the rule
 */
static bool try_map(qa_rule_fn rule, const stage_t *stage, char *note) {
  bool ok = sim_load(&sim, stage->file, 1);
  if (!ok)
    snprintf(note, QA_NOTE, "%s does not load", stage->file);
  else if (!rule(&sim))
    snprintf(note, QA_NOTE, "%s breaks the rule", stage->file), ok = false;
  return ok;
}

bool qa_check(const qa_item_t *item, char *note) {
  if (item->run != NULL)
    return item->run(note);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    if (!try_map(item->rule, &CAMPAIGN[i], note))
      return false;
  return snprintf(note, QA_NOTE, "%d maps", CAMPAIGN_COUNT), true;
}
