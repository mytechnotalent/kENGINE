![image](kENGINE.png)

<br>

## FREE Reverse Engineering Self-Study Course [HERE](https://github.com/mytechnotalent/Reverse-Engineering)

<br>

# kENGINE

A FREE comprehensive step-by-step course on building a 3D game in C and raylib, from an empty window to a finished first-person dungeon shooter with its own engine. It comes before [kDOOM Development](https://github.com/mytechnotalent/kDOOM-Development) and [kDOOM Hacking](https://github.com/mytechnotalent/kDOOM-Hacking) and prepares you for both.

![The last level of the game](docs/screenshot.png)

<br>

# FREE Book [Read Online](CHAPTERS/README.md)

The course has 256 lessons, numbered in hex from `0x00` to `0xFF`. Every lesson has a chapter to read in [CHAPTERS](CHAPTERS/README.md), and a program to build and tests to run in `lessons`.

<br>

# Required Skills

None but curiosity and some patience. The book is written for a reader in the seventh grade and explains every new word. These help:

- **Command Line Interface (CLI):** moving between folders and running `make`.

  - Training Link [HERE](https://www.freecodecamp.org/news/command-line-commands-cli-tutorial)

- **C Programming:** a first look at variables, functions and loops. Structs, arrays, pointers and memory are explained in Part I.

<br>

# Development Environment Setup

Everything installs natively. No VM is required. The book is written and tested on macOS with Apple Silicon. Linux and Windows use the same code, but the full game has not been tested there yet.

### macOS

```sh
xcode-select --install
brew install raylib clang-format git-lfs
git lfs install
```

### Linux / Windows

Step-by-step instructions, also for Vim and VS Code, are in [docs/TRANSFER.md](docs/TRANSFER.md). On Windows use MSYS2.

### Content tools

You need these only to change pictures, maps and sounds. The finished files are in the repository.

- **Aseprite** for all art.
- **Tiled** for the levels.
- **LMMS** for sound design, taught in `0x1C`. The sounds in the finished game were synthesized with **sox**.

Run `git lfs install` before you clone. Sounds and `.aseprite` files are stored with Git LFS.

<br>

# How to Use This Book

```sh
cd lessons/0x00-hello-window
make run
make test
```

```text
CHAPTERS/
  README.md                   <- the index
  chapter-0xNN-lesson-name.md <- the chapter
lessons/0xNN-lesson-name/
  Makefile
  src/                        <- the program
  tests/                      <- the tests, they need no window
```

To play the finished game at once:

```sh
cd lessons/0xF7-beyond-milestone
make run
```

To run every check on a lesson - build, tests, memory checks, analyzer, format and chapter - use the gate from the repository root. Without a lesson number it checks the whole book.

```sh
python3 scripts/gate.py 0x03
```

<br>

# The Game

A first-person dungeon shooter in the spirit of DOOM: six levels, four weapons, six kinds of enemies and a boss, keys, doors, lifts, secrets, three difficulties, save slots and an ending. The world is 3D, and everything in it is 2D art: textured walls, floors and ceilings, and sprites that turn to face you. There is no music. A second, smaller game, *Lantern Cave*, uses the same engine library.

The code follows the kDOOM house style: functions of at most 8 lines, Doxygen comments on each one, and a bare `main.c`.

<br>

# Syllabus

## Part I - Foundations

The C, raylib and tooling you need before the engine starts. The part ends with a textured 3D room that you can walk through.

### 0x00 - Hello, Window
Get a window on screen, draw one line of text inside it, and understand the loop that every game in this book is built on.

-> Click [HERE](CHAPTERS/chapter-0x00-hello-window.md) to read the lesson.

### 0x01 - Shapes and Input
Learn raylib's 2D drawing primitives and read the keyboard and mouse, by moving a square around a window.

-> Click [HERE](CHAPTERS/chapter-0x01-shapes-and-input.md) to read the lesson.

### 0x02 - Time and Motion
Understand why moving by "pixels per frame" is wrong, and fix it with `GetFrameTime()` so motion is measured in pixels per second.

-> Click [HERE](CHAPTERS/chapter-0x02-time-and-motion.md) to read the lesson.

### 0x03 - Data
Learn how a computer stores *many* things instead of one - with structs, arrays, an index and a count - by turning a single square into a small army of them.

-> Click [HERE](CHAPTERS/chapter-0x03-data.md) to read the lesson.

### 0x04 - Modules and the Build
Understand what actually happens when several `.c` and `.h` files become one executable, and what `static` means to the linker.

-> Click [HERE](CHAPTERS/chapter-0x04-modules-and-the-build.md) to read the lesson.

### 0x05 - Debugging with lldb
Learn to catch a crash, find out where it happened, inspect the program's memory, and fix the bug - then step through working code to watch it think.

-> Click [HERE](CHAPTERS/chapter-0x05-debugging-with-lldb.md) to read the lesson.

### 0x06 - Text and Fonts
Learn what a string is in memory, how a font turns characters into pixels, and how to measure and draw text.

-> Click [HERE](CHAPTERS/chapter-0x06-text-and-fonts.md) to read the lesson.

### 0x07 - Textures and Images
Understand the two kinds of picture in a game - an `Image` in CPU memory and a `Texture2D` on the GPU - by painting pixels by hand, uploading them, cropping them and sampling them.

-> Click [HERE](CHAPTERS/chapter-0x07-textures-and-images.md) to read the lesson.

### 0x08 - Sprite Animation
Animate a 2D sprite from a sheet of frames, driven by time instead of frame rate, and learn the animation state that every actor in the game will carry.

-> Click [HERE](CHAPTERS/chapter-0x08-sprite-animation.md) to read the lesson.

### 0x09 - Audio Basics
Understand what a sound is to a computer, generate one from math, play it through raylib's audio device, and tell the difference between a fully loaded sound and a streamed music track.

-> Click [HERE](CHAPTERS/chapter-0x09-audio-basics.md) to read the lesson.

### 0x0A - Input Mapping
Stop hardcoding keys. Turn raw keyboard input into named actions - `ACTION_UP`, `ACTION_LEFT` - stored in a table that can be rebound at run time, and keep the mapping logic pure enough to test without a window.

-> Click [HERE](CHAPTERS/chapter-0x0A-input-mapping.md) to read the lesson.

### 0x0B - Fixed Timestep
Separate simulation from rendering. Simulate in equal slices with an accumulator, render smoothly in between, and keep a slow frame from spiraling out of control.

-> Click [HERE](CHAPTERS/chapter-0x0B-fixed-timestep.md) to read the lesson.

### 0x0C - Math: Vectors
Learn the one piece of math every 2D game runs on - the vector - by moving a player, chasing it with seekers, and drawing a vision cone.

-> Click [HERE](CHAPTERS/chapter-0x0C-math-vectors.md) to read the lesson.

### 0x0D - Math: Matrices
Learn how a grid of numbers transforms points. Build translation, scaling and rotation as 3x3 matrices, multiply them to compose transforms, and see with your own eyes why the order matters.

-> Click [HERE](CHAPTERS/chapter-0x0D-math-matrices.md) to read the lesson.

### 0x0E - Random and Noise
Learn how computers produce random-looking numbers, why the same seed reproduces the same world, and how smooth noise turns those numbers into natural-looking terrain.

-> Click [HERE](CHAPTERS/chapter-0x0E-random-and-noise.md) to read the lesson.

### 0x0F - Memory Arenas
Learn the allocator game engines use instead of calling `malloc` every frame. One big block, a moving offset, and a reset that frees everything in constant time - with alignment, capacity checks and a particle demo that fills a 1 MiB arena.

-> Click [HERE](CHAPTERS/chapter-0x0F-memory-arenas.md) to read the lesson.

### 0x10 - Dynamic Arrays
Build a container that grows at run time. Track count and capacity, double when full, and learn why the average cost per push stays constant even though some pushes copy everything.

-> Click [HERE](CHAPTERS/chapter-0x10-dynamic-arrays.md) to read the lesson.

### 0x11 - Hash Maps
Build a container that finds a value by key in O(1) average time. Hash a string into a slot index, handle collisions with linear probing, grow and rehash when the table fills, and count typed characters with it.

-> Click [HERE](CHAPTERS/chapter-0x11-hash-maps.md) to read the lesson.

### 0x12 - Files and Strings
Read real data from disk, parse it safely, and display it. You will learn what a file is, how C's standard I/O works, how strings are handled without overrunning buffers, and how to split text into lines in place.

-> Click [HERE](CHAPTERS/chapter-0x12-files-and-strings.md) to read the lesson.

### 0x13 - Logging and Asserts
Build a small logging system with severities, filtering and a fixed-size ring buffer, and learn when to use `assert`, when it disappears, and when it is the wrong tool entirely.

-> Click [HERE](CHAPTERS/chapter-0x13-logging-and-asserts.md) to read the lesson.

### 0x14 - Config and Command Line
Take settings from three places - built-in defaults, a config file and the command line - apply them in priority order, validate them, and use them to open a window with the chosen size, frame cap and speed.

-> Click [HERE](CHAPTERS/chapter-0x14-config-and-command-line.md) to read the lesson.

### 0x15 - Game States
Structure a game as a stack of states - title, playing, paused, game over - where each state has its own update and draw behavior stored in a table of function pointers.

-> Click [HERE](CHAPTERS/chapter-0x15-game-states.md) to read the lesson.

### 0x16 - Scene Management
Give the game more than one world. A scene owns the entities and resources of one screen or level, loads them on entry, frees them on exit, and switches only at a safe point in the frame.

-> Click [HERE](CHAPTERS/chapter-0x16-scene-management.md) to read the lesson.

### 0x17 - Save and Load
Turn the game's state into bytes on disk and back again, with a format that can be validated, versioned and extended.

-> Click [HERE](CHAPTERS/chapter-0x17-save-and-load.md) to read the lesson.

### 0x18 - Profiling Basics
Measure where the frame time goes instead of guessing. Time sections of the loop, keep a rolling window of samples, and read the average, the maximum and how often the frame budget was exceeded.

-> Click [HERE](CHAPTERS/chapter-0x18-profiling-basics.md) to read the lesson.

### 0x19 - Git and Asset Layout
Put the project under version control and organize its assets so source and generated files never get mixed up.

-> Click [HERE](CHAPTERS/chapter-0x19-git-and-asset-layout.md) to read the lesson.

### 0x1A - Aseprite Basics
Learn the art tool that makes every visual in this game, and build the small C tool that reads its palette export.

-> Click [HERE](CHAPTERS/chapter-0x1A-aseprite-basics.md) to read the lesson.

### 0x1B - Tiled Basics
Learn the level editor and read its JSON export. Build a small JSON parser, then a Tiled map loader on top of it, and draw the map as a grid.

-> Click [HERE](CHAPTERS/chapter-0x1B-tiled-basics.md) to read the lesson.

### 0x1C - LMMS Basics
Learn the audio tool and connect it to the game. Make a sound in LMMS, understand the WAV file it exports, and build the C code that reads WAV bytes, plays them through raylib and draws the waveform.

-> Click [HERE](CHAPTERS/chapter-0x1C-lmms-basics.md) to read the lesson.

### 0x1D - The 3D Camera
Leave flatland. Represent an eye in 3D with a position, a yaw and a pitch, derive its forward and right directions, move it with `dt`, and hand it to raylib as a `Camera3D` to draw a real 3D scene.

-> Click [HERE](CHAPTERS/chapter-0x1D-3d-camera.md) to read the lesson.

### 0x1E - First 3D Scene
Build a real 3D room from a text map, walk through it with a first-person camera, and collide with the walls using axis-separated movement that slides along them.

-> Click [HERE](CHAPTERS/chapter-0x1E-first-3d-scene.md) to read the lesson.

### 0x1F - First Billboard
Put 2D sprites inside the room from `0x1E`, always facing the camera - the DOOM trick - and understand the quad math behind it, including how a sprite sheet picks a rotation frame.

-> Click [HERE](CHAPTERS/chapter-0x1F-first-billboard.md) to read the lesson.

## Part II - Engine Core

The demo grows into a library: assets, render targets, cameras, entities, a 2D renderer, collision, audio, events, UI, tests and hot reload. The part ends with two small 2D games on the same engine.

### 0x20 - Engine Skeleton
Start Part II by turning the scattered modules into one engine: a loop that owns the window and the frame, plus an ordered list of pluggable systems that the game registers into it.

-> Click [HERE](CHAPTERS/chapter-0x20-engine-skeleton.md) to read the lesson.

### 0x21 - Asset Manager
Load every asset once, share it by name, and unload it when the last user lets go. Reference counting, a generic cache driven by load/release callbacks, and a demo where actors share one texture.

-> Click [HERE](CHAPTERS/chapter-0x21-asset-manager.md) to read the lesson.

### 0x22 - Error Handling
Make failure explicit. Return an error code from every fallible function, give each code a name and a human message, propagate the first failure, and never leave a caller guessing whether a result is valid.

-> Click [HERE](CHAPTERS/chapter-0x22-error-handling.md) to read the lesson.

### 0x23 - Palette
Treat the shared color palette as a real engine resource. Load it from Aseprite's `.gpl` export, find the nearest color, swap entries, blend and tint it - and watch one tint recolor every piece of art at once.

-> Click [HERE](CHAPTERS/chapter-0x23-palette.md) to read the lesson.

### 0x24 - Math Extensions
Grow the math toolkit the renderer will lean on - scalar interpolation and remapping, angle wrapping, safe vector normalization, reflection, and ray intersections with a plane and a sphere - all in a tested module.

-> Click [HERE](CHAPTERS/chapter-0x24-math-extensions.md) to read the lesson.

### 0x25 - Render Targets
Draw into a texture instead of the screen, then draw that texture wherever and however you like.

-> Click [HERE](CHAPTERS/chapter-0x25-render-targets.md) to read the lesson.

### 0x26 - 2D Renderer
Collect sprites for a frame, sort them by layer with a stable order, and draw them through a 2D camera that can pan and zoom.

-> Click [HERE](CHAPTERS/chapter-0x26-2d-renderer.md) to read the lesson.

### 0x27 - UI Widgets
Build a button and a slider with immediate-mode UI - widgets as plain functions called every frame, with hot/active tracking, and the interaction logic kept pure enough to test with fake mouse input.

-> Click [HERE](CHAPTERS/chapter-0x27-ui-widgets.md) to read the lesson.

### 0x28 - Debug Draw
Build a debug drawing layer - a queue of wireframe lines, boxes, spheres and labels that any system can push into and that draws in two passes, so 3D primitives go through the camera while labels stay in screen space.

-> Click [HERE](CHAPTERS/chapter-0x28-debug-draw.md) to read the lesson.

### 0x29 - Camera System
Give the engine one camera abstraction with several behaviors - orbit around a target, follow behind it - plus smooth motion that looks the same at any frame rate.

-> Click [HERE](CHAPTERS/chapter-0x29-camera-system.md) to read the lesson.

### 0x2A - Text Input
Build an editable text buffer with a cursor - insert at the cursor, backspace and delete, home/end - and wire it to the keyboard in a live input field that keeps a history of submitted lines.

-> Click [HERE](CHAPTERS/chapter-0x2A-text-input.md) to read the lesson.

### 0x2B - Event Queue
Decouple the code that discovers something happened from the code that reacts. Producers push tagged events into a bounded ring; consumers pop and dispatch them through a handler table.

-> Click [HERE](CHAPTERS/chapter-0x2B-event-queue.md) to read the lesson.

### 0x2C - Audio Mixer
Sum several sound sources into one stereo stream with per-channel gain, constant-power pan, mute and a master fader - clamping to [-1, 1] and reporting the peak.

-> Click [HERE](CHAPTERS/chapter-0x2C-audio-mixer.md) to read the lesson.

### 0x2D - Shaders
Write a fragment shader that runs on the GPU for every pixel, feed it uniforms from the game, and apply it to a render target.

-> Click [HERE](CHAPTERS/chapter-0x2D-shaders.md) to read the lesson.

### 0x2E - Font Packing
Understand what happens between a font file and a glyph on screen, and build the two steps in the middle: a packer that fits many differently sized rectangles into one fixed atlas, and a glyph atlas that uses it to store 95 characters and draw text.

-> Click [HERE](CHAPTERS/chapter-0x2E-font-packing.md) to read the lesson.

### 0x2F - Input Devices
Turn keyboard, mouse and gamepad into one logical input state, with the tricky parts - deadzones, rescaling and button edges - in a tested module.

-> Click [HERE](CHAPTERS/chapter-0x2F-input-devices.md) to read the lesson.

### 0x30 - Text Renderer
Lay out text before drawing it. Wrap a paragraph to a measured width, respecting spaces, newlines and over-long words, then draw each line with alignment.

-> Click [HERE](CHAPTERS/chapter-0x30-text-renderer.md) to read the lesson.

### 0x31 - Entity Component System
Structure a game world as entities (ids), components (data) and systems (behavior). Spawn and destroy entities with reusable slots and generation-checked handles, attach components by bitmask, and run systems that iterate matching entities.

-> Click [HERE](CHAPTERS/chapter-0x31-entity-component-system.md) to read the lesson.

### 0x32 - Scene Graph
Represent a hierarchy of objects where each node has a local transform and inherits its parent's.

-> Click [HERE](CHAPTERS/chapter-0x32-scene-graph.md) to read the lesson.

### 0x33 - Spatial Hash
Find neighbors without comparing every pair. Insert points into a hashed grid of chained buckets, query only the cells that overlap a radius, and draw links between nearby dots.

-> Click [HERE](CHAPTERS/chapter-0x33-spatial-hash.md) to read the lesson.

### 0x34 - State Machine
Model behavior as a finite state machine - states, events, transitions and guards - stored in a table instead of a `switch`, and drive an enemy AI that idles, chases, attacks and dies.

-> Click [HERE](CHAPTERS/chapter-0x34-state-machine.md) to read the lesson.

### 0x35 - Behavior Tree
Build composable AI from a tree of nodes - sequences, selectors, inverters and leaves - where each tick returns success, failure or running, and a running child resumes where it left off.

-> Click [HERE](CHAPTERS/chapter-0x35-behavior-tree.md) to read the lesson.

### 0x36 - Pathfinding
Flood a grid with distances from a start cell, then reconstruct the shortest path to any reachable goal by walking downhill from it.

-> Click [HERE](CHAPTERS/chapter-0x36-pathfinding.md) to read the lesson.

### 0x37 - Particles
Manage hundreds of short-lived effects in a fixed pool: spawn, age, apply gravity and drag, recycle dead slots, fade by remaining life.

-> Click [HERE](CHAPTERS/chapter-0x37-particles.md) to read the lesson.

### 0x38 - Animation System
Turn `0x08`'s single animation into a system: a table of named clips, one player that selects and times them, loop/once modes, playback speed and a crossfade weight when switching.

-> Click [HERE](CHAPTERS/chapter-0x38-animation-system.md) to read the lesson.

### 0x39 - Hot Reload
Change a file while the program runs and see the result immediately. A tested watcher detects modification-time changes; the game reloads its settings live.

-> Click [HERE](CHAPTERS/chapter-0x39-hot-reload.md) to read the lesson.

### 0x3A - Unit Testing
Build a tiny test framework - suites, named cases, counted checks - and use it to test a small module.

-> Click [HERE](CHAPTERS/chapter-0x3A-unit-testing.md) to read the lesson.

### 0x3B - Small 2D Game
Build a playable game on the engine you made: move, collect coins, dodge enemies that chase you, watch the difficulty ramp, die, restart.

-> Click [HERE](CHAPTERS/chapter-0x3B-small-2d-game.md) to read the lesson.

### 0x3C - Engine Demo
Prove the engine is reusable by building a second, different game on it: Pong. The engine, the systems list, the event queue, the state machine and the particles are the same files as in `0x3B`.

-> Click [HERE](CHAPTERS/chapter-0x3C-engine-demo.md) to read the lesson.

### 0x3D - Performance Pass
Measure before optimizing. Count all neighbour pairs two ways - the honest O(n²) double loop and the spatial hash from `0x33` - prove they agree with a differential test, and watch the cost diverge as the point count grows.

-> Click [HERE](CHAPTERS/chapter-0x3D-performance-pass.md) to read the lesson.

### 0x3E - Packaging
Turn a game executable into a double-clickable macOS `.app` bundle. Build a packaging tool that creates the bundle tree, writes a valid `Info.plist`, and copies the executable with the right permissions, and keep the plist generation and validation in a tested module.

-> Click [HERE](CHAPTERS/chapter-0x3E-packaging.md) to read the lesson.

### 0x3F - Part II Review
Close Part II with a capstone tour. The program switches between four panels - 2D primitives, matrix transforms, a particle fountain and text - each one a module from an earlier lesson working inside the same window and loop.

-> Click [HERE](CHAPTERS/chapter-0x3F-part-ii-review.md) to read the lesson.

## Part III - 3D Foundations

Meshes, UVs, materials, light, shaders, billboards, depth, culling, fog, post-processing, 3D collision and raycasts. The part ends with a lit, textured level.

### 0x40 - Mesh Basics
The first lesson of Part III. Build our own 3D geometry on the CPU - vertices, indices, triangles, normals - upload it to the GPU and draw it.

-> Click [HERE](CHAPTERS/chapter-0x40-mesh-basics.md) to read the lesson.

### 0x41 - 3D Quads
The wall and floor primitive. Build a quad from four corners and four texture coordinates, generate walls from floor segments, floors from rectangles, and assemble a textured room you can walk through.

-> Click [HERE](CHAPTERS/chapter-0x41-3d-quads.md) to read the lesson.

### 0x42 - UV Mapping
Put textures on surfaces correctly. Compare per-face UVs with world-space planar projection, choose a projection by the dominant normal axis, remap tiling coordinates into an atlas cell, and reason about texel density.

-> Click [HERE](CHAPTERS/chapter-0x42-uv-mapping.md) to read the lesson.

### 0x43 - Texture Sampling
Implement the sampler itself. Given an image and a UV, produce a color - nearest or bilinear - with repeat, clamp and mirror wrapping, and choose a mip level from the texel footprint.

-> Click [HERE](CHAPTERS/chapter-0x43-texture-sampling.md) to read the lesson.

### 0x44 - Sector Lighting
Light a room the classic way - a base light level per sector, attenuated by distance, optionally quantized into colormap bands, and carried in vertex colors.

-> Click [HERE](CHAPTERS/chapter-0x44-sector-lighting.md) to read the lesson.

### 0x45 - Billboards and Sorting
Draw many camera-facing sprites in a 3D scene and get the draw order right. Transparent billboards must paint far to near; the list computes distances, sorts stably, and culls what is behind the camera.

-> Click [HERE](CHAPTERS/chapter-0x45-billboards-and-sorting.md) to read the lesson.

### 0x46 - Frustum Culling
The visible region of a camera is a pyramid - the frustum - bounded by six planes. Build it from the camera parameters and reject any object fully outside it, testing spheres and boxes.

-> Click [HERE](CHAPTERS/chapter-0x46-frustum-culling.md) to read the lesson.

### 0x47 - Fog
Fade the world with distance. Implement linear and exponential fog factors, blend object colors toward the fog color, and watch a corridor of pillars dissolve into the background.

-> Click [HERE](CHAPTERS/chapter-0x47-fog.md) to read the lesson.

### 0x48 - 3D Collision
Start block 10 with collision in three dimensions. Test box-vs-box overlap, sphere-vs-box contact (including corners), and ray-vs-box with the slab method, then drive a sphere through a field of boxes while a camera ray picks the nearest one.

-> Click [HERE](CHAPTERS/chapter-0x48-3d-collision.md) to read the lesson.

### 0x49 - Raycasts and Picking
Turn a screen point into a world ray, hit-test it against spheres and the ground plane, and pick the nearest object.

-> Click [HERE](CHAPTERS/chapter-0x49-raycasts-and-picking.md) to read the lesson.

### 0x4A - Materials
Treat the state that travels with a draw - shader, texture, blend, culling, tint - as a material, sort draws by it, and measure how many state changes sorting saves.

-> Click [HERE](CHAPTERS/chapter-0x4A-materials.md) to read the lesson.

### 0x4B - Blend Modes
The equation behind transparency. Implement alpha, additive and multiply blending on the CPU, then compare them on the GPU with overlapping circles and matching swatches.

-> Click [HERE](CHAPTERS/chapter-0x4B-blend-modes.md) to read the lesson.

### 0x4C - Alpha Cutout
Compare the three ways to handle transparency: blending, alpha cutout (discard) and ordered dithering.

-> Click [HERE](CHAPTERS/chapter-0x4C-alpha-cutout.md) to read the lesson.

### 0x4D - Post-processing
Treat the finished frame as an image and process it. Render the scene into a target, blur it with two separable passes, then present it through a grade shader with grayscale and vignette controls.

-> Click [HERE](CHAPTERS/chapter-0x4D-post-processing.md) to read the lesson.

### 0x4E - Depth Buffer
Understand the depth buffer - one depth per pixel that decides which fragment is visible - by drawing boxes in a deliberately bad order and toggling the depth test.

-> Click [HERE](CHAPTERS/chapter-0x4E-depth-buffer.md) to read the lesson.

### 0x4F - Color Space
Stop treating 8-bit color values as light. Convert between sRGB and linear light, interpolate in both, and see why mixing the raw bytes gives less light than it should.

-> Click [HERE](CHAPTERS/chapter-0x4F-color-space.md) to read the lesson.

### 0x50 - Rotation Frames
Show a 2D actor from every angle. Compute the rotation frame from the eye's position, mirror the second half of the frames instead of storing them, and map frames to cells of a sprite sheet.

-> Click [HERE](CHAPTERS/chapter-0x50-rotation-frames.md) to read the lesson.

### 0x51 - Camera Collision
Keep a third-person camera out of walls. A boom ("spring arm") extends behind the player, a ray from the player's head finds the nearest wall, and the arm shortens to stay in front of it - at once when pulling in, slowly when extending.

-> Click [HERE](CHAPTERS/chapter-0x51-camera-collision.md) to read the lesson.

### 0x52 - Render Scale
Trade pixels for frame time. Render the scene into a target sized by a scale factor, present it stretched to the window, and let a controller adjust the scale from the measured frame time.

-> Click [HERE](CHAPTERS/chapter-0x52-render-scale.md) to read the lesson.

### 0x53 - Post FX Chain
Run several post effects in sequence through two ping-pong targets, with a data-driven chain that decides which pass reads and writes where.

-> Click [HERE](CHAPTERS/chapter-0x53-post-fx-chain.md) to read the lesson.

### 0x54 - Vignette and Grain
Add two cheap filmic touches on the CPU: a radial vignette and animated per-pixel grain from an integer hash.

-> Click [HERE](CHAPTERS/chapter-0x54-vignette-and-grain.md) to read the lesson.

### 0x55 - Debug 3D
See what the engine sees. Project 3D points into screen space with our own math, label objects with their names and distances, draw world axes, and add an x-ray wireframe mode that ignores depth.

-> Click [HERE](CHAPTERS/chapter-0x55-debug-3d.md) to read the lesson.

### 0x56 - Screen Shake
Add impact feedback the good way. Events add *trauma*, the visible shake is trauma squared, and the offset comes from smooth noise rather than per-frame randomness - so it decays naturally instead of strobing.

-> Click [HERE](CHAPTERS/chapter-0x56-screen-shake.md) to read the lesson.

### 0x57 - Camera Transitions
Blend smoothly between camera shots. Store shots as position, target and field of view, ease from one to the next over a duration, and sample an interpolated camera every frame.

-> Click [HERE](CHAPTERS/chapter-0x57-camera-transitions.md) to read the lesson.

### 0x58 - Raycasting Renderer
Render a first-person view of a 2D grid the classic way - one ray per screen column, DDA traversal to the wall, perpendicular distance to size the column, and a shaded wall strip.

-> Click [HERE](CHAPTERS/chapter-0x58-raycasting-renderer.md) to read the lesson.

### 0x59 - Sprites in 3D
Put billboard sprites into the raycaster's world. Keep a wall distance per screen column, project each sprite into the view, sort far to near, and clip each sprite column against the wall behind it.

-> Click [HERE](CHAPTERS/chapter-0x59-sprites-in-3d.md) to read the lesson.

### 0x5A - Door and Lift Animation
Animate a moving height with a real state machine. A door or lift travels between two stops, waits when open, reverses on a new trigger, and answers gameplay questions - how far open, is it blocking.

-> Click [HERE](CHAPTERS/chapter-0x5A-door-and-lift-animation.md) to read the lesson.

### 0x5B - Sector Elevation
The DOOM world model. Cells belong to sectors, and each sector has a floor and ceiling height.

-> Click [HERE](CHAPTERS/chapter-0x5B-sector-elevation.md) to read the lesson.

### 0x5C - Portal Rendering
Model the openings that connect sectors and draw a room only where its doorways let you see it.

-> Click [HERE](CHAPTERS/chapter-0x5C-portal-rendering.md) to read the lesson.

### 0x5D - Sprite Lighting
Shade a billboard by the light where it stands. Store light levels on a grid, sample them bilinearly at a continuous position, and tint the sprite color by the result.

-> Click [HERE](CHAPTERS/chapter-0x5D-sprite-lighting.md) to read the lesson.

### 0x5E - Sky and Clouds
A sky with depth. All layers turn together with the view, but when you walk, near hills slide past far mountains, and the sun stays where it is.

-> Click [HERE](CHAPTERS/chapter-0x5E-sky-and-clouds.md) to read the lesson.

### 0x5F - 3D Milestone
Put the 3D lessons together. One small level uses the sectors of `0x5B`, the light of `0x44`, the collision boxes of `0x48`, the picking ray of `0x49` and the sorted sprites of `0x45`.

-> Click [HERE](CHAPTERS/chapter-0x5F-3d-milestone.md) to read the lesson.

## Part IV - World and Levels

Tiled maps become geometry with sectors, doors, lifts, stairs, triggers and secrets. Then come palettes, sprite sheets, cameras, input and particles. Every idea has its own small program; they come together in one playable level at `0xC1`.

### 0x60 - Tiled Pipeline
Turn Tiled's tile data into pixels. Slice a tileset image into tiles, decode the GID flip flags, and draw a tile grid with per-tile flips and mirroring.

-> Click [HERE](CHAPTERS/chapter-0x60-tiled-pipeline.md) to read the lesson.

### 0x61 - Map Loader
Load the full Tiled schema into engine data: the sector grid, sector definitions from an object layer's custom properties, the wall, floor and ceiling tiles, named things including the player spawn, and the linedefs - then check it.

-> Click [HERE](CHAPTERS/chapter-0x61-map-loader.md) to read the lesson.

### 0x62 - Geometry from Map
Connect the loaded Tiled map to the sector mesh builder. Adapt the map into the sector view the span functions expect, generate flats and walls for every cell, and walk the result.

-> Click [HERE](CHAPTERS/chapter-0x62-geometry-from-map.md) to read the lesson.

### 0x63 - Map Validation
Check a map before the engine trusts it. A validator runs a set of rules over a loaded map - size, defined sectors, sane heights, a usable spawn, things in bounds, reachable space - and records every problem it finds with its kind and location.

-> Click [HERE](CHAPTERS/chapter-0x63-map-validation.md) to read the lesson.

### 0x64 - Entity Spawning
Turn map objects into live entities. Classify a thing's type by prefix, give each kind a component mask, spawn it into the ECS at its cell, and fill its data.

-> Click [HERE](CHAPTERS/chapter-0x64-entity-spawning.md) to read the lesson.

### 0x65 - Tiled Objects as Entities
Turn Tiled custom properties into component data. Parse each object's `type`, cell, `hp` and `speed` (with defaults), spawn ECS entities carrying them, and let the velocity component move them.

-> Click [HERE](CHAPTERS/chapter-0x65-tiled-objects-as-entities.md) to read the lesson.

### 0x66 - Asset Packing
Bundle several assets into one blob with a name directory, then fetch them by name and use them as their real types.

-> Click [HERE](CHAPTERS/chapter-0x66-asset-packing.md) to read the lesson.

### 0x67 - Map Tests
A data-driven test harness for the map pipeline. Each fixture is a map text plus the outcome it should produce; the runner loads and validates it, compares, prints a line per case, and counts pass and fail.

-> Click [HERE](CHAPTERS/chapter-0x67-map-tests.md) to read the lesson.

### 0x68 - Sector Floors and Ceilings
Make sector heights physical. A body falls under gravity, lands on the floor, stops under the ceiling, and jumps when grounded.

-> Click [HERE](CHAPTERS/chapter-0x68-sector-floors-and-ceilings.md) to read the lesson.

### 0x69 - Sector UVs
Texture sector surfaces without visible breaks. Compute wall UVs with U along the wall edge and V from the **absolute world height**, so a texture continues across floor and ceiling steps, and project flats from world xz.

-> Click [HERE](CHAPTERS/chapter-0x69-sector-uvs.md) to read the lesson.

### 0x6A - Doors as Sectors
Make doors real. A door is a sector column whose ceiling moves; the manager drives its mover, reports when anything moved (so geometry can be rebuilt), and answers whether a body fits through.

-> Click [HERE](CHAPTERS/chapter-0x6A-doors-as-sectors.md) to read the lesson.

### 0x6B - Lifts and Stairs
Move floors. A lift is a moving floor that **carries** whatever stands on it by reporting its height delta each frame; stairs are a sequence of floor heights.

-> Click [HERE](CHAPTERS/chapter-0x6B-lifts-and-stairs.md) to read the lesson.

### 0x6C - Stairs and Steps
Turn height differences into a climbable sequence. Build a run of steps from a count, a first height and a rise, index a height to its step, test climbability against a maximum rise, and block unclimbable upward moves.

-> Click [HERE](CHAPTERS/chapter-0x6C-stairs-and-steps.md) to read the lesson.

### 0x6D - Sector Triggers
Wire events to sector effects. A trigger table maps an event kind and a tag to action ids, honoring one-shot flags and a bounded action list.

-> Click [HERE](CHAPTERS/chapter-0x6D-sector-triggers.md) to read the lesson.

### 0x6E - Trigger Chaining
One event starting a sequence of effects. A chain is a list of steps - an action and a delay - advanced by elapsed time: each due step emits its action, the cursor moves on, and the chain stops at the end.

-> Click [HERE](CHAPTERS/chapter-0x6E-trigger-chaining.md) to read the lesson.

### 0x6F - Secret Areas
Track hidden areas. Mark ids as secret, count each one the first time it is entered, and report a completion fraction.

-> Click [HERE](CHAPTERS/chapter-0x6F-secret-areas.md) to read the lesson.

### 0x70 - Palette Shader
Indexed color on the GPU. Store an image as indices, build a 256-entry shaded palette, and let a fragment shader look up the palette for each index.

-> Click [HERE](CHAPTERS/chapter-0x70-palette-shader.md) to read the lesson.

### 0x71 - Dither Patterns
Approximate colors a palette lacks by mixing the ones it has. Implement nearest-color quantization, ordered (Bayer) dithering and Floyd-Steinberg error diffusion, and show the same gradient three ways.

-> Click [HERE](CHAPTERS/chapter-0x71-dither-patterns.md) to read the lesson.

### 0x72 - Pixel Perfect
Keep pixel art crisp at any window size. Render the game at its art resolution, upscale by a whole number with nearest filtering, center the result, and snap positions to the art-pixel grid.

-> Click [HERE](CHAPTERS/chapter-0x72-pixel-perfect.md) to read the lesson.

### 0x73 - Sprite Sheets
Give a sprite sheet its metadata. Describe the atlas (cell size, columns, count), add named tags with a frame range, rate and loop mode, and compute the frame showing at any time.

-> Click [HERE](CHAPTERS/chapter-0x73-sprite-sheets.md) to read the lesson.

### 0x74 - Palette Swap Sprites
Recolor one piece of art into many variants. A remap table maps source indices to destination indices; applying it between the pixel and the palette gives every variant from the same image.

-> Click [HERE](CHAPTERS/chapter-0x74-palette-swap-sprites.md) to read the lesson.

### 0x75 - Aseprite Export
Consume the art tool's output. Parse Aseprite's JSON export - per-frame rectangles and durations, tag ranges with playback direction, sheet size - and animate a texture from it with duration-accurate frame timing.

-> Click [HERE](CHAPTERS/chapter-0x75-aseprite-export.md) to read the lesson.

### 0x76 - Palette Cycling
Animate art without touching its pixels. Rotate a range of palette entries over time and every pixel using that range appears to flow - an effect many 1990s games used for lava, water and waterfalls.

-> Click [HERE](CHAPTERS/chapter-0x76-palette-cycling.md) to read the lesson.

### 0x77 - Palette Limits
Live with a small palette and know what it costs. Match an image to a palette, measure the error (mean, worst, off-palette pixels, entries used), and snap every pixel to its nearest entry.

-> Click [HERE](CHAPTERS/chapter-0x77-palette-limits.md) to read the lesson.

### 0x78 - Camera Follow
A camera that tracks a target without nailing itself to it. A dead zone lets the target move before the camera does, look-ahead biases the view toward motion, smoothing eases the motion and clamping keeps the view inside the world.

-> Click [HERE](CHAPTERS/chapter-0x78-camera-follow.md) to read the lesson.

### 0x79 - Input Buffer
Stop losing presses. Buffer recent inputs with short lifetimes and consume them when the action becomes possible - the jump buffer and coyote time that make platforming feel responsive.

-> Click [HERE](CHAPTERS/chapter-0x79-input-buffer.md) to read the lesson.

### 0x7A - Gamepad Mapping
Merge many devices into one action set. A binding table says where each action's value comes from - a digital key source, a stick axis or a trigger - and duplicates merge by the larger magnitude.

-> Click [HERE](CHAPTERS/chapter-0x7A-gamepad-mapping.md) to read the lesson.

### 0x7B - Combo Inputs
Recognize sequences of presses within a time window. Recent actions live in a small history that is forgotten after a pause; a combo matches when its steps are the **newest suffix** of that history.

-> Click [HERE](CHAPTERS/chapter-0x7B-combo-inputs.md) to read the lesson.

### 0x7C - Particle Emitters
Shape how particles leave a source. An emitter picks a spawn point in a volume (point, disc or box) and an initial velocity (base direction plus spread), all from a seeded generator.

-> Click [HERE](CHAPTERS/chapter-0x7C-particle-emitters.md) to read the lesson.

### 0x7D - Particle Shapes
One particle, several looks. A draw-geometry function turns a particle's position, velocity, size and remaining life into what the renderer needs - a dot, a motion streak or an expanding ring - and the demo switches between them.

-> Click [HERE](CHAPTERS/chapter-0x7D-particle-shapes.md) to read the lesson.

### 0x7E - Particle Trails
Leave a ribbon behind a moving point. Keep the recent positions in a bounded ring, filter out points too close together, and turn consecutive points into fading segments - oldest dimmest, newest brightest.

-> Click [HERE](CHAPTERS/chapter-0x7E-particle-trails.md) to read the lesson.

### 0x7F - Particle Pool Revisit
Put the block together. A pool of particles, an emitter feeding it at a **rate** with a fractional accumulator, a shape switch for drawing and a ribbon behind the moving source - the ideas of `0x37`, `0x7C`, `0x7D` and `0x7E` in one system.

-> Click [HERE](CHAPTERS/chapter-0x7F-particle-pool-revisit.md) to read the lesson.

## Part V - Gameplay

The player controller, weapons, hitscan and projectiles, damage and armor, pickups, keys, enemy AI, a boss, the HUD, menus and difficulty. The part ends with the full gameplay loop.

### 0x80 - Player Controller
Turn intent into motion. A command (move, look, jump) is applied to the player's physical state against a height map: slide along walls, step up small ledges, jump and land.

-> Click [HERE](CHAPTERS/chapter-0x80-player-controller.md) to read the lesson.

### 0x81 - Weapon Base
Give a weapon its own rules. A weapon is a small state machine: it is ready, it is cooling down between shots, or it is reloading.

-> Click [HERE](CHAPTERS/chapter-0x81-weapon-base.md) to read the lesson.

### 0x82 - Pistol
Turn the weapon base into a pistol you can feel. Two new rules on top of `0x81`: **semi-automatic** fire (one shot per press, no matter how long the trigger is held) and **spread** (each shot deviates from the aim by a small random angle).

-> Click [HERE](CHAPTERS/chapter-0x82-pistol.md) to read the lesson.

### 0x83 - Shotgun
Generalize the pistol into a shotgun: one press fires **eight pellets**, each with its own random deviation inside a wide cone.

-> Click [HERE](CHAPTERS/chapter-0x83-shotgun.md) to read the lesson.

### 0x84 - Weapon View Bob
Make the gun feel carried. A walk cycle driven by **distance**, not time, sways the weapon in a figure-eight: side to side once per stride, up and down twice (once per footstep).

-> Click [HERE](CHAPTERS/chapter-0x84-weapon-view-bob.md) to read the lesson.

### 0x85 - Weapon Sway
The second half of weapon feel. Where `0x84` bobs the gun with your steps, sway makes it **lag behind your look**: turn right and the gun trails left, then eases back to center when you stop.

-> Click [HERE](CHAPTERS/chapter-0x85-weapon-sway.md) to read the lesson.

### 0x86 - Reload Animation
Make the reload visible, driven by the weapon's own timer. The done fraction of the reload maps to a pose: the gun lowers, swaps its magazine, and rises back - and the ammo counter refills at the exact moment the animation ends, because both read the same clock.

-> Click [HERE](CHAPTERS/chapter-0x86-reload-animation.md) to read the lesson.

### 0x87 - Weapon Switching
Hold more than one gun. An arsenal is an array of weapons plus an active index: number keys select a slot, `Q` cycles through what you own, and every weapon keeps its own ammo and timers while holstered.

-> Click [HERE](CHAPTERS/chapter-0x87-weapon-switching.md) to read the lesson.

### 0x88 - Hitscan
Make shots mean something. A hitscan ray is tested against a list of axis-aligned boxes and keeps the nearest hit: distance, identity and position.

-> Click [HERE](CHAPTERS/chapter-0x88-hitscan.md) to read the lesson.

### 0x89 - Projectiles
Let the shot move. A projectile integrates velocity and gravity every frame, then sweeps the path it travelled in short substeps against the box world from `0x88`, stopping at the first surface.

-> Click [HERE](CHAPTERS/chapter-0x89-projectiles.md) to read the lesson.

### 0x8A - Damage and Armor
Give a hit a value. Damage arrives as one number and splits between armor and health: the armor takes a configured fraction (wearing down as it does), the rest comes out of health, and nothing goes below zero.

-> Click [HERE](CHAPTERS/chapter-0x8A-damage-and-armor.md) to read the lesson.

### 0x8B - Pickups
Items that touch back. A pickup is a position, a kind, an amount and a radius; a player is health, armor and ammo.

-> Click [HERE](CHAPTERS/chapter-0x8B-pickups.md) to read the lesson.

### 0x8C - Keys and Locked Doors
Gates for the level. A key is one bit in a bitmask; a locked door is a map line (DOOM calls it a linedef) that only opens when its key is carried.

-> Click [HERE](CHAPTERS/chapter-0x8C-keys-and-locked-doors.md) to read the lesson.

### 0x8D - Enemy State Machine
The first enemy. An enemy is a position, a velocity, health and a state machine with four states - idle, chase, attack, dead - driven by sight and attack range.

-> Click [HERE](CHAPTERS/chapter-0x8D-enemy-state-machine.md) to read the lesson.

### 0x8E - Enemy Pathfinding
Make the enemy walk around walls. The breadth-first search from `0x36` fills a grid with distances from the player, and a new small module, `chase`, turns them into steps: look at the four neighbors and enter the one that is one step closer.

-> Click [HERE](CHAPTERS/chapter-0x8E-enemy-pathfinding.md) to read the lesson.

### 0x8F - Combat and Items Milestone
Close the block with a small level you can win. Take the shells and the red key, open the door, and fight three enemies that wake up, walk around walls and bite.

-> Click [HERE](CHAPTERS/chapter-0x8F-combat-and-items-milestone.md) to read the lesson.

### 0x90 - Enemy AI States
Richer enemies. Five states - patrol, alert, chase, search, attack - driven by sight and hearing, with timers and a patrol route.

-> Click [HERE](CHAPTERS/chapter-0x90-enemy-ai-states.md) to read the lesson.

### 0x91 - Three Enemy Types
One machine, three behaviors. Grunt, imp and demon share the same update shape but carry different stats - health, speed, sight, range, damage, cooldown and color.

-> Click [HERE](CHAPTERS/chapter-0x91-three-enemy-types.md) to read the lesson.

### 0x92 - Boss Fight
One enemy, three fights. A boss is a state machine like `0x8D`'s, but health moves it forward: phase one above 66 percent, phase two above 33 percent, phase three below, and dead at zero.

-> Click [HERE](CHAPTERS/chapter-0x92-boss-fight.md) to read the lesson.

### 0x93 - HUD and Status Bar
The player's readout. A status bar shows health, armor and ammo; a crosshair gives aim; a low-health tint darkens the screen.

-> Click [HERE](CHAPTERS/chapter-0x93-hud-and-status-bar.md) to read the lesson.

### 0x94 - Menus and Screens
The game's flow. A screen stack holds the title, play, pause and game-over screens; pushing pauses, popping resumes, replacing swaps.

-> Click [HERE](CHAPTERS/chapter-0x94-menus-and-screens.md) to read the lesson.

### 0x95 - Death and Restart
The loop's end. A life counter starts with three lives; losing the last one sets a game-over flag; resetting restores the starting lives.

-> Click [HERE](CHAPTERS/chapter-0x95-death-and-restart.md) to read the lesson.

### 0x96 - Difficulty Settings
One game, three feels. A difficulty is a table of multipliers - enemy health, speed, damage, player health, ammo and lives - for easy, normal and hard.

-> Click [HERE](CHAPTERS/chapter-0x96-difficulty-settings.md) to read the lesson.

### 0x97 - Gameplay Milestone
One playable game out of the last thirteen lessons. Health, enemies, boss, HUD, screens, lives and difficulty are finished modules; this lesson connects them.

-> Click [HERE](CHAPTERS/chapter-0x97-gameplay-milestone.md) to read the lesson.

### 0x98 - Victory Screen
A proper ending. When a run is over, a small `result_t` keeps the outcome, the score and the lives, and an end screen shows them and offers another round.

-> Click [HERE](CHAPTERS/chapter-0x98-victory-screen.md) to read the lesson.

### 0x99 - Pause Menu
Stop time. `P` freezes the run, a menu appears over it, and everything continues exactly where it was.

-> Click [HERE](CHAPTERS/chapter-0x99-pause-menu.md) to read the lesson.

### 0x9A - Options Menu
Let the player change the game. One struct holds volume, mouse sensitivity, difficulty and fullscreen; setters keep every value in its range; and each setting really does something you can hear or see.

-> Click [HERE](CHAPTERS/chapter-0x9A-options-menu.md) to read the lesson.

### 0x9B - High Score
Remember the best runs. A table holds up to five names and scores, always sorted from best to worst; a new score goes straight to its place, and a score that is too low is refused.

-> Click [HERE](CHAPTERS/chapter-0x9B-high-score.md) to read the lesson.

### 0x9C - Save Game
Write a run to disk so that it survives closing the program. The file uses the KENG format from `0x17`: a header, a tagged chunk and a checksum.

-> Click [HERE](CHAPTERS/chapter-0x9C-save-game.md) to read the lesson.

### 0x9D - Load Game
Load a run and tell the player the truth about it. A missing file is normal, a damaged file is bad news, and a complete file may still hold impossible values.

-> Click [HERE](CHAPTERS/chapter-0x9D-load-game.md) to read the lesson.

### 0x9E - Full Game Loop
One shell around the whole game: title, play, pause, options, high scores and the end of a run.

-> Click [HERE](CHAPTERS/chapter-0x9E-full-game-loop.md) to read the lesson.

### 0x9F - Gameplay Milestone
The end of Part 5: a game you can start, win, lose, save, close and continue. Nothing is a stand-in any more.

-> Click [HERE](CHAPTERS/chapter-0x9F-gameplay-milestone.md) to read the lesson.

## Part VI - Content and Tools

Aseprite, Tiled and sound in depth, asset packing, content in text files and small tools. The part ends with a repeatable way to add a weapon, an enemy or a level.

### 0xA0 - Palette
One box of paints for the whole game. 64 colors, built by a simple rule, with "transparent" in slot 0; a search for the nearest color; and a palette file that Aseprite opens, so drawing program and game agree.

-> Click [HERE](CHAPTERS/chapter-0xA0-palette.md) to read the lesson.

### 0xA1 - Tiles
Cut a picture into tiles. One PNG from Aseprite holds eight tiles of 128 x 128 pixels; the number of a tile gives its place in the picture, and two bits in that number flip it.

-> Click [HERE](CHAPTERS/chapter-0xA1-tiles.md) to read the lesson.

### 0xA2 - Enemy Sheet
An enemy that moves. Eight drawings of an imp lie in one sheet; two tags name the frames for standing and walking; and the time decides which frame is shown.

-> Click [HERE](CHAPTERS/chapter-0xA2-enemy-sheet.md) to read the lesson.

### 0xA3 - Weapons
The weapon at the bottom of the screen. A shotgun with four large frames: at rest, flash, kick, settle.

-> Click [HERE](CHAPTERS/chapter-0xA3-weapons.md) to read the lesson.

### 0xA4 - HUD
The readout with real pictures. A heart, a shield, a shell and a star from Aseprite; a layout that places bars, numbers and icons for any window size; and a test that proves nothing overlaps.

-> Click [HERE](CHAPTERS/chapter-0xA4-hud.md) to read the lesson.

### 0xA5 - Icon
The application icon. A 64 x 64 picture from Aseprite is loaded into a small pixel grid, shown five times as large, and given to the window, with an honest answer to the question where you will see it.

-> Click [HERE](CHAPTERS/chapter-0xA5-icon.md) to read the lesson.

### 0xA6 - Cursor
Your own mouse pointer. An arrow from Aseprite follows the mouse, and one of its pixels, the hotspot, is the one that points.

-> Click [HERE](CHAPTERS/chapter-0xA6-cursor.md) to read the lesson.

### 0xA7 - Aseprite Pipeline Milestone
The complete art pipeline: one palette, six pictures, and a program that checks every file.

-> Click [HERE](CHAPTERS/chapter-0xA7-aseprite-pipeline-milestone.md) to read the lesson.

### 0xA8 - Animation Tags
Play a tag. An animation player turns a named range of frames and a clock into "which frame do I draw now", and it knows when a one-time animation is over.

-> Click [HERE](CHAPTERS/chapter-0xA8-animation-tags.md) to read the lesson.

### 0xA9 - Sheet Packing
Pack rectangles into an atlas. A shelf packer puts each rectangle next to the last one, starts a new row when the current one is full, and refuses what cannot fit.

-> Click [HERE](CHAPTERS/chapter-0xA9-sheet-packing.md) to read the lesson.

### 0xAA - Tiled Schema
Write down what a valid Tiled map looks like, and check real map files against those rules before the game uses them.

-> Click [HERE](CHAPTERS/chapter-0xAA-tiled-schema.md) to read the lesson.

### 0xAB - Map Metadata
Read the title, author, version and par time of a map out of its file, with safe defaults for whatever is missing.

-> Click [HERE](CHAPTERS/chapter-0xAB-map-metadata.md) to read the lesson.

### 0xAC - Sound Export
List the sounds the game expects in a manifest, and check that each file exists and really is an OGG file.

-> Click [HERE](CHAPTERS/chapter-0xAC-sound-export.md) to read the lesson.

### 0xAD - Sound Loading
Decode the sound files into memory and remember for every slot whether it worked.

-> Click [HERE](CHAPTERS/chapter-0xAD-sound-loading.md) to read the lesson.

### 0xAE - Sound Playback
Play sounds by name. A request is accepted only if the slot exists and its file was loaded, and accepted requests are really heard.

-> Click [HERE](CHAPTERS/chapter-0xAE-sound-playback.md) to read the lesson.

### 0xAF - Sound and Metadata Milestone
Finish block 22 with one state that reads the label of a map, loads its sounds and plays them by name.

-> Click [HERE](CHAPTERS/chapter-0xAF-sound-metadata-milestone.md) to read the lesson.

### 0xB0 - Content Table
Describe game content as rows in a table. Adding an enemy then means adding a row, not writing new code.

-> Click [HERE](CHAPTERS/chapter-0xB0-content-table.md) to read the lesson.

### 0xB1 - Content Validation
Check a whole content table before the game uses it, and report the first problem with its row number and a clear message.

-> Click [HERE](CHAPTERS/chapter-0xB1-content-validation.md) to read the lesson.

### 0xB2 - Content Loading
Read content from a text file, so a value can change without compiling the game, and say exactly which line is wrong when one is.

-> Click [HERE](CHAPTERS/chapter-0xB2-content-loading.md) to read the lesson.

### 0xB3 - Hot Reload
Reload content while the game runs. When the file changes, the new version is read, checked, and used only if all of it is good.

-> Click [HERE](CHAPTERS/chapter-0xB3-hot-reload.md) to read the lesson.

### 0xB4 - Content Packaging
Put several files into one package: a list of names, and all their bytes one after another.

-> Click [HERE](CHAPTERS/chapter-0xB4-content-packaging.md) to read the lesson.

### 0xB5 - Pack Reader
Turn a package into bytes, save it as a file, and read it back without trusting a single number in it.

-> Click [HERE](CHAPTERS/chapter-0xB5-pack-reader.md) to read the lesson.

### 0xB6 - Content Bundle
Bundle different files, texts and a sound, into one package with one call per file, and read a text back out.

-> Click [HERE](CHAPTERS/chapter-0xB6-content-bundle.md) to read the lesson.

### 0xB7 - Content Milestone
Finish block 23: one owner that packs the content, reads it back, checks it, puts it into use and follows every change of the file.

-> Click [HERE](CHAPTERS/chapter-0xB7-content-milestone.md) to read the lesson.

### 0xB8 - Add a Weapon
Add a weapon by writing one line in a text file, and fire it at a target.

-> Click [HERE](CHAPTERS/chapter-0xB8-add-a-weapon.md) to read the lesson.

### 0xB9 - Add an Enemy
Add an enemy by writing one line in a text file, and put it on the field with the hit points from that line.

-> Click [HERE](CHAPTERS/chapter-0xB9-add-an-enemy.md) to read the lesson.

### 0xBA - Add a Level
Add a new kind of content, the level, and check that each level row has a map file that keeps its promise.

-> Click [HERE](CHAPTERS/chapter-0xBA-add-a-level.md) to read the lesson.

### 0xBB - Document the Pipeline
Let the pipeline describe itself: run load, validate, convert and bundle, and report for each step whether it was really done.

-> Click [HERE](CHAPTERS/chapter-0xBB-document-the-pipeline.md) to read the lesson.

### 0xBC - Content Tooling Review
Review a content file with a checklist, and give one clear verdict: may it ship or not?

-> Click [HERE](CHAPTERS/chapter-0xBC-content-tooling-review.md) to read the lesson.

### 0xBD - Campaign Content
Build the campaign, the levels in the order of play, from the level rows of the content file.

-> Click [HERE](CHAPTERS/chapter-0xBD-campaign-content.md) to read the lesson.

### 0xBE - Level List
Move a selection up and down through the campaign, with the last level leading back to the first.

-> Click [HERE](CHAPTERS/chapter-0xBE-level-list.md) to read the lesson.

### 0xBF - Content Milestone Complete
Finish block 24: from one content file, review the content, build the campaign, find the map of every level, and say with good reason "this can be played".

-> Click [HERE](CHAPTERS/chapter-0xBF-content-milestone-complete.md) to read the lesson.

## Part VII - The Full Game

One game that grows lesson by lesson: six levels, the last with the boss, the intro and ending, menus, options, key binds and saves. Then it is measured, balanced, tested and polished.

### 0xC0 - Campaign Design
Plan a whole campaign before you build it. Six levels are written down as text plans, a script turns the plans into Tiled maps, and a small program shows every map from above with its doors, keys, enemies and exit.

-> Click [HERE](CHAPTERS/chapter-0xC0-campaign-design.md) to read the lesson.

### 0xC1 - Level One
Step into the first map. You see the Gatehouse through the eyes of the player, walk through its rooms, open doors, climb two steps, find a secret and leave through the exit.

-> Click [HERE](CHAPTERS/chapter-0xC1-level-one.md) to read the lesson.

### 0xC2 - Level Two
Fill the levels with things. Items lie on the floor and give health, armor, rounds, weapons and keys.

-> Click [HERE](CHAPTERS/chapter-0xC2-level-two.md) to read the lesson.

### 0xC3 - Level Three
Give the player four weapons. Bullets hit at once, pellets spread, rockets fly and explode.

-> Click [HERE](CHAPTERS/chapter-0xC3-level-three.md) to read the lesson.

### 0xC4 - Level Four
The enemies wake up. They see you, hear your shots, find their way around shelves and attack with a warning you can react to.

-> Click [HERE](CHAPTERS/chapter-0xC4-level-four.md) to read the lesson.

### 0xC5 - Level Five
The game gets sounds, and a second player. The bot is a piece of code that plays like you: it sees the level, sends commands, collects, fights and leaves.

-> Click [HERE](CHAPTERS/chapter-0xC5-level-five.md) to read the lesson.

### 0xC6 - Level Six
Meet the last guard. The sixth level is one big room with one big enemy. He has 900 health, throws three fireballs at once when he is angry, and the exit stays locked while he lives.

-> Click [HERE](CHAPTERS/chapter-0xC6-level-six.md) to read the lesson.

### 0xC7 - Campaign Flow
Turn six levels into one game. You start in the Gatehouse with a pistol, carry your weapons and your wounds from level to level, try a level again when you die, and see your totals at the end.

-> Click [HERE](CHAPTERS/chapter-0xC7-campaign-flow.md) to read the lesson.

### 0xC8 - Intro Screen
The game starts with a story. Its letters appear one after the other, like on an old typewriter, and then the first level begins.

-> Click [HERE](CHAPTERS/chapter-0xC8-intro-screen.md) to read the lesson.

### 0xC9 - Title Menu
The program opens with a title and two rows, "New game" and "Quit". `Escape` stops a running level and shows the same menu over it.

-> Click [HERE](CHAPTERS/chapter-0xC9-title-menu.md) to read the lesson.

### 0xCA - Options Screen
Volume, mouse speed, view angle and fullscreen can be changed in the game, and the program remembers them the next time it starts.

-> Click [HERE](CHAPTERS/chapter-0xCA-options-screen.md) to read the lesson.

### 0xCB - Key Binds
The player chooses the keys for walking, turning, firing and using. A key that is already taken is swapped, so no action is ever left without a key.

-> Click [HERE](CHAPTERS/chapter-0xCB-key-binds.md) to read the lesson.

### 0xCC - Save Slots
The player saves at any moment of a level into one of three slots and goes on from exactly there, even after switching the computer off.

-> Click [HERE](CHAPTERS/chapter-0xCC-save-slots.md) to read the lesson.

### 0xCD - End Screen
After each level the player sees kills, items, secrets, time and score. After the last level the same screen shows the whole run, with a rank.

-> Click [HERE](CHAPTERS/chapter-0xCD-end-screen.md) to read the lesson.

### 0xCE - Shell Flow
All menus come from one table. Title, difficulty, load, save, options, keys, pause and defeat are rows of data, and one short function walks through them.

-> Click [HERE](CHAPTERS/chapter-0xCE-shell-flow.md) to read the lesson.

### 0xCF - Shell Milestone
The end of this part: a complete game, from the title to the ending and back. To prove it, a test presses the same menu keys as a player and lets the bot play all six levels, with a save, a load and a defeat on the way.

-> Click [HERE](CHAPTERS/chapter-0xCF-shell-milestone.md) to read the lesson.

### 0xD0 - Weapon Balance
Find out what each weapon really does. A program takes the weapons to a firing range, lets the bot aim, and prints damage per second and the time to kill for four distances.

-> Click [HERE](CHAPTERS/chapter-0xD0-weapon-balance.md) to read the lesson.

### 0xD1 - Enemy Balance
Measure how dangerous each enemy is. The bot fights every enemy alone, 25 times on each difficulty, and a report prints the health it lost.

-> Click [HERE](CHAPTERS/chapter-0xD1-enemy-balance.md) to read the lesson.

### 0xD2 - Ammo Balance
Find out if the levels hold the right amount of ammunition. A report counts every round that lies in a level, every round the bot takes, and every round it fires.

-> Click [HERE](CHAPTERS/chapter-0xD2-ammo-balance.md) to read the lesson.

### 0xD3 - Pacing
See the rhythm of a level on one line. A program follows the bot through the campaign and writes one letter for every two seconds: F for a fight, w for walking, l for looking around.

-> Click [HERE](CHAPTERS/chapter-0xD3-pacing.md) to read the lesson.

### 0xD4 - Secrets
Check the secrets of the campaign. For every level a program finds the hidden door in the map, lists what lies behind it, and sends the bot in.

-> Click [HERE](CHAPTERS/chapter-0xD4-secrets.md) to read the lesson.

### 0xD5 - Difficulty Tuning
Find out what "easy", "normal" and "hard" change. Two small tables in the code do all the work.

-> Click [HERE](CHAPTERS/chapter-0xD5-difficulty-tuning.md) to read the lesson.

### 0xD6 - Playtest Notes
Write a playtest log. Every important event of a run becomes one row in a file: a shot, a kill, a hit, an item.

-> Click [HERE](CHAPTERS/chapter-0xD6-playtest-notes.md) to read the lesson.

### 0xD7 - Balance Milestone
The balance milestone. We write down twelve promises about the finished game, each with a smallest and a largest value.

-> Click [HERE](CHAPTERS/chapter-0xD7-balance-milestone.md) to read the lesson.

### 0xD8 - QA Checklist
Before a game goes out to other people, somebody must check that everything works. Here that somebody is a program.

-> Click [HERE](CHAPTERS/chapter-0xD8-qa-checklist.md) to read the lesson.

### 0xD9 - Bug Log
Every program has bugs, and ours had some good ones. This lesson keeps a log of six real bugs from this project.

-> Click [HERE](CHAPTERS/chapter-0xD9-bug-log.md) to read the lesson.

### 0xDA - Polish Pass
The rules of our game are finished, but it feels a little dry. Now the screen shakes when a rocket explodes, flashes red when you are hurt and white when you pick something up.

-> Click [HERE](CHAPTERS/chapter-0xDA-polish-pass.md) to read the lesson.

### 0xDB - Release Checklist
Soon other people will get our game. Before that we ask new questions: is every file really what its name says, is the license in every source, and did we leave our own saves in the folder?

-> Click [HERE](CHAPTERS/chapter-0xDB-release-checklist.md) to read the lesson.

### 0xDC - Final QA
All our tests so far try things that we thought of. The bugs that are left are the ones that nobody thought of.

-> Click [HERE](CHAPTERS/chapter-0xDC-final-qa.md) to read the lesson.

### 0xDD - Release Notes
Players want to know what is new, and they do not want to read our code to find out. We keep one small text file with a line for every change, and a program turns it into release notes.

-> Click [HERE](CHAPTERS/chapter-0xDD-release-notes.md) to read the lesson.

### 0xDE - Version Number
Somebody writes: "The game does not load my save." The first question back is always the same: which version do you have?

-> Click [HERE](CHAPTERS/chapter-0xDE-version-number.md) to read the lesson.

### 0xDF - Credits
After the ending, names move slowly up the screen. That is an old custom, and it answers an honest question: who made this, and with what?

-> Click [HERE](CHAPTERS/chapter-0xDF-credits.md) to read the lesson.

## Part VIII - Ship It and Beyond

Speed, memory, the build script, the Mac app with its icon, signing and release. Then mods, a second game and the appendices.

### 0xE0 - Frame Time
The game is complete, so now we ask how fast it is. A number like "60 frames per second" hides the moments that hurt.

-> Click [HERE](CHAPTERS/chapter-0xE0-frame-time.md) to read the lesson.

### 0xE1 - Memory Use
Every picture, sound and level has to live somewhere while the game runs. We find out how many megabytes that is, which part is the largest, and whether the game loses memory over time.

-> Click [HERE](CHAPTERS/chapter-0xE1-memory-use.md) to read the lesson.

### 0xE2 - Load Time
Between the double-click and the title menu the game loads everything it needs. We measure each part of that wait, find the slowest one, and learn why a first time is different from a second time.

-> Click [HERE](CHAPTERS/chapter-0xE2-load-time.md) to read the lesson.

### 0xE3 - Frame Budget
A frame has a fixed amount of time to spend, like pocket money. We divide it into updating, drawing and waiting, show in the running game how much is used, and find out what happens when the money is gone.

-> Click [HERE](CHAPTERS/chapter-0xE3-frame-budget.md) to read the lesson.

### 0xE4 - Profiling
"drawing is slow" is not precise enough to act on. A profiler tells us which function needs how much time.

-> Click [HERE](CHAPTERS/chapter-0xE4-profiling.md) to read the lesson.

### 0xE5 - Optimization
The profile says: drawing the walls takes most of the processor time, and we send the same walls again in every frame.

-> Click [HERE](CHAPTERS/chapter-0xE5-optimization.md) to read the lesson.

### 0xE6 - Performance Milestone
We have measured time, memory and loading. Now we decide what is good enough. We write down five limits, let the bot play the whole campaign, and let the program say "met" or "missed".

-> Click [HERE](CHAPTERS/chapter-0xE6-performance-milestone.md) to read the lesson.

### 0xE7 - Performance Review
A game rarely becomes slow in one day. It loses a little with every change, and nobody notices.

-> Click [HERE](CHAPTERS/chapter-0xE7-performance-review.md) to read the lesson.

### 0xE8 - Package Manifest
The game needs 35 files besides the program. If one is missing, the finished game from `0xDF` closes without a word and even reports success.

-> Click [HERE](CHAPTERS/chapter-0xE8-package-manifest.md) to read the lesson.

### 0xE9 - Build Script
Making a release by hand means a dozen steps, and one forgotten step ends up at the player.

-> Click [HERE](CHAPTERS/chapter-0xE9-build-script.md) to read the lesson.

### 0xEA - App Bundle
Turn the program and its files into one thing that looks like an app on a Mac: `kENGINE.app`.

-> Click [HERE](CHAPTERS/chapter-0xEA-app-bundle.md) to read the lesson.

### 0xEB - App Icon
Make the icon that players click on. One picture of 1024 x 1024 pixels becomes ten pictures in one file, and macOS shows the one that fits.

-> Click [HERE](CHAPTERS/chapter-0xEB-app-icon.md) to read the lesson.

### 0xEC - Asset Paths
Make the game find its files no matter who starts it and from where, and give saves, options and keys a proper home.

-> Click [HERE](CHAPTERS/chapter-0xEC-asset-paths.md) to read the lesson.

### 0xED - Self-Contained Libraries
Make an app that needs nothing but macOS. So far it starts only on a computer where raylib is installed.

-> Click [HERE](CHAPTERS/chapter-0xED-self-contained-libraries.md) to read the lesson.

### 0xEE - Code Signing and Release
Seal the app so that every change is noticed, pack it into one file that can be handed out, and write down its checksum.

-> Click [HERE](CHAPTERS/chapter-0xEE-code-signing-and-release.md) to read the lesson.

### 0xEF - Packaging Milestone
Bring the whole part together. One command tests the game, builds it, puts it into an app, seals it, packs it, unpacks it in a strange place and starts it there.

-> Click [HERE](CHAPTERS/chapter-0xEF-packaging-milestone.md) to read the lesson.

### 0xF0 - Mod Support
Let players change the game without touching our files. A folder with pictures, sounds or maps in it, put into the right place, replaces the originals.

-> Click [HERE](CHAPTERS/chapter-0xF0-mod-support.md) to read the lesson.

### 0xF1 - Map Packs
Play campaigns that other people made. A map pack is a folder with maps and a small text list.

-> Click [HERE](CHAPTERS/chapter-0xF1-map-packs.md) to read the lesson.

### 0xF2 - The Engine Library
Cut the reusable part out of the game. At the end there is one file, `libkengine.a`, and a folder with 25 headers.

-> Click [HERE](CHAPTERS/chapter-0xF2-engine-library.md) to read the lesson.

### 0xF3 - A Second Game
Build a small, complete game on the library, and not another shooter. *Lantern Cave* is seen from above and played in turns.

-> Click [HERE](CHAPTERS/chapter-0xF3-a-second-game.md) to read the lesson.

### 0xF4 - API Documentation
Write a reference for the library, a list of every function with its meaning and its parameters.

-> Click [HERE](CHAPTERS/chapter-0xF4-api-documentation.md) to read the lesson.

### 0xF5 - Demo Replay
Record a level while you play it, and watch it again, step by step and exactly. The file is small, because it holds only what you pressed and not what you saw.

-> Click [HERE](CHAPTERS/chapter-0xF5-demo-replay.md) to read the lesson.

### 0xF6 - Save Migration
Change the format of the save files without losing a single saved game. An old file is converted step by step when it is loaded, and the old one is kept beside the new.

-> Click [HERE](CHAPTERS/chapter-0xF6-save-migration.md) to read the lesson.

### 0xF7 - Beyond Milestone
Use everything of this part at the same time, as one player would. A single test plays the role of that player.

-> Click [HERE](CHAPTERS/chapter-0xF7-beyond-milestone.md) to read the lesson.

### 0xF8 - Appendix: Build and Make
Look up every compiler flag and every make rule of this book in one place, and find out with one command whether your computer has all the tools.

-> Click [HERE](CHAPTERS/chapter-0xF8-appendix-build-and-make.md) to read the lesson.

### 0xF9 - Appendix: raylib
Find every raylib function this book calls, what it does, and the lesson that explains it.

-> Click [HERE](CHAPTERS/chapter-0xF9-appendix-raylib.md) to read the lesson.

### 0xFA - Appendix: Aseprite
Look up every Aseprite command and every script function this book uses, and draw, export and check a small animated coin with them.

-> Click [HERE](CHAPTERS/chapter-0xFA-appendix-aseprite.md) to read the lesson.

### 0xFB - Appendix: Tiled
Look up everything a map of this book may contain, build a small level by hand, and let a program find the mistakes in it.

-> Click [HERE](CHAPTERS/chapter-0xFB-appendix-tiled.md) to read the lesson.

### 0xFC - Appendix: lldb
Find three planted bugs with a debugger and three checking tools, and look up the commands later.

-> Click [HERE](CHAPTERS/chapter-0xFC-appendix-lldb.md) to read the lesson.

### 0xFD - Appendix: Glossary
Look up any word this book has defined, on a page or with a program. By the end you will be able to read a table from a text file, search it, and keep a list of more than a thousand entries in order without sorting it by hand.

-> Click [HERE](CHAPTERS/chapter-0xFD-appendix-glossary.md) to read the lesson.

### 0xFE - The Road to kDOOM
See how much of a real Doom engine you already know, and write a small file in the format that Doom has used since 1993.

-> Click [HERE](CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) to read the lesson.

### 0xFF - The Last Lesson
Look back at what was built, count it honestly, name what is missing, and choose what to do next.

-> Click [HERE](CHAPTERS/chapter-0xFF-the-last-lesson.md) to read the lesson.

<br>

# Credits

The game is inspired by the original Doom by id Software and contains none of its code or data. The kENGINE implementation and this book are by Kevin Thomas.

<br>

# License

[MIT](LICENSE)
