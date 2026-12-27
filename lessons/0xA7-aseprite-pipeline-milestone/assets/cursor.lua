-- Lesson 0xA6: a 32x32 arrow. Its tip, the hotspot, is pixel (2, 2).

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local s = pix.sprite(32, 32)
local img = pix.frame(s, 1)

-- Black arrow first, then a smaller gold one inside it.
pix.poly(img, {{2, 2}, {24, 16}, {13, 18}, {5, 28}}, rgb(0, 0, 0))
pix.poly(img, {{5, 6}, {19, 15}, {11, 16}, {7, 23}}, rgb(3, 2, 0))

s:saveAs("assets/cursor.aseprite")
s:saveCopyAs("assets/cursor.png")
