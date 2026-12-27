# kENGINE - The Book

A hands-on course in C and raylib game development. You build a first-person dungeon shooter and the engine under it, from an empty window to a finished game. Every line of the game is explained.

> **This book assumes very little.** Every new word is explained in the lesson that needs it, and [Lesson 0xFD](chapter-0xFD-appendix-glossary.md) collects them all.

> **Everything runs.** Each lesson has a program in [`lessons/`](../lessons/) that you can build and test. The numbers in the chapters were measured.

---

## How the book is organized

The book has 256 lessons in eight parts, numbered in hex from `0x00` to `0xFF`. Read them in order. Almost all end with a **Checkpoint**, **Exercises** and **Answers**. When you are done, go on to [kDOOM Development](https://github.com/mytechnotalent/kDOOM-Development).

---

## Part I - Foundations

| # | Title | What you learn |
|---|-------|----------------|
| `0x00` | [Hello, Window](chapter-0x00-hello-window.md) | Get a window on screen, draw one line of text inside it, and understand the loop that every game in this book is built on. |
| `0x01` | [Shapes and Input](chapter-0x01-shapes-and-input.md) | Learn raylib's 2D drawing primitives and read the keyboard and mouse, by moving a square around a window. |
| `0x02` | [Time and Motion](chapter-0x02-time-and-motion.md) | Understand why moving by "pixels per frame" is wrong, and fix it with `GetFrameTime()` so motion is measured in pixels per second. |
| `0x03` | [Data](chapter-0x03-data.md) | Learn how a computer stores *many* things instead of one - with structs, arrays, an index and a count - by turning a single square into a small army of them. |
| `0x04` | [Modules and the Build](chapter-0x04-modules-and-the-build.md) | Understand what actually happens when several `.c` and `.h` files become one executable, and what `static` means to the linker. |
| `0x05` | [Debugging with lldb](chapter-0x05-debugging-with-lldb.md) | Learn to catch a crash, find out where it happened, inspect the program's memory, and fix the bug - then step through working code to watch it think. |
| `0x06` | [Text and Fonts](chapter-0x06-text-and-fonts.md) | Learn what a string is in memory, how a font turns characters into pixels, and how to measure and draw text. |
| `0x07` | [Textures and Images](chapter-0x07-textures-and-images.md) | Understand the two kinds of picture in a game - an `Image` in CPU memory and a `Texture2D` on the GPU - by painting pixels by hand, uploading them, cropping them and sampling them. |
| `0x08` | [Sprite Animation](chapter-0x08-sprite-animation.md) | Animate a 2D sprite from a sheet of frames, driven by time instead of frame rate, and learn the animation state that every actor in the game will carry. |
| `0x09` | [Audio Basics](chapter-0x09-audio-basics.md) | Understand what a sound is to a computer, generate one from math, play it through raylib's audio device, and tell the difference between a fully loaded sound and a streamed music track. |
| `0x0A` | [Input Mapping](chapter-0x0A-input-mapping.md) | Stop hardcoding keys. Turn raw keyboard input into named actions - `ACTION_UP`, `ACTION_LEFT` - stored in a table that can be rebound at run time, and keep the mapping logic pure enough to test without a window. |
| `0x0B` | [Fixed Timestep](chapter-0x0B-fixed-timestep.md) | Separate simulation from rendering. Simulate in equal slices with an accumulator, render smoothly in between, and keep a slow frame from spiraling out of control. |
| `0x0C` | [Math: Vectors](chapter-0x0C-math-vectors.md) | Learn the one piece of math every 2D game runs on - the vector - by moving a player, chasing it with seekers, and drawing a vision cone. |
| `0x0D` | [Math: Matrices](chapter-0x0D-math-matrices.md) | Learn how a grid of numbers transforms points. Build translation, scaling and rotation as 3x3 matrices, multiply them to compose transforms, and see with your own eyes why the order matters. |
| `0x0E` | [Random and Noise](chapter-0x0E-random-and-noise.md) | Learn how computers produce random-looking numbers, why the same seed reproduces the same world, and how smooth noise turns those numbers into natural-looking terrain. |
| `0x0F` | [Memory Arenas](chapter-0x0F-memory-arenas.md) | Learn the allocator game engines use instead of calling `malloc` every frame. One big block, a moving offset, and a reset that frees everything in constant time - with alignment, capacity checks and a particle demo that fills a 1 MiB arena. |
| `0x10` | [Dynamic Arrays](chapter-0x10-dynamic-arrays.md) | Build a container that grows at run time. Track count and capacity, double when full, and learn why the average cost per push stays constant even though some pushes copy everything. |
| `0x11` | [Hash Maps](chapter-0x11-hash-maps.md) | Build a container that finds a value by key in O(1) average time. Hash a string into a slot index, handle collisions with linear probing, grow and rehash when the table fills, and count typed characters with it. |
| `0x12` | [Files and Strings](chapter-0x12-files-and-strings.md) | Read real data from disk, parse it safely, and display it. You will learn what a file is, how C's standard I/O works, how strings are handled without overrunning buffers, and how to split text into lines in place. |
| `0x13` | [Logging and Asserts](chapter-0x13-logging-and-asserts.md) | Build a small logging system with severities, filtering and a fixed-size ring buffer, and learn when to use `assert`, when it disappears, and when it is the wrong tool entirely. |
| `0x14` | [Config and Command Line](chapter-0x14-config-and-command-line.md) | Take settings from three places - built-in defaults, a config file and the command line - apply them in priority order, validate them, and use them to open a window with the chosen size, frame cap and speed. |
| `0x15` | [Game States](chapter-0x15-game-states.md) | Structure a game as a stack of states - title, playing, paused, game over - where each state has its own update and draw behavior stored in a table of function pointers. |
| `0x16` | [Scene Management](chapter-0x16-scene-management.md) | Give the game more than one world. A scene owns the entities and resources of one screen or level, loads them on entry, frees them on exit, and switches only at a safe point in the frame. |
| `0x17` | [Save and Load](chapter-0x17-save-and-load.md) | Turn the game's state into bytes on disk and back again, with a format that can be validated, versioned and extended. |
| `0x18` | [Profiling Basics](chapter-0x18-profiling-basics.md) | Measure where the frame time goes instead of guessing. Time sections of the loop, keep a rolling window of samples, and read the average, the maximum and how often the frame budget was exceeded. |
| `0x19` | [Git and Asset Layout](chapter-0x19-git-and-asset-layout.md) | Put the project under version control and organize its assets so source and generated files never get mixed up. |
| `0x1A` | [Aseprite Basics](chapter-0x1A-aseprite-basics.md) | Learn the art tool that makes every visual in this game, and build the small C tool that reads its palette export. |
| `0x1B` | [Tiled Basics](chapter-0x1B-tiled-basics.md) | Learn the level editor and read its JSON export. Build a small JSON parser, then a Tiled map loader on top of it, and draw the map as a grid. |
| `0x1C` | [LMMS Basics](chapter-0x1C-lmms-basics.md) | Learn the audio tool and connect it to the game. Make a sound in LMMS, understand the WAV file it exports, and build the C code that reads WAV bytes, plays them through raylib and draws the waveform. |
| `0x1D` | [The 3D Camera](chapter-0x1D-3d-camera.md) | Leave flatland. Represent an eye in 3D with a position, a yaw and a pitch, derive its forward and right directions, move it with `dt`, and hand it to raylib as a `Camera3D` to draw a real 3D scene. |
| `0x1E` | [First 3D Scene](chapter-0x1E-first-3d-scene.md) | Build a real 3D room from a text map, walk through it with a first-person camera, and collide with the walls using axis-separated movement that slides along them. |
| `0x1F` | [First Billboard](chapter-0x1F-first-billboard.md) | Put 2D sprites inside the room from `0x1E`, always facing the camera - the DOOM trick - and understand the quad math behind it, including how a sprite sheet picks a rotation frame. |

## Part II - Engine Core

| # | Title | What you learn |
|---|-------|----------------|
| `0x20` | [Engine Skeleton](chapter-0x20-engine-skeleton.md) | Start Part II by turning the scattered modules into one engine: a loop that owns the window and the frame, plus an ordered list of pluggable systems that the game registers into it. |
| `0x21` | [Asset Manager](chapter-0x21-asset-manager.md) | Load every asset once, share it by name, and unload it when the last user lets go. Reference counting, a generic cache driven by load/release callbacks, and a demo where actors share one texture. |
| `0x22` | [Error Handling](chapter-0x22-error-handling.md) | Make failure explicit. Return an error code from every fallible function, give each code a name and a human message, propagate the first failure, and never leave a caller guessing whether a result is valid. |
| `0x23` | [Palette](chapter-0x23-palette.md) | Treat the shared color palette as a real engine resource. Load it from Aseprite's `.gpl` export, find the nearest color, swap entries, blend and tint it - and watch one tint recolor every piece of art at once. |
| `0x24` | [Math Extensions](chapter-0x24-math-extensions.md) | Grow the math toolkit the renderer will lean on - scalar interpolation and remapping, angle wrapping, safe vector normalization, reflection, and ray intersections with a plane and a sphere - all in a tested module. |
| `0x25` | [Render Targets](chapter-0x25-render-targets.md) | Draw into a texture instead of the screen, then draw that texture wherever and however you like. |
| `0x26` | [2D Renderer](chapter-0x26-2d-renderer.md) | Collect sprites for a frame, sort them by layer with a stable order, and draw them through a 2D camera that can pan and zoom. |
| `0x27` | [UI Widgets](chapter-0x27-ui-widgets.md) | Build a button and a slider with immediate-mode UI - widgets as plain functions called every frame, with hot/active tracking, and the interaction logic kept pure enough to test with fake mouse input. |
| `0x28` | [Debug Draw](chapter-0x28-debug-draw.md) | Build a debug drawing layer - a queue of wireframe lines, boxes, spheres and labels that any system can push into and that draws in two passes, so 3D primitives go through the camera while labels stay in screen space. |
| `0x29` | [Camera System](chapter-0x29-camera-system.md) | Give the engine one camera abstraction with several behaviors - orbit around a target, follow behind it - plus smooth motion that looks the same at any frame rate. |
| `0x2A` | [Text Input](chapter-0x2A-text-input.md) | Build an editable text buffer with a cursor - insert at the cursor, backspace and delete, home/end - and wire it to the keyboard in a live input field that keeps a history of submitted lines. |
| `0x2B` | [Event Queue](chapter-0x2B-event-queue.md) | Decouple the code that discovers something happened from the code that reacts. Producers push tagged events into a bounded ring; consumers pop and dispatch them through a handler table. |
| `0x2C` | [Audio Mixer](chapter-0x2C-audio-mixer.md) | Sum several sound sources into one stereo stream with per-channel gain, constant-power pan, mute and a master fader - clamping to [-1, 1] and reporting the peak. |
| `0x2D` | [Shaders](chapter-0x2D-shaders.md) | Write a fragment shader that runs on the GPU for every pixel, feed it uniforms from the game, and apply it to a render target. |
| `0x2E` | [Font Packing](chapter-0x2E-font-packing.md) | Understand what happens between a font file and a glyph on screen, and build the two steps in the middle: a packer that fits many differently sized rectangles into one fixed atlas, and a glyph atlas that uses it to store 95 characters and draw text. |
| `0x2F` | [Input Devices](chapter-0x2F-input-devices.md) | Turn keyboard, mouse and gamepad into one logical input state, with the tricky parts - deadzones, rescaling and button edges - in a tested module. |
| `0x30` | [Text Renderer](chapter-0x30-text-renderer.md) | Lay out text before drawing it. Wrap a paragraph to a measured width, respecting spaces, newlines and over-long words, then draw each line with alignment. |
| `0x31` | [Entity Component System](chapter-0x31-entity-component-system.md) | Structure a game world as entities (ids), components (data) and systems (behavior). Spawn and destroy entities with reusable slots and generation-checked handles, attach components by bitmask, and run systems that iterate matching entities. |
| `0x32` | [Scene Graph](chapter-0x32-scene-graph.md) | Represent a hierarchy of objects where each node has a local transform and inherits its parent's. |
| `0x33` | [Spatial Hash](chapter-0x33-spatial-hash.md) | Find neighbors without comparing every pair. Insert points into a hashed grid of chained buckets, query only the cells that overlap a radius, and draw links between nearby dots. |
| `0x34` | [State Machine](chapter-0x34-state-machine.md) | Model behavior as a finite state machine - states, events, transitions and guards - stored in a table instead of a `switch`, and drive an enemy AI that idles, chases, attacks and dies. |
| `0x35` | [Behavior Tree](chapter-0x35-behavior-tree.md) | Build composable AI from a tree of nodes - sequences, selectors, inverters and leaves - where each tick returns success, failure or running, and a running child resumes where it left off. |
| `0x36` | [Pathfinding](chapter-0x36-pathfinding.md) | Flood a grid with distances from a start cell, then reconstruct the shortest path to any reachable goal by walking downhill from it. |
| `0x37` | [Particles](chapter-0x37-particles.md) | Manage hundreds of short-lived effects in a fixed pool: spawn, age, apply gravity and drag, recycle dead slots, fade by remaining life. |
| `0x38` | [Animation System](chapter-0x38-animation-system.md) | Turn `0x08`'s single animation into a system: a table of named clips, one player that selects and times them, loop/once modes, playback speed and a crossfade weight when switching. |
| `0x39` | [Hot Reload](chapter-0x39-hot-reload.md) | Change a file while the program runs and see the result immediately. A tested watcher detects modification-time changes; the game reloads its settings live. |
| `0x3A` | [Unit Testing](chapter-0x3A-unit-testing.md) | Build a tiny test framework - suites, named cases, counted checks - and use it to test a small module. |
| `0x3B` | [Small 2D Game](chapter-0x3B-small-2d-game.md) | Build a playable game on the engine you made: move, collect coins, dodge enemies that chase you, watch the difficulty ramp, die, restart. |
| `0x3C` | [Engine Demo](chapter-0x3C-engine-demo.md) | Prove the engine is reusable by building a second, different game on it: Pong. The engine, the systems list, the event queue, the state machine and the particles are the same files as in `0x3B`. |
| `0x3D` | [Performance Pass](chapter-0x3D-performance-pass.md) | Measure before optimizing. Count all neighbour pairs two ways - the honest O(n²) double loop and the spatial hash from `0x33` - prove they agree with a differential test, and watch the cost diverge as the point count grows. |
| `0x3E` | [Packaging](chapter-0x3E-packaging.md) | Turn a game executable into a double-clickable macOS `.app` bundle. Build a packaging tool that creates the bundle tree, writes a valid `Info.plist`, and copies the executable with the right permissions, and keep the plist generation and validation in a tested module. |
| `0x3F` | [Part II Review](chapter-0x3F-part-ii-review.md) | Close Part II with a capstone tour. The program switches between four panels - 2D primitives, matrix transforms, a particle fountain and text - each one a module from an earlier lesson working inside the same window and loop. |

## Part III - 3D Foundations

| # | Title | What you learn |
|---|-------|----------------|
| `0x40` | [Mesh Basics](chapter-0x40-mesh-basics.md) | The first lesson of Part III. Build our own 3D geometry on the CPU - vertices, indices, triangles, normals - upload it to the GPU and draw it. |
| `0x41` | [3D Quads](chapter-0x41-3d-quads.md) | The wall and floor primitive. Build a quad from four corners and four texture coordinates, generate walls from floor segments, floors from rectangles, and assemble a textured room you can walk through. |
| `0x42` | [UV Mapping](chapter-0x42-uv-mapping.md) | Put textures on surfaces correctly. Compare per-face UVs with world-space planar projection, choose a projection by the dominant normal axis, remap tiling coordinates into an atlas cell, and reason about texel density. |
| `0x43` | [Texture Sampling](chapter-0x43-texture-sampling.md) | Implement the sampler itself. Given an image and a UV, produce a color - nearest or bilinear - with repeat, clamp and mirror wrapping, and choose a mip level from the texel footprint. |
| `0x44` | [Sector Lighting](chapter-0x44-sector-lighting.md) | Light a room the classic way - a base light level per sector, attenuated by distance, optionally quantized into colormap bands, and carried in vertex colors. |
| `0x45` | [Billboards and Sorting](chapter-0x45-billboards-and-sorting.md) | Draw many camera-facing sprites in a 3D scene and get the draw order right. Transparent billboards must paint far to near; the list computes distances, sorts stably, and culls what is behind the camera. |
| `0x46` | [Frustum Culling](chapter-0x46-frustum-culling.md) | The visible region of a camera is a pyramid - the frustum - bounded by six planes. Build it from the camera parameters and reject any object fully outside it, testing spheres and boxes. |
| `0x47` | [Fog](chapter-0x47-fog.md) | Fade the world with distance. Implement linear and exponential fog factors, blend object colors toward the fog color, and watch a corridor of pillars dissolve into the background. |
| `0x48` | [3D Collision](chapter-0x48-3d-collision.md) | Start block 10 with collision in three dimensions. Test box-vs-box overlap, sphere-vs-box contact (including corners), and ray-vs-box with the slab method, then drive a sphere through a field of boxes while a camera ray picks the nearest one. |
| `0x49` | [Raycasts and Picking](chapter-0x49-raycasts-and-picking.md) | Turn a screen point into a world ray, hit-test it against spheres and the ground plane, and pick the nearest object. |
| `0x4A` | [Materials](chapter-0x4A-materials.md) | Treat the state that travels with a draw - shader, texture, blend, culling, tint - as a material, sort draws by it, and measure how many state changes sorting saves. |
| `0x4B` | [Blend Modes](chapter-0x4B-blend-modes.md) | The equation behind transparency. Implement alpha, additive and multiply blending on the CPU, then compare them on the GPU with overlapping circles and matching swatches. |
| `0x4C` | [Alpha Cutout](chapter-0x4C-alpha-cutout.md) | Compare the three ways to handle transparency: blending, alpha cutout (discard) and ordered dithering. |
| `0x4D` | [Post-processing](chapter-0x4D-post-processing.md) | Treat the finished frame as an image and process it. Render the scene into a target, blur it with two separable passes, then present it through a grade shader with grayscale and vignette controls. |
| `0x4E` | [Depth Buffer](chapter-0x4E-depth-buffer.md) | Understand the depth buffer - one depth per pixel that decides which fragment is visible - by drawing boxes in a deliberately bad order and toggling the depth test. |
| `0x4F` | [Color Space](chapter-0x4F-color-space.md) | Stop treating 8-bit color values as light. Convert between sRGB and linear light, interpolate in both, and see why mixing the raw bytes gives less light than it should. |
| `0x50` | [Rotation Frames](chapter-0x50-rotation-frames.md) | Show a 2D actor from every angle. Compute the rotation frame from the eye's position, mirror the second half of the frames instead of storing them, and map frames to cells of a sprite sheet. |
| `0x51` | [Camera Collision](chapter-0x51-camera-collision.md) | Keep a third-person camera out of walls. A boom ("spring arm") extends behind the player, a ray from the player's head finds the nearest wall, and the arm shortens to stay in front of it - at once when pulling in, slowly when extending. |
| `0x52` | [Render Scale](chapter-0x52-render-scale.md) | Trade pixels for frame time. Render the scene into a target sized by a scale factor, present it stretched to the window, and let a controller adjust the scale from the measured frame time. |
| `0x53` | [Post FX Chain](chapter-0x53-post-fx-chain.md) | Run several post effects in sequence through two ping-pong targets, with a data-driven chain that decides which pass reads and writes where. |
| `0x54` | [Vignette and Grain](chapter-0x54-vignette-and-grain.md) | Add two cheap filmic touches on the CPU: a radial vignette and animated per-pixel grain from an integer hash. |
| `0x55` | [Debug 3D](chapter-0x55-debug-3d.md) | See what the engine sees. Project 3D points into screen space with our own math, label objects with their names and distances, draw world axes, and add an x-ray wireframe mode that ignores depth. |
| `0x56` | [Screen Shake](chapter-0x56-screen-shake.md) | Add impact feedback the good way. Events add *trauma*, the visible shake is trauma squared, and the offset comes from smooth noise rather than per-frame randomness - so it decays naturally instead of strobing. |
| `0x57` | [Camera Transitions](chapter-0x57-camera-transitions.md) | Blend smoothly between camera shots. Store shots as position, target and field of view, ease from one to the next over a duration, and sample an interpolated camera every frame. |
| `0x58` | [Raycasting Renderer](chapter-0x58-raycasting-renderer.md) | Render a first-person view of a 2D grid the classic way - one ray per screen column, DDA traversal to the wall, perpendicular distance to size the column, and a shaded wall strip. |
| `0x59` | [Sprites in 3D](chapter-0x59-sprites-in-3d.md) | Put billboard sprites into the raycaster's world. Keep a wall distance per screen column, project each sprite into the view, sort far to near, and clip each sprite column against the wall behind it. |
| `0x5A` | [Door and Lift Animation](chapter-0x5A-door-and-lift-animation.md) | Animate a moving height with a real state machine. A door or lift travels between two stops, waits when open, reverses on a new trigger, and answers gameplay questions - how far open, is it blocking. |
| `0x5B` | [Sector Elevation](chapter-0x5B-sector-elevation.md) | The DOOM world model. Cells belong to sectors, and each sector has a floor and ceiling height. |
| `0x5C` | [Portal Rendering](chapter-0x5C-portal-rendering.md) | Model the openings that connect sectors and draw a room only where its doorways let you see it. |
| `0x5D` | [Sprite Lighting](chapter-0x5D-sprite-lighting.md) | Shade a billboard by the light where it stands. Store light levels on a grid, sample them bilinearly at a continuous position, and tint the sprite color by the result. |
| `0x5E` | [Sky and Clouds](chapter-0x5E-sky-and-clouds.md) | A sky with depth. All layers turn together with the view, but when you walk, near hills slide past far mountains, and the sun stays where it is. |
| `0x5F` | [3D Milestone](chapter-0x5F-3d-milestone.md) | Put the 3D lessons together. One small level uses the sectors of `0x5B`, the light of `0x44`, the collision boxes of `0x48`, the picking ray of `0x49` and the sorted sprites of `0x45`. |

## Part IV - World and Levels

| # | Title | What you learn |
|---|-------|----------------|
| `0x60` | [Tiled Pipeline](chapter-0x60-tiled-pipeline.md) | Turn Tiled's tile data into pixels. Slice a tileset image into tiles, decode the GID flip flags, and draw a tile grid with per-tile flips and mirroring. |
| `0x61` | [Map Loader](chapter-0x61-map-loader.md) | Load the full Tiled schema into engine data: the sector grid, sector definitions from an object layer's custom properties, the wall, floor and ceiling tiles, named things including the player spawn, and the linedefs - then check it. |
| `0x62` | [Geometry from Map](chapter-0x62-geometry-from-map.md) | Connect the loaded Tiled map to the sector mesh builder. Adapt the map into the sector view the span functions expect, generate flats and walls for every cell, and walk the result. |
| `0x63` | [Map Validation](chapter-0x63-map-validation.md) | Check a map before the engine trusts it. A validator runs a set of rules over a loaded map - size, defined sectors, sane heights, a usable spawn, things in bounds, reachable space - and records every problem it finds with its kind and location. |
| `0x64` | [Entity Spawning](chapter-0x64-entity-spawning.md) | Turn map objects into live entities. Classify a thing's type by prefix, give each kind a component mask, spawn it into the ECS at its cell, and fill its data. |
| `0x65` | [Tiled Objects as Entities](chapter-0x65-tiled-objects-as-entities.md) | Turn Tiled custom properties into component data. Parse each object's `type`, cell, `hp` and `speed` (with defaults), spawn ECS entities carrying them, and let the velocity component move them. |
| `0x66` | [Asset Packing](chapter-0x66-asset-packing.md) | Bundle several assets into one blob with a name directory, then fetch them by name and use them as their real types. |
| `0x67` | [Map Tests](chapter-0x67-map-tests.md) | A data-driven test harness for the map pipeline. Each fixture is a map text plus the outcome it should produce; the runner loads and validates it, compares, prints a line per case, and counts pass and fail. |
| `0x68` | [Sector Floors and Ceilings](chapter-0x68-sector-floors-and-ceilings.md) | Make sector heights physical. A body falls under gravity, lands on the floor, stops under the ceiling, and jumps when grounded. |
| `0x69` | [Sector UVs](chapter-0x69-sector-uvs.md) | Texture sector surfaces without visible breaks. Compute wall UVs with U along the wall edge and V from the **absolute world height**, so a texture continues across floor and ceiling steps, and project flats from world xz. |
| `0x6A` | [Doors as Sectors](chapter-0x6A-doors-as-sectors.md) | Make doors real. A door is a sector column whose ceiling moves; the manager drives its mover, reports when anything moved (so geometry can be rebuilt), and answers whether a body fits through. |
| `0x6B` | [Lifts and Stairs](chapter-0x6B-lifts-and-stairs.md) | Move floors. A lift is a moving floor that **carries** whatever stands on it by reporting its height delta each frame; stairs are a sequence of floor heights. |
| `0x6C` | [Stairs and Steps](chapter-0x6C-stairs-and-steps.md) | Turn height differences into a climbable sequence. Build a run of steps from a count, a first height and a rise, index a height to its step, test climbability against a maximum rise, and block unclimbable upward moves. |
| `0x6D` | [Sector Triggers](chapter-0x6D-sector-triggers.md) | Wire events to sector effects. A trigger table maps an event kind and a tag to action ids, honoring one-shot flags and a bounded action list. |
| `0x6E` | [Trigger Chaining](chapter-0x6E-trigger-chaining.md) | One event starting a sequence of effects. A chain is a list of steps - an action and a delay - advanced by elapsed time: each due step emits its action, the cursor moves on, and the chain stops at the end. |
| `0x6F` | [Secret Areas](chapter-0x6F-secret-areas.md) | Track hidden areas. Mark ids as secret, count each one the first time it is entered, and report a completion fraction. |
| `0x70` | [Palette Shader](chapter-0x70-palette-shader.md) | Indexed color on the GPU. Store an image as indices, build a 256-entry shaded palette, and let a fragment shader look up the palette for each index. |
| `0x71` | [Dither Patterns](chapter-0x71-dither-patterns.md) | Approximate colors a palette lacks by mixing the ones it has. Implement nearest-color quantization, ordered (Bayer) dithering and Floyd-Steinberg error diffusion, and show the same gradient three ways. |
| `0x72` | [Pixel Perfect](chapter-0x72-pixel-perfect.md) | Keep pixel art crisp at any window size. Render the game at its art resolution, upscale by a whole number with nearest filtering, center the result, and snap positions to the art-pixel grid. |
| `0x73` | [Sprite Sheets](chapter-0x73-sprite-sheets.md) | Give a sprite sheet its metadata. Describe the atlas (cell size, columns, count), add named tags with a frame range, rate and loop mode, and compute the frame showing at any time. |
| `0x74` | [Palette Swap Sprites](chapter-0x74-palette-swap-sprites.md) | Recolor one piece of art into many variants. A remap table maps source indices to destination indices; applying it between the pixel and the palette gives every variant from the same image. |
| `0x75` | [Aseprite Export](chapter-0x75-aseprite-export.md) | Consume the art tool's output. Parse Aseprite's JSON export - per-frame rectangles and durations, tag ranges with playback direction, sheet size - and animate a texture from it with duration-accurate frame timing. |
| `0x76` | [Palette Cycling](chapter-0x76-palette-cycling.md) | Animate art without touching its pixels. Rotate a range of palette entries over time and every pixel using that range appears to flow - an effect many 1990s games used for lava, water and waterfalls. |
| `0x77` | [Palette Limits](chapter-0x77-palette-limits.md) | Live with a small palette and know what it costs. Match an image to a palette, measure the error (mean, worst, off-palette pixels, entries used), and snap every pixel to its nearest entry. |
| `0x78` | [Camera Follow](chapter-0x78-camera-follow.md) | A camera that tracks a target without nailing itself to it. A dead zone lets the target move before the camera does, look-ahead biases the view toward motion, smoothing eases the motion and clamping keeps the view inside the world. |
| `0x79` | [Input Buffer](chapter-0x79-input-buffer.md) | Stop losing presses. Buffer recent inputs with short lifetimes and consume them when the action becomes possible - the jump buffer and coyote time that make platforming feel responsive. |
| `0x7A` | [Gamepad Mapping](chapter-0x7A-gamepad-mapping.md) | Merge many devices into one action set. A binding table says where each action's value comes from - a digital key source, a stick axis or a trigger - and duplicates merge by the larger magnitude. |
| `0x7B` | [Combo Inputs](chapter-0x7B-combo-inputs.md) | Recognize sequences of presses within a time window. Recent actions live in a small history that is forgotten after a pause; a combo matches when its steps are the **newest suffix** of that history. |
| `0x7C` | [Particle Emitters](chapter-0x7C-particle-emitters.md) | Shape how particles leave a source. An emitter picks a spawn point in a volume (point, disc or box) and an initial velocity (base direction plus spread), all from a seeded generator. |
| `0x7D` | [Particle Shapes](chapter-0x7D-particle-shapes.md) | One particle, several looks. A draw-geometry function turns a particle's position, velocity, size and remaining life into what the renderer needs - a dot, a motion streak or an expanding ring - and the demo switches between them. |
| `0x7E` | [Particle Trails](chapter-0x7E-particle-trails.md) | Leave a ribbon behind a moving point. Keep the recent positions in a bounded ring, filter out points too close together, and turn consecutive points into fading segments - oldest dimmest, newest brightest. |
| `0x7F` | [Particle Pool Revisit](chapter-0x7F-particle-pool-revisit.md) | Put the block together. A pool of particles, an emitter feeding it at a **rate** with a fractional accumulator, a shape switch for drawing and a ribbon behind the moving source - the ideas of `0x37`, `0x7C`, `0x7D` and `0x7E` in one system. |

## Part V - Gameplay

| # | Title | What you learn |
|---|-------|----------------|
| `0x80` | [Player Controller](chapter-0x80-player-controller.md) | Turn intent into motion. A command (move, look, jump) is applied to the player's physical state against a height map: slide along walls, step up small ledges, jump and land. |
| `0x81` | [Weapon Base](chapter-0x81-weapon-base.md) | Give a weapon its own rules. A weapon is a small state machine: it is ready, it is cooling down between shots, or it is reloading. |
| `0x82` | [Pistol](chapter-0x82-pistol.md) | Turn the weapon base into a pistol you can feel. Two new rules on top of `0x81`: **semi-automatic** fire (one shot per press, no matter how long the trigger is held) and **spread** (each shot deviates from the aim by a small random angle). |
| `0x83` | [Shotgun](chapter-0x83-shotgun.md) | Generalize the pistol into a shotgun: one press fires **eight pellets**, each with its own random deviation inside a wide cone. |
| `0x84` | [Weapon View Bob](chapter-0x84-weapon-view-bob.md) | Make the gun feel carried. A walk cycle driven by **distance**, not time, sways the weapon in a figure-eight: side to side once per stride, up and down twice (once per footstep). |
| `0x85` | [Weapon Sway](chapter-0x85-weapon-sway.md) | The second half of weapon feel. Where `0x84` bobs the gun with your steps, sway makes it **lag behind your look**: turn right and the gun trails left, then eases back to center when you stop. |
| `0x86` | [Reload Animation](chapter-0x86-reload-animation.md) | Make the reload visible, driven by the weapon's own timer. The done fraction of the reload maps to a pose: the gun lowers, swaps its magazine, and rises back - and the ammo counter refills at the exact moment the animation ends, because both read the same clock. |
| `0x87` | [Weapon Switching](chapter-0x87-weapon-switching.md) | Hold more than one gun. An arsenal is an array of weapons plus an active index: number keys select a slot, `Q` cycles through what you own, and every weapon keeps its own ammo and timers while holstered. |
| `0x88` | [Hitscan](chapter-0x88-hitscan.md) | Make shots mean something. A hitscan ray is tested against a list of axis-aligned boxes and keeps the nearest hit: distance, identity and position. |
| `0x89` | [Projectiles](chapter-0x89-projectiles.md) | Let the shot move. A projectile integrates velocity and gravity every frame, then sweeps the path it travelled in short substeps against the box world from `0x88`, stopping at the first surface. |
| `0x8A` | [Damage and Armor](chapter-0x8A-damage-and-armor.md) | Give a hit a value. Damage arrives as one number and splits between armor and health: the armor takes a configured fraction (wearing down as it does), the rest comes out of health, and nothing goes below zero. |
| `0x8B` | [Pickups](chapter-0x8B-pickups.md) | Items that touch back. A pickup is a position, a kind, an amount and a radius; a player is health, armor and ammo. |
| `0x8C` | [Keys and Locked Doors](chapter-0x8C-keys-and-locked-doors.md) | Gates for the level. A key is one bit in a bitmask; a locked door is a map line (DOOM calls it a linedef) that only opens when its key is carried. |
| `0x8D` | [Enemy State Machine](chapter-0x8D-enemy-state-machine.md) | The first enemy. An enemy is a position, a velocity, health and a state machine with four states - idle, chase, attack, dead - driven by sight and attack range. |
| `0x8E` | [Enemy Pathfinding](chapter-0x8E-enemy-pathfinding.md) | Make the enemy walk around walls. The breadth-first search from `0x36` fills a grid with distances from the player, and a new small module, `chase`, turns them into steps: look at the four neighbors and enter the one that is one step closer. |
| `0x8F` | [Combat and Items Milestone](chapter-0x8F-combat-and-items-milestone.md) | Close the block with a small level you can win. Take the shells and the red key, open the door, and fight three enemies that wake up, walk around walls and bite. |
| `0x90` | [Enemy AI States](chapter-0x90-enemy-ai-states.md) | Richer enemies. Five states - patrol, alert, chase, search, attack - driven by sight and hearing, with timers and a patrol route. |
| `0x91` | [Three Enemy Types](chapter-0x91-three-enemy-types.md) | One machine, three behaviors. Grunt, imp and demon share the same update shape but carry different stats - health, speed, sight, range, damage, cooldown and color. |
| `0x92` | [Boss Fight](chapter-0x92-boss-fight.md) | One enemy, three fights. A boss is a state machine like `0x8D`'s, but health moves it forward: phase one above 66 percent, phase two above 33 percent, phase three below, and dead at zero. |
| `0x93` | [HUD and Status Bar](chapter-0x93-hud-and-status-bar.md) | The player's readout. A status bar shows health, armor and ammo; a crosshair gives aim; a low-health tint darkens the screen. |
| `0x94` | [Menus and Screens](chapter-0x94-menus-and-screens.md) | The game's flow. A screen stack holds the title, play, pause and game-over screens; pushing pauses, popping resumes, replacing swaps. |
| `0x95` | [Death and Restart](chapter-0x95-death-and-restart.md) | The loop's end. A life counter starts with three lives; losing the last one sets a game-over flag; resetting restores the starting lives. |
| `0x96` | [Difficulty Settings](chapter-0x96-difficulty-settings.md) | One game, three feels. A difficulty is a table of multipliers - enemy health, speed, damage, player health, ammo and lives - for easy, normal and hard. |
| `0x97` | [Gameplay Milestone](chapter-0x97-gameplay-milestone.md) | One playable game out of the last thirteen lessons. Health, enemies, boss, HUD, screens, lives and difficulty are finished modules; this lesson connects them. |
| `0x98` | [Victory Screen](chapter-0x98-victory-screen.md) | A proper ending. When a run is over, a small `result_t` keeps the outcome, the score and the lives, and an end screen shows them and offers another round. |
| `0x99` | [Pause Menu](chapter-0x99-pause-menu.md) | Stop time. `P` freezes the run, a menu appears over it, and everything continues exactly where it was. |
| `0x9A` | [Options Menu](chapter-0x9A-options-menu.md) | Let the player change the game. One struct holds volume, mouse sensitivity, difficulty and fullscreen; setters keep every value in its range; and each setting really does something you can hear or see. |
| `0x9B` | [High Score](chapter-0x9B-high-score.md) | Remember the best runs. A table holds up to five names and scores, always sorted from best to worst; a new score goes straight to its place, and a score that is too low is refused. |
| `0x9C` | [Save Game](chapter-0x9C-save-game.md) | Write a run to disk so that it survives closing the program. The file uses the KENG format from `0x17`: a header, a tagged chunk and a checksum. |
| `0x9D` | [Load Game](chapter-0x9D-load-game.md) | Load a run and tell the player the truth about it. A missing file is normal, a damaged file is bad news, and a complete file may still hold impossible values. |
| `0x9E` | [Full Game Loop](chapter-0x9E-full-game-loop.md) | One shell around the whole game: title, play, pause, options, high scores and the end of a run. |
| `0x9F` | [Gameplay Milestone](chapter-0x9F-gameplay-milestone.md) | The end of Part 5: a game you can start, win, lose, save, close and continue. Nothing is a stand-in any more. |

## Part VI - Content and Tools

| # | Title | What you learn |
|---|-------|----------------|
| `0xA0` | [Palette](chapter-0xA0-palette.md) | One box of paints for the whole game. 64 colors, built by a simple rule, with "transparent" in slot 0; a search for the nearest color; and a palette file that Aseprite opens, so drawing program and game agree. |
| `0xA1` | [Tiles](chapter-0xA1-tiles.md) | Cut a picture into tiles. One PNG from Aseprite holds eight tiles of 128 x 128 pixels; the number of a tile gives its place in the picture, and two bits in that number flip it. |
| `0xA2` | [Enemy Sheet](chapter-0xA2-enemy-sheet.md) | An enemy that moves. Eight drawings of an imp lie in one sheet; two tags name the frames for standing and walking; and the time decides which frame is shown. |
| `0xA3` | [Weapons](chapter-0xA3-weapons.md) | The weapon at the bottom of the screen. A shotgun with four large frames: at rest, flash, kick, settle. |
| `0xA4` | [HUD](chapter-0xA4-hud.md) | The readout with real pictures. A heart, a shield, a shell and a star from Aseprite; a layout that places bars, numbers and icons for any window size; and a test that proves nothing overlaps. |
| `0xA5` | [Icon](chapter-0xA5-icon.md) | The application icon. A 64 x 64 picture from Aseprite is loaded into a small pixel grid, shown five times as large, and given to the window, with an honest answer to the question where you will see it. |
| `0xA6` | [Cursor](chapter-0xA6-cursor.md) | Your own mouse pointer. An arrow from Aseprite follows the mouse, and one of its pixels, the hotspot, is the one that points. |
| `0xA7` | [Aseprite Pipeline Milestone](chapter-0xA7-aseprite-pipeline-milestone.md) | The complete art pipeline: one palette, six pictures, and a program that checks every file. |
| `0xA8` | [Animation Tags](chapter-0xA8-animation-tags.md) | Play a tag. An animation player turns a named range of frames and a clock into "which frame do I draw now", and it knows when a one-time animation is over. |
| `0xA9` | [Sheet Packing](chapter-0xA9-sheet-packing.md) | Pack rectangles into an atlas. A shelf packer puts each rectangle next to the last one, starts a new row when the current one is full, and refuses what cannot fit. |
| `0xAA` | [Tiled Schema](chapter-0xAA-tiled-schema.md) | Write down what a valid Tiled map looks like, and check real map files against those rules before the game uses them. |
| `0xAB` | [Map Metadata](chapter-0xAB-map-metadata.md) | Read the title, author, version and par time of a map out of its file, with safe defaults for whatever is missing. |
| `0xAC` | [Sound Export](chapter-0xAC-sound-export.md) | List the sounds the game expects in a manifest, and check that each file exists and really is an OGG file. |
| `0xAD` | [Sound Loading](chapter-0xAD-sound-loading.md) | Decode the sound files into memory and remember for every slot whether it worked. |
| `0xAE` | [Sound Playback](chapter-0xAE-sound-playback.md) | Play sounds by name. A request is accepted only if the slot exists and its file was loaded, and accepted requests are really heard. |
| `0xAF` | [Sound and Metadata Milestone](chapter-0xAF-sound-metadata-milestone.md) | Finish block 22 with one state that reads the label of a map, loads its sounds and plays them by name. |
| `0xB0` | [Content Table](chapter-0xB0-content-table.md) | Describe game content as rows in a table. Adding an enemy then means adding a row, not writing new code. |
| `0xB1` | [Content Validation](chapter-0xB1-content-validation.md) | Check a whole content table before the game uses it, and report the first problem with its row number and a clear message. |
| `0xB2` | [Content Loading](chapter-0xB2-content-loading.md) | Read content from a text file, so a value can change without compiling the game, and say exactly which line is wrong when one is. |
| `0xB3` | [Hot Reload](chapter-0xB3-hot-reload.md) | Reload content while the game runs. When the file changes, the new version is read, checked, and used only if all of it is good. |
| `0xB4` | [Content Packaging](chapter-0xB4-content-packaging.md) | Put several files into one package: a list of names, and all their bytes one after another. |
| `0xB5` | [Pack Reader](chapter-0xB5-pack-reader.md) | Turn a package into bytes, save it as a file, and read it back without trusting a single number in it. |
| `0xB6` | [Content Bundle](chapter-0xB6-content-bundle.md) | Bundle different files, texts and a sound, into one package with one call per file, and read a text back out. |
| `0xB7` | [Content Milestone](chapter-0xB7-content-milestone.md) | Finish block 23: one owner that packs the content, reads it back, checks it, puts it into use and follows every change of the file. |
| `0xB8` | [Add a Weapon](chapter-0xB8-add-a-weapon.md) | Add a weapon by writing one line in a text file, and fire it at a target. |
| `0xB9` | [Add an Enemy](chapter-0xB9-add-an-enemy.md) | Add an enemy by writing one line in a text file, and put it on the field with the hit points from that line. |
| `0xBA` | [Add a Level](chapter-0xBA-add-a-level.md) | Add a new kind of content, the level, and check that each level row has a map file that keeps its promise. |
| `0xBB` | [Document the Pipeline](chapter-0xBB-document-the-pipeline.md) | Let the pipeline describe itself: run load, validate, convert and bundle, and report for each step whether it was really done. |
| `0xBC` | [Content Tooling Review](chapter-0xBC-content-tooling-review.md) | Review a content file with a checklist, and give one clear verdict: may it ship or not? |
| `0xBD` | [Campaign Content](chapter-0xBD-campaign-content.md) | Build the campaign, the levels in the order of play, from the level rows of the content file. |
| `0xBE` | [Level List](chapter-0xBE-level-list.md) | Move a selection up and down through the campaign, with the last level leading back to the first. |
| `0xBF` | [Content Milestone Complete](chapter-0xBF-content-milestone-complete.md) | Finish block 24: from one content file, review the content, build the campaign, find the map of every level, and say with good reason "this can be played". |

## Part VII - The Full Game

| # | Title | What you learn |
|---|-------|----------------|
| `0xC0` | [Campaign Design](chapter-0xC0-campaign-design.md) | Plan a whole campaign before you build it. Six levels are written down as text plans, a script turns the plans into Tiled maps, and a small program shows every map from above with its doors, keys, enemies and exit. |
| `0xC1` | [Level One](chapter-0xC1-level-one.md) | Step into the first map. You see the Gatehouse through the eyes of the player, walk through its rooms, open doors, climb two steps, find a secret and leave through the exit. |
| `0xC2` | [Level Two](chapter-0xC2-level-two.md) | Fill the levels with things. Items lie on the floor and give health, armor, rounds, weapons and keys. |
| `0xC3` | [Level Three](chapter-0xC3-level-three.md) | Give the player four weapons. Bullets hit at once, pellets spread, rockets fly and explode. |
| `0xC4` | [Level Four](chapter-0xC4-level-four.md) | The enemies wake up. They see you, hear your shots, find their way around shelves and attack with a warning you can react to. |
| `0xC5` | [Level Five](chapter-0xC5-level-five.md) | The game gets sounds, and a second player. The bot is a piece of code that plays like you: it sees the level, sends commands, collects, fights and leaves. |
| `0xC6` | [Level Six](chapter-0xC6-level-six.md) | Meet the last guard. The sixth level is one big room with one big enemy. He has 900 health, throws three fireballs at once when he is angry, and the exit stays locked while he lives. |
| `0xC7` | [Campaign Flow](chapter-0xC7-campaign-flow.md) | Turn six levels into one game. You start in the Gatehouse with a pistol, carry your weapons and your wounds from level to level, try a level again when you die, and see your totals at the end. |
| `0xC8` | [Intro Screen](chapter-0xC8-intro-screen.md) | The game starts with a story. Its letters appear one after the other, like on an old typewriter, and then the first level begins. |
| `0xC9` | [Title Menu](chapter-0xC9-title-menu.md) | The program opens with a title and two rows, "New game" and "Quit". `Escape` stops a running level and shows the same menu over it. |
| `0xCA` | [Options Screen](chapter-0xCA-options-screen.md) | Volume, mouse speed, view angle and fullscreen can be changed in the game, and the program remembers them the next time it starts. |
| `0xCB` | [Key Binds](chapter-0xCB-key-binds.md) | The player chooses the keys for walking, turning, firing and using. A key that is already taken is swapped, so no action is ever left without a key. |
| `0xCC` | [Save Slots](chapter-0xCC-save-slots.md) | The player saves at any moment of a level into one of three slots and goes on from exactly there, even after switching the computer off. |
| `0xCD` | [End Screen](chapter-0xCD-end-screen.md) | After each level the player sees kills, items, secrets, time and score. After the last level the same screen shows the whole run, with a rank. |
| `0xCE` | [Shell Flow](chapter-0xCE-shell-flow.md) | All menus come from one table. Title, difficulty, load, save, options, keys, pause and defeat are rows of data, and one short function walks through them. |
| `0xCF` | [Shell Milestone](chapter-0xCF-shell-milestone.md) | The end of this part: a complete game, from the title to the ending and back. To prove it, a test presses the same menu keys as a player and lets the bot play all six levels, with a save, a load and a defeat on the way. |
| `0xD0` | [Weapon Balance](chapter-0xD0-weapon-balance.md) | Find out what each weapon really does. A program takes the weapons to a firing range, lets the bot aim, and prints damage per second and the time to kill for four distances. |
| `0xD1` | [Enemy Balance](chapter-0xD1-enemy-balance.md) | Measure how dangerous each enemy is. The bot fights every enemy alone, 25 times on each difficulty, and a report prints the health it lost. |
| `0xD2` | [Ammo Balance](chapter-0xD2-ammo-balance.md) | Find out if the levels hold the right amount of ammunition. A report counts every round that lies in a level, every round the bot takes, and every round it fires. |
| `0xD3` | [Pacing](chapter-0xD3-pacing.md) | See the rhythm of a level on one line. A program follows the bot through the campaign and writes one letter for every two seconds: F for a fight, w for walking, l for looking around. |
| `0xD4` | [Secrets](chapter-0xD4-secrets.md) | Check the secrets of the campaign. For every level a program finds the hidden door in the map, lists what lies behind it, and sends the bot in. |
| `0xD5` | [Difficulty Tuning](chapter-0xD5-difficulty-tuning.md) | Find out what "easy", "normal" and "hard" change. Two small tables in the code do all the work. |
| `0xD6` | [Playtest Notes](chapter-0xD6-playtest-notes.md) | Write a playtest log. Every important event of a run becomes one row in a file: a shot, a kill, a hit, an item. |
| `0xD7` | [Balance Milestone](chapter-0xD7-balance-milestone.md) | The balance milestone. We write down twelve promises about the finished game, each with a smallest and a largest value. |
| `0xD8` | [QA Checklist](chapter-0xD8-qa-checklist.md) | Before a game goes out to other people, somebody must check that everything works. Here that somebody is a program. |
| `0xD9` | [Bug Log](chapter-0xD9-bug-log.md) | Every program has bugs, and ours had some good ones. This lesson keeps a log of six real bugs from this project. |
| `0xDA` | [Polish Pass](chapter-0xDA-polish-pass.md) | The rules of our game are finished, but it feels a little dry. Now the screen shakes when a rocket explodes, flashes red when you are hurt and white when you pick something up. |
| `0xDB` | [Release Checklist](chapter-0xDB-release-checklist.md) | Soon other people will get our game. Before that we ask new questions: is every file really what its name says, is the license in every source, and did we leave our own saves in the folder? |
| `0xDC` | [Final QA](chapter-0xDC-final-qa.md) | All our tests so far try things that we thought of. The bugs that are left are the ones that nobody thought of. |
| `0xDD` | [Release Notes](chapter-0xDD-release-notes.md) | Players want to know what is new, and they do not want to read our code to find out. We keep one small text file with a line for every change, and a program turns it into release notes. |
| `0xDE` | [Version Number](chapter-0xDE-version-number.md) | Somebody writes: "The game does not load my save." The first question back is always the same: which version do you have? |
| `0xDF` | [Credits](chapter-0xDF-credits.md) | After the ending, names move slowly up the screen. That is an old custom, and it answers an honest question: who made this, and with what? |

## Part VIII - Ship It and Beyond

| # | Title | What you learn |
|---|-------|----------------|
| `0xE0` | [Frame Time](chapter-0xE0-frame-time.md) | The game is complete, so now we ask how fast it is. A number like "60 frames per second" hides the moments that hurt. |
| `0xE1` | [Memory Use](chapter-0xE1-memory-use.md) | Every picture, sound and level has to live somewhere while the game runs. We find out how many megabytes that is, which part is the largest, and whether the game loses memory over time. |
| `0xE2` | [Load Time](chapter-0xE2-load-time.md) | Between the double-click and the title menu the game loads everything it needs. We measure each part of that wait, find the slowest one, and learn why a first time is different from a second time. |
| `0xE3` | [Frame Budget](chapter-0xE3-frame-budget.md) | A frame has a fixed amount of time to spend, like pocket money. We divide it into updating, drawing and waiting, show in the running game how much is used, and find out what happens when the money is gone. |
| `0xE4` | [Profiling](chapter-0xE4-profiling.md) | "drawing is slow" is not precise enough to act on. A profiler tells us which function needs how much time. |
| `0xE5` | [Optimization](chapter-0xE5-optimization.md) | The profile says: drawing the walls takes most of the processor time, and we send the same walls again in every frame. |
| `0xE6` | [Performance Milestone](chapter-0xE6-performance-milestone.md) | We have measured time, memory and loading. Now we decide what is good enough. We write down five limits, let the bot play the whole campaign, and let the program say "met" or "missed". |
| `0xE7` | [Performance Review](chapter-0xE7-performance-review.md) | A game rarely becomes slow in one day. It loses a little with every change, and nobody notices. |
| `0xE8` | [Package Manifest](chapter-0xE8-package-manifest.md) | The game needs 35 files besides the program. If one is missing, the finished game from `0xDF` closes without a word and even reports success. |
| `0xE9` | [Build Script](chapter-0xE9-build-script.md) | Making a release by hand means a dozen steps, and one forgotten step ends up at the player. |
| `0xEA` | [App Bundle](chapter-0xEA-app-bundle.md) | Turn the program and its files into one thing that looks like an app on a Mac: `kENGINE.app`. |
| `0xEB` | [App Icon](chapter-0xEB-app-icon.md) | Make the icon that players click on. One picture of 1024 x 1024 pixels becomes ten pictures in one file, and macOS shows the one that fits. |
| `0xEC` | [Asset Paths](chapter-0xEC-asset-paths.md) | Make the game find its files no matter who starts it and from where, and give saves, options and keys a proper home. |
| `0xED` | [Self-Contained Libraries](chapter-0xED-self-contained-libraries.md) | Make an app that needs nothing but macOS. So far it starts only on a computer where raylib is installed. |
| `0xEE` | [Code Signing and Release](chapter-0xEE-code-signing-and-release.md) | Seal the app so that every change is noticed, pack it into one file that can be handed out, and write down its checksum. |
| `0xEF` | [Packaging Milestone](chapter-0xEF-packaging-milestone.md) | Bring the whole part together. One command tests the game, builds it, puts it into an app, seals it, packs it, unpacks it in a strange place and starts it there. |
| `0xF0` | [Mod Support](chapter-0xF0-mod-support.md) | Let players change the game without touching our files. A folder with pictures, sounds or maps in it, put into the right place, replaces the originals. |
| `0xF1` | [Map Packs](chapter-0xF1-map-packs.md) | Play campaigns that other people made. A map pack is a folder with maps and a small text list. |
| `0xF2` | [The Engine Library](chapter-0xF2-engine-library.md) | Cut the reusable part out of the game. At the end there is one file, `libkengine.a`, and a folder with 25 headers. |
| `0xF3` | [A Second Game](chapter-0xF3-a-second-game.md) | Build a small, complete game on the library, and not another shooter. *Lantern Cave* is seen from above and played in turns. |
| `0xF4` | [API Documentation](chapter-0xF4-api-documentation.md) | Write a reference for the library, a list of every function with its meaning and its parameters. |
| `0xF5` | [Demo Replay](chapter-0xF5-demo-replay.md) | Record a level while you play it, and watch it again, step by step and exactly. The file is small, because it holds only what you pressed and not what you saw. |
| `0xF6` | [Save Migration](chapter-0xF6-save-migration.md) | Change the format of the save files without losing a single saved game. An old file is converted step by step when it is loaded, and the old one is kept beside the new. |
| `0xF7` | [Beyond Milestone](chapter-0xF7-beyond-milestone.md) | Use everything of this part at the same time, as one player would. A single test plays the role of that player. |
| `0xF8` | [Appendix: Build and Make](chapter-0xF8-appendix-build-and-make.md) | Look up every compiler flag and every make rule of this book in one place, and find out with one command whether your computer has all the tools. |
| `0xF9` | [Appendix: raylib](chapter-0xF9-appendix-raylib.md) | Find every raylib function this book calls, what it does, and the lesson that explains it. |
| `0xFA` | [Appendix: Aseprite](chapter-0xFA-appendix-aseprite.md) | Look up every Aseprite command and every script function this book uses, and draw, export and check a small animated coin with them. |
| `0xFB` | [Appendix: Tiled](chapter-0xFB-appendix-tiled.md) | Look up everything a map of this book may contain, build a small level by hand, and let a program find the mistakes in it. |
| `0xFC` | [Appendix: lldb](chapter-0xFC-appendix-lldb.md) | Find three planted bugs with a debugger and three checking tools, and look up the commands later. |
| `0xFD` | [Appendix: Glossary](chapter-0xFD-appendix-glossary.md) | Look up any word this book has defined, on a page or with a program. By the end you will be able to read a table from a text file, search it, and keep a list of more than a thousand entries in order without sorting it by hand. |
| `0xFE` | [The Road to kDOOM](chapter-0xFE-the-road-to-kdoom.md) | See how much of a real Doom engine you already know, and write a small file in the format that Doom has used since 1993. |
| `0xFF` | [The Last Lesson](chapter-0xFF-the-last-lesson.md) | Look back at what was built, count it honestly, name what is missing, and choose what to do next. |
