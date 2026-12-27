#!/usr/bin/env python3
"""Carve the six level plans and save them as Tiled maps.

A plan starts as solid rock. room() cuts a rectangle out of it, and put()
places doors, lines and things on single cells, one letter each. save() turns
the finished plan into the JSON file that Tiled and the game read.

Usage: python3 tools/levels.py [folder]     default folder: assets/maps
"""

import json
import pathlib
import re
import sys

# Pixels per cell in the Tiled file.
TILE = 128
# Letter in a plan, and the object type it becomes.
THINGS = {
    "P": "player_start",
    "g": "enemy_grunt",
    "h": "enemy_hound",
    "i": "enemy_imp",
    "G": "enemy_gunner",
    "b": "enemy_brute",
    "w": "enemy_warlock",
    "B": "enemy_boss",
    "+": "item_health",
    "a": "item_armor",
    "n": "item_bullets",
    "s": "item_shells",
    "r": "item_rockets",
    "S": "item_shotgun",
    "C": "item_chaingun",
    "L": "item_launcher",
    "R": "key_red",
    "U": "key_blue",
    "Y": "key_yellow",
}
# Letter of an open cell, and its floor and ceiling heights.
HEIGHT = {
    ".": (0, 3),
    ",": (0.5, 3.5),
    ":": (1, 4),
    ";": (1.5, 4.5),
    "_": (-0.5, 3),
}
# Letter of a door, and the number of its line action (special_t in level.h).
DOORS = {"D": 1, "Z": 1, "1": 4, "2": 5, "3": 6}
# Wall picture of a door. Z has none: a secret door looks like the wall.
DOOR_TILE = {"D": 13, "1": 14, "2": 15, "3": 16}
# Floor picture of an exit: the same metal plate as on a plain door.
EXIT_PLATE = 13
# Letter of a line across an open cell: its action and its name in Tiled.
CROSS = {"X": (3, "exit"), "?": (7, "secret"), "T": (8, "teleporter")}
# Action of a lift line, and the heights of a lift at rest.
LIFT = 2
LIFT_HEIGHT = (1.5, 4.5)


class Plan:
    """One level as a grid of letters."""

    def __init__(self, name, width, height, tiles):
        """Start with solid rock; tiles are the wall, floor and ceiling."""
        self.name, self.width, self.height = name, width, height
        self.tiles = tiles
        self.grid = [["#"] * width for _ in range(height)]
        self.things = []

    def room(self, x, y, width, height, letter="."):
        """Fill a rectangle with one letter."""
        for row in self.grid[y : y + height]:
            row[x : x + width] = [letter] * width

    def put(self, text):
        """Place letters on cells: "D15,9 g17,12" is a door and a grunt."""
        for item in text.split():
            letter, (x, y) = item[0], map(int, item[1:].split(","))
            if not (0 < x < self.width - 1 and 0 < y < self.height - 1):
                sys.exit(f"{self.name}: {item} is on or outside the border")
            if letter not in THINGS:
                self.grid[y][x] = letter
            elif self.grid[y][x] in HEIGHT:
                self.things.append((letter, x, y))
            else:
                sys.exit(f"{self.name}: {item} does not stand on open floor")

    def text(self):
        """Return the plan as text, with the things on top."""
        rows = [row[:] for row in self.grid]
        for letter, x, y in self.things:
            rows[y][x] = letter
        return "\n".join("".join(row) for row in rows)


class Carver:
    """Turns the letters of a plan into sectors, wall tiles and lines."""

    def __init__(self, plan):
        """Walk over every cell once, row by row."""
        self.plan, self.grid = plan, plan.grid
        self.cells = [[0] * plan.width for _ in range(plan.height)]
        self.walls = [[plan.tiles[0]] * plan.width for _ in range(plan.height)]
        self.ids = {}  # Sector id by letter, or by letter and cell.
        self.sectors = []  # Tuples of id, floor, ceiling, tag.
        self.lines = []  # Tuples of action, tag, ends, name.
        self.last_tag = 0
        self.arrival = 0  # Tag of the cell a teleporter leads to.
        for y in range(plan.height):
            for x in range(plan.width):
                self.carve(x, y, self.grid[y][x])

    def carve(self, x, y, letter):
        """Turn one letter into a sector, and into lines if it needs them."""
        if letter in HEIGHT:
            self.cells[y][x] = self.sector(letter, HEIGHT[letter])
        elif letter in CROSS:
            self.cells[y][x] = self.sector(".", HEIGHT["."])
            self.cross(x, y, letter)
        elif letter == "t":
            self.arrival = self.new_tag()
            self.cells[y][x] = self.sector("t", HEIGHT["."], self.arrival)
        elif letter != "#":
            self.mover(x, y, letter)

    def new_tag(self):
        """Return the next free tag."""
        self.last_tag += 1
        return self.last_tag

    def sector(self, key, heights, tag=0):
        """Return the id of a sector, and define it the first time."""
        if key not in self.ids:
            self.ids[key] = len(self.ids) + 1
            self.sectors.append((self.ids[key], *heights, tag))
        return self.ids[key]

    def cross(self, x, y, letter):
        """Lay a line across the middle of a cell, from wall to wall."""
        action, name = CROSS[letter]
        if self.grid[y][x - 1] == "#" and self.grid[y][x + 1] == "#":
            ends = (x, y + 0.5, x + 1, y + 0.5)
        else:
            ends = (x + 0.5, y, x + 0.5, y + 1)
        self.lines.append((action, letter, ends, name))

    def mover(self, x, y, letter):
        """Make a cell part of a door or a lift, with lines around it."""
        lift = letter == "="
        number, tag = self.mover_sector(x, y, letter)
        self.cells[y][x] = number
        self.walls[y][x] = DOOR_TILE.get(letter, self.walls[y][x])
        action = LIFT if lift else DOORS[letter]
        sides = (
            (-1, 0, (x, y, x, y + 1)),
            (1, 0, (x + 1, y, x + 1, y + 1)),
            (0, -1, (x, y, x + 1, y)),
            (0, 1, (x, y + 1, x + 1, y + 1)),
        )
        for dx, dy, ends in sides:
            if self.grid[y + dy][x + dx] not in ("#", letter):
                self.lines.append((action, tag, ends, "lift" if lift else "door"))

    def mover_sector(self, x, y, letter):
        """Return id and tag: those of a neighbor cell of the same door."""
        for nx, ny in ((x - 1, y), (x, y - 1)):
            if self.grid[ny][nx] == letter:
                number = self.cells[ny][nx]
                return number, self.sectors[number - 1][3]
        tag = self.new_tag()
        heights = LIFT_HEIGHT if letter == "=" else (0, 0)
        return self.sector((letter, x, y), heights, tag), tag


class Objects:
    """Builds Tiled objects and numbers them from 1."""

    def __init__(self):
        """Start without objects."""
        self.count = 0

    def make(self, name, kind, x, y, properties=None, polyline=None):
        """Return a point, or a line when a polyline is given."""
        self.count += 1
        result = {"height": 0, "id": self.count, "name": name, "rotation": 0}
        result |= {"type": kind, "visible": True, "width": 0}
        result |= {"x": x * TILE, "y": y * TILE}
        result |= {"polyline": polyline} if polyline else {"point": True}
        if properties:
            result["properties"] = [
                {
                    "name": key,
                    "type": "float" if isinstance(value, float) else "int",
                    "value": value,
                }
                for key, value in properties.items()
            ]
        return result

    def sector(self, number, floor, ceiling, tag):
        """Return the object that defines one sector."""
        heights = {"floor": float(floor), "ceil": float(ceiling)}
        properties = {"id": number, **heights, "tag": tag}
        return self.make("", "sector", number + 0.5, -0.5, properties)

    def thing(self, letter, x, y):
        """Return the object of one thing, in the middle of its cell."""
        return self.make(THINGS[letter], THINGS[letter], x + 0.5, y + 0.5)

    def line(self, action, tag, ends, name):
        """Return the object of one line."""
        x0, y0, x1, y1 = ends
        end = {"x": (x1 - x0) * TILE, "y": (y1 - y0) * TILE}
        properties = {"special": action, "tag": tag}
        return self.make(name, "", x0, y0, properties, [{"x": 0, "y": 0}, end])


def tile_layer(number, name, width, data):
    """Return a Tiled tile layer; data is one flat list."""
    layer = {"data": data, "height": len(data) // width, "id": number}
    layer |= {"name": name, "opacity": 1, "type": "tilelayer"}
    return layer | {"visible": True, "width": width, "x": 0, "y": 0}


def object_layer(number, name, objects):
    """Return a Tiled object layer."""
    layer = {"draworder": "topdown", "id": number, "name": name}
    layer |= {"objects": objects, "opacity": 1, "type": "objectgroup"}
    return layer | {"visible": True, "x": 0, "y": 0}


def floors(plan):
    """Return the floor picture of every cell, a metal plate at an exit."""
    letters = [letter for row in plan.grid for letter in row]
    return [EXIT_PLATE if a == "X" else plan.tiles[1] for a in letters]


def layers(plan, objects):
    """Return the four tile layers and three object layers of a plan."""
    carver, size = Carver(plan), plan.width * plan.height
    tags = {"T": carver.arrival, "X": 0, "?": 0}
    lines = [(a, tags.get(tag, tag), *rest) for a, tag, *rest in carver.lines]
    return [
        tile_layer(1, "sectors", plan.width, sum(carver.cells, [])),
        tile_layer(2, "walls", plan.width, sum(carver.walls, [])),
        tile_layer(3, "floors", plan.width, floors(plan)),
        tile_layer(4, "ceilings", plan.width, [plan.tiles[2]] * size),
        object_layer(5, "sector_defs", [objects.sector(*s) for s in carver.sectors]),
        object_layer(6, "things", [objects.thing(*t) for t in plan.things]),
        object_layer(7, "linedefs", [objects.line(*n) for n in lines]),
    ]


def tileset():
    """Return the description of the tile picture."""
    result = {"columns": 4, "firstgid": 1, "image": "../tiles.png"}
    result |= {"imageheight": 512, "imagewidth": 512, "margin": 0}
    result |= {"name": "tiles", "spacing": 0, "tilecount": 16}
    return result | {"tileheight": TILE, "tilewidth": TILE}


def document(plan):
    """Return a whole map in the format of Tiled."""
    objects = Objects()
    version = {"name": "schema_version", "type": "int", "value": 1}
    result = {"compressionlevel": -1, "height": plan.height, "infinite": False}
    result |= {"layers": layers(plan, objects), "nextlayerid": 8}
    result |= {"nextobjectid": objects.count + 1, "orientation": "orthogonal"}
    result |= {"properties": [version], "renderorder": "right-down"}
    result |= {"tiledversion": "1.11.0", "tileheight": TILE}
    result |= {"tilesets": [tileset()], "tilewidth": TILE}
    return result | {"type": "map", "version": "1.10", "width": plan.width}


def tidy(text, width):
    """Write the numbers of each tile layer in rows as long as the map."""

    def rows(match):
        numbers = re.findall(r"\d+", match.group(1))
        starts = range(0, len(numbers), width)
        lines = ["    " + ",".join(numbers[i : i + width]) for i in starts]
        return '"data": [\n' + ",\n".join(lines) + "\n   ]"

    return re.sub(r'"data": \[([\d,\s]+)\]', rows, text)


def save(plan, path):
    """Write one plan as a Tiled map."""
    text = json.dumps(document(plan), indent=1)
    path.write_text(tidy(text, plan.width) + "\n")


def gatehouse():
    """Level 1: walk, use a door, find a key."""
    p = Plan("The Gatehouse", 28, 20, (1, 5, 9))
    p.room(1, 13, 7, 6)  # Start room.
    p.room(8, 15, 3, 2)  # Passage.
    p.room(11, 10, 9, 9)  # Hall with four pillars.
    p.room(15, 7, 1, 3)  # Way north, closed by a door.
    p.room(10, 1, 10, 6)  # Key room with two steps.
    p.room(17, 1, 1, 6, ",")
    p.room(18, 1, 2, 6, ":")
    p.room(21, 11, 6, 7)  # Exit room.
    p.room(5, 2, 3, 3)  # Secret room.
    p.put("#14,13 #16,13 #14,16 #16,16 D15,9 120,14 X24,18 Z9,3 ?8,3")
    p.put("P2,16 n6,14 g17,12 g18,16 g12,11 S15,14 +12,17 R19,3 g12,3 g16,5")
    p.put("h11,5 s11,2 i24,12 g23,16 +22,12 a5,3 n6,2 s6,4")
    return p


def cisterns():
    """Level 2: a sunken pool and a lift."""
    p = Plan("The Cisterns", 32, 24, (2, 6, 10))
    p.room(1, 1, 6, 5)  # Start room.
    p.room(7, 3, 3, 1)  # Way in.
    p.room(10, 1, 12, 10)  # Pool hall.
    p.room(12, 3, 8, 6, "_")  # Pool.
    p.room(15, 11, 2, 3)  # Way south.
    p.room(9, 14, 14, 8)  # Lower hall.
    p.room(24, 16, 6, 5, ";")  # Ledge with the blue key.
    p.room(1, 14, 7, 8)  # Exit room.
    p.room(22, 5, 3, 1)  # Way east.
    p.room(25, 1, 6, 9)  # Store.
    p.room(27, 12, 3, 2)  # Secret room.
    p.put("D8,3 =23,18 28,17 X4,22 Z28,10 ?28,11")
    p.put("P2,3 S4,4 n5,2 i15,5 h13,7 h18,4 i20,9 s11,9 +21,1 g11,16 g20,16")
    p.put("i15,20 s10,21 U28,18 i27,17 n29,20 h3,16 h6,20 i4,19 +2,15 g28,3")
    p.put("g29,8 a30,1 s26,8 +26,1 s27,13 +28,13 a29,13")
    return p


def foundry():
    """Level 3: two keys and crossfire."""
    p = Plan("The Foundry", 36, 28, (3, 7, 11))
    p.room(15, 22, 6, 5)  # Start room.
    p.room(17, 18, 1, 3)  # Way north.
    p.room(10, 8, 16, 10)  # Furnace hall with a stage of two steps.
    p.room(14, 10, 8, 6, ",")
    p.room(16, 11, 4, 4, ":")
    p.room(7, 12, 3, 1)  # Way west.
    p.room(1, 8, 6, 10)  # Red key room.
    p.room(27, 8, 8, 10)  # East hall.
    p.room(27, 2, 8, 5, ";")  # Ledge with the yellow key.
    p.room(12, 1, 13, 6)  # Last room.
    p.room(2, 20, 5, 3)  # Secret room.
    p.put("D17,21 126,12 =30,7 318,7 X11,3 Z4,18 ?4,19")
    p.put("P17,25 S16,23 s19,23 n15,26 C17,12 G12,9 G23,9 g11,16 g24,16 i18,9")
    p.put("+25,17 h2,15 h5,10 g3,12 R2,9 +5,16 n6,8 i29,10 i33,15 G32,9 s28,16")
    p.put("+34,17 Y33,3 i29,3 s34,6 a34,2 G14,2 G22,2 i16,5 b20,3 +24,6 n12,6")
    p.put("r2,22 a4,22 +6,20")
    return p


def archive():
    """Level 4: shelves that hide enemies, and a teleporter."""
    p = Plan("The Archive", 40, 30, (4, 8, 12))
    p.room(1, 1, 6, 6)  # Start room.
    p.room(8, 1, 20, 14)  # Library.
    for x in (11, 14, 17, 20, 23):
        p.room(x, 3, 1, 10, "#")  # Shelf.
    p.room(17, 15, 2, 3)  # Way south.
    p.room(10, 18, 16, 10)  # Reading hall.
    p.room(1, 18, 8, 10)  # Blue vault with the teleporter.
    p.room(30, 1, 9, 9)  # Arrival room.
    p.room(30, 11, 9, 10)  # Red key room.
    p.room(30, 22, 9, 7)  # Last room.
    p.room(2, 9, 5, 4)  # Secret room.
    p.put("D7,4 29,22 T4,28 t33,4 D34,10 134,21 X29,25 Z4,7 ?4,8")
    p.put("P2,2 S3,5 n5,1 s5,5 i12,8 i18,8 w25,7 g15,4 g21,12 h9,13 s9,1 n27,1")
    p.put("+27,14 s8,14 w12,25 G23,20 G23,26 i17,24 U24,23 +11,19 n25,27 b4,24")
    p.put("s1,18 +8,27 L36,2 w37,8 r38,1 +31,1 b33,18 w37,15 R31,19 s38,20")
    p.put("+30,11 G32,27 w37,24 n38,28 r5,12 a3,11 +6,9")
    return p


def pit():
    """Level 5: three keys around one big arena."""
    p = Plan("The Pit", 44, 32, (3, 5, 10))
    p.room(19, 27, 6, 4)  # Start room.
    p.room(21, 25, 1, 1)  # Way north.
    p.room(10, 8, 24, 17)  # Arena.
    p.room(14, 11, 16, 11, "_")  # Pit.
    p.room(9, 16, 1, 1)  # Way west.
    p.room(1, 11, 8, 10)  # Red key room.
    p.room(35, 11, 8, 10)  # Blue key room.
    p.room(14, 1, 16, 6)  # Yellow key room.
    p.room(1, 22, 8, 7)  # Last room.
    p.room(36, 23, 5, 4)  # Secret room.
    p.put("D21,26 134,16 221,7 39,22 X4,29 Z38,21 ?38,22")
    p.put("P21,29 S20,28 C23,28 s19,30 n24,30 b21,14 b26,18 h15,12 h28,12 h16,20")
    p.put("G11,9 G32,9 i31,23 +12,23 +33,8 r22,16 s10,8 n33,24 w3,12 i6,14 i5,19")
    p.put("R2,19 +1,11 s8,20 G37,13 w41,18 b39,16 U41,12 a42,20 n35,11 +35,20")
    p.put("w16,2 w27,5 G21,3 Y28,2 +14,6 s29,6 b3,25 w6,27 G7,23 +1,28 n8,28")
    p.put("L37,25 r39,25 a38,26")
    return p


def warden():
    """Level 6: one guard and the last exit."""
    p = Plan("The Warden", 32, 32, (4, 6, 9))
    p.room(12, 26, 8, 5)  # Armory, the start room.
    p.room(4, 6, 24, 19)  # Arena.
    p.room(13, 12, 6, 6, ",")  # Low stage.
    p.room(13, 2, 7, 3)  # Gate room.
    for x, y in ((9, 10), (21, 10), (9, 19), (21, 19)):
        p.room(x, y, 2, 2, "#")  # Pillar to hide behind.
    p.put("D15,25 D16,25 D16,5 X16,1")
    p.put("P15,29 S13,27 C15,27 L17,27 s12,30 n14,30 r17,30 r19,30 +12,26 a19,26")
    p.put("B16,9 i6,8 i25,8 w5,14 +4,24 +27,24 +4,6 r27,6 r4,15 n27,15 s7,24")
    p.put("s24,24 a16,15")
    return p


def main():
    """Save all six maps and print their plans."""
    default = pathlib.Path(__file__).resolve().parent.parent / "assets" / "maps"
    folder = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else default
    folder.mkdir(parents=True, exist_ok=True)
    plans = (gatehouse(), cisterns(), foundry(), archive(), pit(), warden())
    for number, plan in enumerate(plans, 1):
        save(plan, folder / f"level{number}.json")
        print(plan.name)
        print(plan.text())


if __name__ == "__main__":
    main()
