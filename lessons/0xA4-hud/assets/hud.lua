-- Lesson 0xA4: four 32x32 icons in a row: heart, shield, shell, star.

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local WHITE = rgb(3, 3, 3)
local s = pix.sprite(128, 32)
local img = pix.frame(s, 1)

-- Heart: two circles over a triangle.
local function heart(x, c, grow)
  pix.oval(img, x + 10, 11, 7 + grow, 7 + grow, c)
  pix.oval(img, x + 21, 11, 7 + grow, 7 + grow, c)
  pix.poly(img, {{x + 4 - grow, 14}, {x + 27 + grow, 14}, {x + 16, 27 + grow}}, c)
end
heart(0, rgb(1, 0, 0), 1)
heart(0, rgb(3, 0, 0), 0)
pix.rect(img, 7, 7, 4, 3, rgb(3, 2, 2))

-- Shield: a box over a triangle, split into two shades.
pix.rect(img, 37, 4, 22, 13, rgb(0, 0, 2))
pix.poly(img, {{37, 16}, {58, 16}, {48, 29}}, rgb(0, 0, 2))
pix.rect(img, 40, 7, 8, 10, rgb(1, 2, 3))
pix.poly(img, {{40, 16}, {47, 16}, {47, 25}}, rgb(1, 2, 3))

-- Shell: a red case with a brass base.
pix.rect(img, 74, 4, 12, 24, rgb(1, 0, 0))
pix.rect(img, 75, 5, 10, 15, rgb(3, 0, 0))
pix.rect(img, 77, 5, 2, 15, rgb(3, 1, 1))
pix.rect(img, 73, 20, 14, 8, rgb(3, 2, 0))
pix.rect(img, 73, 26, 14, 2, rgb(2, 1, 0))

-- Star: two crossed squares.
pix.rect(img, 104, 9, 16, 16, rgb(3, 2, 0))
pix.poly(img, {{112, 3}, {126, 17}, {112, 30}, {98, 17}}, rgb(3, 3, 0))
pix.rect(img, 109, 12, 3, 3, WHITE)

s:saveAs("assets/hud.aseprite")
s:saveCopyAs("assets/hud.png")
