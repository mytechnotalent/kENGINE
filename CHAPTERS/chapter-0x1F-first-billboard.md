# Lesson 0x1F - First Billboard

> **Before you start:** [Lesson 0x1E - First 3D Scene](chapter-0x1E-first-3d-scene.md)
>
> **Goal:** put 2D sprites inside the room from `0x1E`, always facing the camera - the DOOM trick - and understand the quad math behind it, including how a sprite sheet picks a rotation frame. The walls get a brick texture too, so Part I ends with a textured 3D room you can walk through, with sprites in it.
>
> **Files:** [`lessons/0x1F-first-billboard/`](../lessons/0x1F-first-billboard/)

Controls: `WASD` move, arrow keys look, `Esc` exits.

By the end you will be able to explain what a billboard is, how a camera-facing quad is built from the view direction, why world-up fails when looking straight down, how depth and transparency interact, and how `atan2` selects one of eight rotation frames.

## What you need

- Lesson `0x1E` finished
- `clang-format` for the format check

## What a billboard is

A **billboard** is a flat 2D sprite placed in a 3D world and rotated to always face the camera. However you move, you see its front.

That is how DOOM drew every monster, item and weapon: the world was 3D geometry, the actors were flat pictures. It is cheap (one quad instead of a model), it matches a pixel-art style, and it still reads as 3D because the world around it has perspective and depth.

Two kinds:

- **Full billboard:** faces the camera completely, including up/down. Good for sparks and round objects.
- **Y-axis billboard:** rotates only around the vertical axis. Good for characters standing on the floor - they stay upright when you look down.

raylib's `DrawBillboard` and `DrawBillboardRec` draw the upright kind: the quad turns left and right with the camera, and its up direction is always world up `(0, 1, 0)`. `DrawBillboardRec` adds a source rectangle, and `DrawBillboardPro` lets you choose the up vector, the origin and a rotation. The quad math below builds the full kind yourself.

## The quad math

A billboard is one square, centered at the actor, lying in the plane perpendicular to the line from the eye to the actor. To build it you need three perpendicular axes:

```
forward = normalize(at - eye)        where the camera looks
right   = normalize(cross(forward, world_up))
up      = cross(right, forward)
```

`cross(a, b)` is the vector perpendicular to both, following the right-hand rule. `cross(forward, up)` gives a vector pointing to the camera's right when `forward` is the view direction.

Then the four corners are the center plus or minus half the size along `right` and `up`:

```
corner(sr, su) = at + right * (sr * half) + up * (su * half)
```

with `sr` and `su` each `-1` or `+1`. That gives bottom-left, bottom-right, top-right, top-left.

Why `world_up` and not the camera's up? For a standing actor, keeping the quad vertical looks right even when the camera tilts. The cost: when the view direction is exactly vertical, `cross(forward, up)` is zero and there is no "right". Clamping the pitch does not help: the direction here runs from the eye to the *sprite*, and you can stand right above one whatever the camera looks at. Any horizontal direction is as good as another then, so our code picks the world x axis.

## Billboards and depth

Opaque geometry writes depth; the billboard quad is tested against it like any triangle. Sprite pixels are mostly transparent, though, and a transparent pixel that still writes depth can hide whatever is drawn behind it later.

The practical rules:

1. Draw all opaque geometry first.
2. Draw billboards after, with alpha blending.
3. Sort billboards back to front when they overlap each other.
4. Use alpha testing (discard) or careful blending rather than opaque depth writes for cutouts.

raylib's default blending handles the color; overlapping transparent sprites remain a sorting problem - an exercise.

## Rotation frames

An 8-direction sprite has a different picture depending on where the camera stands. Given an eye and an actor:

```
dx = eye.x - at.x
dz = eye.z - at.z
angle = atan2(dx, dz)          radians, -pi..pi, 0 when the eye is at +z
frame = round(angle / (2*pi) * rotations) mod rotations
```

`atan2(y, x)` returns the angle of the point `(x, y)` with the correct quadrant - unlike `atan(y/x)`, which cannot tell opposite directions apart. Here the arguments are `dx` and `dz`, so the angle is measured around the vertical axis from +z.

The modulo must handle negatives: in C, `-2 % 8` is `-2`, not `6`. The idiom `((i % n) + n) % n` maps any remainder into `[0, n)`.

With 8 rotations: eye at +z gives frame 0, +x gives 2, -z gives 4, -x gives 6; the other quadrants fall in between.

## The demo

The room, the walking and the collision come from `0x1E`, without changes. New are the pictures, both made in code:

- an 8-frame sheet: a body circle with a marker line pointing in 8 directions,
- a brick wall for the texture of every wall cube.

Four actors stand in the room. As you walk around one, its selected frame changes and the marker turns with your position, exactly like a monster showing its side. Walls hide the actors behind them: that is the depth buffer at work.

## New words

| Word | Meaning |
| --- | --- |
| billboard | 2D sprite that faces the camera |
| quad | four-cornered polygon, two triangles |
| facing | perpendicular to the line from eye to actor |
| right / up vectors | the quad's local axes |
| cross product | vector perpendicular to two inputs |
| rotation frame | one of N pre-drawn views of a sprite |
| atan2 | angle from a pair of coordinates, with quadrant |
| alpha blending | mixing by transparency |
| alpha test | discarding fully transparent pixels |
| sorting | drawing far before near for transparency |
| Y-axis billboard | upright billboard that only yaws |

## The code

```
src/
  main.c      <- entry point
  game.c      <- room, actors, camera and loop
  game.h
  billboard.c <- quad, frame rectangle and rotation index
  billboard.h
  art.c       <- sprite sheet and brick wall, made in code
  art.h
  grid.c      <- collision with the walls, reused from 0x1E
  grid.h
  walk.c      <- the step to take on the floor, reused from 0x1E
  walk.h
  camera3d.c  <- the yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  billboard_test.c <- center, facing plane, size, frame, rotation, vertical
  art_test.c       <- transparent top, feet on the bottom row, bricks
  grid_test.c      <- the collision tests from 0x1E
  walk_test.c      <- the walking tests from 0x1E
```

`src/camera3d.c` is identical to Lesson `0x1D`, and `src/grid.c` and `src/walk.c` are identical to Lesson `0x1E`, headers included. They are not repeated here.

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/billboard.h
#ifndef BILLBOARD_H
#define BILLBOARD_H

#include "raylib.h"

// Corners of one billboard.
#define QUAD_CORNERS 4

/**
 * @brief The four corners of a camera-facing square
 */
typedef struct {
  Vector3 corners[QUAD_CORNERS]; // Around the quad in order.
} quad_t;

/**
 * @brief Build a camera-facing quad
 *
 * Directly above or below the center, the world x axis serves as "right".
 *
 * @param eye camera position
 * @param at quad center
 * @param size side length in world units
 * @return quad corners
 */
quad_t billboard_quad(Vector3 eye, Vector3 at, float size);

/**
 * @brief Center of a sprite that stands on a point
 *
 * @param feet bottom center of the sprite
 * @param size side length in world units
 * @return center to draw it at
 */
Vector3 billboard_center(Vector3 feet, float size);

/**
 * @brief Source rectangle of one frame in a sheet
 *
 * @param frame frame index
 * @param columns frames per row
 * @param fw frame width
 * @param fh frame height
 * @return source rectangle
 */
Rectangle billboard_frame(int frame, int columns, int fw, int fh);

/**
 * @brief Rotation frame of a sprite seen from an eye
 *
 * @param eye camera position
 * @param at sprite position
 * @param rotations number of rotation frames
 * @return frame index in [0, rotations)
 */
int billboard_rotation(Vector3 eye, Vector3 at, int rotations);

#endif // BILLBOARD_H
```

```c
// src/billboard.c
#include "billboard.h"
#include "raymath.h"
#include <math.h>

// Below this length a direction counts as zero.
#define TINY 0.0001f

/**
 * @brief One corner of the quad
 *
 * @param at center
 * @param r right axis
 * @param u up axis
 * @param h half size
 * @param sr right sign
 * @param su up sign
 * @return corner position
 */
static Vector3 corner(Vector3 at, Vector3 r, Vector3 u, float h, float sr,
                      float su) {
  return Vector3Add(
      at, Vector3Add(Vector3Scale(r, sr * h), Vector3Scale(u, su * h)));
}

/**
 * @brief Unit direction from the eye to the center
 *
 * @param eye camera position
 * @param at quad center
 * @return direction, -z when both are the same point
 */
static Vector3 quad_forward(Vector3 eye, Vector3 at) {
  Vector3 f = Vector3Subtract(at, eye);
  return Vector3Length(f) < TINY ? (Vector3){0, 0, -1} : Vector3Normalize(f);
}

/**
 * @brief Horizontal unit direction to the right of a view direction
 *
 * @param f unit view direction
 * @return right, +x when the view is vertical
 */
static Vector3 quad_right(Vector3 f) {
  Vector3 r = Vector3CrossProduct(f, (Vector3){0, 1, 0});
  return Vector3Length(r) < TINY ? (Vector3){1, 0, 0} : Vector3Normalize(r);
}

quad_t billboard_quad(Vector3 eye, Vector3 at, float size) {
  Vector3 f = quad_forward(eye, at), r = quad_right(f);
  Vector3 u = Vector3CrossProduct(r, f);
  float h = size / 2.0f;
  return (quad_t){{corner(at, r, u, h, -1, -1), corner(at, r, u, h, 1, -1),
                   corner(at, r, u, h, 1, 1), corner(at, r, u, h, -1, 1)}};
}

Vector3 billboard_center(Vector3 feet, float size) {
  return (Vector3){feet.x, feet.y + size / 2.0f, feet.z};
}

Rectangle billboard_frame(int frame, int columns, int fw, int fh) {
  return (Rectangle){(float)(frame % columns * fw),
                     (float)(frame / columns * fh), (float)fw, (float)fh};
}

int billboard_rotation(Vector3 eye, Vector3 at, int rotations) {
  if (rotations <= 0)
    return 0;
  float turn = atan2f(eye.x - at.x, eye.z - at.z) / (2.0f * PI);
  int i = (int)roundf(turn * (float)rotations);
  return ((i % rotations) + rotations) % rotations;
}
```

```c
// src/art.h

#ifndef ART_H
#define ART_H

#include "raylib.h"

// Rotation frames in the sprite sheet.
#define ART_FRAMES 8
// Side of one sprite frame in pixels.
#define ART_FRAME 32

/**
 * @brief A row of sprite frames, each with a marker in one of 8 directions
 *
 * @param none
 * @return sheet image, transparent around the sprites
 */
Image art_sheet(void);

/**
 * @brief A brick wall, twice as tall as wide
 *
 * @param none
 * @return wall image
 */
Image art_bricks(void);

#endif // ART_H
```

```c
// src/art.c

#include "art.h"
#include <math.h>

// Radius of the sprite's body in pixels.
#define BODY 10
// Row of the body's center. The body touches the bottom of the frame.
#define BODY_Y (ART_FRAME - 1 - BODY)
// Brick size in pixels, mortar included.
#define BRICK_W 32
#define BRICK_H 16
// Wall image size in pixels.
#define WALL_PX_W 64
#define WALL_PX_H 128

/**
 * @brief Draw one rotation frame into the sheet
 *
 * @param img sheet image
 * @param i frame index
 * @return none
 */
static void draw_frame(Image *img, int i) {
  int x = i * ART_FRAME + ART_FRAME / 2;
  float a = (float)i * (2.0f * PI / (float)ART_FRAMES);
  int dx = (int)roundf(BODY * sinf(a)), dy = (int)roundf(BODY * cosf(a));
  ImageDrawCircle(img, x, BODY_Y, BODY, MAROON);
  ImageDrawLine(img, x, BODY_Y, x + dx, BODY_Y + dy, WHITE);
}

Image art_sheet(void) {
  Image img = GenImageColor(ART_FRAME * ART_FRAMES, ART_FRAME, BLANK);
  for (int i = 0; i < ART_FRAMES; ++i)
    draw_frame(&img, i);
  return img;
}

/**
 * @brief Draw one row of bricks, odd rows shifted by half a brick
 *
 * @param img wall image
 * @param row row index from the top
 * @return none
 */
static void draw_row(Image *img, int row) {
  Color brick = {150, 75, 60, 255};
  for (int x = -(row % 2) * BRICK_W / 2; x < WALL_PX_W; x += BRICK_W)
    ImageDrawRectangle(img, x + 1, row * BRICK_H + 1, BRICK_W - 2, BRICK_H - 2,
                       brick);
}

Image art_bricks(void) {
  Image img = GenImageColor(WALL_PX_W, WALL_PX_H, LIGHTGRAY);
  for (int row = 0; row < WALL_PX_H / BRICK_H; ++row)
    draw_row(&img, row);
  return img;
}
```

```c
// src/game.c
#include "game.h"
#include "art.h"
#include "billboard.h"
#include "camera3d.h"
#include "grid.h"
#include "walk.h"
#include "raylib.h"
#include "raymath.h"

// Sprite side in world units.
#define SPRITE_SIZE 1.5f
// Movement speed in units per second.
#define SPEED 4.0f
// Turn speed in radians per second.
#define TURN_SPEED 1.8f
// Field of view in degrees.
#define FOVY 60.0f
// Collision radius in map units.
#define RADIUS 0.3f
// Wall height and eye height in units.
#define WALL_H 2.0f
#define EYE 1.6f

// The level from 0x1E: '#' is solid, '.' is floor.
static const char *const LEVEL[] = {
    "############", "#..........#", "#..##......#",
    "#..##..###.#", "#......#...#", "#..#...#...#",
    "#..#.......#", "#..........#", "############",
};
// Grid over the level.
static const grid_t grid = {12, 9, LEVEL};
// Where each actor's feet are.
static const Vector3 ACTORS[] = {
    {8.5f, 0, 1.5f}, {5.5f, 0, 4.5f}, {9.5f, 0, 5.5f}, {1.5f, 0, 6.5f}};
// Number of actors.
#define ACTOR_COUNT (int)(sizeof(ACTORS) / sizeof(ACTORS[0]))

// Sprite sheet.
static Texture2D sheet;
// Brick texture.
static Texture2D bricks;
// One textured wall cube, drawn once per solid cell.
static Model wall;
// The camera.
static cam_t cam;

/**
 * @brief Upload an image and release the CPU copy
 *
 * @param img image, freed here
 * @return texture
 */
static Texture2D upload(Image img) {
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Build the textures and the wall cube
 *
 * @param none
 * @return none
 */
static void load_art(void) {
  sheet = upload(art_sheet());
  bricks = upload(art_bricks());
  wall = LoadModelFromMesh(GenMeshCube(1.0f, WALL_H, 1.0f));
  wall.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = bricks;
}

/**
 * @brief Release the textures and the wall cube
 *
 * @param none
 * @return none
 */
static void unload_art(void) {
  UnloadModel(wall);
  UnloadTexture(bricks), UnloadTexture(sheet);
}

/**
 * @brief One key pair as -1, 0 or 1
 *
 * @param pos key for the positive direction
 * @param neg key for the negative direction
 * @return axis value
 */
static float axis(int pos, int neg) {
  return (float)IsKeyDown(pos) - (float)IsKeyDown(neg);
}

/**
 * @brief Turn and tilt with the arrow keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_look(float dt) {
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
}

/**
 * @brief Walk with collision
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_move(float dt) {
  Vector2 p = {cam.pos.x, cam.pos.z};
  Vector2 step =
      walk_delta(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), SPEED * dt);
  p = grid_move(&grid, p, step, RADIUS);
  cam.pos.x = p.x, cam.pos.z = p.y;
}

/**
 * @brief Draw one textured cube per solid cell
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid_solid(&grid, x, y))
        DrawModel(wall, (Vector3){x + 0.5f, WALL_H / 2, y + 0.5f}, 1.0f, WHITE);
}

/**
 * @brief Draw the floor and the walls
 *
 * @param none
 * @return none
 */
static void draw_room(void) {
  DrawPlane((Vector3){(float)grid.width / 2, 0, (float)grid.height / 2},
            (Vector2){(float)grid.width, (float)grid.height}, DARKGRAY);
  draw_walls();
}

/**
 * @brief Draw every actor as a billboard
 *
 * @param view camera
 * @return none
 */
static void draw_actors(Camera3D view) {
  for (int i = 0; i < ACTOR_COUNT; ++i) {
    int frame = billboard_rotation(view.position, ACTORS[i], ART_FRAMES);
    Rectangle src = billboard_frame(frame, ART_FRAMES, ART_FRAME, ART_FRAME);
    DrawBillboardRec(view, sheet, src, billboard_center(ACTORS[i], SPRITE_SIZE),
                     (Vector2){SPRITE_SIZE, SPRITE_SIZE}, WHITE);
  }
}

/**
 * @brief Draw the 3D world through the camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = cam_view(&cam, FOVY);
  BeginMode3D(view);
  draw_room();
  draw_actors(view);
  EndMode3D();
}

/**
 * @brief Draw the camera state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.1f %.1f  yaw %.0f", cam.pos.x, cam.pos.z,
                      cam.yaw * RAD2DEG),
           10, 10, 16, WHITE);
  DrawText("WASD move  arrows look  Esc quit", 10, 30, 16, WHITE);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(SKYBLUE);
  draw_world();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    update_look(dt);
    update_move(dt);
    draw();
  }
}

/**
 * @brief Open the window and load the resources
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1F: Billboard");
  cam = (cam_t){{1.5f, EYE, 1.5f}, PI / 2, 0.0f};
  load_art();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  unload_art();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x1F-first-billboard
make run
```

You start at the end of a corridor and see an actor in front of you. Walk up to it with `W` and around it: the marker inside the sprite turns as your angle changes.

## Line by line

### `corner`

```c
return Vector3Add(
    at, Vector3Add(Vector3Scale(r, sr * h), Vector3Scale(u, su * h)));
```

Center plus signed offsets along right and up. Four calls with the four sign pairs produce the quad.

### `billboard_quad`

`f` is the unit vector from eye to center, from `quad_forward`. `r` is perpendicular to it and to world up, so it stays horizontal; it comes from `quad_right`. `u = cross(r, f)` completes a right-handed basis perpendicular to `f`. Every corner lies in the plane through `at` with normal `f`.

The degenerate case: if `f` is parallel to `(0,1,0)`, the cross product is `(0,0,0)`. raymath's `Vector3Normalize` returns zero for it, so `r` and `u` would both be zero, all four corners would land on the center, and the sprite would vanish. `quad_right` checks the length first:

```c
Vector3 r = Vector3CrossProduct(f, (Vector3){0, 1, 0});
return Vector3Length(r) < TINY ? (Vector3){1, 0, 0} : Vector3Normalize(r);
```

With the eye at `(1, 9, 3)` and the center at `(1, 2, 3)`, `f` is `(0, -1, 0)`, `r` becomes `(1, 0, 0)` and `u` is `cross(r, f) = (0, 0, -1)`: a full-size quad lying flat. `quad_forward` covers the last hole, an eye exactly at the center, in the same way.

### `billboard_center`

An actor's position is where its feet are, on the floor at y = 0. A quad is placed by its center, half a sprite higher: for a size of 1.5 that is y = 0.75. This is called a **bottom-center anchor**. It lets you change the size of a sprite without it sinking into the floor.

### `billboard_frame`

Row-major sheet arithmetic: column is `frame % columns`, row is `frame / columns`, multiplied by the frame size. Identical to `0x08`'s source rectangles.

### `billboard_rotation`

`atan2f(dx, dz)` gives the angle around the vertical axis. Dividing by `2*pi` gives turns in `[-0.5, 0.5]`, multiplying by the frame count and rounding picks the nearest frame. The double modulo fixes negatives.

Rounding rather than truncating matters: truncation would give frames of unequal angular width around zero.

### `art.c`: the sheet and the bricks

The body circle has radius 10 and its center is on row 21 of 32, so its lowest pixel is on row 31, the last one. A sprite with empty rows at the bottom would float above the floor.

The marker's direction is `(sin a, cos a)`, which is a circle in the image: 8 evenly spaced directions. `BLANK` gives a transparent background so the sprite cuts out cleanly against the scene.

`art_bricks` fills an image with light gray mortar and draws bricks of 30x14 pixels on a 32x16 grid. Odd rows start at `x = -16`, half a brick to the left, and the part outside the image is cut off. The image is 64x128 because a wall face is 1 unit wide and 2 units tall: with the same shape, the bricks are not stretched.

### `load_art` and `draw_walls`

```c
wall = LoadModelFromMesh(GenMeshCube(1.0f, WALL_H, 1.0f));
wall.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = bricks;
```

`DrawCube` cannot show a texture. A **model** can: it is a mesh, the triangles, plus a material, how to paint them. `GenMeshCube` makes one wall block and also writes where on the image each corner belongs, covering the whole image once per side. `DrawModel` then draws the same block at every `#` of the map. `UnloadModel` frees the mesh but not the texture, which is why `unload_art` releases `bricks` itself.

### `draw_actors`

For each actor: compute the rotation frame from the camera position, turn it into a source rectangle, and call `DrawBillboardRec` with the center from `billboard_center`. raylib builds its own upright quad inside; ours is the math the chapter explains.

### `draw_world` and `draw`

3D first, HUD second. The billboards are drawn after the floor and walls, so opaque geometry is already in the depth buffer.

## Under the hood

- **Why billboards look 3D.** Perspective shrinks them with distance, the floor and walls provide depth cues, and the sprite changes view with your angle. The illusion is strong because our brains expect 2D things to face us.
- **Full vs Y-axis billboards.** Full billboards tilt to face the eye; Y-axis ones stay upright. raylib's `DrawBillboard` and `DrawBillboardRec` are upright, which is what you want for characters. For a round spark, draw the quad from `billboard_quad` or pass your own up vector to `DrawBillboardPro`.
- **World-space vs screen-space.** Screen-space sprites ignore depth and always draw on top (HUDs, weapon). World-space billboards are occluded by walls - walk around a corner and watch an actor disappear.
- **The quad is two triangles.** Six vertices, textured, alpha-blended. Thousands of them batch into one draw call if the texture is shared.
- **Transparency sorting.** Alpha-blended fragments do not write depth in the ideal pipeline, so overlapping billboards must be drawn far-to-near. Our actors rarely overlap. When they do and the near one is drawn first, its transparent corners can cut a hole in the one behind. A sorted list by distance is the standard fix.
- **Alpha test.** Discarding fully transparent texels avoids depth writes from invisible pixels. raylib's default blend does not discard; a shader can.
- **`atan2` quadrants.** `atan2(dx, dz)` distinguishes all four quadrants, which `atan(dx/dz)` cannot. Its range is `[-pi, pi]`, hence the negative modulo.
- **Frame count trade-off.** More rotations look smoother from more angles but multiply the art work. Eight is the DOOM classic.

## Testing

`make test` runs four suites. `grid_test` and `walk_test` are the ones from `0x1E`. `billboard_test`:

- the quad is centered on its anchor
- every corner lies in the plane facing the eye (dot with forward is zero)
- the quad's edges equal the requested size
- frame rectangles come from a row-major sheet, wrapping rows
- rotation frames follow the eye: +z is 0, +x is 2, -z is 4, -x is 6, and zero rotations return 0
- above, below and exactly at the center the quad keeps its size
- a sprite of size 1.5 with its feet at y = 0 has its center at y = 0.75

`art_test`:

- every frame is transparent on top and has a solid pixel in its last row
- the wall image is twice as tall as wide, with mortar in the right places

The facing-plane test is the heart: it fails if the basis is not perpendicular to the view.

## Common mistakes

- **Using `atan` instead of `atan2`.** Opposite directions collapse to the same angle.
- **Forgetting the negative modulo.** Frames behind the actor index out of range.
- **Truncating instead of rounding the frame.** Uneven frame widths.
- **Normalizing a zero cross product.** With a hand-written divide you get NaN; with raymath the quad collapses into a point. Check the length first.
- **Drawing billboards before opaque geometry.** They get overdrawn or blend wrong.
- **Expecting transparency to sort itself.** The depth buffer does not reorder.
- **Forgetting the source rectangle.** The whole sheet appears on every quad.
- **Mixing 2D and 3D modes.** Draw the HUD after `EndMode3D`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Four actors stand on the floor, and walls hide them.
- Walk around an actor and its marker turns through eight pictures.
- The bricks are not stretched, and you cannot walk through a wall.
- `make test` runs four suites without an assertion message.

## Exercises

1. Draw the full billboard: use the corners from `billboard_quad` with `DrawTriangle3D`, or `DrawBillboardPro` with the camera's up. Compare it with the upright one when looking down.
2. Sort actors back to front by distance before drawing.
3. Add an alpha-test shader that discards transparent texels.
4. Fade a billboard with distance.
5. Animate the sheet frames with `anim_t` from `0x08`.
6. Draw a health bar above each actor using `DrawBillboardPro`.
7. Place 500 actors from a dynamic array and profile the draw.
8. Compare 1, 8 and 16 rotation frames and describe the difference.

## Answers

1. Looking down, the upright sprite gets flatter and the full one keeps its shape but leans. The camera's up is `cross(right, forward)`. If your triangles are invisible, reverse the order of their corners.
2. Sort by the squared distance to the eye, largest first, every frame. The far sprite is then already there when a transparent edge is drawn over it.
3. In the fragment shader: `if (texel.a < 0.5) discard;`. A discarded pixel writes no depth, so the order no longer matters for hard edges.
4. Lower the alpha of the tint: `Fade(WHITE, 1 - distance / 20)`, clamped to 0 to 1. Such sprites do need sorting.
5. Use one row per rotation and one column per step: `src.x` from the `anim_t`, `src.y` from `billboard_rotation`.
6. Use a 1x1 white texture with a tint, placed a little above the sprite. Draw the dark background first and the bar slightly nearer to the eye.
7. Measure with the timers from `0x18`. All sprites share one texture, so raylib can put many into one batch; the sorting costs CPU time.
8. One picture always looks at you. Eight change every 45 degrees with a visible jump, sixteen every 22.5 degrees more smoothly, for twice the art.

## What you learned

- A billboard is a camera-facing quad that puts 2D art in a 3D world.
- The quad's axes are the view direction, the horizontal right, and their cross product.
- World-up gives no "right" when the eye is straight above the sprite; the code needs a fallback direction.
- Depth applies to billboards, but transparency needs sorting and alpha handling.
- `atan2` plus rounding and a positive modulo selects rotation frames.
- Sprite sheets map frame indices to source rectangles, as in `0x08`.

## Next

[Lesson 0x20 - Engine Skeleton](chapter-0x20-engine-skeleton.md): the first
lesson of Part II, where the scattered modules become one reusable engine.
