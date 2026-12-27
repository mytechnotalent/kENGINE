/**
 * @file config.h
 * @brief Header for the settings table
 * @author Kevin Thomas
 * @date 2026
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

#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

/**
 * @brief Run-time settings
 */
typedef struct {
  int width;   // Window width in pixels.
  int height;  // Window height in pixels.
  int fps;     // Frame cap.
  float speed; // Player speed in pixels per second.
} config_t;

/**
 * @brief The built-in defaults
 *
 * @param none
 * @return default settings
 */
config_t config_default(void);

/**
 * @brief Apply one key and value
 *
 * @param c settings
 * @param key setting name
 * @param value text value
 * @return true when the key is known and the value parses
 */
bool config_set(config_t *c, const char *key, const char *value);

/**
 * @brief Load "key = value" lines from a file, ignoring a missing file
 *
 * @param c settings
 * @param path file path
 * @return none
 */
void config_load(config_t *c, const char *path);

/**
 * @brief Apply "--key value" pairs from the command line
 *
 * @param c settings
 * @param argc argument count
 * @param argv argument vector
 * @return none
 */
void config_args(config_t *c, int argc, char **argv);

#endif // CONFIG_H
