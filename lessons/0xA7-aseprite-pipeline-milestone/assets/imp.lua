-- Lesson 0xA2: an imp, 8 frames of 256x256 with the tags idle and walk.

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local SKIN, SHADE = rgb(2, 1, 0), rgb(1, 0, 0)
local LIGHT, HORN = rgb(3, 2, 1), rgb(3, 3, 2)
local EYE, BLACK = rgb(3, 3, 0), rgb(0, 0, 0)
local s = pix.sprite(256, 256)

-- One leg: hip x, how far the foot is lifted.
local function leg(img, x, lift)
  pix.oval(img, x, 196 - lift, 15, 34, SHADE)
  pix.oval(img, x, 193 - lift, 12, 30, SKIN)
  pix.rect(img, x - 18, 226 - lift, 36, 14, SHADE)
end

-- One arm: shoulder x, hand height, claws.
local function arm(img, x, hand)
  pix.oval(img, x, (118 + hand) / 2, 12, (hand - 100) / 2, SHADE)
  pix.oval(img, x, (118 + hand) / 2, 9, (hand - 106) / 2, SKIN)
  for i = -1, 1 do pix.rect(img, x + i * 7 - 2, hand, 4, 12, HORN) end
end

-- Head with horns, eyes and teeth; y is the center.
local function head(img, y)
  pix.poly(img, {{92, y - 58}, {112, y - 22}, {96, y - 14}}, HORN)
  pix.poly(img, {{164, y - 58}, {160, y - 14}, {144, y - 22}}, HORN)
  pix.oval(img, 128, y, 38, 34, SHADE)
  pix.oval(img, 128, y - 2, 34, 30, SKIN)
  pix.oval(img, 113, y - 6, 8, 6, EYE)
  pix.oval(img, 143, y - 6, 8, 6, EYE)
  pix.rect(img, 112, y - 8, 4, 5, BLACK)
  pix.rect(img, 142, y - 8, 4, 5, BLACK)
  pix.rect(img, 110, y + 12, 36, 8, BLACK)
  for i = 0, 3 do pix.rect(img, 113 + i * 9, y + 12, 4, 5, HORN) end
end

-- The whole imp: bob moves the upper body, step lifts one foot.
local function imp(n, bob, step)
  local img = pix.frame(s, n)
  leg(img, 104, math.max(step, 0))
  leg(img, 152, math.max(-step, 0))
  arm(img, 70, 176 + bob + step)
  arm(img, 186, 176 + bob - step)
  pix.oval(img, 128, 138 + bob, 52, 48, SHADE)
  pix.oval(img, 128, 135 + bob, 47, 43, SKIN)
  pix.oval(img, 128, 144 + bob, 28, 28, LIGHT)
  head(img, 74 + bob)
end

-- Idle breathes: down and up. Walk lifts the left foot, then the right.
for i, bob in ipairs({0, 2, 4, 2}) do imp(i, bob, 0) end
for i, step in ipairs({14, 0, -14, 0}) do imp(4 + i, step == 0 and 4 or 0, step) end
for i = 1, 8 do s.frames[i].duration = i <= 4 and 0.2 or 0.125 end

local idle, walk = s:newTag(1, 4), s:newTag(5, 8)
idle.name, walk.name = "idle", "walk"
s:saveAs("assets/imp.aseprite")
