-- Four weapons seen from behind, 4 frames of 512x256 each.
-- Frame 1 rests; 2 flashes and kicks back; 3 and 4 settle.

local pix = dofile("assets/art/pix.lua")
local rgb = pix.rgb
local STEEL, DARK, SHINE = rgb(1, 1, 1), rgb(0, 0, 0), rgb(2, 2, 2)
local WOOD, WOOD_D = rgb(2, 1, 0), rgb(1, 0, 0)
local GREEN, GREEN_D = rgb(1, 2, 1), rgb(0, 1, 0)
local SKIN, SKIN_D = rgb(3, 2, 1), rgb(2, 1, 1)

-- Muzzle flash of a given size.
local function flash(img, y, size)
  pix.oval(img, 256, y, size, size * 0.8, rgb(3, 1, 0))
  pix.oval(img, 256, y, size * 0.7, size * 0.6, rgb(3, 2, 0))
  pix.oval(img, 256, y, size * 0.4, size * 0.35, rgb(3, 3, 2))
end

-- One barrel around x, w wide.
local function barrel(img, x, y, w, h, face)
  pix.rect(img, x - w // 2 - 3, y, w + 6, h, DARK)
  pix.rect(img, x - w // 2, y + 3, w, h, face)
  pix.rect(img, x - w // 2 + 3, y + 3, math.max(3, w // 5), h, SHINE)
  pix.oval(img, x, y + 8, w * 0.36, 6, DARK)
end

-- Hand around the grip.
local function hand(img, y, w)
  pix.oval(img, 256, y, w + 4, 46, SKIN_D)
  pix.oval(img, 256, y - 4, w, 42, SKIN)
  for i = 0, 3 do pix.rect(img, 256 - w * 0.7 + i * w * 0.4, y - 22, 4, 40, SKIN_D) end
end

local draw = {}
function draw.pistol(img, y)
  barrel(img, 256, y + 50, 34, 100, STEEL)
  hand(img, y + 176, 52)
end
function draw.shotgun(img, y)
  barrel(img, 238, y, 30, 110, STEEL)
  barrel(img, 274, y, 30, 110, STEEL)
  pix.rect(img, 208, y + 100, 96, 160, WOOD_D)
  pix.rect(img, 213, y + 104, 86, 156, WOOD)
  hand(img, y + 170, 70)
end
function draw.chaingun(img, y)
  for _, x in ipairs({222, 290, 240, 272, 256}) do barrel(img, x, y + 20, 18, 110, STEEL) end
  pix.rect(img, 196, y + 110, 120, 150, DARK)
  pix.rect(img, 201, y + 114, 110, 146, SHINE)
  pix.rect(img, 201, y + 140, 110, 10, STEEL)
  hand(img, y + 194, 76)
end
function draw.launcher(img, y)
  barrel(img, 256, y + 6, 92, 200, GREEN)
  pix.oval(img, 256, y + 14, 40, 14, DARK)
  pix.rect(img, 206, y + 70, 100, 14, GREEN_D)
  hand(img, y + 190, 84)
end

for name, paint in pairs(draw) do
  local s = pix.sprite(512, 256)
  for i, kick in ipairs({0, 40, 24, 10}) do
    local img = pix.frame(s, i)
    local top = name == "pistol" and 90 or 50
    if i == 2 then flash(img, top + 40, name == "pistol" and 42 or 64) end
    paint(img, 40 + kick)
  end
  s:saveAs("assets/art/" .. name .. ".aseprite")
end
