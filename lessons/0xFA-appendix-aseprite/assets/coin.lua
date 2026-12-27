-- Lesson 0xFA: a coin that turns, 4 frames of 32x32 with the tag spin.

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local GOLD, LIGHT, DARK = rgb(3, 2, 0), rgb(3, 3, 1), rgb(2, 1, 0)
local s = pix.sprite(32, 32)

-- Half widths of the coin: wide, narrower, seen from the side, narrower.
for i, rx in ipairs({12, 8, 3, 8}) do
  local img = pix.frame(s, i)
  pix.oval(img, 16, 16, rx, 12, DARK)
  pix.oval(img, 16, 16, rx - 1, 11, GOLD)
  pix.rect(img, 15, 10, 2, 12, LIGHT)
  s.frames[i].duration = 0.12
end

s:newTag(1, 4).name = "spin"
s:saveAs("assets/coin.aseprite")
