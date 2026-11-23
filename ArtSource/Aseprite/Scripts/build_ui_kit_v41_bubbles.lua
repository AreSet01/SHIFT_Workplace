-- ============================================================================
-- Shift Happens - V4.1 Tailless Speech Bubble 9-Slices + Top-Left IM Tail
-- Matches build_ui_kit_v4.lua 100% (shift_comic48 palette, 2x texel lock)
-- Assets:
--   1. T_UI_BubbleBoxLight (64x64 -> 128x128 @ 2x, center 12,12,40,40, NO baked tail)
--   2. T_UI_BubbleBoxDark  (64x64 -> 128x128 @ 2x, center 12,12,40,40, NO baked tail)
--   3. T_UI_BubbleTail_TL  (12x8  ->  24x16  @ 2x, pointing UP-LEFT toward avatar)
-- ============================================================================

local PAL_FILE    = "E:/SHIFT/ArtSource/Aseprite/Palette/shift_comic48.pal"
local UI_ASE_DIR  = "E:/SHIFT/ArtSource/Aseprite/UI/"
local PNG_OUT_DIR = "E:/SHIFT/Saved/Imports/PixelUI_V2/"

app.fs.makeAllDirectories(UI_ASE_DIR)
app.fs.makeAllDirectories(PNG_OUT_DIR)

local function parseHex(h)
  local s = h:gsub("#", "")
  return tonumber(s:sub(1, 2), 16), tonumber(s:sub(3, 4), 16), tonumber(s:sub(5, 6), 16)
end

local function px(h, a)
  local r, g, b = parseHex(h)
  return app.pixelColor.rgba(r, g, b, a or 255)
end

local function col(h, a)
  local r, g, b = parseHex(h)
  return Color{ r = r, g = g, b = b, a = a or 255 }
end

local comicPal = Palette{ fromFile = PAL_FILE }

local C_WHT      = px("#FFFFFF")
local C_NAVY3    = px("#344269")
local C_PAPER_M  = px("#E2D9C2")
local C_PAPER_HI = px("#FFFDF7")
local C_RED_HI   = px("#FF3B5C")
local C_PLUM0    = px("#14071F")
local C_PLUM2    = px("#3B1533")
local C_SLATE_L  = px("#CBD5E1")

local function put(img, x, y, c)
  if x >= 0 and x < img.width and y >= 0 and y < img.height then
    img:drawPixel(x, y, c)
  end
end

local function insideChamfer(x, y, x0, y0, x1, y1, cut)
  if x < x0 or x > x1 or y < y0 or y > y1 then return false end
  local dx = math.min(x - x0, x1 - x)
  local dy = math.min(y - y0, y1 - y)
  return (dx + dy) >= cut
end

local function buildSprite2x(name, w, h, cx, cy, cw, ch, builder)
  local spr = Sprite(w, h, ColorMode.RGB)
  spr:setPalette(comicPal)

  local lShadow = spr.layers[1]; lShadow.name = "01_DropShadow"
  local lFill   = spr:newLayer(); lFill.name  = "02_FillAndDither"
  local lBevel  = spr:newLayer(); lBevel.name = "03_BevelAndDetails"
  local lBorder = spr:newLayer(); lBorder.name = "04_PixelBorder"

  local imgShd  = Image(w, h, ColorMode.RGB); imgShd:clear(0)
  local imgFill = Image(w, h, ColorMode.RGB); imgFill:clear(0)
  local imgBev  = Image(w, h, ColorMode.RGB); imgBev:clear(0)
  local imgBrd  = Image(w, h, ColorMode.RGB); imgBrd:clear(0)

  builder(imgShd, imgFill, imgBev, imgBrd)

  spr:newCel(lShadow, 1, imgShd)
  spr:newCel(lFill,   1, imgFill)
  spr:newCel(lBevel,  1, imgBev)
  spr:newCel(lBorder, 1, imgBrd)

  if cx and cy and cw and ch then
    local sl = spr:newSlice(Rectangle(0, 0, w, h))
    sl.name = "NineSlice"
    sl.center = Rectangle(cx, cy, cw, ch)
    sl.color = col("#FFCA47", 255)
  end

  spr:saveAs(UI_ASE_DIR .. name .. ".aseprite")

  -- Export strict 2x nearest-neighbor PNG matching PixelUI_V2 pipeline
  spr:resize(w * 2, h * 2)
  spr:saveCopyAs(PNG_OUT_DIR .. name .. ".png")
  spr:close()
  print(string.format("Built %-24s native=%dx%d export=%dx%d", name, w, h, w * 2, h * 2))
end

-- 1. T_UI_BubbleBoxLight (64x64 -> 128x128 @ 2x, center 12,12,40,40, margin 0.1875)
--    Clean tailless warm-cream comic bubble matching V4 T_UI_BubbleLight 1:1
buildSprite2x("T_UI_BubbleBoxLight", 64, 64, 12, 12, 40, 40, function(shd, fill, bev, brd)
  local cBubInk = C_NAVY3
  for y = 0, 63 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 63, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 63 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, cBubInk)
        else
          put(fill, x, y, C_PAPER_HI)
          if y == 1 or x == 1 then
            put(bev, x, y, C_WHT)
          elseif y == 62 or x == 62 then
            put(bev, x, y, C_PAPER_M)
          end
        end
      end
    end
  end
end)

-- 2. T_UI_BubbleBoxDark (64x64 -> 128x128 @ 2x, center 12,12,40,40, margin 0.1875)
--    Clean tailless dark-plum + crimson hairline bubble matching V4 T_UI_BubbleDark 1:1
buildSprite2x("T_UI_BubbleBoxDark", 64, 64, 12, 12, 40, 40, function(shd, fill, bev, brd)
  for y = 0, 63 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 63, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 63 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, C_PLUM0)
        elseif dx == 1 or dy == 1 or (dx + dy) == 3 then
          put(brd, x, y, C_RED_HI)
        else
          put(fill, x, y, C_PLUM2)
          if y == 61 then put(bev, x, y, C_PLUM0) end
        end
      end
    end
  end
  local barbs = { {3,2},{2,3}, {60,2},{61,3}, {3,61},{2,60}, {60,61},{61,60} }
  for _, p in ipairs(barbs) do put(bev, p[1], p[2], C_RED_HI) end
end)

-- 3. T_UI_BubbleTail_TL (12x8 -> 24x16 @ 2x)
--    Exact vertical flip of V4 T_UI_BubbleTail_L: points UP-LEFT toward top-left Boss/HR avatar!
--    Open bottom seam (y=7) overlaps Border_IncomingBubble's 2px top border seamlessly.
local TAIL_TL_MAP = {
  "NNN.........",
  "NWSNN.......",
  ".NWWSN......",
  ".NWWWSNN....",
  "..NWWWWSN...",
  "..NWWWWWSN..",
  "...NWWWWWSN.",
  "...NWWWWWWSN",
}

buildSprite2x("T_UI_BubbleTail_TL", 12, 8, nil, nil, nil, nil, function(shd, fill, bev, brd)
  for ry = 1, 8 do
    local row = TAIL_TL_MAP[ry]
    local y = ry - 1
    for rx = 1, 12 do
      local ch = row:sub(rx, rx)
      local x = rx - 1
      if ch == "W" then
        put(fill, x, y, C_WHT)
      elseif ch == "S" then
        put(fill, x, y, C_WHT)
        put(bev,  x, y, C_SLATE_L)
      elseif ch == "N" then
        put(brd, x, y, C_NAVY3)
      end
    end
  end
end)

print("V41_BUBBLES_DONE")
