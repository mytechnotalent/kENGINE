-- Lesson 0xA3: a shotgun seen from behind, 4 frames of 512x256.
-- Frame 1 rests; 2 flashes and kicks back; 3 and 4 settle.

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local STEEL, DARK, SHINE = rgb(1, 1, 1), rgb(0, 0, 0), rgb(2, 2, 2)
local WOOD, WOOD_D = rgb(2, 1, 0), rgb(1, 0, 0)
local SKIN, SKIN_D = rgb(3, 2, 1), rgb(2, 1, 1)
local s = pix.sprite(512, 256)

-- Muzzle flash above the barrels.
local function flash(img, y)
  pix.oval(img, 256, y - 14, 52, 40, rgb(3, 1, 0))
  pix.oval(img, 256, y - 12, 38, 30, rgb(3, 2, 0))
  pix.oval(img, 256, y - 10, 20, 18, rgb(3, 3, 2))
end

-- Two barrels, 100 pixels long, with a shine on each.
local function barrels(img, y)
  for _, x in ipairs({238, 274}) do
    pix.rect(img, x - 18, y, 36, 110, DARK)
    pix.rect(img, x - 15, y + 3, 30, 107, STEEL)
    pix.rect(img, x - 11, y + 3, 6, 107, SHINE)
    pix.oval(img, x, y + 8, 11, 6, DARK)
  end
end

-- Wooden grip with the hand around it.
local function grip(img, y)
  pix.rect(img, 208, y + 100, 96, 160, WOOD_D)
  pix.rect(img, 213, y + 104, 86, 156, WOOD)
  pix.oval(img, 256, y + 170, 74, 46, SKIN_D)
  pix.oval(img, 256, y + 166, 70, 42, SKIN)
  for i = 0, 3 do pix.rect(img, 204 + i * 28, y + 146, 4, 40, SKIN_D) end
end

for i, kick in ipairs({0, 44, 28, 12}) do
  local img = pix.frame(s, i)
  if i == 2 then flash(img, 60 + kick) end
  barrels(img, 60 + kick)
  grip(img, 60 + kick)
end
s:saveAs("assets/shotgun.aseprite")
