# Lesson 0x3E - Packaging

> **Before you start:** [Lesson 0x3D - Performance Pass](chapter-0x3D-performance-pass.md)
>
> **Goal:** turn a game executable into a double-clickable macOS `.app` bundle. Build a packaging tool that creates the bundle tree, writes a valid `Info.plist`, and copies the executable with the right permissions, and keep the plist generation and validation in a tested module.
>
> **Files:** [`lessons/0x3E-packaging/`](../lessons/0x3E-packaging/)

Run `make run` for the game, `make bundle` to build and sign the bundle, `make app` to open it as well, `make test` for the tests.

By the end you will be able to explain what a bundle is, what each directory holds, what `Info.plist` keys mean, why bundle identifiers are reverse-DNS, why the executable needs the execute bit, what code signing does, and why a Homebrew-linked binary is not yet distributable.

## What you need

- Lesson `0x3D` finished
- `clang-format` for the format check
- macOS for the signing and `open` steps (the C code builds anywhere)

## What a `.app` is

A macOS application is not a single file. It is a **directory** with a `.app` suffix that Finder presents as one item:

```
kENGINE.app/
  Contents/
    Info.plist          <- identity and metadata
    MacOS/
      kENGINE           <- the executable
    Resources/
      icon.icns         <- optional artwork
```

Double-clicking or `open kENGINE.app` hands the bundle to **LaunchServices**, which reads `Info.plist`, finds `CFBundleExecutable`, and runs `Contents/MacOS/<that name>` as a new process.

Two consequences that surprise people:

- You can `cd` into an `.app` - it is a directory.
- Moving the bundle moves everything it contains, which is why it is the unit of distribution.

The same idea exists elsewhere: Windows ships an `.exe` plus DLLs and assets, Linux an executable plus a `.desktop` file or an AppImage. The bundle is macOS's container convention.

## Info.plist

A property list (XML here) describing the bundle:

| Key | Meaning | Example |
| --- | --- | --- |
| `CFBundleExecutable` | file name in `MacOS/` | `gamebin` |
| `CFBundleIdentifier` | unique reverse-DNS id | `com.kengine.demo` |
| `CFBundleName` | display name | `Demo` |
| `CFBundlePackageType` | `APPL` for an application | `APPL` |
| `CFBundleShortVersionString` | version shown to users | `1.0.0` |

The **bundle identifier** identifies the app to the system - preferences, caches, code signing and updates key off it. The convention is reverse-DNS (`com.company.app`), lowercase, dot-separated. Two apps with the same id conflict, so it should be globally unique-ish. Ours is derived from the app name: `com.kengine.demo`.

```xml
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN"
  "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleExecutable</key><string>gamebin</string>
  ...
</dict>
</plist>
```

XML text needs escaping: `&` and `<` are the two characters that cannot appear raw. Generating the plist from a template with an escaping function is exactly what the module does.

## The executable bit

Copying a file with `fopen("wb")` creates it with default permissions - typically `0644`, readable but **not executable**. LaunchServices tries to run `Contents/MacOS/gamebin` and the kernel says permission denied.

The fix is one call:

```c
chmod(dest, 0755);
```

This lesson learned it the hard way: the first packaged app failed to launch with "permission denied" until the tool set the mode. A detail no amount of correct XML would fix.

## Code signing

macOS verifies that an app's code has not been modified since it was signed. For local development an **ad-hoc** signature is enough:

```sh
codesign --force --sign - kENGINE.app
```

The `-` means "no identity, ad-hoc". Gatekeeper still blocks apps downloaded from the internet without a Developer ID signature and notarization - a distribution topic (`0xE8` block). For your own machine, ad-hoc is fine and takes a second.

The signature covers every file in the bundle, so sign *after* packing, and re-sign after changing anything inside.

## Dylibs and rpath

Our game links raylib from `/opt/homebrew/lib`. That works on this machine and fails on anyone else's - the `.app` is not self-contained.

Real packaging copies the dylibs into `Contents/Frameworks/`, changes the executable's load commands to `@rpath/libraylib.dylib` with `install_name_tool`, and adds an rpath. Tools like `dylibbundler` automate it. Static linking is the other answer.

Inspect with:

```sh
otool -L kENGINE.app/Contents/MacOS/gamebin
```

## Working directory

Launching with `open` does **not** set the working directory to the bundle - it inherits from LaunchServices, often `/`. Asset paths relative to the current directory break. Find files relative to the executable (`GetApplicationDirectory()` in raylib) or put them in `Contents/Resources` and resolve through the bundle path.

This is the same rule as `0x12`: relative paths are relative to the process's working directory, not to the binary.

## The pack tool

```
usage: pack <app-dir> <executable>

pack build/Demo.app ./gamebin
```

It:

1. derives the display name from the app directory (`Demo.app` -> `Demo`), ignoring a trailing slash,
2. builds the bundle id `com.kengine.demo` (lowercased) and checks it with `app_id_ok`,
3. creates `Contents`, `Contents/MacOS`, `Contents/Resources`,
4. writes `Contents/Info.plist`,
5. copies the executable into `MacOS/` and sets it executable.

Each step is a small function: directory creation with `mkdir` (tolerating `EEXIST`), file copy with `fread`/`fwrite`, and the plist from the module.

A tool that fails must say why, because the person at the keyboard cannot see inside it. A name with a space gives an id that the system would not accept, and a missing folder cannot be filled:

```
$ ./pack "build/My Game.app" ./gamebin
pack: 'com.kengine.my game' is not a valid bundle id
$ ./pack nowhere/Demo.app ./gamebin
pack: nowhere/Demo.app: No such file or directory
```

Both end with exit code 1, so `make` stops instead of signing half a bundle.

## New words

| Word | Meaning |
| --- | --- |
| bundle | a directory that the system treats as one app |
| Info.plist | metadata describing the bundle |
| bundle identifier | unique reverse-DNS app name |
| LaunchServices | the system service that launches apps |
| ad-hoc signing | code signature with no identity |
| Gatekeeper | the system check on downloaded apps |
| notarization | Apple's server-side check for distribution |
| rpath | search path recorded in the executable |
| install_name | the recorded path of a linked library |
| property list | Apple's structured data format (XML/binary) |
| UTI | uniform type identifier, the file kind |

## The code

```
src/
  main.c      <- entry point of the game
  game.c      <- the bouncy square being packaged
  game.h
  plist.c     <- identifier/version validation, escaping, plist template
  plist.h
tools/
  main.c      <- entry point of the pack tool
  pack.c      <- bundle tree, plist file and executable copy
  pack.h
tests/
  plist_test.c <- ids, versions, escape, plist contents, small buffer
  pack_test.c  <- real bundles, execute bit, bad names, missing folders
```

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/plist.h
#ifndef PLIST_H
#define PLIST_H

#include <stdbool.h>

// Maximum plist length.
#define PLIST_MAX 1024

/**
 * @brief Values written into Info.plist
 */
typedef struct {
  const char *name;      // Display name.
  const char *exe;       // Executable file name.
  const char *bundle_id; // Reverse-DNS identifier.
  const char *version;   // Version string.
} app_info_t;

/**
 * @brief Whether a bundle identifier is acceptable
 *
 * Lowercase letters, digits, dots and hyphens, at least one dot, and no
 * leading or trailing dot.
 *
 * @param id identifier
 * @return true when valid
 */
bool app_id_ok(const char *id);

/**
 * @brief Whether a version string is acceptable
 *
 * Digits and dots only, at most seven characters, no leading or trailing
 * dot.
 *
 * @param v version
 * @return true when valid
 */
bool version_ok(const char *v);

/**
 * @brief Escape XML text
 *
 * Escapes `&` and `<`, the two characters that are not allowed raw.
 *
 * @param in input
 * @param out destination
 * @param cap capacity of out
 * @return bytes written, or -1 when it does not fit
 */
int xml_escape(const char *in, char *out, int cap);

/**
 * @brief Write the Info.plist XML
 *
 * The caller is expected to have validated the id and version with
 * app_id_ok and version_ok.
 *
 * @param buf destination
 * @param cap capacity
 * @param info values
 * @return length written, or -1 when it does not fit
 */
int plist_write(char *buf, int cap, const app_info_t *info);

#endif // PLIST_H
```

```c
// src/plist.c
#include "plist.h"
#include <stdio.h>
#include <string.h>

// Characters allowed in an identifier.
#define ID_CHARS "abcdefghijklmnopqrstuvwxyz0123456789.-"
// Characters allowed in a version.
#define VER_CHARS "0123456789."

// Template with slots for executable, id, name and version.
static const char *TEMPLATE =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
    "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
    "<plist version=\"1.0\">\n"
    "<dict>\n"
    "  <key>CFBundleExecutable</key><string>%s</string>\n"
    "  <key>CFBundleIdentifier</key><string>%s</string>\n"
    "  <key>CFBundleName</key><string>%s</string>\n"
    "  <key>CFBundlePackageType</key><string>APPL</string>\n"
    "  <key>CFBundleShortVersionString</key><string>%s</string>\n"
    "</dict>\n"
    "</plist>\n";

bool app_id_ok(const char *id) {
  size_t n = strlen(id);
  if (n == 0 || strspn(id, ID_CHARS) != n)
    return false;
  return id[0] != '.' && id[n - 1] != '.' && strchr(id, '.') != NULL;
}

bool version_ok(const char *v) {
  size_t n = strlen(v);
  if (n == 0 || n > 7 || strspn(v, VER_CHARS) != n)
    return false;
  return v[0] != '.' && v[n - 1] != '.';
}

/**
 * @brief Escape one character
 *
 * @param c character
 * @param out destination
 * @return bytes written
 */
static int escape_char(char c, char *out) {
  const char *rep = c == '&' ? "&amp;" : (c == '<' ? "&lt;" : NULL);
  if (rep == NULL)
    return out[0] = c, 1;
  memcpy(out, rep, strlen(rep));
  return (int)strlen(rep);
}

/**
 * @brief Escape characters into a buffer
 *
 * @param in input
 * @param out output
 * @param cap capacity
 * @return characters written, -1 when it does not fit
 */
static int escape_all(const char *in, char *out, int cap) {
  int n = 0;
  for (; *in && n + 6 < cap; ++in)
    n += escape_char(*in, out + n);
  return *in ? -1 : n;
}

int xml_escape(const char *in, char *out, int cap) {
  int n = escape_all(in, out, cap);
  if (n < 0)
    return -1;
  out[n] = '\0';
  return n;
}

int plist_write(char *buf, int cap, const app_info_t *info) {
  char name[128], exe[128], bid[128];
  if (xml_escape(info->name, name, sizeof(name)) < 0 ||
      xml_escape(info->exe, exe, sizeof(exe)) < 0 ||
      xml_escape(info->bundle_id, bid, sizeof(bid)) < 0)
    return -1;
  return snprintf(buf, (size_t)cap, TEMPLATE, exe, bid, name, info->version);
}
```

```c
// tools/pack.h
#ifndef PACK_H
#define PACK_H

/**
 * @brief Create a macOS app bundle from an executable
 *
 * @param argc argument count
 * @param argv argument vector: pack <app-dir> <executable>
 * @return 0 on success
 */
int tool_run(int argc, char **argv);

#endif // PACK_H
```

```c
// tools/pack.c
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
```

```c
// tools/main.c
#include "pack.h"

int main(int argc, char **argv) { return tool_run(argc, argv); }
```

`src/game.c` is a short bouncing-square demo, not repeated here; `src/main.c` calls `game_run`.

## Build and run

```sh
cd lessons/0x3E-packaging
make run                       # the game directly
make bundle                    # build and sign build/kENGINE.app
make app                       # the same, then open it
./pack build/Demo.app ./gamebin # or pack by hand
```

## Line by line

### `app_id_ok`

`strspn` checks that every character is allowed; then the structural rules: non-empty, contains a dot, no leading or trailing dot. Lowercase only, per the identifier convention.

### `version_ok`

Digits and dots, at most seven characters, no leading or trailing dot. Simple and strict enough for `1.0.0`.

### `escape_char`

Returns the replacement for `&` and `<` or the character itself. `>` is legal in XML text, so it is left alone; quotes would matter only inside attributes.

### `xml_escape`

Walks the input, reserving room for the worst case (`&amp;` plus the terminator) and failing with -1 rather than truncating. A truncated plist is worse than a reported error.

### `plist_write`

Escapes the three string fields into bounded buffers, then one `snprintf` fills the template. It returns the length, which `snprintf` would have truncated at `cap` - the caller can compare.

### `make_one` and `make_dirs`

`mkdir` returns -1 with `EEXIST` when the directory is already there - tolerated. Any other failure prints the path. The four directories are created in order because a child needs its parent. `mkdir` makes one level only: for `build/kENGINE.app` the folder `build` must exist first, which is why the Makefile lists `build` as something the `bundle` target needs.

### `fail`

`errno` holds the number of the last system error, and `strerror` turns it into words. `fail` prints the path with those words and returns `false`, so a caller can write `return fail(path);`.

### `write_plist` and `write_text`

`plist_write` into a buffer, then a binary file write of the exact bytes. `plist_write` returns the length it *wanted* to write. If that is not smaller than the buffer, the text was cut off, and nothing is written to disk.

### `copy_file` and `copy_bytes`

A buffered binary copy with `fread`/`fwrite` - no text functions, because the executable contains zeros. A full block means there may be more; a short one means the end or an error, and `ferror` tells which. A file of 10,000 bytes arrives as blocks of 4,096, 4,096 and 1,808. The error path closes whatever was opened.

### `copy_exe`

Copy, then `chmod 0755`. Without it the bundled app cannot launch - the bug this lesson hit.

### `trimmed` and `app_name`

The shell's tab key likes to add a slash: `build/Demo.app/`. The part after the last slash would then be empty. `trimmed` counts how many characters to keep, and `%.*s` prints only that many. `app_name` removes `.app` only from the end, so `my.app.tool.app` becomes `my.app.tool`.

### `make_id` and `check_id`

`com.kengine.<name>` lowercased, so `Demo` becomes `com.kengine.demo` and passes `app_id_ok`. `My Game` becomes `com.kengine.my game`, which has a space and is refused before anything is created.

### `build_bundle` and `tool_run`

Derive, fill, pack, report. `tool_run` returns the exit code the shell sees.

## Under the hood

- **Bundle anatomy.** `Contents/Info.plist`, `Contents/MacOS/`, `Contents/Resources/`, and optionally `Contents/Frameworks/`, `Contents/PlugIns/`. Finder, `open` and Spotlight treat the directory as a single UTI-typed item.
- **LaunchServices.** It maps bundle ids to apps, handles `open`, document types and the Dock. `open -a App file` goes through it; running the inner binary directly bypasses it - different working directory, no Dock icon.
- **Code signing.** The signature covers hashes of every file plus entitlements. Ad-hoc signatures have no identity but still enable some checks. Distribution needs a Developer ID certificate and notarization.
- **Gatekeeper and quarantine.** Files downloaded get a quarantine attribute; Gatekeeper checks signature and notarization before the first launch. Locally built bundles are not quarantined.
- **Dylib packaging.** `otool -L` shows load commands; `install_name_tool -change` rewrites them; `@rpath` plus `LC_RPATH` lets the loader find `Contents/Frameworks`. Universal binaries use `lipo`.
- **Working directory.** `open` does not cd into the bundle. Resolve assets from `GetApplicationDirectory()` or `Contents/Resources`.
- **Icons.** A `.icns` is a container of PNGs at several sizes, made with `iconutil` from an `.iconset` folder. `CFBundleIconFile` names it.
- **Other platforms.** Windows: an `.exe` with resources and DLLs beside it. Linux: a binary, a `.desktop` file and an icon, or an AppImage bundling it all. The concepts - identity, metadata, dependencies, signing - map across.

## Testing

`make test` runs `tests/plist_test.c` against the real `plist.c`:

- valid ids accepted, malformed ones (`no dot`, leading/trailing dot, uppercase, space) rejected
- versions: `1` and `1.0.2` accepted; empty, leading/trailing dot, too long and letters rejected
- escaping `&` and `<`, and the too-small buffer case
- the generated plist contains the executable, id, name and version
- a name with `&` is escaped in the output
- a small buffer fails rather than truncating silently

The escaping and small-buffer tests are the ones that catch an unsafe writer.

It also runs `tests/pack_test.c`, which calls the real `tool_run` and looks at the files it leaves in `build/`:

- the tree and the plist exist, and the plist holds the id
- the copy has the same size as the original and mode 0755
- a trailing slash gives the same id as without it
- a name with a space is refused and creates nothing
- a missing parent folder or executable gives exit code 1

A packaging tool is only correct if the package is, so test the files and not only the text functions. The refused cases print their messages during `make test`; that is expected.

## Common mistakes

- **No execute bit** on the bundled executable. The app refuses to launch.
- **A missing or malformed Info.plist.** LaunchServices cannot find the executable.
- **An invalid bundle id.** Uppercase or no dot.
- **Signing before packing.** Any later change breaks the signature.
- **Relative asset paths.** `open` sets a different working directory.
- **Shipping with Homebrew dylibs.** Works on one machine only.
- **A plist that is truncated.** Fail instead.
- **Forgetting the Resources folder.** Icon and data have nowhere to go.
- **Calling your tool `pack` in a Makefile.** Without `./` the shell searches the system folders in `PATH`, not the current one, and reports "No such file". Write `./pack`.
- **Expecting `open` to behave like running the binary.** Different cwd, different environment.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make bundle` ends without an error, and `ls build/kENGINE.app/Contents` shows `Info.plist`, `MacOS` and `Resources`.
- `make app` opens the game in a window of its own.
- `codesign --verify build/kENGINE.app` prints nothing, which means the signature is good.
- `./pack "build/My Game.app" ./gamebin` is refused with a message that names the bad id.
- `make test` builds real bundles inside `build/` and checks them.

## Exercises

1. Add an icon: create an `.iconset`, run `iconutil`, place it in `Resources`, and set `CFBundleIconFile`.
2. Bundle raylib into `Contents/Frameworks` with `install_name_tool` and an rpath.
3. Add a document type so the app can open a file from Finder.
4. Make `pack` accept a bundle id and version on the command line.
5. Add `LSMinimumSystemVersion` to the plist.
6. Build a universal binary with `lipo`.
7. Write the equivalent packaging for Windows (`.exe` + assets folder).
8. Add a `make dist` target that zips the signed bundle.

## Answers

1. Put PNG files named like `icon_128x128.png` into `kENGINE.iconset` and run `iconutil -c icns kENGINE.iconset`. Copy the result into `Resources` and add the key with the file's name. Sign afterwards. Finder may show the old icon for a while.
2. Copy the library to `Contents/Frameworks`. Run `install_name_tool -change` with the old path and `@rpath/` plus the file name, and add the rpath `@executable_path/../Frameworks`. `otool -L` must then show no path in `/opt/homebrew`. Sign the library first and the app last.
3. Add `CFBundleDocumentTypes` with the file extension and a role to the plist. Finder then offers the app. The path arrives as an event of the system and not in `argv`; raylib does not pass it on, so this needs a little code of your own.
4. Read `argv[3]` and `argv[4]` when they are there, and check them with `app_id_ok` and `version_ok` before anything is created. Those two functions are ready and tested.
5. Add a line with the key and a value such as `13.0` to the template. The value should match what the program was built for; `otool -l gamebin` shows it as `minos`.
6. Build twice with `-arch arm64` and `-arch x86_64` and join them with `lipo -create -output`. raylib must exist for both; Homebrew installs only the one of your machine. `lipo -info` shows the result.
7. There is no bundle. Make a folder with the `.exe`, `raylib.dll` and `assets`, and zip it. Windows looks for the DLL next to the program first. The icon and version go into the `.exe` as a resource.
8. Depend on `bundle` and run `ditto -c -k --keepParent build/kENGINE.app build/kENGINE.zip`. `ditto` keeps the execute bit and the signature intact. Unpack it somewhere else and run `codesign --verify` on it.

## What you learned

- A macOS app is a directory bundle that Finder and LaunchServices treat as one item.
- `Info.plist` identifies the bundle: executable, id, name, type and version.
- Bundle ids are unique reverse-DNS strings, conventionally lowercase.
- The executable inside must have the execute bit - a copy does not preserve it.
- Ad-hoc signing makes a local bundle valid; distribution also needs notarization.
- Linked dylibs must be bundled and their load commands rewritten for the app to be redistributable.
- `open` changes the working directory, so assets must resolve relative to the executable.
- XML text needs `&` and `<` escaped, and generators should fail rather than truncate.

## Next

[Lesson 0x3F - Part II Review](chapter-0x3F-part-ii-review.md): the block's capstone, an engine tour that ties the modules together.
