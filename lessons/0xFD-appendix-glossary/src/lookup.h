/**
 * @file lookup.h
 * @brief Header for looking up a word
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#ifndef LOOKUP_H
#define LOOKUP_H

#include "glossary.h"

/**
 * @brief Print the meaning of a word, or the words that contain it
 *
 * @param g glossary
 * @param word word to look for
 * @return number of words printed
 */
int lookup(const glossary_t *g, const char *word);

/**
 * @brief Read a glossary file and look up the words of a command line
 *
 * @param path glossary file
 * @param argc number of words
 * @param argv words, joined with spaces
 * @return 0 when something was found, 1 otherwise
 */
int lookup_run(const char *path, int argc, char **argv);

#endif // LOOKUP_H
