# The library behind kENGINE

This file is written by `make reference` from the comments in the headers.
Do not change it by hand.

## kengine.h

The whole library in one line

### `KENGINE_LIBRARY`

Changes when a program must be changed to work with a new library.

```c
#define KENGINE_LIBRARY 1
```

## appicon.h

Icon in the Dock or the taskbar

### `appicon_set`

Show a picture as the icon of the running program

Call it after the window is open. On macOS the icon is in the Dock, on
Windows and Linux in the taskbar.

- `path`: PNG file
- return false when the picture could not be read; the icon stays as it was

```c
bool appicon_set(const char *path);
```

## codec.h

Header for reading and writing little-endian bytes

### `codec_t`

A buffer that is either being filled or being read

The same function describes a record for both directions, so the reader
can never disagree with the writer about the order of the fields.

```c
typedef struct {
  uint8_t *data; // Bytes.
  size_t size;   // Bytes that may be used.
  size_t pos;    // Next byte.
  bool writing;  // True stores values, false loads them.
  bool ok;       // False after the first step past the end.
} codec_t;
```

### `codec_u32`

Transfer a 32-bit unsigned number

- `c`: codec
- `v`: number, stored or replaced
- return none

```c
void codec_u32(codec_t *c, uint32_t *v);
```

### `codec_u16`

Transfer a 16-bit unsigned number

- `c`: codec
- `v`: number, stored or replaced
- return none

```c
void codec_u16(codec_t *c, uint16_t *v);
```

### `codec_int`

Transfer a signed number

- `c`: codec
- `v`: number, stored or replaced
- return none

```c
void codec_int(codec_t *c, int *v);
```

### `codec_float`

Transfer a float, bit for bit, refusing infinite and undefined ones

- `c`: codec
- `v`: number, stored or replaced
- return none

```c
void codec_float(codec_t *c, float *v);
```

### `codec_bool`

Transfer a flag as one byte, 0 or 1

- `c`: codec
- `v`: flag, stored or replaced
- return none

```c
void codec_bool(codec_t *c, bool *v);
```

### `codec_crc`

Checksum used by PNG and ZIP

- `data`: bytes
- `size`: number of bytes
- return CRC-32

```c
uint32_t codec_crc(const uint8_t *data, size_t size);
```

## frametime.h

The last frame times and what they say

### `FRAMES_KEPT`

Frames remembered: 4 seconds at 60 frames per second.

```c
#define FRAMES_KEPT 240
```

### `pace_t`

What a list of times says, in milliseconds

```c
typedef struct {
  float average; // Sum divided by count.
  float slow;    // 99 of 100 frames are not slower than this.
  float worst;   // The slowest frame.
} pace_t;
```

### `frametime_t`

The last FRAMES_KEPT frame times

```c
typedef struct {
  float ms[FRAMES_KEPT]; // Times in milliseconds.
  int count;             // Times stored.
  int next;              // Place of the next one.
} frametime_t;
```

### `frametime_add`

Remember one frame, and forget the oldest when all places are taken

- `f`: frame times, all zero at the start
- `ms`: length of the frame in milliseconds
- return none

```c
void frametime_add(frametime_t *f, float ms);
```

### `frametime_pace`

Judge the remembered frames

- `f`: frame times
- return average, slow and worst, all 0 without frames

```c
pace_t frametime_pace(const frametime_t *f);
```

### `pace_of`

Judge a list of times

- `ms`: times, sorted by this function
- `n`: number of times
- return average, slow and worst, all 0 when n is 0

```c
pace_t pace_of(float *ms, int n);
```

### `pace_rate`

Frames per second at a frame time

- `ms`: milliseconds per frame
- return frames per second, 0 when ms is not positive

```c
float pace_rate(float ms);
```

## health.h

Header for health and armor

### `HEALTH_MAX`

Caps for health and armor.

```c
#define HEALTH_MAX 100.0f
```

### `ARMOR_MAX`

Caps for health and armor.

```c
#define ARMOR_MAX 100.0f
```

### `health_t`

Health and the armor that absorbs part of each hit

```c
typedef struct {
  float hp;     // Health left.
  float armor;  // Armor left.
  float absorb; // Fraction of damage armor takes, 0..1.
} health_t;
```

### `health_init`

Start at the given values, clamped to the caps

- `h`: health
- `hp`: health
- `armor`: armor
- `absorb`: fraction the armor takes
- return none

```c
void health_init(health_t *h, float hp, float armor, float absorb);
```

### `health_damage`

Apply a hit, armor first

- `h`: health
- `amount`: damage
- return health actually lost

```c
float health_damage(health_t *h, float amount);
```

### `health_heal`

Restore health up to the cap

- `h`: health
- `amount`: health gained
- return none

```c
void health_heal(health_t *h, float amount);
```

### `health_add_armor`

Pick up armor up to the cap

- `h`: health
- `amount`: armor gained
- return none

```c
void health_add_armor(health_t *h, float amount);
```

### `health_fraction`

Health as a fraction of its cap

- `h`: health
- return 0..1

```c
float health_fraction(const health_t *h);
```

### `health_dead`

Whether health has run out

- `h`: health
- return true at zero

```c
bool health_dead(const health_t *h);
```

## json.h

Header for the small JSON parser

### `JSON_MAX`

Maximum nodes in one document.

```c
#define JSON_MAX 20480
```

### `json_type_t`

Kinds of JSON value

```c
typedef enum {
  JSON_NULL, // null
  JSON_BOOL, // true or false
  JSON_NUM,  // number
  JSON_STR,  // string
  JSON_ARR,  // array
  JSON_OBJ,  // object
} json_type_t;
```

### `json_node_t`

One parsed value

```c
typedef struct {
  json_type_t type; // Kind.
  int first;        // First child, -1 when none.
  int next;         // Next sibling, -1 when none.
  double num;       // Number, or 1/0 for booleans.
  const char *str;  // String bytes in the source.
  int len;          // String length.
  const char *key;  // Member key bytes, NULL outside objects.
  int key_len;      // Member key length.
} json_node_t;
```

### `json_t`

A parsed document, borrowing the source text

```c
typedef struct {
  json_node_t nodes[JSON_MAX]; // Node pool.
  int count;                   // Nodes used.
  int root;                    // Root node index.
  const char *text;            // Source text.
  bool ok;                     // False after any error.
} json_t;
```

### `json_parse`

Parse a whole document

Strings are stored as slices of the source; escape sequences are not
decoded.

- `j`: document
- `text`: source text, must outlive the document
- return true on success

```c
bool json_parse(json_t *j, const char *text);
```

### `json_root`

Root value

- `j`: document
- return root, or NULL after a failed parse

```c
const json_node_t *json_root(const json_t *j);
```

### `json_get`

Member of an object by key

- `j`: document
- `obj`: object node, NULL finds nothing
- `key`: member name
- return member value, or NULL

```c
const json_node_t *json_get(const json_t *j, const json_node_t *obj,
                            const char *key);
```

### `json_at`

Element of an array by index

- `j`: document
- `arr`: array node, NULL has no elements
- `i`: index
- return element, or NULL when out of range

```c
const json_node_t *json_at(const json_t *j, const json_node_t *arr, int i);
```

### `json_child_count`

Number of children of an array or object

- `j`: document
- `v`: array or object, NULL counts as empty
- return child count

```c
int json_child_count(const json_t *j, const json_node_t *v);
```

### `json_number`

Number value with a fallback

- `v`: node
- `fallback`: value when v is not a number
- return number

```c
double json_number(const json_node_t *v, double fallback);
```

### `json_string`

Copy a string value into a buffer

- `v`: node
- `buf`: destination
- `cap`: buffer capacity
- return buf, or NULL when v is not a string or does not fit

```c
const char *json_string(const json_node_t *v, char *buf, int cap);
```

## laps.h

Times of one piece of work after the other

### `LAP_MAX`

Most laps of one measurement.

```c
#define LAP_MAX 8
```

### `laps_t`

A row of laps

```c
typedef struct {
  const char *name[LAP_MAX]; // What was done.
  float ms[LAP_MAX];         // How long it took in milliseconds.
  int count;                 // Laps stored.
  double last;               // Clock at the end of the last lap.
} laps_t;
```

### `laps_start`

Forget all laps and start the clock

- `l`: laps
- `now`: clock in milliseconds
- return none

```c
void laps_start(laps_t *l, double now);
```

### `laps_mark`

End a lap, the next one begins at the same moment

When all places are taken, the time is added to the last lap.

- `l`: laps
- `name`: what was done, must stay valid
- `now`: clock in milliseconds
- return length of the lap in milliseconds

```c
float laps_mark(laps_t *l, const char *name, double now);
```

### `laps_total`

Sum of all laps

- `l`: laps
- return milliseconds

```c
float laps_total(const laps_t *l);
```

## level.h

Header for a loaded level with moving sectors

### `STEP_UP`

Highest ledge a body can walk up, in units.

```c
#define STEP_UP 0.55f
```

### `move_t`

How a sector is moving

```c
typedef enum {
  MOVE_NONE, // Standing still.
  MOVE_AWAY, // Leaving its rest position.
  MOVE_WAIT, // Holding still before the way back.
  MOVE_BACK, // Returning.
} move_t;
```

### `mover_t`

Movement of one sector

```c
typedef struct {
  move_t state; // What it does now.
  bool lift;    // True moves the floor, false moves the ceiling.
  float goal;   // Height to reach before waiting.
  float wait;   // Seconds left to hold.
} mover_t;
```

### `level_t`

A level ready to play

```c
typedef struct {
  tiled_map_t map;         // The file as loaded, never changed in play.
  sector_t live[DEF_MAX];  // Current heights.
  mover_t movers[DEF_MAX]; // Movement per sector.
} level_t;
```

### `level_load`

Load a Tiled map and put every sector at rest

- `l`: level
- `path`: file path
- return true on success, l->map.error says why not

```c
bool level_load(level_t *l, const char *path);
```

### `level_view`

Current heights as a sector map

- `l`: level, must outlive the view
- return view for the sector functions

```c
sectormap_t level_view(const level_t *l);
```

### `level_floor`

Highest floor under a square body

- `l`: level
- `p`: center
- `r`: half width
- return floor height

```c
float level_floor(const level_t *l, Vector2 p, float r);
```

### `level_mark`

Mark every sector a square body touches

- `l`: level
- `p`: center
- `r`: half width
- `marks`: one flag per sector id, only ever set to true
- return none

```c
void level_mark(const level_t *l, Vector2 p, float r, bool marks[DEF_MAX]);
```

### `level_fits`

Whether a square body can stand at a point

- `l`: level
- `p`: center
- `z`: height of the feet
- `r`: half width
- `h`: body height
- return false in walls, above steps and under low ceilings

```c
bool level_fits(const level_t *l, Vector2 p, float z, float r, float h);
```

### `level_slide`

Move a body along both axes and stop at obstacles

- `l`: level
- `p`: start
- `move`: wanted movement
- `z`: height of the feet
- `r`: half width
- `h`: body height
- return new position

```c
Vector2 level_slide(const level_t *l, Vector2 p, Vector2 move, float z, float r,
                    float h);
```

### `level_trace`

Distance a straight ray travels before it meets the level

- `l`: level
- `from`: start, y is height
- `dir`: unit direction
- `max`: longest distance
- return distance, max when nothing is in the way

```c
float level_trace(const level_t *l, Vector3 from, Vector3 dir, float max);
```

### `level_sees`

Whether nothing solid lies between two points

- `l`: level
- `a`: first point
- `b`: second point
- return true when the line is free

```c
bool level_sees(const level_t *l, Vector3 a, Vector3 b);
```

### `level_crossed`

Next line crossed by a movement

- `l`: level
- `a`: start
- `b`: end
- `from`: first line index to test
- return line index, or -1

```c
int level_crossed(const level_t *l, Vector2 a, Vector2 b, int from);
```

### `level_tag_center`

Center of the first cell of the sector with a tag

- `l`: level
- `tag`: sector tag
- `out`: receives the center
- return false when no sector has the tag

```c
bool level_tag_center(const level_t *l, int tag, Vector2 *out);
```

### `level_start_yaw`

Yaw from the spawn toward the longest free view

- `l`: level
- return yaw in radians, 0 looks toward smaller y

```c
float level_start_yaw(const level_t *l);
```

## manifest.h

The list of all files the game needs

### `MANIFEST_FILE`

The list itself, seen from the folder of the game.

```c
#define MANIFEST_FILE "assets/manifest.txt"
```

### `ASSET_MAX`

The list itself, seen from the folder of the game.
Most files in the list.

```c
#define ASSET_MAX 64
```

### `ASSET_PATH`

The list itself, seen from the folder of the game.
Most files in the list.
Longest path including the end.

```c
#define ASSET_PATH 96
```

### `asset_t`

One file as it should be

```c
typedef struct {
  char path[ASSET_PATH]; // Path from the folder of the game.
  long size;             // Bytes.
  uint32_t crc;          // Checksum of the bytes.
} asset_t;
```

### `manifest_t`

All files

```c
typedef struct {
  asset_t list[ASSET_MAX]; // Files.
  int count;               // Files stored.
} manifest_t;
```

### `asset_state_t`

How a file compares with the list

```c
typedef enum {
  ASSET_GOOD,    // As it should be.
  ASSET_MISSING, // Cannot be opened.
  ASSET_CHANGED, // Other size or other bytes.
} asset_state_t;
```

### `manifest_add`

Measure a file and add it to the list

- `m`: list
- `root`: folder of the game
- `path`: path from there, without spaces
- return false when the file cannot be read or does not fit into the list

```c
bool manifest_add(manifest_t *m, const char *root, const char *path);
```

### `manifest_save`

Write the list, one line for every file

- `m`: list
- `path`: file
- return true when everything was written

```c
bool manifest_save(const manifest_t *m, const char *path);
```

### `manifest_load`

Read a list

- `m`: list, replaced
- `path`: file
- return false without the file, when it is empty or a line makes no sense

```c
bool manifest_load(manifest_t *m, const char *path);
```

### `manifest_state`

Compare one file with the list

- `a`: entry of the list
- `root`: folder of the game
- return state

```c
asset_state_t manifest_state(const asset_t *a, const char *root);
```

### `manifest_check`

Compare all files and name every bad one

- `m`: list
- `root`: folder of the game
- `out`: receives one line for every bad file
- return number of bad files

```c
int manifest_check(const manifest_t *m, const char *root, FILE *out);
```

### `manifest_ready`

Read the list of a folder and compare all files with it

- `root`: folder of the game
- `out`: receives what is wrong
- return true when the list is there and every file is as it should be

```c
bool manifest_ready(const char *root, FILE *out);
```

## memuse.h

How much memory the program uses

### `memuse_peak`

Largest amount of memory the program has used so far

- `none`:
- return bytes, 0 when the system does not tell

```c
size_t memuse_peak(void);
```

### `memuse_mb`

Bytes as megabytes

- `bytes`: bytes
- return megabytes of 1024 * 1024 bytes

```c
float memuse_mb(size_t bytes);
```

## menu.h

Header for a list the player can pick from

### `menu_move`

Move the pick, going from the last row to the first and back

- `pick`: current row
- `count`: number of rows
- `step`: 1 down, -1 up, 0 stay
- return new row

```c
int menu_move(int pick, int count, int step);
```

### `menu_title`

Draw a title over a dark screen

- `title`: text
- return none

```c
void menu_title(const char *title);
```

### `menu_row`

Draw one row of a menu

- `row`: row number from 0
- `text`: text on the left
- `value`: text on the right, may be empty
- `picked`: true for the current row
- return none

```c
void menu_row(int row, const char *text, const char *value, int picked);
```

### `menu_note`

Draw a line of small text in the middle

- `at`: height on the screen, 0 to 1
- `text`: text
- return none

```c
void menu_note(float at, const char *text);
```

## mover.h

Header for doors and lifts

### `DOOR_SPEED`

Speeds in units per second.

```c
#define DOOR_SPEED 3.0f
```

### `LIFT_SPEED`

Speeds in units per second.

```c
#define LIFT_SPEED 2.0f
```

### `MOVER_WAIT`

Speeds in units per second.
Seconds a door stays open and a lift stays down.

```c
#define MOVER_WAIT 3.0f
```

### `mover_start`

Start every resting sector with a tag

A door raises its ceiling to the ceiling next to it. A lift lowers its
floor to the lowest floor next to it. Both come back after a pause.

- `l`: level
- `tag`: sector tag, 0 does nothing
- `lift`: true for lifts, false for doors
- return true when something started to move

```c
bool mover_start(level_t *l, int tag, bool lift);
```

### `mover_tick`

Advance every moving sector

- `l`: level
- `busy`: sectors with a body in them, whose doors must not close
- `dt`: seconds
- return none

```c
void mover_tick(level_t *l, const bool busy[DEF_MAX], float dt);
```

## panel.h

Lines of text over the picture

### `panel_begin`

Begin a new panel in the upper left corner

- `none`:
- return none

```c
void panel_begin(void);
```

### `panel_line`

Draw one line below the last one

- `text`: text
- return none

```c
void panel_line(const char *text);
```

## path.h

Header for the grid path finder

### `PATH_MAX`

Maximum cells in one grid: 64 by 64, for example.

```c
#define PATH_MAX 4096
```

### `grid_t`

A grid of cells, '#' solid

```c
typedef struct {
  int width;               // Columns.
  int height;              // Rows.
  const char *const *rows; // Row strings.
} grid_t;
```

### `cell_t`

One cell coordinate

```c
typedef struct {
  int x; // Column.
  int y; // Row.
} cell_t;
```

### `field_t`

Distance field from one start cell

```c
typedef struct {
  int dist[PATH_MAX]; // Steps from start, -1 unreachable.
  int width;          // Columns.
  int height;         // Rows.
} field_t;
```

### `path_field`

Flood the distance field from a start cell

A grid with more than PATH_MAX cells is refused: the field comes back
empty, 0 by 0, and has no route to anywhere.

- `f`: field
- `g`: grid
- `start`: start cell
- return none

```c
void path_field(field_t *f, const grid_t *g, cell_t start);
```

### `path_route`

Build a shortest path to a goal cell

- `f`: field
- `goal`: goal cell
- `out`: receives the cells from start to goal
- `max`: capacity of out
- return number of cells written, 0 when unreachable or too long

```c
int path_route(const field_t *f, cell_t goal, cell_t *out, int max);
```

## paths.h

Header for finding the assets and the folder of the player

### `PATHS_MAX`

Longest folder name we accept, with the end of the text.

```c
#define PATHS_MAX 512
```

### `os_t`

Systems the game is made for

```c
typedef enum {
  OS_MACOS,   // Apple computers.
  OS_LINUX,   // Linux and similar systems.
  OS_WINDOWS, // Windows.
} os_t;
```

### `env_fn`

Looks up an environment variable, NULL when it is not set

```c
typedef const char *(*env_fn)(const char *name);
```

### `rename_fn`

Renames a file and returns 0 on success

```c
typedef int (*rename_fn)(const char *from, const char *to);
```

### `paths_os`

System this program was built for

- `none`:
- return system

```c
os_t paths_os(void);
```

### `paths_app`

Name the program, before any other function of this module is called

- `name`: name of its folder for saves, such as "kENGINE"
- `proof`: a file that is there when the assets are there, NULL when the
program has none
- return none

```c
void paths_app(const char *name, const char *proof);
```

### `paths_user_folder`

Work out the folder for saves, options and keys

Nothing is created. Any system can be asked for on any other.

- `os`: system
- `env`: looks up environment variables
- `out`: receives the folder without a slash at the end
- `size`: room in out
- return false when no variable helps or the name is too long

```c
bool paths_user_folder(os_t os, env_fn env, char *out, size_t size);
```

### `paths_begin`

Go to the assets and remember where the user folder belongs

No folder is created yet. A program without assets stays where it is.

- `os`: system
- `env`: looks up environment variables
- `program`: folder of the program, with a slash at the end
- return true when the assets were found

```c
bool paths_begin(os_t os, env_fn env, const char *program);
```

### `paths_start`

The same for the system and the program that are running

- `none`:
- return true when the assets were found

```c
bool paths_start(void);
```

### `paths_user`

Full name of a file in the user folder

The folder is created if it does not exist.

- `name`: name such as "slot1.sav"
- return path, valid until the next call, empty when there is no folder

```c
const char *paths_user(const char *name);
```

### `paths_replace`

Give a new file the name of an old one, which it replaces

- `from`: new file
- `to`: name of the old file, which may exist or not
- return true on success, on failure the old file is still there

```c
bool paths_replace(const char *from, const char *to);
```

### `paths_replace_with`

The same with another function for renaming, for tests

- `move`: renames one file
- `from`: new file
- `to`: name of the old file
- return true on success

```c
bool paths_replace_with(rename_fn move, const char *from, const char *to);
```

## prof.h

Named zones that measure where the time goes

### `ZONE_MAX`

Most zones with different names.

```c
#define ZONE_MAX 32
```

### `zone_t`

Times of one zone

```c
typedef struct {
  const char *name; // Name.
  int calls;        // How often the zone was entered.
  double total;     // Milliseconds between begin and end.
  double inner;     // The part of total spent in zones inside this one.
} zone_t;
```

### `prof_enable`

Switch the measuring on or off, and forget all zones

While it is off, the other functions return at once.

- `on`: true to measure
- return none

```c
void prof_enable(bool on);
```

### `prof_clock`

Use another clock, so that a test can say what time it is

- `clock`: function that returns milliseconds, NULL for the real clock
- return none

```c
void prof_clock(double (*clock)(void));
```

### `prof_begin`

Enter a zone, inside the zone that is open now

- `name`: name, must stay valid
- return none

```c
void prof_begin(const char *name);
```

### `prof_end`

Leave the zone that was entered last

- `none`:
- return none

```c
void prof_end(void);
```

### `prof_next`

Leave a zone and enter the next one

- `name`: name of the next zone
- return none

```c
void prof_next(const char *name);
```

### `prof_count`

Number of zones

- `none`:
- return count

```c
int prof_count(void);
```

### `prof_zone`

One zone, in the order of the first visit

- `i`: number from 0 to prof_count() - 1
- return copy of the zone

```c
zone_t prof_zone(int i);
```

### `prof_own`

Time spent in a zone itself, not in the zones inside it

- `z`: zone
- return milliseconds

```c
double prof_own(const zone_t *z);
```

## rng.h

Header for the pseudo-random generator

### `rng_t`

A linear congruential generator

```c
typedef struct {
  uint32_t state; // Current value in the sequence.
} rng_t;
```

### `rng_seed`

Set the starting state

- `r`: random generator
- `seed`: starting value
- return none

```c
void rng_seed(rng_t *r, uint32_t seed);
```

### `rng_next`

Next 32-bit value

- `r`: random generator
- return next value

```c
uint32_t rng_next(rng_t *r);
```

### `rng_range`

Next value in an inclusive integer range

- `r`: random generator
- `min`: lowest value
- `max`: highest value
- return value in [min, max], min when the range is empty

```c
int rng_range(rng_t *r, int min, int max);
```

### `rng_float`

Next value in [0, 1)

- `r`: random generator
- return float below 1

```c
float rng_float(rng_t *r);
```

## safepath.h

Header for names that stay inside a folder

### `SAFE_NAME`

Longest name inside a folder, and longest full name, with the end.

```c
#define SAFE_NAME 96
```

### `SAFE_PATH`

Longest name inside a folder, and longest full name, with the end.

```c
#define SAFE_PATH 1024
```

### `safe_t`

What a name inside a folder leads to

```c
typedef enum {
  SAFE_OK,      // A normal file or folder that belongs to the root.
  SAFE_MISSING, // Nothing there.
  SAFE_BAD,     // The name itself is not allowed.
  SAFE_LINK,    // A link, which may lead anywhere.
  SAFE_KIND,    // A folder instead of a file, or the other way round.
} safe_t;
```

### `safepath_name`

Whether a name can only mean something inside a folder

Allowed are letters, digits, '_', '-', '.' and '/'. No part between two
slashes may be empty or begin with a dot. That excludes "/etc/passwd",
"../save", "C:\\file" and hidden files.

- `name`: name such as "maps/level1.json"
- return true when the name is harmless on every system

```c
bool safepath_name(const char *name);
```

### `safepath_file`

Find a file inside a folder without ever leaving it

Every folder on the way is looked at. A link anywhere is refused.

- `root`: folder that must not be left
- `name`: name inside of it
- `out`: receives the full name, SAFE_PATH bytes, empty unless SAFE_OK
- return SAFE_OK for a file that may be read

```c
safe_t safepath_file(const char *root, const char *name, char *out);
```

### `safepath_folder`

The same for a folder

- `root`: folder that must not be left
- `name`: name inside of it
- `out`: receives the full name, SAFE_PATH bytes, empty unless SAFE_OK
- return SAFE_OK for a real folder

```c
safe_t safepath_folder(const char *root, const char *name, char *out);
```

### `safepath_text`

Words for a result

- `s`: result
- return text such as "is a link"

```c
const char *safepath_text(safe_t s);
```

## sectors.h

Header for the sector height model

### `sector_t`

One sector's heights

```c
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
} sector_t;
```

### `sectormap_t`

A grid of sector ids with their definitions

```c
typedef struct {
  int width, height;    // Grid size.
  const int *cells;     // Row-major sector id, 0 solid.
  const sector_t *defs; // Sector table, index 0 unused.
  int count;            // Entries in defs.
} sectormap_t;
```

### `span_kind_t`

Kinds of wall span

```c
typedef enum {
  SPAN_NONE,  // Nothing to draw.
  SPAN_FLOOR, // Step between two floors.
  SPAN_CEIL,  // Step between two ceilings.
  SPAN_WALL,  // Full wall against a solid.
} span_kind_t;
```

### `span_t`

A vertical wall piece

```c
typedef struct {
  float bottom;     // Lower height.
  float top;        // Upper height.
  span_kind_t kind; // What it is.
} span_t;
```

### `sector_id`

Sector id at a cell, 0 outside

- `m`: map
- `x`: column
- `y`: row
- return id

```c
int sector_id(const sectormap_t *m, int x, int y);
```

### `sector_get`

Heights of a sector, zeros for an invalid id

- `m`: map
- `id`: sector id
- return heights

```c
sector_t sector_get(const sectormap_t *m, int id);
```

### `sector_lower`

Lower wall span between a cell and its neighbor

A floor step, or the full wall when the neighbor is solid.

- `m`: map
- `x`: column
- `y`: row
- `dx`: neighbor step x
- `dy`: neighbor step y
- return span

```c
span_t sector_lower(const sectormap_t *m, int x, int y, int dx, int dy);
```

### `sector_upper`

Upper wall span between a cell and its neighbor

A ceiling step when both sides are open.

- `m`: map
- `x`: column
- `y`: row
- `dx`: neighbor step x
- `dy`: neighbor step y
- return span

```c
span_t sector_upper(const sectormap_t *m, int x, int y, int dx, int dy);
```

### `sector_can_enter`

Whether somebody can walk from one sector into another

- `m`: sector map
- `from`: sector id being left
- `to`: sector id being entered
- `step`: highest floor difference that can be climbed
- `head`: room needed between floor and ceiling
- return false for solid cells, tall ledges and openings that are too low

```c
bool sector_can_enter(const sectormap_t *m, int from, int to, float step,
                      float head);
```

### `sector_eye`

Height of the eyes in a sector, lowered under a low ceiling

- `s`: sector
- `eye`: eye height when standing upright
- `gap`: space to keep under the ceiling
- return world height of the eyes

```c
float sector_eye(sector_t s, float eye, float gap);
```

### `sector_at`

Sector id under a position

- `m`: sector map
- `p`: position in map units, y is depth
- return sector id, 0 in solid cells and outside

```c
int sector_at(const sectormap_t *m, Vector2 p);
```

### `sector_slide`

Move along both axes, one after the other, and stop at obstacles

- `m`: sector map
- `p`: start position
- `move`: wanted movement
- `step`: highest floor difference that can be climbed
- `head`: room needed between floor and ceiling
- return new position

```c
Vector2 sector_slide(const sectormap_t *m, Vector2 p, Vector2 move, float step,
                     float head);
```

## shape.h

The floors, ceilings and walls of a level as triangles

### `shape_t`

Corners of triangles, three after each other make one triangle

```c
typedef struct {
  Vector3 *pos; // Places, y is height.
  Vector2 *uv;  // Places in the tile picture, 0 to 1.
  float *light; // Brightness before distance, 0 to 1.
  Color *color; // Brightness at the distance of the viewer.
  int count;    // Corners stored.
  int capacity; // Corners that fit.
} shape_t;
```

### `shape_build`

Collect every visible surface at its current height

- `s`: shape, all zero before the first call, its memory is used again
- `l`: level
- return false when there is not enough memory

```c
bool shape_build(shape_t *s, const level_t *l);
```

### `shape_light`

Compute the light of every corner for a viewer

- `s`: shape
- `eye`: viewer, far corners become darker
- return none

```c
void shape_light(shape_t *s, Vector3 eye);
```

### `shape_free`

Free the memory

- `s`: shape, empty after this
- return none

```c
void shape_free(shape_t *s);
```

## stopwatch.h

A clock for measuring short times

### `watch_ms`

Milliseconds on a clock that never jumps

Only the difference between two readings means something.

- `none`:
- return milliseconds since an unknown moment

```c
double watch_ms(void);
```

## textfile.h

Header for bounded file and string helpers

### `file_read`

Read a file into a bounded buffer

- `path`: file path
- `buf`: destination, always terminated on success
- `cap`: buffer capacity in bytes
- return bytes read, or -1 when cap is not positive or the file will not open

```c
int file_read(const char *path, char *buf, int cap);
```

### `file_write`

Write a string to a file

- `path`: file path
- `text`: text to write
- return true when every byte reached the file, false on a full disk

```c
bool file_write(const char *path, const char *text);
```

### `text_lines`

Split text into trimmed lines in place

- `text`: mutable text, modified
- `lines`: receives the line pointers
- `max`: maximum number of lines
- return number of lines stored

```c
int text_lines(char *text, char **lines, int max);
```

### `text_trim`

Trim whitespace from both ends in place

- `s`: mutable string
- return none

```c
void text_trim(char *s);
```

## ticker.h

Header for the fixed-step accumulator

### `ticker_t`

Fixed-step accumulator

```c
typedef struct {
  float dt;          // Fixed step in seconds.
  float accumulator; // Time not yet simulated.
  int ticks;         // Steps run since init.
} ticker_t;
```

### `ticker_init`

Set the fixed step and clear the state

- `t`: ticker
- `dt`: step in seconds, clamped above zero
- return none

```c
void ticker_init(ticker_t *t, float dt);
```

### `ticker_update`

Add a frame's time and take as many fixed steps as fit

- `t`: ticker
- `frame_dt`: seconds since the last frame
- `max_ticks`: safety limit per frame
- return steps to simulate now

```c
int ticker_update(ticker_t *t, float frame_dt, int max_ticks);
```

### `ticker_alpha`

Fraction of a step left over, for render interpolation

- `t`: ticker
- return value in [0, 1)

```c
float ticker_alpha(const ticker_t *t);
```

## tiledmap.h

Header for the Tiled map loader

### `MAP_SCHEMA`

Schema version this loader understands.

```c
#define MAP_SCHEMA 1
```

### `MAP_MAX`

Schema version this loader understands.
Maximum cells.

```c
#define MAP_MAX 4096
```

### `THING_MAX`

Schema version this loader understands.
Maximum cells.
Maximum named things.

```c
#define THING_MAX 256
```

### `THING_NAME`

Schema version this loader understands.
Maximum cells.
Maximum named things.
Maximum name length including the terminator.

```c
#define THING_NAME 32
```

### `DEF_MAX`

Schema version this loader understands.
Maximum cells.
Maximum named things.
Maximum name length including the terminator.
Maximum sector definitions.

```c
#define DEF_MAX 64
```

### `LINEDEF_MAX`

Schema version this loader understands.
Maximum cells.
Maximum named things.
Maximum name length including the terminator.
Maximum sector definitions.
Maximum linedefs.

```c
#define LINEDEF_MAX 128
```

### `tiled_error_t`

Why a load failed, in the order the checks run

```c
typedef enum {
  TILED_OK,     // The map is complete.
  TILED_JSON,   // The text is empty, not JSON, or too large to parse.
  TILED_SCHEMA, // schema_version is missing or not MAP_SCHEMA.
  TILED_SIZE,   // The size is missing or needs more than MAP_MAX cells.
  TILED_LAYER,  // A tile layer is missing or has bad data.
  TILED_SECTOR, // A cell uses a sector with no definition.
  TILED_SPAWN,  // There is no player_start thing.
} tiled_error_t;
```

### `sector_def_t`

Heights and tag of one sector

```c
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
  int tag;     // Group number for linedefs, 0 for none.
} sector_def_t;
```

### `thing_t`

One named object from the things layer

```c
typedef struct {
  int x, y;              // Cell.
  char type[THING_NAME]; // Copied type name.
} thing_t;
```

### `linedef_t`

One line from the linedefs layer

```c
typedef struct {
  Vector2 a, b; // End points in cells.
  int special;  // What crossing or using the line does, 0 for nothing.
  int tag;      // Sectors the line acts on, 0 for none.
} linedef_t;
```

### `tiled_map_t`

Everything loaded from one Tiled map

```c
typedef struct {
  tiled_error_t error;          // Result of the last load.
  int width, height;            // Grid size.
  float tile;                   // Tile size in pixels.
  int cells[MAP_MAX];           // Sector ids from the sectors layer.
  int walls[MAP_MAX];           // Wall tile ids, 0 for the default.
  int floors[MAP_MAX];          // Floor tile ids, 0 for the default.
  int ceilings[MAP_MAX];        // Ceiling tile ids, 0 for the default.
  sector_def_t defs[DEF_MAX];   // Definitions by id.
  bool defined[DEF_MAX];        // Which ids have a definition.
  int def_count;                // Highest defined id plus one.
  thing_t things[THING_MAX];    // Named things.
  int thing_count;              // Things stored.
  linedef_t lines[LINEDEF_MAX]; // Lines with their actions.
  int line_count;               // Lines stored.
  int dropped;                  // Objects that did not fit.
  Vector2 spawn;                // Player start cell.
  bool has_spawn;               // Spawn found.
} tiled_map_t;
```

### `tiled_load`

Parse and check a Tiled map

Requires schema_version, the four tile layers, a definition for every
nonzero sector cell and a player_start thing. The linedefs layer is
optional. After an error up to TILED_LAYER the size is 0, so no cell of a
half-read map can be used.

- `m`: map, reset first
- `json`: map text, not needed after the call
- return true on success, m->error says why not

```c
bool tiled_load(tiled_map_t *m, const char *json);
```

### `tiled_defined`

Whether a sector id has a definition

- `m`: map
- `id`: sector id
- return true when defined, false for 0 and out-of-range ids

```c
bool tiled_defined(const tiled_map_t *m, int id);
```

### `tiled_error_name`

Short text for a load result

- `e`: load result
- return text, "?" when out of range

```c
const char *tiled_error_name(tiled_error_t e);
```

## world.h

Draws the floors, ceilings and walls of a level

### `world_load`

Load the tile picture

- `tiles`: file with 4 by 4 tiles
- return true on success

```c
bool world_load(const char *tiles);
```

### `world_unload`

Free the tile picture

- `none`:
- return none

```c
void world_unload(void);
```

### `world_draw`

Draw every floor, ceiling and wall at its current height

Call it between BeginMode3D and EndMode3D. The triangles stay in the memory
of the graphics card until a height changes or another level comes.

- `l`: level
- `eye`: viewer, far surfaces are drawn darker
- return none

```c
void world_draw(const level_t *l, Vector3 eye);
```

### `world_corners`

Corners of the triangles that the graphics card keeps

- `none`:
- return count

```c
int world_corners(void);
```

### `world_light`

Brightness of a surface at a distance

- `d`: distance in units
- return 0.12 far away to 1 at the eye

```c
float world_light(float d);
```

In all: 107 functions, 34 types, 24 macros.
