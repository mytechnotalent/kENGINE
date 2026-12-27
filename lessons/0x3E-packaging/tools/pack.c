/**
 * @file pack.c
 * @brief The bundle tool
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

#include "pack.h"
#include "plist.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

// Longest bundle directory accepted, and longest path built from it.
#define DIR_CAP 512
#define PATH_CAP 1024

// Directories of a bundle, parents first.
static const char *SUB[] = {"", "/Contents", "/Contents/MacOS",
                            "/Contents/Resources"};

/**
 * @brief Print the usage line
 *
 * @param none
 * @return failure exit code
 */
static int usage(void) {
  fprintf(stderr, "usage: pack <app-dir> <executable>\n");
  return 1;
}

/**
 * @brief Last path component
 *
 * @param path path
 * @return component inside path
 */
static const char *base_name(const char *path) {
  const char *slash = strrchr(path, '/');
  return slash ? slash + 1 : path;
}

/**
 * @brief Report a path that caused a failure
 *
 * @param path file or directory
 * @return always false
 */
static bool fail(const char *path) {
  fprintf(stderr, "pack: %s: %s\n", path, strerror(errno));
  return false;
}

/**
 * @brief Copy the app name, dropping a .app suffix
 *
 * @param dir bundle directory without a trailing slash
 * @param out destination
 * @param cap capacity
 * @return none
 */
static void app_name(const char *dir, char *out, int cap) {
  snprintf(out, (size_t)cap, "%s", base_name(dir));
  char *dot = strrchr(out, '.');
  if (dot && strcmp(dot, ".app") == 0)
    *dot = '\0';
}

/**
 * @brief Length of a path without its trailing slashes
 *
 * @param path path
 * @return characters to keep
 */
static int trimmed(const char *path) {
  size_t n = strlen(path);
  while (n > 1 && path[n - 1] == '/')
    --n;
  return (int)n;
}

/**
 * @brief Create one directory, tolerating an existing one
 *
 * @param path directory
 * @return true on success
 */
static bool make_one(const char *path) {
  if (mkdir(path, 0755) == 0 || errno == EEXIST)
    return true;
  return fail(path);
}

/**
 * @brief Create the bundle directory tree, parents first
 *
 * @param app bundle directory
 * @return true on success
 */
static bool make_dirs(const char *app) {
  char path[PATH_CAP];
  bool ok = true;
  for (int i = 0; ok && i < 4; ++i)
    snprintf(path, sizeof(path), "%s%s", app, SUB[i]), ok = make_one(path);
  return ok;
}

/**
 * @brief Write text to a file
 *
 * @param path file
 * @param text contents
 * @return true on success
 */
static bool write_text(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  if (f == NULL)
    return fail(path);
  size_t n = strlen(text);
  bool ok = fwrite(text, 1, n, f) == n;
  return fclose(f) == 0 && ok;
}

/**
 * @brief Write Contents/Info.plist
 *
 * @param app bundle directory
 * @param info values
 * @return true on success
 */
static bool write_plist(const char *app, const app_info_t *info) {
  char path[PATH_CAP], xml[PLIST_MAX];
  snprintf(path, sizeof(path), "%s/Contents/Info.plist", app);
  int n = plist_write(xml, sizeof(xml), info);
  if (n < 0 || n >= (int)sizeof(xml))
    return false;
  return write_text(path, xml);
}

/**
 * @brief Copy a stream, one block at a time
 *
 * @param in source
 * @param out destination
 * @return true when everything was read and written
 */
static bool copy_bytes(FILE *in, FILE *out) {
  char buf[4096];
  size_t n = sizeof(buf);
  bool ok = true;
  while (ok && n == sizeof(buf))
    n = fread(buf, 1, sizeof(buf), in), ok = fwrite(buf, 1, n, out) == n;
  return ok && !ferror(in);
}

/**
 * @brief Copy a file
 *
 * @param from source path
 * @param to destination path
 * @return true on success
 */
static bool copy_file(const char *from, const char *to) {
  FILE *in = fopen(from, "rb"), *out = in ? fopen(to, "wb") : NULL;
  if (out == NULL)
    return fail(in ? to : from), in ? fclose(in) : 0, false;
  bool ok = copy_bytes(in, out);
  fclose(in);
  return fclose(out) == 0 && ok;
}

/**
 * @brief Copy the executable into Contents/MacOS
 *
 * @param app bundle directory
 * @param exe source executable
 * @param name executable name inside the bundle
 * @return true on success
 */
static bool copy_exe(const char *app, const char *exe, const char *name) {
  char dest[PATH_CAP];
  snprintf(dest, sizeof(dest), "%s/Contents/MacOS/%s", app, name);
  return copy_file(exe, dest) && chmod(dest, 0755) == 0;
}

/**
 * @brief Check a bundle id and explain a bad one
 *
 * @param id bundle identifier
 * @return true when valid
 */
static bool check_id(const char *id) {
  if (app_id_ok(id))
    return true;
  fprintf(stderr, "pack: '%s' is not a valid bundle id\n", id);
  return false;
}

/**
 * @brief Build a lowercase bundle id from a display name
 *
 * @param name display name
 * @param id destination
 * @param cap capacity
 * @return true when the id is valid
 */
static bool make_id(const char *name, char *id, int cap) {
  snprintf(id, (size_t)cap, "com.kengine.%s", name);
  for (char *p = id; *p; ++p)
    *p = (char)tolower((unsigned char)*p);
  return check_id(id);
}

/**
 * @brief Create the tree, plist and executable of a bundle
 *
 * @param dir bundle directory
 * @param exe source executable
 * @param info values
 * @return true on success
 */
static bool write_bundle(const char *dir, const char *exe,
                         const app_info_t *info) {
  if (!make_dirs(dir) || !write_plist(dir, info))
    return false;
  return copy_exe(dir, exe, info->exe);
}

/**
 * @brief Build one bundle from paths
 *
 * @param dir bundle directory
 * @param exe source executable
 * @return true on success
 */
static bool build_bundle(const char *dir, const char *exe) {
  char path[DIR_CAP], name[64], id[96];
  snprintf(path, sizeof(path), "%.*s", trimmed(dir), dir);
  app_name(path, name, sizeof(name));
  app_info_t info = {name, base_name(exe), id, "1.0.0"};
  return make_id(name, id, sizeof(id)) && write_bundle(path, exe, &info);
}

int tool_run(int argc, char **argv) {
  if (argc < 3 || strlen(argv[1]) >= DIR_CAP)
    return usage();
  return build_bundle(argv[1], argv[2]) ? 0 : 1;
}
