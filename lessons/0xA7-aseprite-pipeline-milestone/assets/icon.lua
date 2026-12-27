-- Lesson 0xA5: the 64x64 application icon, a K on a dark plate.

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local s = pix.sprite(64, 64)
local img = pix.frame(s, 1)

-- Rounded plate: a cross of two rectangles and four corners.
local function plate(edge, c)
  local size = 64 - 2 * edge
  pix.rect(img, edge + 8, edge, size - 16, size, c)
  pix.rect(img, edge, edge + 8, size, size - 16, c)
  for i = 0, 3 do
    local x, y = (i % 2) * (size - 17), (i // 2) * (size - 17)
    pix.oval(img, edge + 8 + x, edge + 8 + y, 8, 8, c)
  end
end
plate(0, rgb(0, 0, 0))
plate(3, rgb(2, 0, 0))
plate(6, rgb(1, 0, 0))

-- The letter: a stem and two slanted strokes.
local GOLD = rgb(3, 2, 0)
pix.rect(img, 17, 14, 9, 36, GOLD)
pix.poly(img, {{38, 14}, {49, 14}, {32, 34}, {26, 28}}, GOLD)
pix.poly(img, {{26, 34}, {32, 28}, {49, 49}, {38, 49}}, GOLD)

s:saveAs("assets/icon.aseprite")
s:saveCopyAs("assets/icon.png")
