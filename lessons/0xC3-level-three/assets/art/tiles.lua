-- The 16 level tiles, 128x128 each, 4 columns.
-- 1-4 walls, 5-8 floors, 9-12 ceilings, 13 door, 14-16 locked doors.

local pix = dofile("assets/art/pix.lua")
local rgb = pix.rgb
local SIZE = 128
local s = pix.sprite(4 * SIZE, 4 * SIZE)
local img = pix.frame(s, 1)
local GRAY, LIGHT, DARK = rgb(1, 1, 1), rgb(2, 2, 2), rgb(0, 0, 0)
local WOOD, WOOD_L, WOOD_D = rgb(2, 1, 0), rgb(3, 2, 1), rgb(1, 0, 0)

-- Top left corner of a tile, counted from 1.
local function corner(id)
  return (id - 1) % 4 * SIZE, (id - 1) // 4 * SIZE
end

-- Four rows of bricks, every other row shifted by half a brick.
local function bricks(id, face, light, mortar)
  local x, y = corner(id)
  pix.rect(img, x, y, SIZE, SIZE, mortar)
  for row = 0, 3 do
    for col = 0, 2 do
      local left = col * 64 - (row % 2) * 32
      local a, b = math.max(left + 2, 0), math.min(left + 62, SIZE)
      if b > a then
        pix.rect(img, x + a, y + row * 32 + 2, b - a, 28, face)
        pix.rect(img, x + a, y + row * 32 + 2, b - a, 3, light)
      end
    end
  end
  pix.speckle(img, x, y, SIZE - 2, SIZE - 2, 90, mortar, id)
  return x, y
end

-- n by n plates with a light and a dark edge.
local function plates(id, n, face, light, dark)
  local x, y = corner(id)
  local w = SIZE // n
  for i = 0, n * n - 1 do
    local px, py = x + i % n * w, y + i // n * w
    pix.rect(img, px, py, w, w, dark)
    pix.rect(img, px, py, w - 2, w - 2, light)
    pix.rect(img, px + 2, py + 2, w - 4, w - 4, face)
  end
  return x, y
end

-- Vertical boards.
local function boards(id, n, face, light, dark)
  local x, y = corner(id)
  pix.rect(img, x, y, SIZE, SIZE, face)
  for i = 0, n - 1 do
    pix.rect(img, x + i * SIZE // n, y, 3, SIZE, dark)
    pix.rect(img, x + i * SIZE // n + 3, y, 2, SIZE, light)
  end
  return x, y
end

-- A door: metal frame, two panels and a bar in the color of its key.
local function door(id, bar)
  local x, y = plates(id, 1, rgb(1, 1, 2), rgb(2, 2, 3), DARK)
  pix.rect(img, x + 14, y + 12, 100, 44, DARK)
  pix.rect(img, x + 18, y + 16, 92, 36, rgb(1, 1, 1))
  pix.rect(img, x + 14, y + 74, 100, 44, DARK)
  pix.rect(img, x + 18, y + 78, 92, 36, rgb(1, 1, 1))
  pix.rect(img, x + 8, y + 60, 112, 10, bar)
end

bricks(1, GRAY, LIGHT, DARK)
local x, y = bricks(2, rgb(0, 1, 1), rgb(1, 2, 2), DARK)
pix.speckle(img, x, y + 76, SIZE - 2, 50, 420, rgb(0, 1, 0), 7)
bricks(3, rgb(2, 1, 1), rgb(3, 1, 1), rgb(1, 0, 0))
x, y = boards(4, 6, WOOD, WOOD_L, WOOD_D)
pix.rect(img, x, y + 100, SIZE, 6, WOOD_D)
x, y = plates(5, 2, GRAY, LIGHT, DARK)
pix.speckle(img, x, y, SIZE - 2, SIZE - 2, 160, DARK, 4)
x, y = plates(6, 2, rgb(0, 1, 1), rgb(1, 1, 1), DARK)
pix.speckle(img, x, y, SIZE - 2, SIZE - 2, 260, rgb(0, 1, 2), 6)
x, y = plates(7, 4, rgb(1, 1, 1), rgb(2, 1, 1), DARK)
pix.speckle(img, x, y, SIZE - 2, SIZE - 2, 120, rgb(1, 0, 0), 9)
boards(8, 4, WOOD_D, WOOD, DARK)
plates(9, 1, rgb(1, 1, 1), rgb(1, 1, 1), DARK)
x, y = plates(10, 1, rgb(0, 1, 1), rgb(0, 1, 1), DARK)
pix.speckle(img, x, y, SIZE - 2, SIZE - 2, 200, DARK, 11)
plates(11, 2, rgb(1, 0, 0), rgb(1, 1, 1), DARK)
boards(12, 3, WOOD_D, WOOD_D, DARK)
door(13, rgb(2, 2, 2))
door(14, rgb(3, 0, 0))
door(15, rgb(0, 1, 3))
door(16, rgb(3, 3, 0))
s:saveAs("assets/art/tiles.aseprite")
s:saveCopyAs("assets/tiles.png")
