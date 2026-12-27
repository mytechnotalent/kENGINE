-- Drawing helpers shared by the art scripts. Every color is a palette index.

local pix = {}

-- Palette index of a cube color; r, g and b go from 0 to 3.
-- (0,0,0) is black, slot 1: slot 0 means transparent.
function pix.rgb(r, g, b)
  local i = r * 16 + g * 4 + b
  return i == 0 and 1 or i
end

-- New indexed sprite with the shared palette.
function pix.sprite(w, h)
  local s = Sprite(w, h, ColorMode.INDEXED)
  s:setPalette(Palette{ fromFile = "assets/art/kengine.gpl" })
  s.transparentColor = 0
  return s
end

-- Filled rectangle.
function pix.rect(img, x, y, w, h, c)
  for py = math.floor(y), math.floor(y + h) - 1 do
    for px = math.floor(x), math.floor(x + w) - 1 do
      pix.dot(img, px, py, c)
    end
  end
end

-- One pixel, ignored outside the image.
function pix.dot(img, x, y, c)
  if x >= 0 and y >= 0 and x < img.width and y < img.height then
    img:drawPixel(x, y, c)
  end
end

-- Filled ellipse around (cx, cy).
function pix.oval(img, cx, cy, rx, ry, c)
  for y = math.floor(cy - ry), math.ceil(cy + ry) do
    for x = math.floor(cx - rx), math.ceil(cx + rx) do
      local dx, dy = (x - cx) / rx, (y - cy) / ry
      if dx * dx + dy * dy <= 1 then pix.dot(img, x, y, c) end
    end
  end
end

-- Filled triangle or other convex shape; points in clockwise screen order.
function pix.poly(img, p, c)
  for y = 0, img.height - 1 do
    for x = 0, img.width - 1 do
      if pix.inside(p, x, y) then pix.dot(img, x, y, c) end
    end
  end
end

-- Whether a point lies in a convex clockwise shape.
function pix.inside(p, x, y)
  for i = 1, #p do
    local a, b = p[i], p[i % #p + 1]
    if (b[1] - a[1]) * (y - a[2]) - (b[2] - a[2]) * (x - a[1]) < 0 then
      return false
    end
  end
  return true
end

-- Sprinkle n pixels of a color over a rectangle, the same way every time.
function pix.speckle(img, x, y, w, h, n, c, seed)
  local v = seed
  for _ = 1, n do
    v = (v * 1103515245 + 12345) % 2147483648
    local px = (v // 65536) % w
    v = (v * 1103515245 + 12345) % 2147483648
    pix.rect(img, x + px, y + (v // 65536) % h, 2, 2, c)
  end
end

-- Image of a frame; frames are made when they are first used.
function pix.frame(s, n)
  while #s.frames < n do s:newEmptyFrame() end
  local cel = s:newCel(s.layers[1], n)
  cel.image = Image(s.width, s.height, ColorMode.INDEXED)
  return cel.image, cel
end

return pix
