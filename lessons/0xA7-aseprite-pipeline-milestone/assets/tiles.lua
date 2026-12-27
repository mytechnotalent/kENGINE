-- Lesson 0xA1: eight 128x128 tiles, 4 columns, margin 2, spacing 1.

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local SIZE, MARGIN, SPACING = 128, 2, 1

local s = pix.sprite(2 * MARGIN + 4 * SIZE + 3 * SPACING,
                     2 * MARGIN + 2 * SIZE + 1 * SPACING)
local img, cel = pix.frame(s, 1)

-- Top left corner of a tile, counted from 1.
local function corner(id)
  local col, row = (id - 1) % 4, (id - 1) // 4
  return MARGIN + col * (SIZE + SPACING), MARGIN + row * (SIZE + SPACING)
end

-- Bricks: four rows of 32 pixels, every other row shifted by half a brick.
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
end

-- A plate with a light and a dark edge.
local function plate(id, face, light, dark)
  local x, y = corner(id)
  pix.rect(img, x, y, SIZE, SIZE, dark)
  pix.rect(img, x, y, SIZE - 4, SIZE - 4, light)
  pix.rect(img, x + 4, y + 4, SIZE - 8, SIZE - 8, face)
  return x, y
end

local GRAY, LIGHT, DARK = rgb(1, 1, 1), rgb(2, 2, 2), rgb(0, 0, 0)
local WOOD, WOOD_L, WOOD_D = rgb(2, 1, 0), rgb(3, 2, 1), rgb(1, 0, 0)

-- 1 stone wall, 2 the same wall with moss.
bricks(1, GRAY, LIGHT, DARK)
bricks(2, GRAY, LIGHT, DARK)
local x, y = corner(2)
pix.speckle(img, x, y + 60, SIZE - 2, SIZE - 62, 500, rgb(0, 1, 0), 7)
pix.speckle(img, x, y + 90, SIZE - 2, SIZE - 92, 300, rgb(1, 2, 0), 8)

-- 3 red brick wall, 4 floor slab.
bricks(3, rgb(2, 1, 1), rgb(3, 1, 1), rgb(1, 0, 0))
x, y = plate(4, GRAY, LIGHT, DARK)
pix.speckle(img, x + 4, y + 4, SIZE - 10, SIZE - 10, 200, DARK, 4)

-- 5 wooden door with a handle on the right.
x, y = plate(5, WOOD, WOOD_L, WOOD_D)
for i = 1, 3 do pix.rect(img, x + i * 32 - 2, y + 4, 4, SIZE - 8, WOOD_D) end
pix.oval(img, x + 108, y + 66, 7, 7, rgb(3, 3, 0))

-- 6 metal panel with a rivet in each corner.
x, y = plate(6, rgb(1, 1, 2), rgb(2, 2, 3), DARK)
for i = 0, 3 do
  pix.oval(img, x + 16 + (i % 2) * 95, y + 16 + (i // 2) * 95, 5, 5, LIGHT)
end

-- 7 lava.
x, y = corner(7)
pix.rect(img, x, y, SIZE, SIZE, rgb(3, 1, 0))
pix.speckle(img, x, y, SIZE - 2, SIZE - 2, 700, rgb(3, 2, 0), 3)
pix.speckle(img, x, y, SIZE - 2, SIZE - 2, 400, rgb(2, 0, 0), 5)

-- 8 exit sign with an arrow to the right, so a flip is easy to see.
x, y = plate(8, rgb(0, 1, 0), rgb(0, 2, 0), DARK)
pix.rect(img, x + 20, y + 54, 50, 20, rgb(3, 3, 3))
pix.poly(img, {{x + 66, y + 28}, {x + 108, y + 64}, {x + 66, y + 100}},
         rgb(3, 3, 3))

s:saveAs("assets/tiles.aseprite")
s:saveCopyAs("assets/tiles.png")
