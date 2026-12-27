# Transferring kENGINE

The repository is self-contained for editing and building. This page lists what
travels with it, what you install on each machine, and how to get Vim and VS
Code behaving the same everywhere.

## What travels with the folder

- `.clang-format` - the C formatting rules.
- `.vscode/settings.json` - C language associations and the C formatter.
- `.exrc` - Vim: 2-space C indentation and clang-format on save.
- `.gitattributes` - LF line endings on every platform, and Git LFS for sounds
  and `.aseprite` files.
- `scripts/` - the checks and `gate.py`, which runs all of them.
- `CHAPTERS/` - every chapter of the book.
- `lessons/` - the `Makefile`, sources and tests of every lesson.

## What you install per machine

- A C compiler and `make`.
- raylib.
- `clang-format`.
- git and Git LFS (see below).
- Python 3.9 or later, for `scripts/`.
- Aseprite, Tiled and LMMS for content.
- The VS Code clang-format extension, if you use VS Code.
- `set exrc` in your Vim config, if you want Vim to load `.exrc`.

## Git LFS

Git LFS (Large File Storage) keeps big binary files outside the normal git
history. `.gitattributes` sends every `.wav`, `.ogg`, `.mp3` and `.aseprite`
file through it. Without LFS a clone contains small text pointers instead of
sounds and drawings, so set it up once per machine, before you clone:

```sh
git lfs install
```

If you cloned first, run `git lfs install` and then `git lfs pull` inside the
repository.

## Rules that keep it portable

- 64-bit targets only: `arm64` on Apple Silicon, `x86_64` on Linux and Windows.
- Keep source files LF. `.gitattributes` enforces it through git.
- Lowercase file names: Linux is case-sensitive.
- Forward slashes in includes and Makefiles; Windows accepts them too.
- No platform APIs in game code. If a platform call is ever needed, guard it
  with `#ifdef _WIN32` / `__APPLE__` / `__linux__` inside one module.
- The game is one codebase; only packaging differs per platform.

## macOS (Apple Silicon)

```sh
xcode-select --install
brew install raylib clang-format git-lfs
git lfs install
```

Vim:

```vim
" ~/.vimrc
set exrc
```

VS Code: install the `xaver.clang-format` extension. `.vscode/settings.json`
already selects it for C and formats on save. If VS Code cannot find the binary:

```json
"clang-format.executable": "/opt/homebrew/bin/clang-format"
```

Put that line in your user settings, not in the repository: the path differs
per machine, and `which clang-format` prints yours.

Build and run:

```sh
cd lessons/0x00-hello-window
make run
```

## Linux x64

Debian / Ubuntu:

```sh
sudo apt update
sudo apt install build-essential clang pkg-config clang-format \
  libraylib-dev git-lfs
git lfs install
```

Fedora:

```sh
sudo dnf install clang make pkgconf-pkg-config clang-tools-extra \
  raylib-devel git-lfs
git lfs install
```

Arch:

```sh
sudo pacman -S base-devel pkgconf clang raylib git-lfs
git lfs install
```

If your distribution does not package raylib, install it from
<https://github.com/raysan5/raylib> or use Linuxbrew.

Vim and VS Code use the same `.exrc` / `.vscode/settings.json` as macOS.
`clang-format` usually lands in `/usr/bin/clang-format`.

```sh
cd lessons/0x00-hello-window
make run
```

The Makefile uses `pkg-config` when Homebrew is absent.

## Windows x64

### Option A - MSYS2 (native, recommended)

Install [MSYS2](https://www.msys2.org), then open the **MSYS2 MINGW64** shell:

```sh
pacman -Syu
pacman -S --needed mingw-w64-x86_64-toolchain \
  mingw-w64-x86_64-raylib mingw-w64-x86_64-pkgconf \
  mingw-w64-x86_64-clang make
```

Git for Windows includes Git LFS; run `git lfs install` once.

If `clang-format` is missing afterwards, find it with
`pacman -Ss clang-format` and install the matching package.

Run `make` from the MINGW64 shell, not `cmd.exe`, so `rm`, `mkdir` and
`pkg-config` are available:

```sh
cd lessons/0x00-hello-window
make run
```

The Makefile names the executable `hello-window.exe` on Windows.

### Option B - WSL2

Follow the Linux instructions inside WSL. A window needs WSLg (Windows 11) or
an X server, and OpenGL through WSL is less reliable than MSYS2.

### Windows editor notes

- Vim: if `set exrc` does not load `.exrc`, run `:source .exrc` once per session.
- VS Code: install the clang-format extension and point
  `clang-format.executable` at `C:/msys64/mingw64/bin/clang-format.exe`.

## Packaging is the only real difference

- **macOS**: the `.app` bundle, `Info.plist`, `.icns` icon, signing. This is the
  book's primary target.
- **Windows**: an `.exe` plus its assets folder (an installer is optional).
- **Linux**: a plain executable plus assets (an AppImage is optional).

The engine and the game are the same everywhere; Part VIII covers per-platform
packaging.

## Troubleshooting

| Symptom | Fix |
| --- | --- |
| `raylib.h: No such file` | install raylib, or pass `RAYLIB=/path/to/raylib` |
| `pkg-config: raylib not found` | install the raylib development package |
| `make: command not found` | install `make` (MSYS2: `pacman -S make`) |
| `clang: not found` | the Makefile falls back to `cc`; install clang for the book's warnings |
| `clang-format: not found` | install it, or set the editor's executable path |
| Vim does not format on save | `set exrc` in `~/.vimrc`, or `:source .exrc` |
| sounds or `.aseprite` files are tiny text files | `git lfs install`, then `git lfs pull` |
| `.h` files open as DASM | keep `"*.h": "c"` in the editor associations |
| `$'\r': command not found` in make | CRLF line endings - re-checkout with LF |
