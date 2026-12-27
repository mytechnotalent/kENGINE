# kENGINE Glossary

Every word that a lesson of the kENGINE book defines under *New words*, from A to Z. Each word has one meaning and a link to the lesson that uses it first. Search this page with your editor, or ask the program of [Lesson 0xFD](../../CHAPTERS/chapter-0xFD-appendix-glossary.md): `./word ring buffer`.

<!-- begin words -->
## Numbers and signs

| Word | Meaning | Lesson |
| --- | --- | --- |
| `*` | Dereference: read or write the value at a pointer | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| `&` | Address-of: produce a pointer to a variable | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| `->` | Dereference a struct pointer and take a member | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| `..` | The name for "one folder up" | [0xF0](../../CHAPTERS/chapter-0xF0-mod-support.md) |
| `.bss` | The section for zero-initialized globals and statics | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| `.icns` | The file format of macOS for icons, many pictures in one file | [0xEB](../../CHAPTERS/chapter-0xEB-app-icon.md) |
| `@2x` | An ending that means "for a Retina screen" | [0xEB](../../CHAPTERS/chapter-0xEB-app-icon.md) |

## A

| Word | Meaning | Lesson |
| --- | --- | --- |
| A* | Dijkstra plus a goal heuristic | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| AABB | Axis-aligned bounding box: a rectangle or box whose sides are parallel to the axes, used for quick collision tests | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| absolute path | A file name that begins at the top of the disk | [0xEC](../../CHAPTERS/chapter-0xEC-asset-paths.md) |
| absorb | To take a part of a hit, as armor does, so that less of it reaches the health | [0x8A](../../CHAPTERS/chapter-0x8A-damage-and-armor.md) |
| acceptance test | Does the pipeline accept or reject this | [0x67](../../CHAPTERS/chapter-0x67-map-tests.md) |
| accumulator | A variable that collects frame time until there is enough for one fixed step | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| achievement | Persistent reward outside the level | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| acquire / release | To add one user of a shared resource, and to remove one; at zero users it can be unloaded | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| action | A named thing the player can do, such as jump, independent of the key for it | [0x0A](../../CHAPTERS/chapter-0x0A-input-mapping.md) |
| action id | The name of an action in code, used instead of a key | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| action leaf | Does something, may run for several ticks | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| action map | Bindings from raw sources to logical actions | [0x7A](../../CHAPTERS/chapter-0x7A-gamepad-mapping.md) |
| active | The slot in use at the moment | [0x87](../../CHAPTERS/chapter-0x87-weapon-switching.md) |
| ad-hoc signature | A seal without a name on it | [0xEE](../../CHAPTERS/chapter-0xEE-code-signing-and-release.md) |
| ad-hoc signing | Code signature with no identity | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| adapter | Code translating one interface into another | [0x62](../../CHAPTERS/chapter-0x62-geometry-from-map.md) |
| additive | A way of blending that adds the colors, so overlapping lights get brighter | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| additive blending | Colors add, for sparks and glows | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| additive grain | Random grain that is added to the brightness of a picture | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| address-of `&` | The operator that produces a pointer to a variable | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| admissible | A heuristic that never overestimates | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| advance | How far the pen moves to the right after it draws a character | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| affine transform | Linear transform plus translation | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| AI speed limit | Cap that keeps the opponent beatable | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| aim vector | Unit direction the player points | [0x82](../../CHAPTERS/chapter-0x82-pistol.md) |
| alert | The state of an enemy that heard something and listens | [0x90](../../CHAPTERS/chapter-0x90-enemy-ai-states.md) |
| alias | A second handle that plays the same samples | [0xAE](../../CHAPTERS/chapter-0xAE-sound-playback.md) |
| aliasing | Two pointers to the same memory as different types | [0x62](../../CHAPTERS/chapter-0x62-geometry-from-map.md) |
| alignment | The rule that a value must stand at an address that is a multiple of its size | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| alpha | The part of a color that says how solid it is, from 0 for see-through to 1 for solid; in the game loop, also the fraction between two steps | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| alpha blending | Mixing a color with what is behind it, by its alpha | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| alpha test | Throwing away pixels that are see-through enough, instead of blending them | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| alpha-to-coverage | A way to dither soft edges in the graphics card, together with anti-aliasing | [0x4C](../../CHAPTERS/chapter-0x4C-alpha-cutout.md) |
| ambient | The least light a shadow still gets | [0x5D](../../CHAPTERS/chapter-0x5D-sprite-lighting.md) |
| ammo | Rounds that can still be fired | [0x81](../../CHAPTERS/chapter-0x81-weapon-base.md) |
| ammo budget | The shells a level gives, compared with the shells it needs | [0x8F](../../CHAPTERS/chapter-0x8F-combat-and-items-milestone.md) |
| amortized | Average cost over many operations | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| amount | Perceptual shake, trauma squared | [0x56](../../CHAPTERS/chapter-0x56-screen-shake.md) |
| amplitude | How far a wave swings from its middle; in a sound it is heard as loudness | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| anchor | The point or edge from which other positions are measured | [0x84](../../CHAPTERS/chapter-0x84-weapon-view-bob.md) |
| AND / OR | The operators that test and set bits | [0x8C](../../CHAPTERS/chapter-0x8C-keys-and-locked-doors.md) |
| angular velocity | How quickly a view or a body turns, in angle per second | [0x85](../../CHAPTERS/chapter-0x85-weapon-sway.md) |
| animation | A sequence of pictures shown over time so that something seems to move | [0x08](../../CHAPTERS/chapter-0x08-sprite-animation.md) |
| animation event | A callback at a specific frame | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| anisotropic | Extra samples along the stretched direction | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| API | All functions, types and constants a library offers; short for application programming interface | [0xF4](../../CHAPTERS/chapter-0xF4-api-documentation.md) |
| app bundle | A folder with the ending `.app` that macOS shows as one single thing | [0xEA](../../CHAPTERS/chapter-0xEA-app-bundle.md) |
| application icon | The picture that stands for the program | [0xA5](../../CHAPTERS/chapter-0xA5-icon.md) |
| archetype | A set of components that describes a kind of entity | [0x31](../../CHAPTERS/chapter-0x31-entity-component-system.md) |
| archive | Many files packed into one | [0xE9](../../CHAPTERS/chapter-0xE9-build-script.md) |
| area-weighted | Probability proportional to area | [0x7C](../../CHAPTERS/chapter-0x7C-particle-emitters.md) |
| arena | One block of memory that is handed out piece by piece and given back all at once | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| arm | One of the four lines of a crosshair | [0x93](../../CHAPTERS/chapter-0x93-hud-and-status-bar.md) |
| armory | A room full of weapons before a fight | [0xC6](../../CHAPTERS/chapter-0xC6-level-six.md) |
| array | Many values of one type in a row, indexed by number | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| arrow `->` | Reach a struct member through a pointer | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| arsenal | The collection of weapons you own | [0x87](../../CHAPTERS/chapter-0x87-weapon-switching.md) |
| art resolution | The number of pixels for which the art was drawn, before it is scaled up | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| ASCII | The first 128 codepoints, one byte each | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| asleep | Present in the world but not acting yet | [0x97](../../CHAPTERS/chapter-0x97-gameplay-milestone.md) |
| aspect ratio | Width divided by height | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| assert | Stop the program when an invariant is false | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| assertion | A condition that must be true; the program stops when it is not | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| asset | A file the game loads, such as a picture, a sound or a map | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| asset pack | One file that holds many assets | [0x66](../../CHAPTERS/chapter-0x66-asset-packing.md) |
| asymmetric smoothing | Smoothing with one speed for growing and another for shrinking | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| atan2 | Angle from a pair of coordinates, with quadrant | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| atlas | One large picture that holds many small ones | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| atlas cell | The part of an atlas that holds one picture | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| atmospheric perspective | The real-world haze this imitates | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| atomic | Done completely or not at all, never halfway | [0x9C](../../CHAPTERS/chapter-0x9C-save-game.md) |
| atomic save | Write a temp file, rename over the original | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| attack range | How close an enemy must be to attack | [0x8D](../../CHAPTERS/chapter-0x8D-enemy-state-machine.md) |
| attenuation | Getting weaker with distance | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| attribute | One value stored for every corner of a mesh, such as its position | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| audio device | The part of the computer that plays sound | [0xAD](../../CHAPTERS/chapter-0xAD-sound-loading.md) |
| audit | To check afterwards what really happened | [0xBB](../../CHAPTERS/chapter-0xBB-document-the-pipeline.md) |
| authored data | Data a person made in a tool, not data a program worked out | [0x65](../../CHAPTERS/chapter-0x65-tiled-objects-as-entities.md) |
| avalanche | Mixing so one input bit flips many output bits | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| average | The sum of all values divided by how many there are | [0xD0](../../CHAPTERS/chapter-0xD0-weapon-balance.md) |
| average / max / min | Aggregate statistics of the window | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| awake | The state of an enemy that has noticed the player | [0x8F](../../CHAPTERS/chapter-0x8F-combat-and-items-milestone.md) |
| axial deadzone | A dead zone tested for each axis of a stick alone | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| axis | The movement on one dimension, -1, 0 or 1 | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |

## B

| Word | Meaning | Lesson |
| --- | --- | --- |
| backspace | Remove the character before the cursor | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| backtrace | A printed view of the call stack | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| backup | A copy that is kept in case something goes wrong | [0xF6](../../CHAPTERS/chapter-0xF6-save-migration.md) |
| balance | How well strengths, costs and dangers fit together so that a game is hard but fair | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| banding | Visible steps in what should be a smooth change of brightness | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| base direction | The direction particles take on average | [0x7C](../../CHAPTERS/chapter-0x7C-particle-emitters.md) |
| base palette | The palette as it was loaded, before any effect changes it | [0x76](../../CHAPTERS/chapter-0x76-palette-cycling.md) |
| baseline | The first observed value, not a change | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| basis vector | One of the unit axes, `(1,0)` or `(0,1)` | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| batch | Geometry submitted together under one state | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| batch flush | Ending a batch because the state changed | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| batch mode | Running without a window, for scripts | [0xFA](../../CHAPTERS/chapter-0xFA-appendix-aseprite.md) |
| batching | Grouping draws to reduce state changes | [0x45](../../CHAPTERS/chapter-0x45-billboards-and-sorting.md) |
| Bayer matrix | A small square of numbers that says in which order dots of a dither pattern turn on | [0x4C](../../CHAPTERS/chapter-0x4C-alpha-cutout.md) |
| bearing | Offset from the pen to the glyph | [0x2E](../../CHAPTERS/chapter-0x2E-font-packing.md) |
| behavior tree | A way to describe the thinking of an enemy as a tree of small steps, each of which succeeds, fails or goes on | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| benchmark | A timed, comparable measurement | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| best so far | The scan that keeps only the nearest | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| BFS | Breadth-first search: visiting a grid in waves, one step farther each time, which finds shortest ways | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| bias | Some answers coming up more often than others | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| big-endian | Writing a number with its biggest part first, as we write 742 | [0xEB](../../CHAPTERS/chapter-0xEB-app-icon.md) |
| bilinear | A mix of the four nearest values, weighted by distance | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| billboard | A flat picture that always turns to face the camera | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| billboard sorting | Far-to-near order for alpha blending | [0x5F](../../CHAPTERS/chapter-0x5F-3d-milestone.md) |
| binary mode | Opening a file so that no byte is changed on the way | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| bind | The connection between an action and a key | [0xCB](../../CHAPTERS/chapter-0xCB-key-binds.md) |
| binding | The link between an action and the key for it | [0x0A](../../CHAPTERS/chapter-0x0A-input-mapping.md) |
| bit | One yes or no inside a number | [0xC5](../../CHAPTERS/chapter-0xC5-level-five.md) |
| bit depth | How many bits each sample of a sound has; 16 in this book | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| bit shift | Moving a 1 left to pick its position | [0x8C](../../CHAPTERS/chapter-0x8C-keys-and-locked-doors.md) |
| bitmask | A whole number whose bits each stand for one yes or no | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| blackboard | Values that all parts of an enemy's thinking can read and write | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| blast radius | How far an explosion reaches | [0xC3](../../CHAPTERS/chapter-0xC3-level-three.md) |
| bleeding | Colors of a neighbor picture showing up at the edge of a sprite | [0x2E](../../CHAPTERS/chapter-0x2E-font-packing.md) |
| blend | To mix two values or colors step by step | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| blend equation | The rule that joins the new color with the old one: add, subtract, smallest or largest | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| blend factor | Multiplier for source or destination | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| blend weight | 1 at the switch, 0 when the fade ends | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| blob | A run of bytes without any structure of its own | [0x66](../../CHAPTERS/chapter-0x66-asset-packing.md) |
| block | A group of things handled together, such as the lessons of one topic | [0x2C](../../CHAPTERS/chapter-0x2C-audio-mixer.md) |
| blocking | Whether the mover still blocks passage | [0x5A](../../CHAPTERS/chapter-0x5A-door-and-lift-animation.md) |
| bloom | Bright areas blurred and added back | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| blue noise | Noise with a high-frequency spectrum | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| body | The square the player fills on the map, 0.6 units wide | [0xC1](../../CHAPTERS/chapter-0xC1-level-one.md) |
| bookkeeping | Writing down what comes in and what goes out, so that the sum fits | [0xD2](../../CHAPTERS/chapter-0xD2-ammo-balance.md) |
| boolean | A value that is either true or false | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| boom | Distance from the pivot to the camera | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| borrow | Holding a pointer without owning | [0x89](../../CHAPTERS/chapter-0x89-projectiles.md) |
| borrowed name | A pointer the cache does not own | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| borrowed slice | A pointer into text that belongs to somebody else | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| boss | One strong enemy who guards something | [0xC6](../../CHAPTERS/chapter-0xC6-level-six.md) |
| bot | A program that plays the game | [0x8F](../../CHAPTERS/chapter-0x8F-combat-and-items-milestone.md) |
| boundary | Where outside data enters the program | [0xAA](../../CHAPTERS/chapter-0xAA-tiled-schema.md) |
| bounded | Having a largest size | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| bounded string | A string with a maximum size | [0xAB](../../CHAPTERS/chapter-0xAB-map-metadata.md) |
| bounding sphere | The smallest easy sphere around an object, for quick tests | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| bounds | The limits of the grid | [0xA5](../../CHAPTERS/chapter-0xA5-icon.md) |
| bounds check | Is the place still inside the buffer? asked before reading | [0xB5](../../CHAPTERS/chapter-0xB5-pack-reader.md) |
| branch | A movable name for a line of commits | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| breakpoint | A marker that stops the program when execution reaches it | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| broad phase | A quick first test that throws out pairs which cannot touch | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| bruiser | A slow, tough, hard-hitting enemy | [0x91](../../CHAPTERS/chapter-0x91-three-enemy-types.md) |
| BSP | DOOM's tree for ordering sectors and walls | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| BSP tree | A map cut into small pieces by a tree of straight lines | [0xFE](../../CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) |
| bucket | List of items sharing a hash value | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| bucket / slot | One place in a hash table | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| budget | The most time or memory something may use | [0xE3](../../CHAPTERS/chapter-0xE3-frame-budget.md) |
| buffer | A piece of memory that holds data for a while | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| bug | A mistake in a program that makes it do the wrong thing | [0xD9](../../CHAPTERS/chapter-0xD9-bug-log.md) |
| build script | A script that makes the finished program in the right order | [0xE9](../../CHAPTERS/chapter-0xE9-build-script.md) |
| bump allocator | Allocation by moving the offset forward | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| bundle | A folder that macOS shows and starts as one app | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| bundle identifier | The unique name of a Mac app, such as com.example.kengine | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| burst | Several things sent out at once, such as shots or particles | [0x7C](../../CHAPTERS/chapter-0x7C-particle-emitters.md) |
| busy | Said of a sector that a body touches | [0xC1](../../CHAPTERS/chapter-0xC1-level-one.md) |
| BVH | Bounding volume hierarchy for acceleration | [0x49](../../CHAPTERS/chapter-0x49-raycasts-and-picking.md) |
| by value | Handing over a copy instead of an address | [0x98](../../CHAPTERS/chapter-0x98-victory-screen.md) |
| byte | A number from 0 to 255, the smallest piece of a file; written with two hexadecimal digits | [0xCC](../../CHAPTERS/chapter-0xCC-save-slots.md) |
| byte-identical | Two files that do not differ in a single byte | [0xC0](../../CHAPTERS/chapter-0xC0-campaign-design.md) |

## C

| Word | Meaning | Lesson |
| --- | --- | --- |
| cache | Storage that avoids loading twice | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| cache locality | How well memory access fits the cache | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| cached | Kept for the next time instead of made again | [0xE5](../../CHAPTERS/chapter-0xE5-optimization.md) |
| call stack | The chain of frames, innermost first | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| callback | A function you hand over so that somebody else can call it | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| caller | The code that calls a function | [0x9D](../../CHAPTERS/chapter-0x9D-load-game.md) |
| camera fade | Making the player see-through when the camera comes too close | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| camera lag | Smoothing that trails the target | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| camera shake | Offsetting the camera instead of the scene | [0x56](../../CHAPTERS/chapter-0x56-screen-shake.md) |
| campaign | All levels in the order in which they are played | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| cancel window | When one move may chain into another | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| canvas | The area on which you draw | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| cap | The largest value something may have | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| capacity | How many elements or bytes fit | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| capacity-fill | Write at most `max` items, return the count | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| capstone | A final project combining earlier material | [0x3F](../../CHAPTERS/chapter-0x3F-part-ii-review.md) |
| caret | The blinking cursor drawn on screen | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| carried player | Someone who brings everything from the last level | [0xD2](../../CHAPTERS/chapter-0xD2-ammo-balance.md) |
| carry | To take something along, such as a rider on a platform or ammunition into the next level | [0x6B](../../CHAPTERS/chapter-0x6B-lifts-and-stairs.md) |
| carve | Start with solid rock and cut the rooms out | [0xC0](../../CHAPTERS/chapter-0xC0-campaign-design.md) |
| case | One named test | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| cast | Converting a value from one type to another: `(float)800` | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| catch-up | Running several steps in a row after a slow frame | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| cause | The mistake in the code behind it | [0xD9](../../CHAPTERS/chapter-0xD9-bug-log.md) |
| ceiling height | How high the ceiling of a sector is | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| cel | The picture of one layer in one frame | [0xFA](../../CHAPTERS/chapter-0xFA-appendix-aseprite.md) |
| cell | One square of the map, one unit wide | [0xC0](../../CHAPTERS/chapter-0xC0-campaign-design.md) |
| cell center | The middle of a cell, at its column and row plus 0.5 | [0x5D](../../CHAPTERS/chapter-0x5D-sprite-lighting.md) |
| cell size | Grid resolution in world units | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| centered | With the same free space left and right | [0x98](../../CHAPTERS/chapter-0x98-victory-screen.md) |
| chain | Sequence of effects started by one event | [0x6E](../../CHAPTERS/chapter-0x6E-trigger-chaining.md) |
| chaining | Resolving collisions with a linked list | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| channel | One part of a signal or color: left or right in a sound; red, green, blue or alpha in a picture | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| character | One symbol, such as `A` or `#` | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| chase | To run after the player | [0x8D](../../CHAPTERS/chapter-0x8D-enemy-state-machine.md) |
| check | One condition inside a test | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| checklist | A list of things to look at, each with a yes or no | [0xBC](../../CHAPTERS/chapter-0xBC-content-tooling-review.md) |
| checkpoint save | A save of what was earned, not of the exact moment | [0x9F](../../CHAPTERS/chapter-0x9F-gameplay-milestone.md) |
| checksum | A number calculated from all bytes, stored to notice damage | [0xCC](../../CHAPTERS/chapter-0xCC-save-slots.md) |
| checksum, or hash | A short number calculated from a whole file; change one letter, and it is a different number | [0xEE](../../CHAPTERS/chapter-0xEE-code-signing-and-release.md) |
| choke | How narrow the cone of a shotgun is | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| chunk | A piece of a file with a name, a size and its data | [0x1C](../../CHAPTERS/chapter-0x1C-lmms-basics.md) |
| circle-circle test | Compare center distance to summed radii | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| circle-rect test | Closest point on the rectangle | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| clamp | To force a value into a range | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| clamp by length | Cap a vector's magnitude, keep its direction | [0x85](../../CHAPTERS/chapter-0x85-weapon-sway.md) |
| clamp resolution | Repairing an overlap by moving a body to the nearest free place | [0x68](../../CHAPTERS/chapter-0x68-sector-floors-and-ceilings.md) |
| clamping | Keeping the view inside the world | [0x78](../../CHAPTERS/chapter-0x78-camera-follow.md) |
| classification | Deciding a file's kind from its name | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| cleanup path | Code that frees acquired resources | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| climbable | Every rise within the step limit | [0x6C](../../CHAPTERS/chapter-0x6C-stairs-and-steps.md) |
| clip | One named animation: frames, rate, mode | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| clip space | After projection, before the perspective divide | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| clipping | What happens when a sound is louder than its numbers allow and its tops are cut off | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| clone | Copy a repository with its history | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| closest point | Nearest point of a box to a point | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| closing speed | How fast the distance between two things shrinks | [0xD1](../../CHAPTERS/chapter-0xD1-enemy-balance.md) |
| clustering | Runs of occupied slots that grow | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| coalescing | Merging repeated events into one | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| code signature | A seal: checksums of everything in the app, stored inside the app | [0xEE](../../CHAPTERS/chapter-0xEE-code-signing-and-release.md) |
| codec | Code that turns values into bytes and bytes into values; short for coder and decoder | [0xCC](../../CHAPTERS/chapter-0xCC-save-slots.md) |
| codepoint | The number identifying a character in Unicode | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| collision | Two things touching; in a hash table, two keys that want the same place | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| color cube | All combinations of a few steps of red, green and blue | [0xA0](../../CHAPTERS/chapter-0xA0-palette.md) |
| color reduction | Changing a picture so that it uses only the colors of a palette | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| color space | A mapping between numbers and light | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| colorblind palette | A palette for people who see some colors as alike | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| colormap | DOOM's table that turns a color and a light level into a darker color | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| combo | Ordered sequence of actions in a window | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| comfort options | Player settings to reduce motion | [0x56](../../CHAPTERS/chapter-0x56-screen-shake.md) |
| command | A small message that says what should be done, without naming a key | [0x8F](../../CHAPTERS/chapter-0x8F-combat-and-items-milestone.md) |
| command line | A program started by typing its name and options, without clicking | [0xFA](../../CHAPTERS/chapter-0xFA-appendix-aseprite.md) |
| comment | A line for people that the program skips | [0xB2](../../CHAPTERS/chapter-0xB2-content-loading.md) |
| commit | One saved state of a project in git, with a message | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| commutative | Order does not matter; matrices are *not* | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| commutativity | Whether order changes the result | [0x53](../../CHAPTERS/chapter-0x53-post-fx-chain.md) |
| compact | To close the holes in an array | [0xB9](../../CHAPTERS/chapter-0xB9-add-an-enemy.md) |
| comparison function | A function that tells `qsort` which of two things comes first | [0xFD](../../CHAPTERS/chapter-0xFD-appendix-glossary.md) |
| comparison key | A changed copy of a word that is used only for comparing, here in small letters and without marks | [0xFD](../../CHAPTERS/chapter-0xFD-appendix-glossary.md) |
| compatible | Able to work together; here a game that can load an older save | [0xDE](../../CHAPTERS/chapter-0xDE-version-number.md) |
| completion | The part of the secrets, kills and items that was found | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| complexity | How cost grows with input size | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| component | One part of a whole: x or y of a vector, or one kind of data of an entity | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| component mapping | Properties to component fields | [0x65](../../CHAPTERS/chapter-0x65-tiled-objects-as-entities.md) |
| component mask | Bits for the components an entity has | [0x64](../../CHAPTERS/chapter-0x64-entity-spawning.md) |
| compose | To build something large from smaller parts | [0xAF](../../CHAPTERS/chapter-0xAF-sound-metadata-milestone.md) |
| composite | Node with children: sequence, selector | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| composition | Joining parts, or matrices, into one | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| compound literal | Building an unnamed value on the spot: `(Vector2){10, 20}` | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| compressed | Stored in fewer bytes by describing repetitions | [0xE1](../../CHAPTERS/chapter-0xE1-memory-use.md) |
| condition | A test on a breakpoint: stop only when it is true | [0xFC](../../CHAPTERS/chapter-0xFC-appendix-lldb.md) |
| condition leaf | Returns success or failure, no side effects | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| cone | The angular region the pellets cover | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| conservative test | Never rejects something visible | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| `const` | A promise not to modify through this name or pointer | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| constant factor | The fixed cost hidden by big-O | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| constant-power pan | Pan law keeping total power even | [0x2C](../../CHAPTERS/chapter-0x2C-audio-mixer.md) |
| consume | To use something up, such as a key press or an item | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| consumer | Code that takes events out of a queue | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| content | Game data like items and enemies | [0xB0](../../CHAPTERS/chapter-0xB0-content-table.md) |
| content row | One entry in a table of content | [0xB8](../../CHAPTERS/chapter-0xB8-add-a-weapon.md) |
| context | The memory in which OpenGL keeps its state for one program | [0xE0](../../CHAPTERS/chapter-0xE0-frame-time.md) |
| continue | In a debugger, to run until the next stop; in a game, to use a try and keep going | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| contract | An agreement between producer and consumer | [0xAA](../../CHAPTERS/chapter-0xAA-tiled-schema.md) |
| controller | Code turning intent into state changes | [0x80](../../CHAPTERS/chapter-0x80-player-controller.md) |
| convert | To change data from one form into another | [0xB8](../../CHAPTERS/chapter-0xB8-add-a-weapon.md) |
| cooldown | The time that must pass before an action works again | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| copy | Giving the enemy its own stats at spawn | [0x91](../../CHAPTERS/chapter-0x91-three-enemy-types.md) |
| coroutine | Code that suspends and resumes | [0x6E](../../CHAPTERS/chapter-0x6E-trigger-chaining.md) |
| cost | The health a fight takes from the player | [0xD1](../../CHAPTERS/chapter-0xD1-enemy-balance.md) |
| count | The number of elements currently in use | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| count / size | How many elements are in use | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| cover | Something solid to stand behind | [0xC6](../../CHAPTERS/chapter-0xC6-level-six.md) |
| coverage | The part of the code that the tests run | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| coyote time | Forgiving a jump pressed moments after leaving ground | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| CRC-32 | A well-known checksum of 32 bits, used by PNG and ZIP | [0xCC](../../CHAPTERS/chapter-0xCC-save-slots.md) |
| CRC32 | A 32-bit checksum that finds damaged bytes | [0x9C](../../CHAPTERS/chapter-0x9C-save-game.md) |
| credits | The list of everybody and everything that helped to make the game | [0xDF](../../CHAPTERS/chapter-0xDF-credits.md) |
| cross product | A calculation that gives a vector at a right angle to two others | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| cross-check | Compare two sources that should say the same | [0xBA](../../CHAPTERS/chapter-0xBA-add-a-level.md) |
| crossfade | Blend from the old clip to the new | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| crossfire | Shots from more than one side | [0xC3](../../CHAPTERS/chapter-0xC3-level-three.md) |
| crosshair | The mark in the middle of the view that shows where you aim | [0x93](../../CHAPTERS/chapter-0x93-hud-and-status-bar.md) |
| crossover point | Input size where one approach overtakes another | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| crusher | Door that damages while closing | [0x6A](../../CHAPTERS/chapter-0x6A-doors-as-sectors.md) |
| CSV | Comma-separated values: a text file with one row per line and commas between the columns | [0xD6](../../CHAPTERS/chapter-0xD6-playtest-notes.md) |
| culling | Skipping what cannot be seen | [0x40](../../CHAPTERS/chapter-0x40-mesh-basics.md) |
| cursor | The place in a text or a list where the next change happens | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| custom property | A name with a value that you add to something in Tiled | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| cut | A camera change without any movement between | [0x57](../../CHAPTERS/chapter-0x57-camera-transitions.md) |
| cutout | A picture whose pixels are either solid or see-through, nothing between | [0x4C](../../CHAPTERS/chapter-0x4C-alpha-cutout.md) |
| cutscene | A short scene that plays by itself | [0x57](../../CHAPTERS/chapter-0x57-camera-transitions.md) |
| cycle | One full pass of something that repeats | [0x08](../../CHAPTERS/chapter-0x08-sprite-animation.md) |

## D

| Word | Meaning | Lesson |
| --- | --- | --- |
| damage flash | A variant shown briefly on hit | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| damage per second, DPS | Health a weapon takes away in one second of firing | [0xD0](../../CHAPTERS/chapter-0xD0-weapon-balance.md) |
| damaged | There, but not with the right bytes | [0xE8](../../CHAPTERS/chapter-0xE8-package-manifest.md) |
| dangling pointer | A pointer to memory that was already given back | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| data-driven | Steered by data in tables or files, not by code for every case | [0x62](../../CHAPTERS/chapter-0x62-geometry-from-map.md) |
| data-oriented design | Organize data for the systems that walk it | [0x31](../../CHAPTERS/chapter-0x31-entity-component-system.md) |
| DAW | Digital audio workstation: a program for making music and sound | [0x1C](../../CHAPTERS/chapter-0x1C-lmms-basics.md) |
| dBFS | Decibels relative to full scale | [0x2C](../../CHAPTERS/chapter-0x2C-audio-mixer.md) |
| DDA | Jumping cell to cell along a ray | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| dead state | A state that nothing leaves | [0x8D](../../CHAPTERS/chapter-0x8D-enemy-state-machine.md) |
| dead zone | A range that is ignored, such as tiny movements of a stick | [0x78](../../CHAPTERS/chapter-0x78-camera-follow.md) |
| deadzone | Another spelling of dead zone: the middle of a stick that counts as zero | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| debounce | To treat many changes in a short time as one | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| debug draw | Overlay API for internal shapes and values | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| debug information | The address-to-source map written by `-g` | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| debugger | A program that controls another program to inspect it | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| decay | Getting smaller over time | [0x56](../../CHAPTERS/chapter-0x56-screen-shake.md) |
| declaration | A promise that a name exists, with its type | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| decode | Unpack a compressed file into plain numbers | [0xAD](../../CHAPTERS/chapter-0xAD-sound-loading.md) |
| decorator | Node wrapping one child: inverter, repeat | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| decouple | To keep two parts from depending on each other | [0xAC](../../CHAPTERS/chapter-0xAC-sound-export.md) |
| decoupling | Producers and consumers do not reference each other | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| default | The value used when nobody chose one | [0x65](../../CHAPTERS/chapter-0x65-tiled-objects-as-entities.md) |
| defaults | The values of a fresh start | [0x9D](../../CHAPTERS/chapter-0x9D-load-game.md) |
| deferred transition | Recording a switch to perform later | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| definition | The place where a function or value is really written, not only named; in tables, the fixed facts about one kind of thing | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| degenerate | Input where a formula breaks (zero velocity) | [0x7D](../../CHAPTERS/chapter-0x7D-particle-shapes.md) |
| degenerate case | Input where a formula divides by zero or loses meaning | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| delete | Remove the character at the cursor | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| delta | A difference between two values | [0x6B](../../CHAPTERS/chapter-0x6B-lifts-and-stairs.md) |
| demand | What a level asks of the player, for example in ammunition | [0xD2](../../CHAPTERS/chapter-0xD2-ammo-balance.md) |
| demo | A recorded game that the program plays again | [0xF5](../../CHAPTERS/chapter-0xF5-demo-replay.md) |
| dense range | Live particles packed at the front | [0x7F](../../CHAPTERS/chapter-0x7F-particle-pool-revisit.md) |
| density | How thick fog is | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| dependency | Something that another thing needs | [0xF2](../../CHAPTERS/chapter-0xF2-engine-library.md) |
| deployment target | The oldest version of the system a program was built for | [0xED](../../CHAPTERS/chapter-0xED-self-contained-libraries.md) |
| depth | How many screens are on the stack | [0x94](../../CHAPTERS/chapter-0x94-menus-and-screens.md) |
| depth buffer | A picture that holds how far away each pixel is, so that near things hide far ones | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| depth pre-pass | Drawing depth first, then shading visible fragments | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| depth test | Comparison deciding visibility | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| depth write | Whether drawing a pixel also stores its distance | [0x45](../../CHAPTERS/chapter-0x45-billboards-and-sorting.md) |
| dereference | Read or write memory through a pointer: `*p`, `p->field` | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| derivative | How UV changes between adjacent pixels | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| derived value | A value computed from another one instead of being stored | [0xA3](../../CHAPTERS/chapter-0xA3-weapons.md) |
| descending run | A row of steps that leads down | [0x6C](../../CHAPTERS/chapter-0x6C-stairs-and-steps.md) |
| deserialize | To turn bytes back into values | [0xB5](../../CHAPTERS/chapter-0xB5-pack-reader.md) |
| designated initializer | `[index] = value` in a table | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| despawn | To remove something from the level | [0x64](../../CHAPTERS/chapter-0x64-entity-spawning.md) |
| destination | What is already on the screen when a color is blended over it | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| destination rectangle | Where on the screen a picture goes, and how large | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| determinism | Same inputs, same steps, same result | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| deterministic | Giving the same result every time for the same input | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| Developer ID | A seal with a name that Apple has checked | [0xEE](../../CHAPTERS/chapter-0xEE-code-signing-and-release.md) |
| deviation | This shot's angle offset | [0x82](../../CHAPTERS/chapter-0x82-pistol.md) |
| device layer | Normalization of hardware input | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| diagonal flip | Transpose, combined for rotations | [0x60](../../CHAPTERS/chapter-0x60-tiled-pipeline.md) |
| diff | The differences between two versions | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| differential test | Compare an optimized result with a reference | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| difficulty | How hard the game is | [0x96](../../CHAPTERS/chapter-0x96-difficulty-settings.md) |
| difficulty curve | How challenge grows with progress | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| Dijkstra | Cheapest-first search with costs | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| dip | How far the gun moves down while weapons change | [0x86](../../CHAPTERS/chapter-0x86-reload-animation.md) |
| direction guard | Only collide when approaching | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| direction units | `t` measured in lengths of the direction | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| directional shake | A shake of the camera away from a hit | [0x56](../../CHAPTERS/chapter-0x56-screen-shake.md) |
| directory | The list in a file or a disk that says which entries exist and where they are | [0x66](../../CHAPTERS/chapter-0x66-asset-packing.md) |
| dirty flag | A yes or no that says something must be worked out again | [0x32](../../CHAPTERS/chapter-0x32-scene-graph.md) |
| disassembly | Machine instructions shown as text | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| discard | The order to a shader not to draw a pixel | [0x4C](../../CHAPTERS/chapter-0x4C-alpha-cutout.md) |
| discriminant | `b² - 4ac`, decides if a quadratic has roots | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| dispatch | To send a call or an event to the code that handles it | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| displacement | An arrow: direction plus length | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| distance | How different two colors are | [0xA0](../../CHAPTERS/chapter-0xA0-palette.md) |
| distance field | A grid that holds, for every cell, the number of steps to a target | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| dithering | Mixing available colors to fake missing ones | [0x71](../../CHAPTERS/chapter-0x71-dither-patterns.md) |
| document | Write down how something works | [0xBB](../../CHAPTERS/chapter-0xBB-document-the-pipeline.md) |
| dominant axis | Largest component of the normal | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| door sector | Sector whose ceiling moves to open | [0x6A](../../CHAPTERS/chapter-0x6A-doors-as-sectors.md) |
| dot product | One number that tells how much two vectors point the same way | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| double | 64-bit float used for every JSON number | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| double buffering | Two queues, read the old while writing the new | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| double free | Releasing the same memory twice | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| Doxygen comment | A comment that begins with `/**` and uses words such as `@param` | [0xF4](../../CHAPTERS/chapter-0xF4-api-documentation.md) |
| dps | Damage per second | [0x97](../../CHAPTERS/chapter-0x97-gameplay-milestone.md) |
| drag | How quickly movement fades by itself | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| draw call | One order to the graphics card to draw something | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| draw geometry | The shape data computed for one particle | [0x7D](../../CHAPTERS/chapter-0x7D-particle-shapes.md) |
| draw order | The sequence of draw calls | [0x45](../../CHAPTERS/chapter-0x45-billboards-and-sorting.md) |
| drift | A stick that reports movement although nobody touches it | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| drunkard's walk | A way of making caves: stagger around and dig wherever you go | [0xF3](../../CHAPTERS/chapter-0xF3-a-second-game.md) |
| duel | A fight of one against one | [0xD1](../../CHAPTERS/chapter-0xD1-enemy-balance.md) |
| duplicate | A second entry with a name that exists already | [0xB1](../../CHAPTERS/chapter-0xB1-content-validation.md) |
| duration | Frames divided by rate, in seconds | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| `dyld` | The macOS loader that maps libraries into memory | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| dynamic array | Array whose storage can be replaced at run time | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| dynamic library | A separate `.dylib` loaded at run time | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| dynamic light | A light that moves or changes at run time | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| dynamic resolution | Scale adjusted from frame time | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |

## E

| Word | Meaning | Lesson |
| --- | --- | --- |
| early out | Returning before doing the work when a rule says no | [0x81](../../CHAPTERS/chapter-0x81-weapon-base.md) |
| early-Z | Hardware depth test before shading | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| easing | Changing a value quickly at first and slowly at the end, or the other way round | [0x57](../../CHAPTERS/chapter-0x57-camera-transitions.md) |
| edge | The moment something changes, such as a key going down | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| edge clamping | Repeating the border sample outside the image | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| elapsed | How much time has passed since the start | [0xA8](../../CHAPTERS/chapter-0xA8-animation-tags.md) |
| element | One item of an array | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| element size | Bytes per element | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| emission rate | Particles per second | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| emitter | Code that sends out particles | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| end clamp | Pulling the last frame index back into range | [0x86](../../CHAPTERS/chapter-0x86-reload-animation.md) |
| end-to-end test | A test of the whole program, from the first step to the last | [0x9F](../../CHAPTERS/chapter-0x9F-gameplay-milestone.md) |
| enemy def | The facts about one kind of enemy: health, speed, damage | [0xB9](../../CHAPTERS/chapter-0xB9-add-an-enemy.md) |
| engine | The part of a game that could be used for another game too | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| entity | Something in the level that has its own state, such as an enemy or an item | [0x31](../../CHAPTERS/chapter-0x31-entity-component-system.md) |
| entry | One row of a table or a list | [0x9B](../../CHAPTERS/chapter-0x9B-high-score.md) |
| entry / exit | Where the ray enters and leaves | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| entry distance | Where the ray first enters the box | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| enum | A C type whose values are a short list of named whole numbers | [0x0A](../../CHAPTERS/chapter-0x0A-input-mapping.md) |
| enum underlying type | The integer type a compiler picks for an enum | [0x96](../../CHAPTERS/chapter-0x96-difficulty-settings.md) |
| envelope | How the loudness of a sound changes from its start to its end | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| environment variable | A named text that the system hands to every program, such as `HOME` | [0xEC](../../CHAPTERS/chapter-0xEC-asset-paths.md) |
| epsilon | A small tolerance for "almost zero" | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| errno | The C library's global error number | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| error code | A value describing success or a failure kind | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| error diffusion | Pushing quantization error to neighbors | [0x71](../../CHAPTERS/chapter-0x71-dither-patterns.md) |
| escape code | Secret letters that change colors or clear a terminal | [0xF1](../../CHAPTERS/chapter-0xF1-map-packs.md) |
| event | A small record of something that happened | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| `EXC_BAD_ACCESS` | MacOS's fault for touching invalid memory | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| excess | How far the target is outside the dead zone | [0x78](../../CHAPTERS/chapter-0x78-camera-follow.md) |
| exit code | The number a program gives back when it ends, 0 for success | [0xD8](../../CHAPTERS/chapter-0xD8-qa-checklist.md) |
| expiry | Time after which a press is dropped | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| exponential fog | `1 - e^(-density*d)` | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| exponential smoothing | Time-corrected approach using `1 - e^(-rate*dt)` | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| export | A file one program writes for another, or the act of writing it | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| export pipeline | The way from a drawing in a tool to a picture in the game | [0x73](../../CHAPTERS/chapter-0x73-sprite-sheets.md) |
| extend | Add a new case to existing code | [0xBA](../../CHAPTERS/chapter-0xBA-add-a-level.md) |
| extension | The part after the last dot of a file name | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| external symbol | A name in one source file that other files can use | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| eye | The place from which the level is seen | [0x50](../../CHAPTERS/chapter-0x50-rotation-frames.md) |
| eye height | Camera offset above the feet | [0x68](../../CHAPTERS/chapter-0x68-sector-floors-and-ceilings.md) |

## F

| Word | Meaning | Lesson |
| --- | --- | --- |
| facing | Perpendicular to the line from eye to actor | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| factor | A number that another number is multiplied with | [0xD5](../../CHAPTERS/chapter-0xD5-difficulty-tuning.md) |
| fade | To become visible or invisible bit by bit | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| fail closed | To treat something as bad until it is proven good | [0xAA](../../CHAPTERS/chapter-0xAA-tiled-schema.md) |
| failed | Loading was attempted but did not succeed | [0xAD](../../CHAPTERS/chapter-0xAD-sound-loading.md) |
| fair | Possible to win by skill, with enough warning to react | [0x92](../../CHAPTERS/chapter-0x92-boss-fight.md) |
| fake | A simplified stand-in implementation | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| fake contrast | Brightness adjustment by wall orientation | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| fallback | What is used when the first choice does not work | [0xF0](../../CHAPTERS/chapter-0xF0-mod-support.md) |
| falloff | Getting weaker with distance | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| fallthrough | The part of a hit that armor does not stop | [0x8A](../../CHAPTERS/chapter-0x8A-damage-and-armor.md) |
| false negative | Rejected but visible - a bug | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| false positive | Kept but not visible | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| fan | Several shots with equal angles between them | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| fatal vs recoverable | Cannot continue vs can be reported | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| fBm | Fractal noise made of several octaves | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| fenced listing | Code in Markdown between two lines with three backticks | [0xF9](../../CHAPTERS/chapter-0xF9-appendix-raylib.md) |
| field | The enemies that are in play now | [0xB9](../../CHAPTERS/chapter-0xB9-add-an-enemy.md) |
| field of view | The angle of the visible cone | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| figure-eight | The path of one phase on two frequencies | [0x84](../../CHAPTERS/chapter-0x84-weapon-view-bob.md) |
| file | A named row of bytes on the disk; in C also the type FILE for an open one | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| file descriptor | The OS number behind a FILE | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| file event | OS notification of a change | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| file format | The way in which bytes are ordered inside a file | [0xDB](../../CHAPTERS/chapter-0xDB-release-checklist.md) |
| fill rate | How many pixels a graphics card can color in a given time | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |
| filter | To keep only what fits a rule | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| filtering | How a texel is chosen when sampling | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| Finder | The part of macOS that shows files and folders | [0xEA](../../CHAPTERS/chapter-0xEA-app-bundle.md) |
| finish | In a debugger, to run until the current function returns | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| finite state machine | States, events and transitions between them | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| fire rate | Shots per second; 1 divided by it is the cooldown | [0xA3](../../CHAPTERS/chapter-0xA3-weapons.md) |
| first error | The earliest problem in a file, the one worth repairing first | [0xB1](../../CHAPTERS/chapter-0xB1-content-validation.md) |
| first match | The lowest-index matching row wins | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| first-entry rule | Count only the first time | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| firstgid | The GID of a tileset's first tile | [0x60](../../CHAPTERS/chapter-0x60-tiled-pipeline.md) |
| fixed point | A state that does not change any more when you repeat a step; also a way to store fractions in whole numbers | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| fixed timestep | Simulation always advancing by the same step | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| fixture | Data prepared for a test | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| flag | A short word such as `-Wall` that changes what a program does | [0xF8](../../CHAPTERS/chapter-0xF8-appendix-build-and-make.md) |
| flag mask | Bits reserved above the id | [0x60](../../CHAPTERS/chapter-0x60-tiled-pipeline.md) |
| flaky test | One that passes and fails nondeterministically | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| flat | Horizontal surface texture in DOOM | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| flats | Floor and ceiling surfaces | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| float | A number with a fractional part, such as `6.5` | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| flood fill | Starting at one cell and spreading to all neighbors until walls stop it | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| floor casting | Texturing floors and ceilings by ray | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| floor clamp | Snapping the feet to the floor | [0x80](../../CHAPTERS/chapter-0x80-player-controller.md) |
| floor height | Lower bound of the space | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| flow | Which screen or level comes after which | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| flow field | Shared distance field for many agents | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| Floyd-Steinberg | The 7/3/5/1 kernel | [0x71](../../CHAPTERS/chapter-0x71-dither-patterns.md) |
| FNV-1a | A short, quick function that turns text into a number for a hash table | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| fog | A color that hides things more the farther away they are | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| fog color | The color distant objects become | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| fog factor | 0 clear to 1 fully fogged | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| follow camera | Sits behind and above a target | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| footprint | Texels covered by one screen pixel | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| format | The rules for how a text or a file is built | [0xB2](../../CHAPTERS/chapter-0xB2-content-loading.md) |
| format version | A number in the file that says how to read the rest | [0xF6](../../CHAPTERS/chapter-0xF6-save-migration.md) |
| forward / reverse / ping-pong | Playback directions | [0x75](../../CHAPTERS/chapter-0x75-aseprite-export.md) |
| FPS | Frames per second: how many pictures are shown each second | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| fract | Fractional part, for tiling | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| fraction | A part of a whole, written as a number from 0 to 1 | [0x5A](../../CHAPTERS/chapter-0x5A-door-and-lift-animation.md) |
| fragment | A candidate pixel covered by a triangle | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| fragment shader | Runs per pixel of a triangle | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| frame | One picture of a game or an animation; in a debugger, one function call on the stack | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| frame budget | The time each frame may take: 16.67 milliseconds at 60 per second | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| frame duration | Milliseconds one frame stays | [0x75](../../CHAPTERS/chapter-0x75-aseprite-export.md) |
| frame event | A callback attached to a frame | [0x73](../../CHAPTERS/chapter-0x73-sprite-sheets.md) |
| frame index | Which picture is showing | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| frame rate | Frames per second | [0xE0](../../CHAPTERS/chapter-0xE0-frame-time.md) |
| frame time | How long one frame takes | [0x08](../../CHAPTERS/chapter-0x08-sprite-animation.md) |
| frame time, `dt` | How long the previous frame took, in seconds | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| framebuffer | A picture in memory that is filled pixel by pixel and then shown | [0xFE](../../CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) |
| framework | A library that is part of macOS | [0xED](../../CHAPTERS/chapter-0xED-self-contained-libraries.md) |
| fread / fwrite | Bulk byte input / output | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| free list | Recycled slot indices | [0x31](../../CHAPTERS/chapter-0x31-entity-component-system.md) |
| freeze | No value changes | [0x99](../../CHAPTERS/chapter-0x99-pause-menu.md) |
| frequency | How often a wave repeats in one second, heard as pitch | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| fresh player | Someone who starts the level with 50 bullets, the pistol and nothing else | [0xD2](../../CHAPTERS/chapter-0xD2-ammo-balance.md) |
| frontier | The cells queued but not expanded | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| frustum | The part of the world the camera can see, shaped like a pyramid without its tip | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| fullscreen pass | A draw covering the whole target | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| function pointer | A variable that holds the address of a function | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| function table | An array whose entries are functions | [0xCA](../../CHAPTERS/chapter-0xCA-options-screen.md) |
| fuzzing | Random inputs looking for crashes | [0x67](../../CHAPTERS/chapter-0x67-map-tests.md) |

## G

| Word | Meaning | Lesson |
| --- | --- | --- |
| gain | A number that a signal is multiplied by; for sound it is the volume | [0x2C](../../CHAPTERS/chapter-0x2C-audio-mixer.md) |
| game feel | How a game reacts to the player: light, sound, movement | [0xDA](../../CHAPTERS/chapter-0xDA-polish-pass.md) |
| game over | The state after the last life is lost | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| gamma | The nonlinear encoding of brightness | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| gap | The empty space at the center of a crosshair | [0x93](../../CHAPTERS/chapter-0x93-hud-and-status-bar.md) |
| gate | A check that lets only good work or data pass | [0xAD](../../CHAPTERS/chapter-0xAD-sound-loading.md) |
| Gatekeeper | The system check on downloaded apps | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| generate | Let a program write something | [0xDD](../../CHAPTERS/chapter-0xDD-release-notes.md) |
| generation | A counter that shows whether a slot was reused since | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| generic container | Works for any element type | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| getter | A function that returns one value | [0x9A](../../CHAPTERS/chapter-0x9A-options-menu.md) |
| GID | Global tile id: the number Tiled stores for a tile, with flip marks in its highest bits | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| gimbal lock | Losing a degree of freedom when axes align | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| gizmo | A small figure in the world, such as three arrows, that shows or moves something while you debug | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| glossary | A list of words with their meanings | [0xFD](../../CHAPTERS/chapter-0xFD-appendix-glossary.md) |
| GLSL | The language in which shaders are written | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| glue | Code that connects modules without repeating their rules | [0x97](../../CHAPTERS/chapter-0x97-gameplay-milestone.md) |
| glyph | The picture of one character | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| goal | A limit together with a promise to keep it | [0xE6](../../CHAPTERS/chapter-0xE6-performance-milestone.md) |
| golden file | An expected output stored beside the input | [0x67](../../CHAPTERS/chapter-0x67-map-tests.md) |
| golden value | Expected output compared exactly | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| GPL | GIMP palette, a text color list | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| GPL file | A text file with one color per line, from the program GIMP | [0xA0](../../CHAPTERS/chapter-0xA0-palette.md) |
| GPU bound | The GPU, not the CPU, is the bottleneck | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |
| grade | A change of all colors of a picture at the end | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| grain | Tiny random changes of brightness, as in old film | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| graph search | Exploring nodes connected by edges | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| graphics card | The part that fills the pixels, on a Mac inside the same chip | [0xE0](../../CHAPTERS/chapter-0xE0-frame-time.md) |
| gravity | Downward acceleration | [0x68](../../CHAPTERS/chapter-0x68-sector-floors-and-ceilings.md) |
| greedy wrap | Fill each line as much as fits | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| ground plane | Horizontal placement surface | [0x49](../../CHAPTERS/chapter-0x49-raycasts-and-picking.md) |
| grounded | Standing on a floor | [0x68](../../CHAPTERS/chapter-0x68-sector-floors-and-ceilings.md) |
| grouping | Making equal keys adjacent | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| grow | Allocate a larger block and copy the elements | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| guard | A condition that must hold before something may happen | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |

## H

| Word | Meaning | Lesson |
| --- | --- | --- |
| half size | Half the viewport, for bounds | [0x78](../../CHAPTERS/chapter-0x78-camera-follow.md) |
| half-life | Time to close half the distance, `ln(2)/rate` | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| half-open | The first edge belongs to it, the last one does not | [0xA4](../../CHAPTERS/chapter-0xA4-hud.md) |
| half-space | All points on one side of a plane | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| handle | A number that stands for something and can be checked, used in place of a pointer | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| handler | Function called for one event type | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| hard break | A newline that always ends a line | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| hard edge | An edge without any half-visible pixels | [0x4C](../../CHAPTERS/chapter-0x4C-alpha-cutout.md) |
| hard link | A second name for the same file | [0xF0](../../CHAPTERS/chapter-0xF0-mod-support.md) |
| harness | Code that runs fixtures and reports | [0x67](../../CHAPTERS/chapter-0x67-map-tests.md) |
| hash | A function scrambling inputs into a value | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| hash collision | Different cells mapping to one bucket | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| hash function | Turns a key into a number | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| hash map | Container mapping keys to values | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| HDR | High dynamic range: colors brighter than the screen can show, kept until the end | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| head | The newest point of a trail | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| head / tail | Oldest slot / next free slot | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| head bump | Colliding with the ceiling | [0x68](../../CHAPTERS/chapter-0x68-sector-floors-and-ceilings.md) |
| header | A .h file that tells what a module offers; in a data file, the first bytes that describe the rest | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| heading | The first line, with the names of the columns | [0xD6](../../CHAPTERS/chapter-0xD6-playtest-notes.md) |
| headless | Running without a window | [0x9F](../../CHAPTERS/chapter-0x9F-gameplay-milestone.md) |
| headroom | The distance between the loudest sample and the limit | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| health bar | A bar that shows how much health is left | [0xC6](../../CHAPTERS/chapter-0xC6-level-six.md) |
| heap | The memory from which `malloc` takes its pieces | [0xFC](../../CHAPTERS/chapter-0xFC-appendix-lldb.md) |
| hearing | Reacting to proximity without sight | [0x90](../../CHAPTERS/chapter-0x90-enemy-ai-states.md) |
| height fog | Fog thicker near the ground | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| height function | Floor height as f(position) | [0x6B](../../CHAPTERS/chapter-0x6B-lifts-and-stairs.md) |
| height map | Grid of floor heights and solids | [0x80](../../CHAPTERS/chapter-0x80-player-controller.md) |
| held / level | True for as long as the key is down | [0x0A](../../CHAPTERS/chapter-0x0A-input-mapping.md) |
| helper | A small function that simplifies a task | [0xB6](../../CHAPTERS/chapter-0xB6-content-bundle.md) |
| hex dump | The bytes of a file shown as hexadecimal numbers | [0xB5](../../CHAPTERS/chapter-0xB5-pack-reader.md) |
| hexadecimal | Numbers in base 16, with the digits 0-9 and a-f | [0xB5](../../CHAPTERS/chapter-0xB5-pack-reader.md) |
| hierarchy | Parent-child structure | [0x32](../../CHAPTERS/chapter-0x32-scene-graph.md) |
| high score | One of the best results so far | [0x9B](../../CHAPTERS/chapter-0x9B-high-score.md) |
| high-water mark | The largest offset ever reached | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| hint | Something that helps the player to find or do a thing | [0x98](../../CHAPTERS/chapter-0x98-victory-screen.md) |
| hit offset | Where on the paddle the ball landed | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| hit points | How much damage something can take | [0xB9](../../CHAPTERS/chapter-0xB9-add-an-enemy.md) |
| hit stop | Freezing time briefly for impact | [0x56](../../CHAPTERS/chapter-0x56-screen-shake.md) |
| hitscan | A shot that hits at once, along a straight line | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| holstered | Owned but not active | [0x87](../../CHAPTERS/chapter-0x87-weapon-switching.md) |
| home folder | The folder that belongs to one person, such as `/Users/ana` | [0xEC](../../CHAPTERS/chapter-0xEC-asset-paths.md) |
| Homebrew | The installer that many programmers use on a Mac | [0xED](../../CHAPTERS/chapter-0xED-self-contained-libraries.md) |
| homogeneous coordinates | The extra `1` that enables translation | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| honest return | Reporting what happened, not what was asked | [0x8A](../../CHAPTERS/chapter-0x8A-damage-and-armor.md) |
| horizon | The line where the far ground meets the sky | [0x59](../../CHAPTERS/chapter-0x59-sprites-in-3d.md) |
| horizontal/vertical flip | Mirrored drawing | [0x60](../../CHAPTERS/chapter-0x60-tiled-pipeline.md) |
| hostile | Made to do harm | [0xF7](../../CHAPTERS/chapter-0xF7-beyond-milestone.md) |
| hot path | The code that runs most often | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| hot reload | To take over a changed file while the program runs | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| hot spot | The place that needs the most time | [0xE4](../../CHAPTERS/chapter-0xE4-profiling.md) |
| hot-plug | Connecting or removing a device while running | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| hotspot | The part of a program that uses the most time; in a mouse pointer, the one pixel that points | [0xA6](../../CHAPTERS/chapter-0xA6-cursor.md) |
| HUD | Head-up display: health, ammunition and other numbers drawn over the picture | [0x93](../../CHAPTERS/chapter-0x93-hud-and-status-bar.md) |
| hysteresis | Two limits instead of one, so that a value near the limit does not flip back and forth | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |

## I

| Word | Meaning | Lesson |
| --- | --- | --- |
| icon | A small picture that stands for a word | [0xA4](../../CHAPTERS/chapter-0xA4-hud.md) |
| iconset | A folder with the same picture in several sizes | [0xEB](../../CHAPTERS/chapter-0xEB-app-icon.md) |
| iconutil | A program of macOS that packs an iconset into an `.icns` file | [0xEB](../../CHAPTERS/chapter-0xEB-app-icon.md) |
| idempotent | Repeating it changes nothing | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| identifier | A name that no other app has | [0xEA](../../CHAPTERS/chapter-0xEA-app-bundle.md) |
| identity | The matrix that changes nothing; for an app, the names by which the system knows it | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| identity map | A color table that changes nothing | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| idle | The state of doing nothing | [0x08](../../CHAPTERS/chapter-0x08-sprite-animation.md) |
| ignore | Tell git not to track a pattern | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| image | Pixel data in CPU memory | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| IME | Input method editor for complex scripts | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| immediate drawing | Sending every corner again in every frame | [0xE5](../../CHAPTERS/chapter-0xE5-optimization.md) |
| immediate mode | Draw calls that are redrawn from scratch every frame | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| in-place | Modifying the input instead of copying | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| index | The number of one element in an array, starting at 0 | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| indexed color | Pixels storing palette indices | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| indexed picture | A picture whose pixels are palette numbers, not colors | [0xFA](../../CHAPTERS/chapter-0xFA-appendix-aseprite.md) |
| Info.plist | Metadata describing the bundle | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| input buffer | A short memory for key presses, so that one pressed a little early still counts | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| input display | Showing recent actions for debugging | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| input window | Maximum time between presses | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| insert | To put an element between others | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| inspection | A final check of all parts together | [0xBF](../../CHAPTERS/chapter-0xBF-content-milestone-complete.md) |
| install_name | The recorded path of a linked library | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| instance | One thing in play, made after a definition | [0xB8](../../CHAPTERS/chapter-0xB8-add-a-weapon.md) |
| instancing | Drawing many copies in one call | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| instrument | A sound generator played by notes | [0x1C](../../CHAPTERS/chapter-0x1C-lmms-basics.md) |
| instrumentation | Code added to a program to measure it | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| int | The C type for a whole number, such as 6 | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| integer division | A division of whole numbers that drops the rest: 7 / 2 is 3 | [0xCD](../../CHAPTERS/chapter-0xCD-end-screen.md) |
| integer scaling | Whole-number magnification | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| integrate | Advance position and velocity by `dt` | [0x89](../../CHAPTERS/chapter-0x89-projectiles.md) |
| integration | Making parts that were built apart work together | [0x3F](../../CHAPTERS/chapter-0x3F-part-ii-review.md) |
| integration module | Owns shared data and rules for the demo | [0x5F](../../CHAPTERS/chapter-0x5F-3d-milestone.md) |
| intent | What the player wants to do, without saying which key was used | [0x80](../../CHAPTERS/chapter-0x80-player-controller.md) |
| interleaved | Stored in turn: left, right, left, right | [0x1C](../../CHAPTERS/chapter-0x1C-lmms-basics.md) |
| intermission | The between-level stats screen | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| internal fragmentation | Bytes wasted inside an allocation for alignment | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| interpolation | Drawing between two simulated states | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| interval | The near-to-far range of a ray inside a slab | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| intrusive list | Links stored beside the data | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| invalidation | Old pointers stop being safe after a move | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| invariant | Something that is true at all times | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| inverse | The matrix that undoes another | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| inverse lerp | Fraction of a value between two bounds | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| inversion of control | The engine calls the game, not the reverse | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| inward normal | Facing the room's interior | [0x41](../../CHAPTERS/chapter-0x41-3d-quads.md) |
| isolate | To change one thing and keep the rest, so that its effect can be seen | [0xD5](../../CHAPTERS/chapter-0xD5-difficulty-tuning.md) |
| issue kind | Category of problem | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| IWAD and PWAD | A complete game file, and a patch file that adds or replaces lumps | [0xFE](../../CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) |

## J

| Word | Meaning | Lesson |
| --- | --- | --- |
| jitter | The visible shaking of a rigid camera | [0x78](../../CHAPTERS/chapter-0x78-camera-follow.md) |
| join | Where two segments meet | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| JSON | A text format for data that people and programs can read | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| juice | Small effects that make an action feel good | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| jump buffer | Forgiving a jump pressed too early | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| jump impulse | Instantaneous upward velocity | [0x68](../../CHAPTERS/chapter-0x68-sector-floors-and-ceilings.md) |
| justification | Stretching spaces to fill a line | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |

## K

| Word | Meaning | Lesson |
| --- | --- | --- |
| k-means | Clustering for palette choice | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| kernel | The weights of a filter | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| kerning | Adjusting the advance between specific pairs | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| key | What you look something up by; in the game, an item that opens a door | [0x8C](../../CHAPTERS/chapter-0x8C-keys-and-locked-doors.md) |
| key code | The number a library uses for a key; raylib uses 87 for W | [0x0A](../../CHAPTERS/chapter-0x0A-input-mapping.md) |
| key repeat | Repeated events while a key is held | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| keyframe | A pose or value given for one moment; the moments between are worked out | [0x57](../../CHAPTERS/chapter-0x57-camera-transitions.md) |
| KiB | 1024 bytes | [0xB4](../../CHAPTERS/chapter-0xB4-content-packaging.md) |
| kilobyte, KB | 1024 bytes here | [0xE1](../../CHAPTERS/chapter-0xE1-memory-use.md) |
| kind | Which sort of thing something is | [0x91](../../CHAPTERS/chapter-0x91-three-enemy-types.md) |
| kit | The weapons the player carries into a fight | [0xD1](../../CHAPTERS/chapter-0xD1-enemy-balance.md) |
| known miss | A target that is not met; we know it and wrote it down | [0xD7](../../CHAPTERS/chapter-0xD7-balance-milestone.md) |

## L

| Word | Meaning | Lesson |
| --- | --- | --- |
| label | Screen-space text attached to a world point | [0x55](../../CHAPTERS/chapter-0x55-debug-3d.md) |
| lap | One part of a longer job, measured from the end of the part before | [0xE2](../../CHAPTERS/chapter-0xE2-load-time.md) |
| last known | The last position the player was seen at | [0x90](../../CHAPTERS/chapter-0x90-enemy-ai-states.md) |
| latency | Delay between playing and hearing | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| lattice | The integer points where noise values are fixed | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| LaunchServices | The system service that launches apps | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| lava effect | The classic use of a red-orange ramp | [0x76](../../CHAPTERS/chapter-0x76-palette-cycling.md) |
| layer | One of several drawings or grids that lie on top of each other | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| layout | Where things are placed on the screen or in memory | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| LCG | Linear congruential generator | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| leaf | Condition or action at the bottom | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| leak | Memory that a program asked for and never gives back | [0xE1](../../CHAPTERS/chapter-0xE1-memory-use.md) |
| ledge | A floor that is too high to step on | [0xC2](../../CHAPTERS/chapter-0xC2-level-two.md) |
| leftover | A file that stayed behind by accident | [0xDB](../../CHAPTERS/chapter-0xDB-release-checklist.md) |
| length | How long something is: letters in a text, seconds in an animation | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| length, magnitude | `sqrt(x*x + y*y)` | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| leniency | How generous the window is | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| lerp | Linear interpolation | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| letterbox | Bars to preserve aspect | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| level | One map to play; for a button, a value that stays true while it is held | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| level def | The facts about one level: its name, its map and more | [0xBA](../../CHAPTERS/chapter-0xBA-add-a-level.md) |
| level name | The name by which a level is found | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| LFS | Large File Storage for big binaries | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| library | A collection of finished functions, such as raylib | [0xED](../../CHAPTERS/chapter-0xED-self-contained-libraries.md) |
| license | The text that says what others may do with a work | [0xDB](../../CHAPTERS/chapter-0xDB-release-checklist.md) |
| life | One chance to play | [0x95](../../CHAPTERS/chapter-0x95-death-and-restart.md) |
| lifetime | The time from when something is made until it is gone | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| lift | A sector whose floor moves up and down | [0x6B](../../CHAPTERS/chapter-0x6B-lifts-and-stairs.md) |
| light grid | Light level per cell | [0x5D](../../CHAPTERS/chapter-0x5D-sprite-lighting.md) |
| light level | Brightness 0..255 assigned to a sector | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| light probe | Sampled light at a point | [0x5D](../../CHAPTERS/chapter-0x5D-sprite-lighting.md) |
| lightmap | Texture storing light per texel | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| limit | The largest value that is still good | [0xE6](../../CHAPTERS/chapter-0xE6-performance-milestone.md) |
| line | One row of text | [0xB2](../../CHAPTERS/chapter-0xB2-content-loading.md) |
| line of code | A line that still holds something after comments and empty lines are gone | [0xFF](../../CHAPTERS/chapter-0xFF-the-last-lesson.md) |
| line of sight | A straight line between two points with nothing solid on it | [0x5F](../../CHAPTERS/chapter-0x5F-3d-milestone.md) |
| line range | Start and length into the source text | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| linear light | Intensity proportional to physical light | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| linear probing | Trying the next slot each time | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| linear workflow | Doing math in linear, converting at the edges | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| linearize | Convert window depth back to view distance | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| linedef | A line in the map that does something when you cross or use it | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| linkage | The visibility rule for a name | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| linker | The program that joins objects and libraries into an executable | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| lintel | A wall between two ceilings | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| linting | Letting a program look for mistakes in files | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| list | A collection in sequence | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| listener | Code that is told what happened and never answers back | [0xDA](../../CHAPTERS/chapter-0xDA-polish-pass.md) |
| little-endian | Storing a number with its lowest byte first | [0x9C](../../CHAPTERS/chapter-0x9C-save-game.md) |
| live coding | Hot reloading code itself | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| load | To bring a file into memory | [0xAD](../../CHAPTERS/chapter-0xAD-sound-loading.md) |
| load / unload | Acquire and release a scene's resources | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| load factor | Count divided by capacity | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| load time | The time until something is ready to use | [0xE2](../../CHAPTERS/chapter-0xE2-load-time.md) |
| loaded | In memory and ready to use | [0xAE](../../CHAPTERS/chapter-0xAE-sound-playback.md) |
| loader | Code that reads a file into memory and checks it | [0xAF](../../CHAPTERS/chapter-0xAF-sound-metadata-milestone.md) |
| local space | Coordinates relative to the parent | [0x32](../../CHAPTERS/chapter-0x32-scene-graph.md) |
| locked | Closed until the player has the right key | [0x8C](../../CHAPTERS/chapter-0x8C-keys-and-locked-doors.md) |
| log | A list of what happened, in order | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| logical index | Position as the user sees it, oldest first | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| look-ahead | Offset toward the direction of motion | [0x78](../../CHAPTERS/chapter-0x78-camera-follow.md) |
| look-at | Orienting the camera toward a target | [0x57](../../CHAPTERS/chapter-0x57-camera-transitions.md) |
| lookup | Finding an entry by its name or number | [0x66](../../CHAPTERS/chapter-0x66-asset-packing.md) |
| loop | To start again at the beginning when the end is reached | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| loop mode | Repeat or hold the last frame | [0x73](../../CHAPTERS/chapter-0x73-sprite-sheets.md) |
| lower span | Wall between two floors | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| Lua | A small programming language that Aseprite understands | [0xA1](../../CHAPTERS/chapter-0xA1-tiles.md) |
| luma | Perceived brightness of a color | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| lump | One named piece of data inside a WAD | [0xFE](../../CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) |

## M

| Word | Meaning | Lesson |
| --- | --- | --- |
| Mach-O | The macOS executable and object file format | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| macro | A name that is replaced by text before the compiler reads the program | [0xDE](../../CHAPTERS/chapter-0xDE-version-number.md) |
| magazine | The rounds that are in the weapon now | [0x81](../../CHAPTERS/chapter-0x81-weapon-base.md) |
| magic | Fixed first bytes that tell what kind of file this is | [0x9C](../../CHAPTERS/chapter-0x9C-save-game.md) |
| magic number | Fixed first bytes that identify a file format | [0xAC](../../CHAPTERS/chapter-0xAC-sound-export.md) |
| magnification | Showing a picture larger than it is | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| magnitude merge | Keep the value farthest from zero | [0x7A](../../CHAPTERS/chapter-0x7A-gamepad-mapping.md) |
| major, minor, patch | The first, second and third of the three numbers | [0xDE](../../CHAPTERS/chapter-0xDE-version-number.md) |
| majority | More than half | [0xD3](../../CHAPTERS/chapter-0xD3-pacing.md) |
| manifest | A file that describes a package: its name, version and parts | [0x66](../../CHAPTERS/chapter-0x66-asset-packing.md) |
| map pack | A folder with a campaign: several maps and a list | [0xF1](../../CHAPTERS/chapter-0xF1-map-packs.md) |
| map unit | The measure of Doom maps, a whole number; a player is 56 units high | [0xFE](../../CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) |
| mapping | Assigning device inputs to actions | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| margin | Empty space at the edge | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| Markdown | A simple way to write headings and lists in plain text, used by this book too | [0xDD](../../CHAPTERS/chapter-0xDD-release-notes.md) |
| marker | A sector or cell flagged secret | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| mask | A number whose bits choose which bits to keep | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| master | The final gain applied to the mix | [0x2C](../../CHAPTERS/chapter-0x2C-audio-mixer.md) |
| master toggle | One flag that enables the overlay | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| master volume | One volume for all sounds together | [0x9A](../../CHAPTERS/chapter-0x9A-options-menu.md) |
| material | Shader, textures, state and uniforms for a draw | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| matrix | A grid of numbers that transforms vectors | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| max error | The largest distance between a color and its replacement | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| max ticks | The per-frame safety limit | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| Mealy machine | Actions on transitions | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| mean error | The average distance between colors and their replacements | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| measure | To find out a size or a time | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| measure callback | Caller-supplied width function | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| median | The value in the middle of a sorted list | [0xE2](../../CHAPTERS/chapter-0xE2-load-time.md) |
| median cut | A palette-generation algorithm | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| megabyte, MB | 1024 KB, or 1,048,576 bytes | [0xE1](../../CHAPTERS/chapter-0xE1-memory-use.md) |
| member | One field inside a struct, reached with a dot: `player.pos` | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| memcpy | Copy raw bytes | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| memmove | Overlap-safe byte copy | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| memory leak | Memory that is reserved and never given back | [0xFC](../../CHAPTERS/chapter-0xFC-appendix-lldb.md) |
| menu | A list from which the player chooses | [0xBE](../../CHAPTERS/chapter-0xBE-level-list.md) |
| merge | To make one out of several | [0x41](../../CHAPTERS/chapter-0x41-3d-quads.md) |
| mesh | Vertex and index data describing geometry | [0x40](../../CHAPTERS/chapter-0x40-mesh-basics.md) |
| metadata | Data about data, such as the size of a picture | [0x73](../../CHAPTERS/chapter-0x73-sprite-sheets.md) |
| micro-optimization | Small local tuning, after the algorithm is right | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| midpoint | The color at t = 0.5 | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| midtone weighting | Stronger grain in mid brightness | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| migration | Moving something from an old form to a new one | [0xF6](../../CHAPTERS/chapter-0xF6-save-migration.md) |
| milestone | A point at which everything built so far works together | [0x3F](../../CHAPTERS/chapter-0x3F-part-ii-review.md) |
| millisecond, ms | A thousandth of a second | [0xE0](../../CHAPTERS/chapter-0xE0-frame-time.md) |
| minification | Texture shrunk smaller | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| minimap | Top-down view of the grid and player | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| minimum distance | Filter to drop near-duplicate points | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| mip level | Which copy is selected by footprint | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| mipmap | Pre-shrunk copy of a texture | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| mirroring | Reusing a frame flipped horizontally | [0x50](../../CHAPTERS/chapter-0x50-rotation-frames.md) |
| miter | The angled join of two thick segments | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| mixer | Combines channels with volume and effects | [0x1C](../../CHAPTERS/chapter-0x1C-lmms-basics.md) |
| mixing | Adding several sounds into one | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| mock | A stand-in for a real part in a test, which notes how it was called | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| mod | Short for modification: files that change a game | [0xF0](../../CHAPTERS/chapter-0xF0-mod-support.md) |
| modification time | The file system's timestamp for a file | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| module | A `.c` file plus its matching `.h` header, one topic | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| modulo `%` | The remainder of a division | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| monotonic | Never decreasing | [0x86](../../CHAPTERS/chapter-0x86-reload-animation.md) |
| monotonic clock | A clock that only moves forward | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| Moore machine | Actions on states | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| motion input | Stick directions as combo steps | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| mover | A sector whose floor or ceiling moves | [0x5A](../../CHAPTERS/chapter-0x5A-door-and-lift-animation.md) |
| MTV | Minimum translation vector to separate | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| multiplier | A number that another one is multiplied by | [0x96](../../CHAPTERS/chapter-0x96-difficulty-settings.md) |
| multiply | Colors multiplied | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| mutation testing | Breaking code on purpose to see if tests notice | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| muzzle | The end of the barrel, where shots leave | [0x82](../../CHAPTERS/chapter-0x82-pistol.md) |
| muzzle flash | The bright light at the barrel when a shot is fired | [0x81](../../CHAPTERS/chapter-0x81-weapon-base.md) |

## N

| Word | Meaning | Lesson |
| --- | --- | --- |
| nanosecond, ns | A millionth of a millisecond | [0xE4](../../CHAPTERS/chapter-0xE4-profiling.md) |
| narrow phase | The exact collision test, done only for pairs that passed the quick one | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| navigate | To move through a menu | [0xBE](../../CHAPTERS/chapter-0xBE-level-list.md) |
| navigation | Moving the choice in a menu | [0xBF](../../CHAPTERS/chapter-0xBF-content-milestone-complete.md) |
| navmesh | Polygon representation of walkable space | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| NDC | Normalized device coordinates: positions on the screen from -1 to 1 | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| `NDEBUG` | The macro that removes asserts in release | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| near / far | Linear fog start and end | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| near plane | The closest distance the camera shows | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| nearest | Taking the single closest value, without mixing | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| nearest color | The entry with the smallest distance | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| nearest filter | Sample the closest texel | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| nearest match | Minimum distance entry | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| nearest root | First intersection along the ray | [0x49](../../CHAPTERS/chapter-0x49-raycasts-and-picking.md) |
| nearest sampling | Take the containing cell | [0x5D](../../CHAPTERS/chapter-0x5D-sprite-lighting.md) |
| nearest wins | The smallest valid `t` is the hit | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| negative edge | Matching on release as well as press | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| neighbor | One of the four cells that share an edge | [0x8E](../../CHAPTERS/chapter-0x8E-enemy-pathfinding.md) |
| nested | One inside the other | [0xE4](../../CHAPTERS/chapter-0xE4-profiling.md) |
| node pool | A fixed array of tree nodes | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| noise | Differences between runs that come from chance alone | [0xD5](../../CHAPTERS/chapter-0xD5-difficulty-tuning.md) |
| non-external symbol | Visible only inside its own object file | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| normal | A vector of length 1 that points straight out of a surface | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| normalization | Scaling weights to sum to one | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| normalize | To give a vector the length 1 and keep its direction | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| normalized life | Remaining over total | [0x7F](../../CHAPTERS/chapter-0x7F-particle-pool-revisit.md) |
| normalized progress | Done fraction, 0 to 1 | [0x86](../../CHAPTERS/chapter-0x86-reload-animation.md) |
| notarization | Apple's server-side check for distribution | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| `NULL` | The pointer that points to nothing | [0x03](../../CHAPTERS/chapter-0x03-data.md) |

## O

| Word | Meaning | Lesson |
| --- | --- | --- |
| object file | Compiled machine code plus a symbol table and relocations | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| object layer | A layer in Tiled with points, boxes and lines at free positions | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| object type | The string naming what an object is | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| occlusion culling | Rejecting hidden objects, a separate problem | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| octave | One layer of noise at a frequency | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| off-palette | Pixel not exactly in the palette | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| offset | A distance from a starting point, often in bytes | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| OGG | The sound file format used by the game | [0xAC](../../CHAPTERS/chapter-0xAC-sound-export.md) |
| on paper | Worked out from the table, without trying it | [0xD0](../../CHAPTERS/chapter-0xD0-weapon-balance.md) |
| once | Playing to the end and then stopping | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| one-shot | Working a single time and never again | [0x6D](../../CHAPTERS/chapter-0x6D-sector-triggers.md) |
| one-way | You can go there, but not back | [0xC4](../../CHAPTERS/chapter-0xC4-level-four.md) |
| onion skin | Ghosted neighboring frames | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| opening height | Ceiling minus floor | [0x6A](../../CHAPTERS/chapter-0x6A-doors-as-sectors.md) |
| operator overloading | Redefining `+` for a type - C++ only | [0x85](../../CHAPTERS/chapter-0x85-weapon-sway.md) |
| optimize | To make faster or smaller | [0xE5](../../CHAPTERS/chapter-0xE5-optimization.md) |
| option | A value the player may change | [0xCA](../../CHAPTERS/chapter-0xCA-options-screen.md) |
| optional | Allowed to be missing | [0xAA](../../CHAPTERS/chapter-0xAA-tiled-schema.md) |
| options | Settings the player may change | [0x9A](../../CHAPTERS/chapter-0x9A-options-menu.md) |
| orbit camera | Circles a target, always looking at it | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| order | Which comes first, second and third | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| order of use | What must happen before what | [0xAF](../../CHAPTERS/chapter-0xAF-sound-metadata-milestone.md) |
| order-dependent | Result depends on draw order | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| order-independent transparency | Blending that does not need sorting | [0x45](../../CHAPTERS/chapter-0x45-billboards-and-sorting.md) |
| order-preserving removal | Deleting without disturbing the rest | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| ordered dither | Threshold from a fixed matrix | [0x71](../../CHAPTERS/chapter-0x71-dither-patterns.md) |
| ordered dithering | Threshold by a repeating matrix | [0x4C](../../CHAPTERS/chapter-0x4C-alpha-cutout.md) |
| ordered list | The sequence defines the behavior | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| otool | A program that shows what is inside another program | [0xED](../../CHAPTERS/chapter-0xED-self-contained-libraries.md) |
| out of range | Too large or too small for its type | [0xB2](../../CHAPTERS/chapter-0xB2-content-loading.md) |
| out parameter | A pointer through which a function hands back a result | [0x9D](../../CHAPTERS/chapter-0x9D-load-game.md) |
| out-parameter | A pointer the function fills with a result | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| outcome | How something ended, such as won or lost | [0x67](../../CHAPTERS/chapter-0x67-map-tests.md) |
| over budget | Taking more time or memory than allowed | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| overflow | A result too large for its type, or data too large for its place | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| overflow policy | What to do when full | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| overhead | The cost of measuring itself | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| overkill | Damage beyond what is left | [0x8A](../../CHAPTERS/chapter-0x8A-damage-and-armor.md) |
| overlap | Two shapes sharing some space | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| overlay | A screen drawn on top of another | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| overlong word | A word wider than the line, broken by force | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| overshoot | Going past the target before settling | [0x85](../../CHAPTERS/chapter-0x85-weapon-sway.md) |
| own time | The total time without the zones inside | [0xE4](../../CHAPTERS/chapter-0xE4-profiling.md) |
| owned copy | Data copied out to its own storage | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| owner | The one place that creates and releases something | [0xAF](../../CHAPTERS/chapter-0xAF-sound-metadata-milestone.md) |
| ownership | Which code is responsible for freeing a resource | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| ownership bit | The flag saying a slot holds something | [0x87](../../CHAPTERS/chapter-0x87-weapon-switching.md) |

## P

| Word | Meaning | Lesson |
| --- | --- | --- |
| pacing | The order and length of exciting and calm parts | [0xD3](../../CHAPTERS/chapter-0xD3-pacing.md) |
| pack | To place many small pictures close together in a large one | [0xA9](../../CHAPTERS/chapter-0xA9-sheet-packing.md) |
| package | One file or folder with everything somebody needs | [0xB4](../../CHAPTERS/chapter-0xB4-content-packaging.md) |
| packing | Arranging rectangles in the atlas | [0x2E](../../CHAPTERS/chapter-0x2E-font-packing.md) |
| padding | Unused space around a picture or between values in memory | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| paddle | The player-controlled rectangle | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| page | One full screen of text or numbers | [0xC7](../../CHAPTERS/chapter-0xC7-campaign-flow.md) |
| painter's algorithm | Draw back to front | [0x45](../../CHAPTERS/chapter-0x45-billboards-and-sorting.md) |
| painter's order | Far to near | [0x59](../../CHAPTERS/chapter-0x59-sprites-in-3d.md) |
| palette | The set of colors | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| palette animation | Cycling entries to animate colors | [0x70](../../CHAPTERS/chapter-0x70-palette-shader.md) |
| palette coverage | Entries used | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| palette cycling | Animating by rotating palette entries | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| palette limit | Maximum colors allowed | [0x77](../../CHAPTERS/chapter-0x77-palette-limits.md) |
| palette lookup | Shader mapping index to color | [0x70](../../CHAPTERS/chapter-0x70-palette-shader.md) |
| palette swap | Changing colors by changing the palette or index map | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| pan | How far left or right a sound is heard | [0x2C](../../CHAPTERS/chapter-0x2C-audio-mixer.md) |
| panorama | Wide wrapping sky image | [0x5E](../../CHAPTERS/chapter-0x5E-sky-and-clouds.md) |
| par | The time in which a good player finishes a level | [0xF1](../../CHAPTERS/chapter-0xF1-map-packs.md) |
| par time | A target completion time | [0xAB](../../CHAPTERS/chapter-0xAB-map-metadata.md) |
| parallax | Nearer things shift more when you move | [0x5E](../../CHAPTERS/chapter-0x5E-sky-and-clouds.md) |
| parallel arrays | Arrays whose equal rows belong together | [0x9B](../../CHAPTERS/chapter-0x9B-high-score.md) |
| parallel axis | An axis the direction never moves along | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| parametric | Described by a parameter `t` | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| parent | The screen that Escape leads to | [0xCE](../../CHAPTERS/chapter-0xCE-shell-flow.md) |
| parse | Read text into structured data | [0xB2](../../CHAPTERS/chapter-0xB2-content-loading.md) |
| parse error | Input was not in the expected form | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| parser | Turns tokens into a tree using a grammar | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| particle | One short-lived effect element | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| pass | One rendering stage, 3D or 2D | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| passability | Whether a body fits through | [0x6A](../../CHAPTERS/chapter-0x6A-doors-as-sectors.md) |
| path | The address of a file on a computer | [0xDB](../../CHAPTERS/chapter-0xDB-release-checklist.md) |
| patrol | To walk along a fixed route | [0x90](../../CHAPTERS/chapter-0x90-enemy-ai-states.md) |
| pattern rule | One rule for many files, with `%` standing for the part that changes | [0xF8](../../CHAPTERS/chapter-0xF8-appendix-build-and-make.md) |
| pause | Time stands still, the state stays | [0x99](../../CHAPTERS/chapter-0x99-pause-menu.md) |
| payload | The contents of a chunk | [0x9C](../../CHAPTERS/chapter-0x9C-save-game.md) |
| PCM | Sound stored as one number per moment | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| peak | The highest value reached | [0x2C](../../CHAPTERS/chapter-0x2C-audio-mixer.md) |
| pegging | DOOM's control of whether a texture sticks to floor or ceiling | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| pellet | One of the small balls of a shotgun shell | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| pending | Asked for but not done yet | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| penetration | Overlap after a collision | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| per-column clipping | Hiding sprite columns behind walls | [0x59](../../CHAPTERS/chapter-0x59-sprites-in-3d.md) |
| per-column lighting | Lighting each sprite column separately | [0x5D](../../CHAPTERS/chapter-0x5D-sprite-lighting.md) |
| percentile | The value below which a fraction of samples fall | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| period | The time or number of steps before something repeats | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| permutation | Separate compiled shader variant | [0x53](../../CHAPTERS/chapter-0x53-post-fx-chain.md) |
| perpendicular distance | Distance along the view axis, fisheye-free | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| perspective divide | Dividing by the distance, so that far things look smaller | [0x55](../../CHAPTERS/chapter-0x55-debug-3d.md) |
| perspective-correct | Interpolation done in clip space | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| phase | One part of a larger course; for waves, how far along the wave you are | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| phony target | A target that is only a name for a job, not a file | [0xF8](../../CHAPTERS/chapter-0xF8-appendix-build-and-make.md) |
| physical index | Actual array slot | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| pick | The number of the current row, counted from 0 | [0xC9](../../CHAPTERS/chapter-0xC9-title-menu.md) |
| picking | Choosing an object from a screen point | [0x49](../../CHAPTERS/chapter-0x49-raycasts-and-picking.md) |
| pickup | An item you take by touching it | [0x8B](../../CHAPTERS/chapter-0x8B-pickups.md) |
| pillarbox | Side bars | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| ping-pong | Playing forward and then backward; for buffers, two that swap roles | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| pipe | A connection that lets one program read what another one prints | [0xF8](../../CHAPTERS/chapter-0xF8-appendix-build-and-make.md) |
| pipeline | A fixed order of steps, each using the result of the one before | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| pipeline state | The full GPU configuration | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| pitch | How far you look up or down; for sound, how high a tone is | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| pivot | The point around which something turns or is placed | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| pixel coordinates | Tiled's object positions before cell conversion | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| placeholder | A simple file that stands in until the real one exists | [0xAC](../../CHAPTERS/chapter-0xAC-sound-export.md) |
| plan | A level drawn with one letter per cell | [0xC0](../../CHAPTERS/chapter-0xC0-campaign-design.md) |
| planar projection | UV from two world axes | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| plane | Half-space defined by a normal and offset | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| platform | The floor that moves | [0x6B](../../CHAPTERS/chapter-0x6B-lifts-and-stairs.md) |
| plausible | It could be true | [0xF6](../../CHAPTERS/chapter-0xF6-save-migration.md) |
| play | To start a sound or an animation | [0xA8](../../CHAPTERS/chapter-0xA8-animation-tags.md) |
| playback | Playing a sound | [0xAE](../../CHAPTERS/chapter-0xAE-sound-playback.md) |
| playback speed | Time multiplier | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| player | The person who plays; in code, also the state of one running animation | [0x38](../../CHAPTERS/chapter-0x38-animation-system.md) |
| playlist | A list with an order of play | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| PLAYPAL | DOOM's lump with its palettes | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| playtest | To let people play and note what goes wrong | [0xD6](../../CHAPTERS/chapter-0xD6-playtest-notes.md) |
| plugin architecture | Behavior added without changing the host | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| point / bilinear | Nearest texel / blended four | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| pointer | A value that holds the address of another value | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| polish | Small improvements at the end | [0xDA](../../CHAPTERS/chapter-0xDA-polish-pass.md) |
| poll | Ask again and again whether something has changed | [0xB3](../../CHAPTERS/chapter-0xB3-hot-reload.md) |
| polling | Asking again and again whether something changed | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| polygon offset | Bias depth to settle coplanar decals | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| polyline | A line with corners; ours have only two points | [0xFB](../../CHAPTERS/chapter-0xFB-appendix-tiled.md) |
| Pong | The classic two-paddle ball game | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| pool | A fixed number of slots that are used again and again | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| pooling | Reusing entities instead of creating | [0x64](../../CHAPTERS/chapter-0x64-entity-spawning.md) |
| pop | To remove what is on top of a stack | [0x94](../../CHAPTERS/chapter-0x94-menus-and-screens.md) |
| portal | An opening between two spaces | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| portal culling | Draw only what openings allow | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| portal graph | Sectors as nodes, openings as edges | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| pose | The presentation values for one instant | [0x86](../../CHAPTERS/chapter-0x86-reload-animation.md) |
| positive modulo | Remainder fixed for negative values | [0x76](../../CHAPTERS/chapter-0x76-palette-cycling.md) |
| positive vertex | The corner farthest along a normal | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| post FX chain | Ordered list of fullscreen effects | [0x53](../../CHAPTERS/chapter-0x53-post-fx-chain.md) |
| post-processing | Changing the finished picture before it is shown | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| prefab | A ready description from which many things of one kind are made | [0x64](../../CHAPTERS/chapter-0x64-entity-spawning.md) |
| prefix | The text before the cursor | [0x2A](../../CHAPTERS/chapter-0x2A-text-input.md) |
| premature optimization | Making code faster before measuring whether it matters | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| premultiplied alpha | RGB already scaled by alpha | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| preprocessor | The part of the compiler that replaces the macros | [0xDE](../../CHAPTERS/chapter-0xDE-version-number.md) |
| prerequisite | A file that must be there and up to date before a rule runs | [0xF8](../../CHAPTERS/chapter-0xF8-appendix-build-and-make.md) |
| presentation | Drawing, separate from state | [0x93](../../CHAPTERS/chapter-0x93-hud-and-status-bar.md) |
| pressed / edge | True only on the frame the key goes down | [0x0A](../../CHAPTERS/chapter-0x0A-input-mapping.md) |
| primitive | A basic shape, such as a line, a box or a triangle | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| probing | Searching neighboring slots | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| procedural | Made by a program and not drawn by a person | [0xF3](../../CHAPTERS/chapter-0xF3-a-second-game.md) |
| process | A running program with its own memory | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| processor | The part of the computer that runs our C code | [0xE0](../../CHAPTERS/chapter-0xE0-frame-time.md) |
| producer | Code that puts events into a queue | [0x2B](../../CHAPTERS/chapter-0x2B-event-queue.md) |
| profiler | A tool that shows where a program spends its time | [0xE4](../../CHAPTERS/chapter-0xE4-profiling.md) |
| profiling | Measuring where a program spends its time | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| progress fraction | Done over total, 0 to 1 | [0x81](../../CHAPTERS/chapter-0x81-weapon-base.md) |
| projectile | A shot that flies and needs time to arrive | [0x89](../../CHAPTERS/chapter-0x89-projectiles.md) |
| projection | How a point in space becomes a point on the screen; for vectors, how much of one lies along another | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| proof run | A complete game played by a test | [0xC5](../../CHAPTERS/chapter-0xC5-level-five.md) |
| propagate | To pass something on, such as an error to the caller | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| property | A name with a value that you add to a map in Tiled | [0xAA](../../CHAPTERS/chapter-0xAA-tiled-schema.md) |
| property list | Apple's structured data format (XML/binary) | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| property schema | The set of names the engine understands | [0x65](../../CHAPTERS/chapter-0x65-tiled-objects-as-entities.md) |
| proximity trigger | Opening when the player is near | [0x6A](../../CHAPTERS/chapter-0x6A-doors-as-sectors.md) |
| pseudo-random | Generated by a formula from a seed | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| public header | A header that belongs to the library and that its users see | [0xF2](../../CHAPTERS/chapter-0xF2-engine-library.md) |
| pump | The slide action between shells | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| pure function | Output depends only on its inputs | [0x8C](../../CHAPTERS/chapter-0x8C-keys-and-locked-doors.md) |
| push | To put something on top of a stack | [0x94](../../CHAPTERS/chapter-0x94-menus-and-screens.md) |
| push / pop | Add on top / remove the top | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| PVS | Potentially visible set, precomputed visibility | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |

## Q

| Word | Meaning | Lesson |
| --- | --- | --- |
| quad | A shape with four corners, drawn as two triangles | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| quadratic | The sphere intersection equation | [0x49](../../CHAPTERS/chapter-0x49-raycasts-and-picking.md) |
| quality assurance, QA | The work of making sure that a product does what it should | [0xD8](../../CHAPTERS/chapter-0xD8-qa-checklist.md) |
| quality issue | A mistake in a file that loads but plays badly | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| quantization | Rounding to one of a few allowed values | [0x50](../../CHAPTERS/chapter-0x50-rotation-frames.md) |
| quarantine | A mark that browsers put on downloaded files | [0xEE](../../CHAPTERS/chapter-0xEE-code-signing-and-release.md) |
| queue | A list where the first one in is the first one out | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| quiet time | Time without an enemy in sight | [0xD3](../../CHAPTERS/chapter-0xD3-pacing.md) |

## R

| Word | Meaning | Lesson |
| --- | --- | --- |
| radial deadzone | Circular threshold | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| radial distance | Distance from the eye | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| radian | A unit for angles; a small angle in radians times the distance gives the sideways way | [0xD0](../../CHAPTERS/chapter-0xD0-weapon-balance.md) |
| radians | A unit for angles: a full circle is 2 times pi, about 6.283 | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| radius | The body's extent for collision | [0x80](../../CHAPTERS/chapter-0x80-player-controller.md) |
| rally | A sequence of hits | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| ramp | A sequence of shades forming a gradient | [0x76](../../CHAPTERS/chapter-0x76-palette-cycling.md) |
| random | Unpredictable; a computer fakes it deterministically | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| range | All values between a smallest and a largest one | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| range check | Is the number between the smallest and the largest allowed one? | [0x9D](../../CHAPTERS/chapter-0x9D-load-game.md) |
| range error | Input was well-formed but invalid | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| ranged | Working from a distance | [0x91](../../CHAPTERS/chapter-0x91-three-enemy-types.md) |
| rank | A word that sums up how well the run went | [0xCD](../../CHAPTERS/chapter-0xCD-end-screen.md) |
| rasterize | Turn an outline into pixels | [0x2E](../../CHAPTERS/chapter-0x2E-font-packing.md) |
| rasterizer | Turns triangles into fragments | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| rate | How much something changes per second | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| raw state | The values as the device gives them, before any change | [0x7A](../../CHAPTERS/chapter-0x7A-gamepad-mapping.md) |
| ray | A line with a start and a direction, but no end | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| raycast | Intersecting a ray with the world | [0x49](../../CHAPTERS/chapter-0x49-raycasts-and-picking.md) |
| raycasting | One ray per screen column sizing a wall strip | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| raymath | The part of raylib with vectors and matrices, in `raymath.h` | [0xF9](../../CHAPTERS/chapter-0xF9-appendix-raylib.md) |
| reach | The longest distance a shot can cover | [0x97](../../CHAPTERS/chapter-0x97-gameplay-milestone.md) |
| reachability | Whether you can get from one place to another | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| reachable | Possible to get to | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| readiness | Whether everything needed is there | [0xBF](../../CHAPTERS/chapter-0xBF-content-milestone-complete.md) |
| ready | Having everything needed to start | [0xAD](../../CHAPTERS/chapter-0xAD-sound-loading.md) |
| `realloc` | Resize an allocation, possibly moving it | [0x10](../../CHAPTERS/chapter-0x10-dynamic-arrays.md) |
| rebinding | Changing which key triggers an action at run time | [0x0A](../../CHAPTERS/chapter-0x0A-input-mapping.md) |
| rebuild | Reinsert everything after movement | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| recipe | The commands of a rule; each of their lines starts with a tab | [0xF8](../../CHAPTERS/chapter-0xF8-appendix-build-and-make.md) |
| recoil | The kick of a weapon after a shot | [0x81](../../CHAPTERS/chapter-0x81-weapon-base.md) |
| reconstruction | Walking back from the goal to the start | [0x36](../../CHAPTERS/chapter-0x36-pathfinding.md) |
| recursion | A function calling itself | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| recursion depth | How many portals deep to render | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| recursive descent | One function per grammar rule | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| recycle | Reuse a dead slot | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| reference | A version we trust and compare with | [0xE5](../../CHAPTERS/chapter-0xE5-optimization.md) |
| reference count | Number of users of one resource | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| reference implementation | The slow, trusted version | [0x3D](../../CHAPTERS/chapter-0x3D-performance-pass.md) |
| reflect | Bounce a direction off a normal | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| reflection | Reversing the velocity component | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| reflow | Recomputing layout after a width change | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| refresh rate | How often a screen shows a new picture in one second | [0xE3](../../CHAPTERS/chapter-0xE3-frame-budget.md) |
| refuse | Answer a request with no, and change nothing | [0xAE](../../CHAPTERS/chapter-0xAE-sound-playback.md) |
| region | A rectangle reserved for one thing | [0xA4](../../CHAPTERS/chapter-0xA4-hud.md) |
| register | A small, fast storage slot inside the CPU | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| registration | Adding a system to the engine's list | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| regression | Something that worked before and is broken again | [0x3F](../../CHAPTERS/chapter-0x3F-part-ii-review.md) |
| regression test | Pins behavior that once broke | [0x67](../../CHAPTERS/chapter-0x67-map-tests.md) |
| rehash | Move every entry after resizing | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| relative path | A file name such as `assets/tiles.png`, which counts from the working folder | [0xEA](../../CHAPTERS/chapter-0xEA-app-bundle.md) |
| release | To give a finished version to the players; for memory, to give it back | [0xDB](../../CHAPTERS/chapter-0xDB-release-checklist.md) |
| release notes | A short text for players about what is new in a version | [0xDD](../../CHAPTERS/chapter-0xDD-release-notes.md) |
| relocation | A placeholder the linker must fill with a final address | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| remainder | What is left after dividing whole numbers: 7 divided by 3 leaves 1 | [0xA8](../../CHAPTERS/chapter-0xA8-animation-tags.md) |
| remap | To change which color a palette number shows | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| remap table | Index-to-index mapping | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| remote | Another copy, usually for backup or sharing | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| render graph | Passes plus their resource dependencies | [0x53](../../CHAPTERS/chapter-0x53-post-fx-chain.md) |
| render scale | Fraction of window resolution used for 3D | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |
| render target | Off-screen buffer at art resolution | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| render-to-texture portal | Render the next view into a texture | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| reparent | Move a node to a new parent | [0x32](../../CHAPTERS/chapter-0x32-scene-graph.md) |
| repeatable | Able to happen more than once; for a build, giving the same result each time | [0x6D](../../CHAPTERS/chapter-0x6D-sector-triggers.md) |
| replace | To put one thing in the place of another | [0x94](../../CHAPTERS/chapter-0x94-menus-and-screens.md) |
| replay | A game played again from recorded commands | [0xD9](../../CHAPTERS/chapter-0xD9-bug-log.md) |
| report | A list of what was found | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| repository | The project plus its full history in `.git/` | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| reproduce | To make a bug happen again on purpose | [0xD9](../../CHAPTERS/chapter-0xD9-bug-log.md) |
| request | A note that asks for something, such as playing a sound | [0xAE](../../CHAPTERS/chapter-0xAE-sound-playback.md) |
| required | Must be there | [0xAA](../../CHAPTERS/chapter-0xAA-tiled-schema.md) |
| resample | To draw new random numbers | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| rescaling | Mapping the remaining range back to 0..1 | [0x2F](../../CHAPTERS/chapter-0x2F-input-devices.md) |
| reseed | Restart the random sequence | [0x7C](../../CHAPTERS/chapter-0x7C-particle-emitters.md) |
| reserve | Room between the measured value and the limit | [0xE6](../../CHAPTERS/chapter-0xE6-performance-milestone.md) |
| reset | Set the offset to zero, freeing everything | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| reskin | The same game with other pictures | [0xF3](../../CHAPTERS/chapter-0xF3-a-second-game.md) |
| resource | Something limited or loaded: ammunition, memory, a picture | [0x8A](../../CHAPTERS/chapter-0x8A-damage-and-armor.md) |
| respawn | To come back after some time | [0x8B](../../CHAPTERS/chapter-0x8B-pickups.md) |
| restart | To begin again from the start | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| result | What a function or a run gives back at its end | [0x98](../../CHAPTERS/chapter-0x98-victory-screen.md) |
| resume | Time runs on | [0x99](../../CHAPTERS/chapter-0x99-pause-menu.md) |
| Retina screen | A screen with twice as many pixels in each direction | [0xEB](../../CHAPTERS/chapter-0xEB-app-icon.md) |
| retry | To play the same level again after a death | [0xC7](../../CHAPTERS/chapter-0xC7-campaign-flow.md) |
| reuse | Apply the same pattern again | [0xB9](../../CHAPTERS/chapter-0xB9-add-an-enemy.md) |
| reversed-Z | Storing inverted depth with `GREATER` | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| review | To look over work and look for mistakes | [0xBC](../../CHAPTERS/chapter-0xBC-content-tooling-review.md) |
| revision | One saved state in the history of a file | [0xAB](../../CHAPTERS/chapter-0xAB-map-metadata.md) |
| revive | Bring the player back and keep the progress | [0x97](../../CHAPTERS/chapter-0x97-gameplay-milestone.md) |
| reward | What the player gets for finding it | [0xD4](../../CHAPTERS/chapter-0xD4-secrets.md) |
| RGBA | Per-pixel red, green, blue, alpha | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| RGBA8 | Four 8-bit channels per pixel | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| ribbon | The strip drawn along a trail | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| RIFF | Tagged chunk container used by WAV | [0x1C](../../CHAPTERS/chapter-0x1C-lmms-basics.md) |
| right / up vectors | The quad's local axes | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| right vector | The direction to the camera's right | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| ring | A list whose end is joined to its start | [0x79](../../CHAPTERS/chapter-0x79-input-buffer.md) |
| ring buffer | An array of fixed size where new entries take the place of the oldest ones | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| ring search | Scanning a circular range with modulo | [0x87](../../CHAPTERS/chapter-0x87-weapon-switching.md) |
| rise | How much higher each step of a stair is | [0x6C](../../CHAPTERS/chapter-0x6C-stairs-and-steps.md) |
| rlgl | The thin layer of raylib that talks to OpenGL, in `rlgl.h` | [0xF9](../../CHAPTERS/chapter-0xF9-appendix-raylib.md) |
| rollback | Keep the old result after failure | [0xB3](../../CHAPTERS/chapter-0xB3-hot-reload.md) |
| rolling window | The most recent N samples | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| room count | How many rooms a level has | [0xBA](../../CHAPTERS/chapter-0xBA-add-a-level.md) |
| rotate | To turn by an angle | [0x82](../../CHAPTERS/chapter-0x82-pistol.md) |
| rotation frame | One of N pre-drawn views of a sprite | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| rotation frames | Different images per viewing angle | [0x59](../../CHAPTERS/chapter-0x59-sprites-in-3d.md) |
| round | One unit of ammunition: a bullet, a shell or a rocket | [0xD2](../../CHAPTERS/chapter-0xD2-ammo-balance.md) |
| round trip | Writing data, reading it back and comparing the two | [0xB5](../../CHAPTERS/chapter-0xB5-pack-reader.md) |
| round up | Go to the next whole number | [0xA7](../../CHAPTERS/chapter-0xA7-aseprite-pipeline-milestone.md) |
| round-robin | Search starting where the last one ended | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| row | One line of a table | [0xB0](../../CHAPTERS/chapter-0xB0-content-table.md) |
| row / column | The two directions of the grid | [0x0D](../../CHAPTERS/chapter-0x0D-math-matrices.md) |
| row by row | The order in which pixels lie in memory | [0xA5](../../CHAPTERS/chapter-0xA5-icon.md) |
| row height | The tallest rect in the row | [0xA9](../../CHAPTERS/chapter-0xA9-sheet-packing.md) |
| row-major | Rotations by rows, animation by columns | [0x50](../../CHAPTERS/chapter-0x50-rotation-frames.md) |
| rpath | Search path recorded in the executable | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| rule | One condition a map must satisfy | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| run | One try at the game, from start to end | [0x97](../../CHAPTERS/chapter-0x97-gameplay-milestone.md) |
| running | Not finished yet | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |

## S

| Word | Meaning | Lesson |
| --- | --- | --- |
| safe point | A place where no scene code is running mid-change | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| safe swap | Only replace when the new data is valid | [0xB3](../../CHAPTERS/chapter-0xB3-hot-reload.md) |
| sample | One measurement; in a sound, the height of the wave at one moment | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| sample rate | Samples per second (44100) | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| sampler | The part of the graphics card that reads colors from a texture | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| sampling profiler | Periodically captures the call stack instead | [0x18](../../CHAPTERS/chapter-0x18-profiling-basics.md) |
| sanitizer | An extra check that the compiler builds into a program to catch bad memory use and bad arithmetic | [0xDC](../../CHAPTERS/chapter-0xDC-final-qa.md) |
| saturation | Reaching the largest value and staying there | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| scalar | One plain number | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| scan | To look at everything in order | [0xB1](../../CHAPTERS/chapter-0xB1-content-validation.md) |
| scanline | Alternating row brightness | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| scarce | So rare that you have to think about using it | [0xD2](../../CHAPTERS/chapter-0xD2-ammo-balance.md) |
| scatter | Sampling each pellet's deviation | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| scene | A world with its own contents and lifetime | [0x16](../../CHAPTERS/chapter-0x16-scene-management.md) |
| scene graph | Forest of nodes with parent/child transforms | [0x32](../../CHAPTERS/chapter-0x32-scene-graph.md) |
| scheduler | Code deciding which passes run and where | [0x53](../../CHAPTERS/chapter-0x53-post-fx-chain.md) |
| schema | The rules that data must follow | [0xAA](../../CHAPTERS/chapter-0xAA-tiled-schema.md) |
| schema validation | Checking the data has what the engine needs | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| schema version | Number that says which rules a file follows | [0x61](../../CHAPTERS/chapter-0x61-map-loader.md) |
| scope | What belongs to a project, and what does not | [0xFF](../../CHAPTERS/chapter-0xFF-the-last-lesson.md) |
| screen | One full view of the program, such as the menu or the level | [0x94](../../CHAPTERS/chapter-0x94-menus-and-screens.md) |
| screen height | The height of the window, used here as a unit: 1.0 is the whole window | [0xDF](../../CHAPTERS/chapter-0xDF-credits.md) |
| screen projection | World point to screen pixels | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| script | A list of steps a program carries out | [0x6D](../../CHAPTERS/chapter-0x6D-sector-triggers.md) |
| scroll | Move text across the screen | [0xDF](../../CHAPTERS/chapter-0xDF-credits.md) |
| SDF | Signed distance field font representation | [0x2E](../../CHAPTERS/chapter-0x2E-font-packing.md) |
| sealed | Closed for good; here: the hidden door is turned into a wall | [0xD4](../../CHAPTERS/chapter-0xD4-secrets.md) |
| seam | A visible line where two pieces meet | [0x41](../../CHAPTERS/chapter-0x41-3d-quads.md) |
| seamless | Edges matching when tiled | [0x5E](../../CHAPTERS/chapter-0x5E-sky-and-clouds.md) |
| search | Look where the player was last seen | [0x90](../../CHAPTERS/chapter-0x90-enemy-ai-states.md) |
| secret | A hidden place that is counted | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| sector | A part of the map with one floor height, one ceiling height and one tag | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| sector renderer | DOOM's variable-height successor | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| sector special | A tagged effect like a door or lift | [0x5A](../../CHAPTERS/chapter-0x5A-door-and-lift-animation.md) |
| sector view | `sectormap_t` over the loaded map | [0x62](../../CHAPTERS/chapter-0x62-geometry-from-map.md) |
| seed | The number from which a random sequence starts | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| segment | The span between two consecutive points | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| selection | The entry that is chosen now | [0xBE](../../CHAPTERS/chapter-0xBE-level-list.md) |
| selector | OR of children | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| self-check | A mode in which a program tests itself, prints the result and ends | [0xEA](../../CHAPTERS/chapter-0xEA-app-bundle.md) |
| semi-automatic | One shot per trigger press | [0x82](../../CHAPTERS/chapter-0x82-pistol.md) |
| semi-implicit | Velocity updated before position | [0x89](../../CHAPTERS/chapter-0x89-projectiles.md) |
| semitone | One step on the 12-note scale | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| sensitivity | How far the view turns for a movement of the mouse | [0x9A](../../CHAPTERS/chapter-0x9A-options-menu.md) |
| sentinel | A special value, such as -1, that means nothing or the end | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| separable | A 2D filter expressible as two 1D filters | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| sequence | Things in a fixed order | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| serialize | To turn values into bytes for a file | [0xB5](../../CHAPTERS/chapter-0xB5-pack-reader.md) |
| serpentine | Alternating row direction in diffusion | [0x71](../../CHAPTERS/chapter-0x71-dither-patterns.md) |
| setter | A function that changes one value and checks it first | [0x9A](../../CHAPTERS/chapter-0x9A-options-menu.md) |
| settings file | A small text file with one option per line | [0xCA](../../CHAPTERS/chapter-0xCA-options-screen.md) |
| settle | To come to rest | [0x84](../../CHAPTERS/chapter-0x84-weapon-view-bob.md) |
| severity level | How serious a message is | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| SHA-256 | A checksum with 256 bits that nobody can fake with known methods | [0xE9](../../CHAPTERS/chapter-0xE9-build-script.md) |
| shade ramp | A color's brightness steps | [0x70](../../CHAPTERS/chapter-0x70-palette-shader.md) |
| shader | A small program that runs on the graphics card | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| share | The part of the budget that something needs, in percent | [0xE3](../../CHAPTERS/chapter-0xE3-frame-budget.md) |
| sheet | One picture file with many small pictures side by side | [0x50](../../CHAPTERS/chapter-0x50-rotation-frames.md) |
| shelf | A horizontal band of packed items | [0x2E](../../CHAPTERS/chapter-0x2E-font-packing.md) |
| shell | The part around the game itself: menus, story and results | [0x9E](../../CHAPTERS/chapter-0x9E-full-game-loop.md) |
| shell script | A text file with commands for the terminal | [0xF7](../../CHAPTERS/chapter-0xF7-beyond-milestone.md) |
| shift | To move every element by the same amount | [0x76](../../CHAPTERS/chapter-0x76-palette-cycling.md) |
| shimmer | Moving uneven pixel sizes | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| ship | To give the game to its players | [0xB6](../../CHAPTERS/chapter-0xB6-content-bundle.md) |
| shoot | Trigger on a bullet | [0x6D](../../CHAPTERS/chapter-0x6D-sector-triggers.md) |
| shortest path | The smaller angular difference | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| shot | One fired round; for a camera, one view without a cut | [0x57](../../CHAPTERS/chapter-0x57-camera-transitions.md) |
| sibling list | Linked list of a parent's children | [0x32](../../CHAPTERS/chapter-0x32-scene-graph.md) |
| side | Which wall face was hit, x or y | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| side distance | Distance to the next cell boundary | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| side effect | A change made by a function | [0x8B](../../CHAPTERS/chapter-0x8B-pickups.md) |
| `SIGABRT` | The signal raised by `abort` | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| sight radius | How far the enemy can notice the player | [0x8D](../../CHAPTERS/chapter-0x8D-enemy-state-machine.md) |
| sigma | Standard deviation of the Gaussian | [0x4D](../../CHAPTERS/chapter-0x4D-post-processing.md) |
| sign | Whether a number can be negative | [0x96](../../CHAPTERS/chapter-0x96-difficulty-settings.md) |
| signal | A flag that is true for one frame | [0xA3](../../CHAPTERS/chapter-0xA3-weapons.md) |
| signal / exception | The operating system's way of reporting a fault | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| signature | The first bytes of a file, which tell its format | [0xDB](../../CHAPTERS/chapter-0xDB-release-checklist.md) |
| signed distance | Positive inside, negative outside | [0x46](../../CHAPTERS/chapter-0x46-frustum-culling.md) |
| signed noise | Values around zero, here -1..1 | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| similar triangles | Equal ratios of offset to depth | [0x55](../../CHAPTERS/chapter-0x55-debug-3d.md) |
| simulation | The part of a game that computes what happens, without drawing | [0xC1](../../CHAPTERS/chapter-0xC1-level-one.md) |
| single source | One place that everything else is derived from | [0xBF](../../CHAPTERS/chapter-0xBF-content-milestone-complete.md) |
| single source of truth | One place where a fact is written, used by all others | [0xDE](../../CHAPTERS/chapter-0xDE-version-number.md) |
| sips | A program of macOS that changes the size of pictures | [0xEB](../../CHAPTERS/chapter-0xEB-app-icon.md) |
| size limit | The largest size that is accepted | [0xB4](../../CHAPTERS/chapter-0xB4-content-packaging.md) |
| `sizeof` | The size of a type or value in bytes | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| skip | To leave something out and go on | [0xB2](../../CHAPTERS/chapter-0xB2-content-loading.md) |
| skybox | A large cube around the world with pictures of the sky | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| skydome | Sphere of sky geometry | [0x5E](../../CHAPTERS/chapter-0x5E-sky-and-clouds.md) |
| slab | The space between two parallel planes | [0x88](../../CHAPTERS/chapter-0x88-hitscan.md) |
| slab method | Ray-box intersection by per-axis intervals | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| slice | A part of something larger, such as a named rectangle in a sprite | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| sliding | Moving along a wall by resolving axes | [0x80](../../CHAPTERS/chapter-0x80-player-controller.md) |
| slot | One place in an array that can be free or in use | [0x31](../../CHAPTERS/chapter-0x31-entity-component-system.md) |
| slug | A single solid projectile instead of pellets | [0x83](../../CHAPTERS/chapter-0x83-shotgun.md) |
| smoke test | A quick test whether a program starts at all | [0xE9](../../CHAPTERS/chapter-0xE9-build-script.md) |
| smoothing | Exponential easing toward the goal | [0x78](../../CHAPTERS/chapter-0x78-camera-follow.md) |
| smoothstep | An ease curve with zero slope at both ends | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| snap | Round to the art grid | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| snapshot | A copy of values at one moment | [0x98](../../CHAPTERS/chapter-0x98-victory-screen.md) |
| snapshot test | Comparing against a recorded result | [0x67](../../CHAPTERS/chapter-0x67-map-tests.md) |
| SoA / AoS | Struct-of-arrays / array-of-structs layout | [0x31](../../CHAPTERS/chapter-0x31-entity-component-system.md) |
| soak test | A test that lets a program run for a very long time | [0xDC](../../CHAPTERS/chapter-0xDC-final-qa.md) |
| soft break | A break at a space | [0x30](../../CHAPTERS/chapter-0x30-text-renderer.md) |
| soft particles | Fading sprites near geometry using depth | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| solid | Letting nothing through; in our maps, a cell with sector 0 | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| solid cell | A cell with sector 0: rock, nobody can go there | [0xFB](../../CHAPTERS/chapter-0xFB-appendix-tiled.md) |
| solver | A program that finds out whether a puzzle has a solution | [0xC0](../../CHAPTERS/chapter-0xC0-campaign-design.md) |
| sort key | The fields that determine batching | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| sorting | Drawing far before near for transparency | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| sound device | The loudspeaker or headphones, as the system shows them to a program | [0xE2](../../CHAPTERS/chapter-0xE2-load-time.md) |
| source | Where something comes from; in blending, the new color | [0x4B](../../CHAPTERS/chapter-0x4B-blend-modes.md) |
| source file | The file in which you work, here `.aseprite` and `.lua` | [0xA7](../../CHAPTERS/chapter-0xA7-aseprite-pipeline-milestone.md) |
| source kind | Key, stick axis or trigger | [0x7A](../../CHAPTERS/chapter-0x7A-gamepad-mapping.md) |
| source of truth | The single place data lives | [0x5F](../../CHAPTERS/chapter-0x5F-3d-milestone.md) |
| source rectangle | The part of a picture that is drawn | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| spacing | Empty space between two tiles in a sheet | [0xA1](../../CHAPTERS/chapter-0xA1-tiles.md) |
| spacing / margin | Gutters and borders in the atlas | [0x60](../../CHAPTERS/chapter-0x60-tiled-pipeline.md) |
| spark | A small glowing dot that flies, falls and goes out | [0xDA](../../CHAPTERS/chapter-0xDA-polish-pass.md) |
| sparse | With many empty places | [0x87](../../CHAPTERS/chapter-0x87-weapon-switching.md) |
| spatial hash | Hashed grid of buckets | [0x33](../../CHAPTERS/chapter-0x33-spatial-hash.md) |
| spawn | To make something appear in the level, or the place where it appears | [0x37](../../CHAPTERS/chapter-0x37-particles.md) |
| spawn debt | Fractional particles owed | [0x7F](../../CHAPTERS/chapter-0x7F-particle-pool-revisit.md) |
| spawn volume | The region particles appear in | [0x7C](../../CHAPTERS/chapter-0x7C-particle-emitters.md) |
| spawner | Code that creates entities over time | [0x3B](../../CHAPTERS/chapter-0x3B-small-2d-game.md) |
| spawning | Creating live entities from data | [0x64](../../CHAPTERS/chapter-0x64-entity-spawning.md) |
| special | The number on a line that says what the line does | [0xFB](../../CHAPTERS/chapter-0xFB-appendix-tiled.md) |
| sphere cast | Swept sphere instead of a thin ray | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| sphere collider | Center plus radius | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| spherical coordinates | Distance, yaw and pitch instead of x, y, z | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| spiral of death | The runaway catch-up loop | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| spread | How far shots stray to the side | [0x71](../../CHAPTERS/chapter-0x71-dither-patterns.md) |
| spring arm | A way to hold the camera behind the player that gets shorter near walls | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| sprite | A picture of a figure or thing in the game | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| sprite sheet | One picture that holds all frames of an animation | [0x08](../../CHAPTERS/chapter-0x08-sprite-animation.md) |
| squared distance | Distance without the square root | [0x23](../../CHAPTERS/chapter-0x23-palette.md) |
| sRGB | The standard display encoding | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| stable sort | Sorting that keeps equal elements in the order they had | [0x45](../../CHAPTERS/chapter-0x45-billboards-and-sorting.md) |
| stack | A pile where the last one in is the first one out | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| stage | One named part of the timeline | [0x86](../../CHAPTERS/chapter-0x86-reload-animation.md) |
| stagger | A short time in which the boss does nothing | [0x92](../../CHAPTERS/chapter-0x92-boss-fight.md) |
| staging area | The set of changes for the next commit | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| stair run | Sequence of step heights | [0x6C](../../CHAPTERS/chapter-0x6C-stairs-and-steps.md) |
| stairs | A sequence of increasing floor heights | [0x6B](../../CHAPTERS/chapter-0x6B-lifts-and-stairs.md) |
| stale | Old data that should be replaced | [0xB3](../../CHAPTERS/chapter-0xB3-hot-reload.md) |
| stand-in | A small replacement for a part that a test cannot use | [0xCF](../../CHAPTERS/chapter-0xCF-shell-milestone.md) |
| standard error | A second output for messages about problems | [0xE8](../../CHAPTERS/chapter-0xE8-package-manifest.md) |
| standing test | Whether the rider is on the platform | [0x6B](../../CHAPTERS/chapter-0x6B-lifts-and-stairs.md) |
| start value | The value before the player changes anything | [0xCA](../../CHAPTERS/chapter-0xCA-options-screen.md) |
| state | One of several ways to be, such as idle or chase; also all values that change while playing | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| state change | Reconfiguring the GPU between draws | [0x4A](../../CHAPTERS/chapter-0x4A-materials.md) |
| state machine | Code that is always in one of several named states and has rules for changing between them | [0x08](../../CHAPTERS/chapter-0x08-sprite-animation.md) |
| statechart | Hierarchical, parallel extended FSM | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| static | At file scope: private to this file; at function scope: private to that function | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| static assert | Compile-time check | [0x13](../../CHAPTERS/chapter-0x13-logging-and-asserts.md) |
| `static const` | File-private, read-only data | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| static library | An archive of object files, searched by the linker | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| station | One step on the way from a file to the game | [0xB7](../../CHAPTERS/chapter-0xB7-content-milestone.md) |
| stats table | Read-only configuration per kind | [0x91](../../CHAPTERS/chapter-0x91-three-enemy-types.md) |
| status | How something stands at the moment | [0x35](../../CHAPTERS/chapter-0x35-behavior-tree.md) |
| status bar | The health/armor/ammo readout | [0x93](../../CHAPTERS/chapter-0x93-hud-and-status-bar.md) |
| stencil portal | Clip the next view with the stencil buffer | [0x5C](../../CHAPTERS/chapter-0x5C-portal-rendering.md) |
| step | One fixed piece of time in the game; in a map, a difference in floor height | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| step into (`step`) | Run the current line; enter a function it calls | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| step limit | The highest floor difference you can walk up | [0x5F](../../CHAPTERS/chapter-0x5F-3d-milestone.md) |
| step over (`next`) | Run the current line; run any call it makes whole | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| step size | How much the scale changes per adjustment | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |
| step up | To walk onto a slightly higher floor | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| step-up | Climbing a small floor difference | [0x80](../../CHAPTERS/chapter-0x80-player-controller.md) |
| stipple | The dotted look of dithering | [0x4C](../../CHAPTERS/chapter-0x4C-alpha-cutout.md) |
| stop | To end playing and go back to the start | [0x5A](../../CHAPTERS/chapter-0x5A-door-and-lift-animation.md) |
| stored frame | The frame actually kept in the sheet | [0x50](../../CHAPTERS/chapter-0x50-rotation-frames.md) |
| strafe | To walk sideways while looking ahead | [0xC5](../../CHAPTERS/chapter-0xC5-level-five.md) |
| strafing | Walking sideways while looking at the enemy | [0xD1](../../CHAPTERS/chapter-0xD1-enemy-balance.md) |
| streak | Line along the direction of motion | [0x7D](../../CHAPTERS/chapter-0x7D-particle-shapes.md) |
| stream | Decoding audio in chunks while playing | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| streaming | Reading assets on demand instead of all at once | [0x66](../../CHAPTERS/chapter-0x66-asset-packing.md) |
| stretching | Texels distorted by projection angle | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| strict | Refuses everything that does not follow the rules | [0xB2](../../CHAPTERS/chapter-0xB2-content-loading.md) |
| strict aliasing | The rule that such access is undefined | [0x62](../../CHAPTERS/chapter-0x62-geometry-from-map.md) |
| stride | Bytes from one row to the next | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| strike | The moment an attack takes effect | [0x92](../../CHAPTERS/chapter-0x92-boss-fight.md) |
| string | A char array ending in a zero byte | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| strip | A sheet with a single row of frames | [0xA4](../../CHAPTERS/chapter-0xA4-hud.md) |
| strong guarantee | State unchanged when an operation fails | [0x22](../../CHAPTERS/chapter-0x22-error-handling.md) |
| struct | A C type that groups several values under one name | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| structural error | Data that cannot be loaded | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| sub-pixel | Position between art pixels | [0x72](../../CHAPTERS/chapter-0x72-pixel-perfect.md) |
| subsequence | Ordered but possibly skipped elements | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| substep | One short piece of the segment | [0x89](../../CHAPTERS/chapter-0x89-projectiles.md) |
| suffix match | The sequence is the newest part of history | [0x7B](../../CHAPTERS/chapter-0x7B-combo-inputs.md) |
| suite | A group of tests | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| summary | A short text with the main facts | [0xBB](../../CHAPTERS/chapter-0xBB-document-the-pipeline.md) |
| supply | What a level offers the player, for example in ammunition | [0xD2](../../CHAPTERS/chapter-0xD2-ammo-balance.md) |
| swap | To exchange two things | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| swap-remove | To delete an element of an array by moving the last one into its place | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| swatch | One color square of a palette | [0x1A](../../CHAPTERS/chapter-0x1A-aseprite-basics.md) |
| sway | A soft swing of the weapon while you walk or turn | [0x85](../../CHAPTERS/chapter-0x85-weapon-sway.md) |
| sweep | Collide the whole travelled segment | [0x89](../../CHAPTERS/chapter-0x89-projectiles.md) |
| swept test | Collision along a movement, not a position | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| symbol | A name in the object file, such as `_counter_add` | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| symbolic link | A small file that only says "look over there" | [0xF0](../../CHAPTERS/chapter-0xF0-mod-support.md) |
| symptom | What somebody sees when the bug happens | [0xD9](../../CHAPTERS/chapter-0xD9-bug-log.md) |
| synthesized | Computed from waves, not recorded | [0xC5](../../CHAPTERS/chapter-0xC5-level-five.md) |
| system | A function that runs once per frame for one task | [0x20](../../CHAPTERS/chapter-0x20-engine-skeleton.md) |
| system cursor | The pointer that the operating system draws | [0xA6](../../CHAPTERS/chapter-0xA6-cursor.md) |

## T

| Word | Meaning | Lesson |
| --- | --- | --- |
| t interval | Range of ray distances inside a shape | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| table | A list of rows with the same columns | [0xB0](../../CHAPTERS/chapter-0xB0-content-table.md) |
| tag | A name for a range of frames in Aseprite; in git, a name for one commit; in a map, a number that links lines and sectors | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| tally | The counted results at the end of a level | [0x6F](../../CHAPTERS/chapter-0x6F-secret-areas.md) |
| taper | Shrinking width toward the tail | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| target | What somebody aims at or wants to reach; in a Makefile, what a rule makes | [0x29](../../CHAPTERS/chapter-0x29-camera-system.md) |
| TDD | Writing the test before the code | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| team color | A variant per player team | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| technical debt | Quick solutions now that cost work later | [0x3F](../../CHAPTERS/chapter-0x3F-part-ii-review.md) |
| telegraph | To show an attack before it lands | [0x92](../../CHAPTERS/chapter-0x92-boss-fight.md) |
| teleporter | A line that puts you into another room | [0xC4](../../CHAPTERS/chapter-0xC4-level-four.md) |
| temporal noise | Noise that changes per frame | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| temporal upscale | Using previous frames to reconstruct detail | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |
| temporary file | A file that exists only while the work is going on | [0x9C](../../CHAPTERS/chapter-0x9C-save-game.md) |
| temporary folder | A folder that is deleted afterwards | [0xEF](../../CHAPTERS/chapter-0xEF-packaging-milestone.md) |
| tension | The feeling that something may happen soon | [0xD3](../../CHAPTERS/chapter-0xD3-pacing.md) |
| terminal | A state that nothing leaves; also the window in which you type commands | [0x8D](../../CHAPTERS/chapter-0x8D-enemy-state-machine.md) |
| terminator | The zero byte that marks the end of a text in C | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| ternary `? :` | The C operator that chooses between two values: a ? b : c | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| tex_scale | World units per texture repeat | [0x41](../../CHAPTERS/chapter-0x41-3d-quads.md) |
| texel | One pixel of a texture | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| texel center | `(i + 0.5) / n`, where a texel is exact | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| texel density | Texture pixels per world unit | [0x41](../../CHAPTERS/chapter-0x41-3d-quads.md) |
| texture | A picture in the memory of the graphics card | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| texture coordinate | Position along the wall, 0..1 | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| texture offset | Shift of the pattern in repeats | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| texture scale | World units per repeat | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| texture space | Normalized coordinate system of the texture | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| thing kind | Classification of a map object | [0x64](../../CHAPTERS/chapter-0x64-entity-spawning.md) |
| thinker | DOOM's name for an updatable map object | [0x5A](../../CHAPTERS/chapter-0x5A-door-and-lift-animation.md) |
| thread | One stream of execution inside a process | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| threshold | The value at which something changes | [0x92](../../CHAPTERS/chapter-0x92-boss-fight.md) |
| tic | One step of the Doom simulation, 1/35 of a second | [0xFE](../../CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) |
| tick | One fixed step of the simulation; as a verb, to move a timer on | [0x0B](../../CHAPTERS/chapter-0x0B-fixed-timestep.md) |
| tie | Two equal scores | [0x9B](../../CHAPTERS/chapter-0x9B-high-score.md) |
| tie-breaker | The rule that picks between two equally good options | [0x8E](../../CHAPTERS/chapter-0x8E-enemy-pathfinding.md) |
| tile | One square picture from which floors and walls are put together | [0xA1](../../CHAPTERS/chapter-0xA1-tiles.md) |
| tile id | 1-based index into one tileset | [0x60](../../CHAPTERS/chapter-0x60-tiled-pipeline.md) |
| tile layer | A grid of tile numbers in Tiled | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| Tiled | The program in which the maps of this book can be edited | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| tileset | One picture cut into numbered tiles | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| tiling | Repeating a texture by UV beyond 1 | [0x41](../../CHAPTERS/chapter-0x41-3d-quads.md) |
| time stamp | The moment a file was last changed, as a number | [0xB3](../../CHAPTERS/chapter-0xB3-hot-reload.md) |
| time to kill | Seconds from the first shot until an enemy falls | [0xD0](../../CHAPTERS/chapter-0xD0-weapon-balance.md) |
| timeline | What happens at which time, in order | [0x6E](../../CHAPTERS/chapter-0x6E-trigger-chaining.md) |
| timer | Seconds accumulated in the current frame | [0x08](../../CHAPTERS/chapter-0x08-sprite-animation.md) |
| timestamp | The date and time a file was last changed | [0xE9](../../CHAPTERS/chapter-0xE9-build-script.md) |
| tint | A color that is multiplied into a picture | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| to blank | To write spaces over a part of a text, so that everything else keeps its place | [0xF9](../../CHAPTERS/chapter-0xF9-appendix-raylib.md) |
| to catch up | To run several steps in one frame after a delay | [0xE3](../../CHAPTERS/chapter-0xE3-frame-budget.md) |
| to curate | To choose and improve entries by hand | [0xFD](../../CHAPTERS/chapter-0xFD-appendix-glossary.md) |
| to diverge | To drift apart, slowly at first and then completely | [0xF5](../../CHAPTERS/chapter-0xF5-demo-replay.md) |
| to forge | To change a file on purpose and make it look correct | [0xCC](../../CHAPTERS/chapter-0xCC-save-slots.md) |
| to fork | To take a copy of a project and develop it in your own direction | [0xFF](../../CHAPTERS/chapter-0xFF-the-last-lesson.md) |
| to generate | To let a program write a file | [0xF4](../../CHAPTERS/chapter-0xF4-api-documentation.md) |
| to parse | To take a text apart and find out what its pieces are | [0xF4](../../CHAPTERS/chapter-0xF4-api-documentation.md) |
| to scan | To read a text from start to end and pick out what you need | [0xF9](../../CHAPTERS/chapter-0xF9-appendix-raylib.md) |
| to stage | To put together everything that belongs into a package | [0xE9](../../CHAPTERS/chapter-0xE9-build-script.md) |
| to trust | To use something without checking it | [0xF0](../../CHAPTERS/chapter-0xF0-mod-support.md) |
| to validate | To check that data follows the rules before using it | [0xF1](../../CHAPTERS/chapter-0xF1-map-packs.md) |
| toggle | To switch between two states | [0x99](../../CHAPTERS/chapter-0x99-pause-menu.md) |
| token | One word, number or sign in a text | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| tokenizer | Turns text into tokens | [0x1B](../../CHAPTERS/chapter-0x1B-tiled-basics.md) |
| tolerance | The difference we accept as noise | [0xE7](../../CHAPTERS/chapter-0xE7-performance-review.md) |
| tombstone | "deleted" marker that keeps probe chains intact | [0x11](../../CHAPTERS/chapter-0x11-hash-maps.md) |
| tone mapping | Mapping HDR light into a display range | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| top | The active screen | [0x94](../../CHAPTERS/chapter-0x94-menus-and-screens.md) |
| top-down | Seen from above, like a map | [0xF3](../../CHAPTERS/chapter-0xF3-a-second-game.md) |
| total | The sum of everything | [0xCD](../../CHAPTERS/chapter-0xCD-end-screen.md) |
| total ascent | Last height minus first | [0x6C](../../CHAPTERS/chapter-0x6C-stairs-and-steps.md) |
| total time | All time spent in a function, over all its calls | [0xE4](../../CHAPTERS/chapter-0xE4-profiling.md) |
| totals | The counters of all finished levels together | [0xC7](../../CHAPTERS/chapter-0xC7-campaign-flow.md) |
| touch radius | How close counts as contact | [0x8B](../../CHAPTERS/chapter-0x8B-pickups.md) |
| touching | Distance exactly equal, counts by convention | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| tracer | The short-lived line showing a shot | [0x82](../../CHAPTERS/chapter-0x82-pistol.md) |
| trade-off | A gain in one place that is paid for in another one | [0xD7](../../CHAPTERS/chapter-0xD7-balance-milestone.md) |
| trail | A line of recent positions behind something that moves | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |
| trailing bytes | Extra bytes after the end of the data | [0xB5](../../CHAPTERS/chapter-0xB5-pack-reader.md) |
| transfer function | The encoding curve | [0x4F](../../CHAPTERS/chapter-0x4F-color-space.md) |
| transform | Translation, rotation and scale | [0x32](../../CHAPTERS/chapter-0x32-scene-graph.md) |
| transient target | A texture reused by later passes | [0x53](../../CHAPTERS/chapter-0x53-post-fx-chain.md) |
| transition | The change from one state to another | [0x15](../../CHAPTERS/chapter-0x15-game-states.md) |
| translation table | DOOM's term for a remap | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| translation unit | One `.c` after preprocessing, with all includes pasted in | [0x04](../../CHAPTERS/chapter-0x04-modules-and-the-build.md) |
| trauma | Accumulated shake energy, 0..1 | [0x56](../../CHAPTERS/chapter-0x56-screen-shake.md) |
| tread | Horizontal length of a step | [0x6C](../../CHAPTERS/chapter-0x6C-stairs-and-steps.md) |
| trial | Here: starting the packed game the way a stranger would | [0xEF](../../CHAPTERS/chapter-0xEF-packaging-milestone.md) |
| triangle | The primitive the GPU draws | [0x40](../../CHAPTERS/chapter-0x40-mesh-basics.md) |
| trigger | Something that starts something else; on a gamepad, the button under your finger that knows how far it is pressed | [0x5A](../../CHAPTERS/chapter-0x5A-door-and-lift-animation.md) |
| trilinear | Blend of two mip levels | [0x43](../../CHAPTERS/chapter-0x43-texture-sampling.md) |
| triplanar | Three projections blended by the normal | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| true color | Direct RGBA per pixel | [0x70](../../CHAPTERS/chapter-0x70-palette-shader.md) |
| truncation | Stopping at capacity instead of overflowing | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| tuning | Changing numbers until the game feels right | [0x96](../../CHAPTERS/chapter-0x96-difficulty-settings.md) |
| tunneling | A quick body passing through a thin wall because no step ends inside it | [0x48](../../CHAPTERS/chapter-0x48-3d-collision.md) |
| turn-based | Nothing moves until the player does something | [0xF3](../../CHAPTERS/chapter-0xF3-a-second-game.md) |
| tween | Interpolated transition between values | [0x6E](../../CHAPTERS/chapter-0x6E-trigger-chaining.md) |
| type erasure | Storing `void *` and casting later | [0x21](../../CHAPTERS/chapter-0x21-asset-manager.md) |
| typed view | A struct with named fields made from a row of general data | [0xB8](../../CHAPTERS/chapter-0xB8-add-a-weapon.md) |
| typedef | Giving a type a new short name | [0x01](../../CHAPTERS/chapter-0x01-shapes-and-input.md) |
| typewriter effect | Text that appears letter by letter | [0xC8](../../CHAPTERS/chapter-0xC8-intro-screen.md) |

## U

| Word | Meaning | Lesson |
| --- | --- | --- |
| U coordinate | Horizontal texture axis | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| UI scale | Keeping interface elements at native resolution | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |
| umbrella header | One header that includes all the others | [0xF2](../../CHAPTERS/chapter-0xF2-engine-library.md) |
| undefined behavior | Code C does not define; anything may happen | [0x03](../../CHAPTERS/chapter-0x03-data.md) |
| uniform | Constant input set by the CPU | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| uniform array | An array uniform set from the CPU | [0x70](../../CHAPTERS/chapter-0x70-palette-shader.md) |
| uniform branch | Shader branch on a uniform value | [0x53](../../CHAPTERS/chapter-0x53-post-fx-chain.md) |
| uniform sampling | Equal density everywhere in a shape | [0x7C](../../CHAPTERS/chapter-0x7C-particle-emitters.md) |
| unit test | A small, isolated, fast check of one behavior | [0x3A](../../CHAPTERS/chapter-0x3A-unit-testing.md) |
| unit vector | A vector of length 1 | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| unloaded | Not in memory yet | [0xAD](../../CHAPTERS/chapter-0xAD-sound-loading.md) |
| unproject | Screen point to world ray | [0x49](../../CHAPTERS/chapter-0x49-raycasts-and-picking.md) |
| unreachable | A cell the wave never enters | [0x8E](../../CHAPTERS/chapter-0x8E-enemy-pathfinding.md) |
| untrusted input | Data from somebody we do not know, which may be wrong or made to harm | [0xF1](../../CHAPTERS/chapter-0xF1-map-packs.md) |
| update texture | Uploading CPU pixels to the GPU | [0x54](../../CHAPTERS/chapter-0x54-vignette-and-grain.md) |
| upload | Copying an image to the GPU | [0x07](../../CHAPTERS/chapter-0x07-textures-and-images.md) |
| upper span | Wall between two ceilings | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| upscale | Stretching the low-res image to the window | [0x52](../../CHAPTERS/chapter-0x52-render-scale.md) |
| use | To press the button that opens doors and works switches | [0x6D](../../CHAPTERS/chapter-0x6D-sector-triggers.md) |
| use after free | Using memory that was already given back | [0x0F](../../CHAPTERS/chapter-0x0F-memory-arenas.md) |
| useful | A collection that changes something | [0x8B](../../CHAPTERS/chapter-0x8B-pickups.md) |
| user folder | The folder in which our game keeps the files of one player | [0xEC](../../CHAPTERS/chapter-0xEC-asset-paths.md) |
| UTF-8 | A variable-length byte encoding of codepoints | [0x06](../../CHAPTERS/chapter-0x06-text-and-fonts.md) |
| UTI | Uniform type identifier, the file kind | [0x3E](../../CHAPTERS/chapter-0x3E-packaging.md) |
| UV | The position inside a texture, from 0 to 1 in both directions | [0x2E](../../CHAPTERS/chapter-0x2E-font-packing.md) |
| UV along | Texture coordinate following the ribbon | [0x7E](../../CHAPTERS/chapter-0x7E-particle-trails.md) |

## V

| Word | Meaning | Lesson |
| --- | --- | --- |
| V coordinate | Vertical texture axis | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| valid | Following all rules | [0xBD](../../CHAPTERS/chapter-0xBD-campaign-content.md) |
| validate | To check whether data follows the rules | [0x9D](../../CHAPTERS/chapter-0x9D-load-game.md) |
| validation | Checking data before using it | [0x63](../../CHAPTERS/chapter-0x63-map-validation.md) |
| value noise | Interpolated random lattice values | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| VAO / VBO / EBO | Vertex array, vertex buffer, index buffer objects | [0x40](../../CHAPTERS/chapter-0x40-mesh-basics.md) |
| variant | One recolored version of an asset | [0x74](../../CHAPTERS/chapter-0x74-palette-swap-sprites.md) |
| varying | Interpolated value between stages | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| vector | Pair of numbers: position or displacement | [0x0C](../../CHAPTERS/chapter-0x0C-math-vectors.md) |
| velocity | Speed with a direction, here `vx` pixels per second | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |
| verdict | The final answer after all checks | [0xBC](../../CHAPTERS/chapter-0xBC-content-tooling-review.md) |
| version | A name or number for one state of a program or a file | [0xAB](../../CHAPTERS/chapter-0xAB-map-metadata.md) |
| version number | The name of one state of a program, written as numbers | [0xDE](../../CHAPTERS/chapter-0xDE-version-number.md) |
| vertex | One corner of a shape, with its position and other values | [0x40](../../CHAPTERS/chapter-0x40-mesh-basics.md) |
| vertex budget | How many vertices a level can hold | [0x62](../../CHAPTERS/chapter-0x62-geometry-from-map.md) |
| vertex lighting | Light stored per vertex, interpolated | [0x44](../../CHAPTERS/chapter-0x44-sector-lighting.md) |
| vertex shader | The small program that runs once for every corner of a mesh | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| view | What the camera sees; in code, a value that looks at data owned by somebody else | [0x62](../../CHAPTERS/chapter-0x62-geometry-from-map.md) |
| view bob | The weapon's sway while walking | [0x84](../../CHAPTERS/chapter-0x84-weapon-view-bob.md) |
| view depth | Distance along the view axis | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| view space | Coordinates relative to the eye | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| vignette | Darker edges around the picture | [0x2D](../../CHAPTERS/chapter-0x2D-shaders.md) |
| visible pixel | A pixel that is not see-through | [0xFA](../../CHAPTERS/chapter-0xFA-appendix-aseprite.md) |
| visplane | A span of ceiling or floor DOOM draws at once | [0x5B](../../CHAPTERS/chapter-0x5B-sector-elevation.md) |
| voice | One playing instance of a sound | [0x09](../../CHAPTERS/chapter-0x09-audio-basics.md) |
| volley | Shots that belong to one attack or one shooter | [0x92](../../CHAPTERS/chapter-0x92-boss-fight.md) |
| volumetric fog | Fog computed through space with light shafts | [0x47](../../CHAPTERS/chapter-0x47-fog.md) |
| vsync | The display synchronization that can cap frames | [0x02](../../CHAPTERS/chapter-0x02-time-and-motion.md) |

## W

| Word | Meaning | Lesson |
| --- | --- | --- |
| WAD | The file in which Doom keeps everything: maps, pictures, sounds | [0xFE](../../CHAPTERS/chapter-0xFE-the-road-to-kdoom.md) |
| walk cycle | One full stride of the sway | [0x84](../../CHAPTERS/chapter-0x84-weapon-view-bob.md) |
| walk-over | A line that works when you walk across it | [0x6D](../../CHAPTERS/chapter-0x6D-sector-triggers.md) |
| walker | A cell position with a timer between steps | [0x8E](../../CHAPTERS/chapter-0x8E-enemy-pathfinding.md) |
| walking field | For every cell, the number of steps to the player | [0xC4](../../CHAPTERS/chapter-0xC4-level-four.md) |
| wall height | Wall size divided by distance, in pixels | [0x58](../../CHAPTERS/chapter-0x58-raycasting-renderer.md) |
| wall segment | A floor line with height, textured as a quad | [0x41](../../CHAPTERS/chapter-0x41-3d-quads.md) |
| warning | The time between the start of an attack and its effect | [0xC4](../../CHAPTERS/chapter-0xC4-level-four.md) |
| watcher | Code that detects a file change | [0x39](../../CHAPTERS/chapter-0x39-hot-reload.md) |
| watchpoint | Stop whenever a chosen memory location changes | [0x05](../../CHAPTERS/chapter-0x05-debugging-with-lldb.md) |
| wave | All cells at the same distance in a search; also a sound in memory | [0x8E](../../CHAPTERS/chapter-0x8E-enemy-pathfinding.md) |
| waveform | The shape of samples over time | [0x1C](../../CHAPTERS/chapter-0x1C-lmms-basics.md) |
| waypoint | A place an enemy walks to on its route | [0x8F](../../CHAPTERS/chapter-0x8F-combat-and-items-milestone.md) |
| weapon def | The facts about one weapon: damage, spread, time between shots | [0xB8](../../CHAPTERS/chapter-0xB8-add-a-weapon.md) |
| whisker | Extra offset ray around the main one | [0x51](../../CHAPTERS/chapter-0x51-camera-collision.md) |
| white noise | Independent random samples | [0x0E](../../CHAPTERS/chapter-0x0E-random-and-noise.md) |
| whitespace | Spaces, tabs, newlines and friends | [0x12](../../CHAPTERS/chapter-0x12-files-and-strings.md) |
| wildcard | An entry that fits everything | [0x34](../../CHAPTERS/chapter-0x34-state-machine.md) |
| win rate | The share of campaigns that reach the end | [0xD5](../../CHAPTERS/chapter-0xD5-difficulty-tuning.md) |
| win state | The match is over and nothing moves | [0x3C](../../CHAPTERS/chapter-0x3C-engine-demo.md) |
| wind-up | The time between the warning and the hit of an attack | [0x92](../../CHAPTERS/chapter-0x92-boss-fight.md) |
| winding | The order of the corners of a triangle, which decides its front side | [0x40](../../CHAPTERS/chapter-0x40-mesh-basics.md) |
| window depth | The normalized `0..1` value stored | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| wireframe | Outlines only, no filled faces | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| workflow | The steps from an idea to its place in the game | [0xB8](../../CHAPTERS/chapter-0xB8-add-a-weapon.md) |
| working folder | The folder in which a program looks for files whose name does not start with `/` | [0xEA](../../CHAPTERS/chapter-0xEA-app-bundle.md) |
| working palette | The per-frame rotated copy | [0x76](../../CHAPTERS/chapter-0x76-palette-cycling.md) |
| working tree | The files as they are on disk | [0x19](../../CHAPTERS/chapter-0x19-git-and-asset-layout.md) |
| world space | Absolute coordinates in the level | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| world struct | The boxes, count and gravity bundled | [0x89](../../CHAPTERS/chapter-0x89-projectiles.md) |
| world-aligned UV | Texture coordinate from world position | [0x69](../../CHAPTERS/chapter-0x69-sector-uvs.md) |
| world-to-screen | Projecting 3D points to pixels | [0x55](../../CHAPTERS/chapter-0x55-debug-3d.md) |
| worst case | The largest cost in any of the fights | [0xD1](../../CHAPTERS/chapter-0xD1-enemy-balance.md) |
| wrap | To go on at the other end, or in the next line | [0x24](../../CHAPTERS/chapter-0x24-math-extensions.md) |
| wrap around | To go from the last one to the first, or back | [0x9A](../../CHAPTERS/chapter-0x9A-options-menu.md) |
| wrap mode | What a texture does outside 0 to 1: repeat, stop or mirror | [0x42](../../CHAPTERS/chapter-0x42-uv-mapping.md) |
| wrapper | A thin layer that makes something easier to use | [0xB6](../../CHAPTERS/chapter-0xB6-content-bundle.md) |

## X

| Word | Meaning | Lesson |
| --- | --- | --- |
| x-ray | Drawing through geometry with depth off | [0x55](../../CHAPTERS/chapter-0x55-debug-3d.md) |
| x-ray mode | Drawing through walls by disabling depth | [0x28](../../CHAPTERS/chapter-0x28-debug-draw.md) |
| XML | A way to write text between names in angle brackets, such as `<key>...</key>` | [0xEA](../../CHAPTERS/chapter-0xEA-app-bundle.md) |
| XOR | Compares two bits: 1 when they differ, 0 when they are equal; written `^` in C | [0xCC](../../CHAPTERS/chapter-0xCC-save-slots.md) |

## Y

| Word | Meaning | Lesson |
| --- | --- | --- |
| Y-axis billboard | Upright billboard that only yaws | [0x1F](../../CHAPTERS/chapter-0x1F-first-billboard.md) |
| yaw | How far you turn left or right | [0x1D](../../CHAPTERS/chapter-0x1D-3d-camera.md) |
| yaw, pitch | Angle to the side, angle up or down | [0xC1](../../CHAPTERS/chapter-0xC1-level-one.md) |

## Z

| Word | Meaning | Lesson |
| --- | --- | --- |
| z-buffer | Another name for the depth buffer | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| z-fighting | Two surfaces alternating at equal depth | [0x4E](../../CHAPTERS/chapter-0x4E-depth-buffer.md) |
| zip file | Many files packed into one and made smaller | [0xEE](../../CHAPTERS/chapter-0xEE-code-signing-and-release.md) |
| zone | A named piece of code that is measured | [0xE4](../../CHAPTERS/chapter-0xE4-profiling.md) |
<!-- end words -->
