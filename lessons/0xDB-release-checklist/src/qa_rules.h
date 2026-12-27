/**
 * @file qa_rules.h
 * @brief Header for rules that every map must keep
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

#ifndef QA_RULES_H
#define QA_RULES_H

#include "sim.h"

/**
 * @brief Whether the player fits at the start point
 *
 * @param s level as loaded
 * @return true when there is room to stand
 */
bool rule_start(const sim_t *s);

/**
 * @brief Whether every locked door has its key in the level
 *
 * @param s level as loaded
 * @return false when a color is asked for and never given
 */
bool rule_keys(const sim_t *s);

/**
 * @brief Whether the level can be left
 *
 * @param s level as loaded
 * @return true when an exit line exists
 */
bool rule_exit(const sim_t *s);

/**
 * @brief Whether every door, lift and teleporter leads to a sector
 *
 * @param s level as loaded
 * @return false when a tag points at nothing
 */
bool rule_tags(const sim_t *s);

/**
 * @brief Whether every enemy and item stands in open space
 *
 * @param s level as loaded
 * @return false when one is inside a wall or a closed door
 */
bool rule_things(const sim_t *s);

#endif // QA_RULES_H
