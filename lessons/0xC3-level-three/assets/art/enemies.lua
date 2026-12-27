-- Seven enemies, 8 frames of 256x256 each, saved as sheets of 4 by 2.
-- Frames: 1 stand, 2 left step, 3 stand, 4 right step,
--         5 warning, 6 attack, 7 hurt, 8 dead.

local pix = dofile("assets/art/pix.lua")
local rgb = pix.rgb
local BLACK, WHITE, RED = rgb(0, 0, 0), rgb(3, 3, 3), rgb(2, 0, 0)
local STEEL, SHINE = rgb(1, 1, 1), rgb(2, 2, 2)
local FIRE, SPARK = rgb(3, 1, 0), rgb(3, 3, 1)

-- Every look: colors, width and height of the body, and extras.
local looks = {
  grunt = {skin = rgb(3, 2, 1), cloth = rgb(1, 1, 0), dark = rgb(0, 1, 0), w = 38, h = 46, gun = true, helmet = rgb(1, 1, 0)},
  hound = {skin = rgb(2, 1, 1), cloth = rgb(2, 0, 0), dark = rgb(1, 0, 0), beast = true},
  imp = {skin = rgb(2, 1, 0), cloth = rgb(2, 1, 0), dark = rgb(1, 0, 0), w = 48, h = 46, horns = true, belly = rgb(3, 2, 1)},
  gunner = {skin = rgb(3, 2, 1), cloth = rgb(1, 1, 2), dark = rgb(0, 0, 1), w = 44, h = 50, gun = true, big = true, helmet = rgb(1, 1, 2)},
  brute = {skin = rgb(3, 1, 1), cloth = rgb(3, 1, 1), dark = rgb(1, 0, 0), w = 62, h = 56, horns = true, belly = rgb(3, 2, 2)},
  warlock = {skin = rgb(1, 2, 1), cloth = rgb(1, 0, 2), dark = rgb(0, 0, 1), w = 44, h = 52, robe = true, helmet = rgb(1, 0, 2)},
  boss = {skin = rgb(1, 1, 1), cloth = rgb(1, 1, 1), dark = rgb(0, 0, 0), w = 70, h = 60, horns = true, belly = rgb(3, 1, 0), armor = true},
}

-- Oval with an outline.
local function ball(img, x, y, rx, ry, face, dark)
  pix.oval(img, x, y, rx, ry, dark)
  pix.oval(img, x, y - 2, rx - 5, ry - 5, face)
end

-- Legs, or the hem of a robe.
local function legs(img, k, step)
  if k.robe then
    pix.poly(img, {{128, 100}, {186, 240}, {70, 240}}, k.dark)
    pix.poly(img, {{128, 104}, {178, 236}, {78, 236}}, k.cloth)
    return
  end
  for i, x in ipairs({128 - k.w * 0.5, 128 + k.w * 0.5}) do
    local lift = math.max(i == 1 and step or -step, 0)
    ball(img, x, 196 - lift, 17, 38, k.cloth, k.dark)
    pix.rect(img, x - 18, 226 - lift, 36, 14, BLACK)
  end
end

-- Head at height y: helmet or horns, eyes, mouth.
local function head(img, k, y, angry)
  if k.horns then
    pix.poly(img, {{88, y - 56}, {112, y - 22}, {96, y - 10}}, WHITE)
    pix.poly(img, {{168, y - 56}, {160, y - 10}, {144, y - 22}}, WHITE)
  end
  ball(img, 128, y, 34, 34, k.skin, k.dark)
  if k.helmet then
    pix.oval(img, 128, y - 14, 36, 24, k.dark)
    pix.oval(img, 128, y - 17, 32, 20, k.helmet)
  end
  for _, x in ipairs({114, 142}) do
    pix.oval(img, x, y - 2, 7, 5, angry and RED or SPARK)
    pix.rect(img, x - 2, y - 4, 4, 5, BLACK)
  end
  pix.rect(img, 114, y + 13, 28, angry and 12 or 5, BLACK)
  for i = 0, 2 do pix.rect(img, 116 + i * 9, y + 13, 5, 4, WHITE) end
end

-- Arms, with a gun, raised for a throw, or hanging.
local function arms(img, k, y, frame)
  local raise = (frame == 5 or frame == 6) and not k.gun
  for i, x in ipairs({128 - k.w - 8, 128 + k.w + 8}) do
    local hand = raise and y - 58 or y + 22
    ball(img, x, (y + hand) / 2 - 6, 15, 40, k.skin, k.dark)
    if raise and k.w and frame == 5 then ball(img, x, hand - 34, 13, 13, SPARK, FIRE) end
  end
  if k.gun then
    local w = k.big and 20 or 12
    pix.rect(img, 128 - w - 3, y - 14, 2 * w + 6, 52, BLACK)
    pix.rect(img, 128 - w, y - 11, 2 * w, 46, STEEL)
    pix.oval(img, 128, y + 12, w - 3, w - 3, frame == 6 and SPARK or BLACK)
    if frame == 6 then ball(img, 128, y + 12, w + 14, w + 14, SPARK, FIRE) end
  end
end

-- A standing enemy.
local function stand(img, k, frame, step, bob)
  local y = 136 + bob
  legs(img, k, step)
  if not k.gun then arms(img, k, y, frame) end
  ball(img, 128, y, k.w, k.h, k.cloth, k.dark)
  if k.belly then pix.oval(img, 128, y + 10, k.w * 0.55, k.h * 0.55, k.belly) end
  if k.armor then
    for i = -1, 1 do pix.rect(img, 128 + i * 34 - 3, y - 44, 6, 80, SHINE) end
  end
  head(img, k, y - 66, frame >= 5)
  if k.gun then arms(img, k, y, frame) end
end

-- A four-legged beast seen from the front.
local function beast(img, k, frame, step)
  for i, x in ipairs({92, 164}) do
    local lift = math.max(i == 1 and step or -step, 0)
    ball(img, x, 208 - lift, 14, 34, k.skin, k.dark)
  end
  ball(img, 128, 180, 56, 40, k.cloth, k.dark)
  local y = frame >= 5 and 150 or 158
  pix.poly(img, {{88, y - 48}, {112, y - 26}, {92, y - 8}}, k.dark)
  pix.poly(img, {{168, y - 48}, {164, y - 8}, {144, y - 26}}, k.dark)
  ball(img, 128, y, 42, 36, k.skin, k.dark)
  for _, x in ipairs({110, 146}) do pix.oval(img, x, y - 10, 7, 5, SPARK) end
  local open = frame >= 5 and 24 or 8
  pix.rect(img, 104, y + 8, 48, open, BLACK)
  for i = 0, 4 do
    pix.poly(img, {{105 + i * 10, y + 8}, {113 + i * 10, y + 8}, {109 + i * 10, y + 18}}, WHITE)
  end
end

-- A body on the floor.
local function dead(img, k)
  pix.oval(img, 128, 230, 92, 12, RED)
  ball(img, 128, 218, 74, 18, k.cloth, k.dark)
  ball(img, 58, 220, 20, 16, k.skin, k.dark)
end

-- One frame of one enemy.
local function draw(img, k, frame)
  if frame == 8 then return dead(img, k) end
  local step = ({0, 16, 0, -16, 0, 0, 0})[frame]
  local bob = ({0, 3, 0, 3, -4, 2, 6})[frame]
  if k.beast then beast(img, k, frame, step) else stand(img, k, frame, step, bob) end
  if frame == 7 then pix.speckle(img, 88, 90, 80, 90, 60, RED, 5) end
end

for name, look in pairs(looks) do
  local s = pix.sprite(256, 256)
  for frame = 1, 8 do draw(pix.frame(s, frame), look, frame) end
  s:saveAs("assets/art/" .. name .. ".aseprite")
end
