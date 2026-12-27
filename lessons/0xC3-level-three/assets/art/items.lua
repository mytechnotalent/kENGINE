-- Thirteen things on the floor or in the air, one 128x128 frame each,
-- in the order of kind_t from K_MEDKIT to K_ROCKET.

local pix = dofile("assets/art/pix.lua")
local rgb = pix.rgb
local BLACK, WHITE, RED = rgb(0, 0, 0), rgb(3, 3, 3), rgb(3, 0, 0)
local STEEL, SHINE, BRASS = rgb(1, 1, 1), rgb(2, 2, 2), rgb(3, 2, 0)
local WOOD, GREEN = rgb(2, 1, 0), rgb(1, 2, 1)
local s = pix.sprite(128, 128)

-- Box with a dark outline.
local function box(img, x, y, w, h, c)
  pix.rect(img, x - 3, y - 3, w + 6, h + 6, BLACK)
  pix.rect(img, x, y, w, h, c)
end

-- A key card with a stripe.
local function key(img, c)
  box(img, 40, 66, 48, 58, c)
  pix.rect(img, 46, 74, 36, 14, WHITE)
  pix.rect(img, 46, 98, 36, 6, BLACK)
end

-- A long gun lying on its side.
local function gun(img, stock, y, thick)
  box(img, 8, y, 74, thick, STEEL)
  pix.rect(img, 8, y + 2, 74, 4, SHINE)
  box(img, 76, y, 44, thick + 8, stock)
end

local draw = {
  function(img) box(img, 28, 72, 72, 52, WHITE); pix.rect(img, 58, 80, 12, 36, RED); pix.rect(img, 46, 92, 36, 12, RED) end,
  function(img) box(img, 34, 62, 60, 62, GREEN); pix.rect(img, 50, 58, 28, 16, BLACK); pix.rect(img, 40, 90, 48, 5, rgb(0, 1, 0)) end,
  function(img) box(img, 40, 92, 48, 32, rgb(1, 1, 0)); for i = 0, 3 do pix.rect(img, 44 + i * 11, 80, 7, 14, BRASS) end end,
  function(img) for i = 0, 3 do box(img, 28 + i * 19, 94, 13, 24, RED); pix.rect(img, 28 + i * 19, 114, 13, 10, BRASS) end end,
  function(img) for i = 0, 2 do box(img, 34 + i * 22, 82, 14, 42, GREEN); pix.poly(img, {{41 + i * 22, 62}, {49 + i * 22, 82}, {33 + i * 22, 82}}, RED) end end,
  function(img) gun(img, WOOD, 100, 12) end,
  function(img) gun(img, STEEL, 92, 24); pix.rect(img, 8, 102, 74, 3, BLACK) end,
  function(img) gun(img, GREEN, 86, 30); pix.rect(img, 8, 96, 74, 12, GREEN) end,
  function(img) key(img, rgb(3, 0, 0)) end,
  function(img) key(img, rgb(0, 1, 3)) end,
  function(img) key(img, rgb(3, 3, 0)) end,
  function(img) pix.oval(img, 64, 64, 56, 56, rgb(3, 1, 0)); pix.oval(img, 64, 64, 40, 40, rgb(3, 2, 0)); pix.oval(img, 64, 64, 22, 22, rgb(3, 3, 2)) end,
  function(img) pix.oval(img, 64, 64, 50, 50, rgb(3, 2, 0)); pix.oval(img, 64, 64, 34, 34, STEEL); pix.oval(img, 64, 64, 14, 14, RED) end,
}
for i, paint in ipairs(draw) do paint(pix.frame(s, i)) end
s:saveAs("assets/art/items.aseprite")
