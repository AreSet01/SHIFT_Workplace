-- ============================================================================
-- Shift Happens - V3 Incremental Pixel UI Assets
-- Unified 48-color palette (shift_comic48), 2x Texel Lock Pipeline
-- Assets:
--   1. T_UI_DesktopIMFrame  (96x96 native -> 192x192 @ 2x, 9-Slice)
--   2. T_UI_BubbleTail_L    (12x8  native ->  24x16  @ 2x, Tintable Comic Tail)
--   3. T_UI_BubbleTail_R    (12x8  native ->  24x16  @ 2x, Exact Horizontal Mirror)
-- Generated via Aseprite CLI Lua 5.4 (UTF-8 without BOM)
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

-- Load authoritative V2 48-color palette directly from shift_comic48.pal
local comicPal = Palette{ fromFile = PAL_FILE }

-- Palette shortcuts (100% strictly from shift_comic48.pal)
local C_BLK       = px("#000000")
local C_WHT       = px("#FFFFFF")

local C_NAVY0     = px("#0B0E1A")
local C_NAVY1     = px("#161B2E")
local C_NAVY2     = px("#222B45")
local C_NAVY3     = px("#344269")
local C_STEEL1    = px("#5A78A8")
local C_STEEL2    = px("#8AB4E8")

local C_OCEAN_D   = px("#183153")
local C_OCEAN_M   = px("#2E6A96")
local C_OCEAN_HI  = px("#48A9E6")

local C_CYAN_D    = px("#164E63")
local C_CYAN_M    = px("#22B8CF")
local C_CYAN_HI   = px("#99E9F2")

local C_GRN_D     = px("#14532D")
local C_GRN_M     = px("#38B764")
local C_GRN_HI    = px("#A7F070")

local C_RED_D     = px("#8A1428")
local C_RED_M     = px("#C91F37")
local C_RED_HI    = px("#FF3B5C")
local C_PINK      = px("#FF8FA3")

local C_SLATE_D   = px("#475569")
local C_SLATE_M   = px("#8B9BB4")
local C_SLATE_L   = px("#CBD5E1")

-- Drawing helpers
local function put(img, x, y, c)
  if x >= 0 and x < img.width and y >= 0 and y < img.height then
    img:drawPixel(x, y, c)
  end
end

local function fillRect(img, x0, y0, x1, y1, c)
  for y = y0, y1 do
    for x = x0, x1 do
      put(img, x, y, c)
    end
  end
end

local function hline(img, x0, x1, y, c)
  for x = x0, x1 do put(img, x, y, c) end
end

local function vline(img, x, y0, y1, c)
  for y = y0, y1 do put(img, x, y, c) end
end

local function insideChamfer(x, y, x0, y0, x1, y1, cut)
  if x < x0 or x > x1 or y < y0 or y > y1 then return false end
  local dx = math.min(x - x0, x1 - x)
  local dy = math.min(y - y0, y1 - y)
  return (dx + dy) >= cut
end

local function drawHardShadow(shd, x0, y0, x1, y1, cut, sx, sy, c)
  for y = y0 + sy, y1 + sy do
    for x = x0 + sx, x1 + sx do
      if insideChamfer(x, y, x0 + sx, y0 + sy, x1 + sx, y1 + sy, cut) then
        put(shd, x, y, c)
      end
    end
  end
end

local function createLayeredSprite(w, h)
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

  return spr, { lShadow, lFill, lBevel, lBorder }, { imgShd, imgFill, imgBev, imgBrd }
end

local function finalizeSprite(spr, layers, imgs, name, sliceRect)
  for i = 1, 4 do
    spr:newCel(layers[i], 1, imgs[i])
  end
  if sliceRect then
    local sl = spr:newSlice(Rectangle(0, 0, spr.width, spr.height))
    sl.name = "NineSlice"
    sl.center = sliceRect
    sl.color = col("#FFCA47", 255)
  end
  spr:saveAs(UI_ASE_DIR .. name .. ".aseprite")
  spr:saveCopyAs(PNG_OUT_DIR .. name .. ".png")
  spr:close()
end

-- ============================================================================
-- 1. T_UI_DesktopIMFrame (96x96 native -> 192x192 @ 2x)
--    Retro corporate desktop messenger window (Feishu/DingTalk/Win98-meets-GBA)
--    NineSlice center = (18, 18, 48, 66)
--      -> Left=18/96 (0.1875), Top=18/96 (0.1875),
--         Right=30/96 (0.3125), Bottom=12/96 (0.1250)
--    Stretch invariants:
--      - x in [18..65]: 100% horizontally constant for all y
--      - y in [18..83]: 100% vertically constant for all x
-- ============================================================================
do
  local W, H = 96, 96
  local spr, layers, imgs = createLayeredSprite(W, H)
  local shd, fill, bev, brd = imgs[1], imgs[2], imgs[3], imgs[4]

  -- Outer window box [0..92, 0..92] with tight 2px retro OS stepped corner chamfer
  -- + crisp 3px hard drop shadow offset (+3, +3) -> [3..95, 3..95]
  drawHardShadow(shd, 0, 0, 92, 92, 2, 3, 3, C_BLK)

  -- Base window fill + crisp 1px pure black outer outline
  for y = 0, 92 do
    for x = 0, 92 do
      if insideChamfer(x, y, 0, 0, 92, 92, 2) then
        local dx = math.min(x, 92 - x)
        local dy = math.min(y, 92 - y)
        local isOuterOutline = (dx == 0) or (dy == 0) or ((dx + dy) == 2)
        if isOuterOutline then
          put(brd, x, y, C_BLK)
        else
          -- Header bar [y = 1..13] vs dark navy/slate message body [y = 15..85] vs slim footer [y = 86..91]
          if y <= 13 then
            if y <= 2 then
              put(fill, x, y, C_STEEL1)
            elseif y <= 7 then
              put(fill, x, y, C_OCEAN_M)
            elseif y <= 12 then
              put(fill, x, y, C_NAVY3)
            else
              put(fill, x, y, C_OCEAN_D)
            end
          elseif y == 14 then
            put(brd, x, y, C_BLK) -- Crisp 1px header-to-body black pixel divider
          elseif y <= 85 then
            put(fill, x, y, C_NAVY1) -- Clean dark navy message body area
          elseif y == 86 then
            put(fill, x, y, C_NAVY0) -- Slim recessed footer groove
          elseif y == 87 then
            put(fill, x, y, C_NAVY3) -- Footer top steel highlight
          elseif y <= 89 then
            put(fill, x, y, C_NAVY2) -- Slim slate footer bar
          else
            put(fill, x, y, C_NAVY0) -- Footer bottom shade
          end
        end
      end
    end
  end

  -- Crisp 1px outer metallic bevels (strictly matching Win98-meets-GBA pixel frame)
  -- Top bright steel specular rim (y=1)
  hline(bev, 2, 90, 1, C_STEEL2)
  -- Left outer highlight bevel (x=1)
  vline(bev, 1, 2, 13, C_STEEL2)
  vline(bev, 1, 15, 90, C_STEEL1)
  -- Right outer dark bevel (x=91)
  vline(bev, 91, 2, 13, C_OCEAN_D)
  vline(bev, 91, 15, 90, C_NAVY0)
  -- Bottom outer dark bevel (y=91)
  hline(bev, 2, 90, 91, C_NAVY0)

  -- Slim 2px metallic side casing & recessed inner viewport edge around body [y=15..85]
  vline(bev, 2, 15, 90, C_NAVY3)
  vline(bev, 3, 15, 85, C_NAVY0) -- left inner recessed groove
  vline(bev, 89, 15, 85, C_NAVY2) -- right inner subtle rim
  vline(bev, 90, 15, 90, C_NAVY2)

  -- Recessed inner top shadow under header bar (y=15) & bottom inner rim above footer (y=85)
  hline(bev, 3, 89, 15, C_NAVY0)
  hline(bev, 4, 89, 85, C_NAVY2)

  -- Corner bevel clean-ups (respecting chamfer at (2,1),(1,2),(90,1),(91,2),(1,90),(2,91),(90,91),(91,90))
  put(bev, 2, 2, C_STEEL2)
  put(bev, 90, 2, C_STEEL1)
  put(bev, 2, 90, C_NAVY2)
  put(bev, 90, 90, C_NAVY0)

  -- Top-Left Retro Corporate Messenger App Glyph [x=4..10, y=4..10] (strictly inside x < 18, y < 18!)
  -- Crisp 7x7 pixel chat-bubble icon in cyan-sky with black outline & two white message dots
  local appIcon = {
    ".KKKKK.",
    "KHHCCCK",
    "KHWCCWK",
    "KCCCCDK",
    "KCCCDKK",
    "KCKKK..",
    "KK.....",
  }
  for ry = 1, #appIcon do
    local row = appIcon[ry]
    for rx = 1, #row do
      local ch = row:sub(rx, rx)
      local gx, gy = 3 + rx, 3 + ry
      if ch == "K" then
        put(brd, gx, gy, C_BLK)
      elseif ch == "H" then
        put(bev, gx, gy, C_CYAN_HI)
      elseif ch == "C" then
        put(bev, gx, gy, C_CYAN_M)
      elseif ch == "D" then
        put(bev, gx, gy, C_CYAN_D)
      elseif ch == "W" then
        put(bev, gx, gy, C_WHT)
      end
    end
  end
  -- Tiny emerald online indicator dot tucked cleanly beside app glyph at (12..13, 8..9)
  put(brd, 12, 7, C_BLK); put(brd, 13, 7, C_BLK)
  put(brd, 11, 8, C_BLK); put(brd, 14, 8, C_BLK)
  put(brd, 11, 9, C_BLK); put(brd, 14, 9, C_BLK)
  put(brd, 12, 10, C_BLK); put(brd, 13, 10, C_BLK)
  put(bev, 12, 8, C_GRN_HI); put(bev, 13, 8, C_GRN_M)
  put(bev, 12, 9, C_GRN_M);  put(bev, 13, 9, C_GRN_D)

  -- Top-Right 3 Tiny Pixel Window Buttons [x=67..89, y=4..10] (strictly inside x >= 66, y < 18!)
  -- Helper: draws one 7x7 Win98-meets-GBA raised beveled button
  local function drawWinBtn(bx, by, cTL, cFace, cInnerBR, cGlyph, glyphRows)
    -- Inner 5x5 face [bx+1..bx+5, by+1..by+5]
    fillRect(bev, bx + 1, by + 1, bx + 5, by + 5, cFace)
    -- Subtle 1px inner bottom-right depth shade inside face
    hline(bev, bx + 2, bx + 5, by + 5, cInnerBR)
    vline(bev, bx + 5, by + 2, by + 5, cInnerBR)
    -- Top & Left 1px raised highlight bevel
    hline(bev, bx, bx + 5, by, cTL)
    vline(bev, bx, by, by + 5, cTL)
    -- Bottom & Right 1px crisp pure black shadow border (on border layer)
    hline(brd, bx, bx + 6, by + 6, C_BLK)
    vline(brd, bx + 6, by, by + 6, C_BLK)
    -- 3x3 pixel glyph centered at [bx+2..bx+4, by+2..by+4]
    for gy = 1, 3 do
      local grow = glyphRows[gy]
      for gx = 1, 3 do
        if grow:sub(gx, gx) == "X" then
          put(bev, bx + 1 + gx, by + 1 + gy, cGlyph)
        end
      end
    end
  end

  -- Button 1: Minimize [_] at x=67..73, y=4..10
  drawWinBtn(67, 4, C_WHT, C_SLATE_L, C_SLATE_M, C_NAVY0, {
    "...",
    "...",
    "XXX",
  })
  -- Button 2: Maximize [□] at x=75..81, y=4..10
  drawWinBtn(75, 4, C_WHT, C_SLATE_L, C_SLATE_M, C_NAVY0, {
    "XXX",
    "X.X",
    "XXX",
  })
  -- Button 3: Close [×] in bold coral-crimson at x=83..89, y=4..10
  drawWinBtn(83, 4, C_PINK, C_RED_HI, C_RED_M, C_WHT, {
    "X.X",
    ".X.",
    "X.X",
  })

  -- Bottom-Left Compact Status LED & Micro Indicators [x=5..15, y=88..89] (strictly inside x < 18, y >= 84!)
  put(bev, 5, 88, C_GRN_HI); put(bev, 6, 88, C_GRN_M)
  put(bev, 5, 89, C_GRN_M);  put(bev, 6, 89, C_GRN_D)
  hline(bev, 9, 11, 88, C_STEEL1)
  hline(bev, 13, 15, 88, C_SLATE_D)

  -- Bottom-Right Classic Win98 Diagonal Pixel Resize Grip [x=84..89, y=87..90] (strictly inside x >= 66, y >= 84!)
  local gripHi = {
    {89,87}, {88,88}, {87,89},
    {86,88}, {85,89},
    {89,89},
  }
  local gripLo = {
    {89,88}, {88,89},
    {86,89},
    {84,89},
  }
  for _, p in ipairs(gripHi) do put(bev, p[1], p[2], C_STEEL1) end
  for _, p in ipairs(gripLo) do put(bev, p[1], p[2], C_NAVY0) end

  finalizeSprite(spr, layers, imgs, "T_UI_DesktopIMFrame", Rectangle(18, 18, 48, 66))
  print("Built 9-Slice T_UI_DesktopIMFrame        [ 96x96 ] center=(18,18,48,66) margins=(0.1875, 0.1875, 0.3125, 0.1250)")
end

-- ============================================================================
-- 2. T_UI_BubbleTail_L (12x8 native -> 24x16 @ 2x)
--    Crisp pixel comic speech-bubble tail pointing DOWN-LEFT.
--    Open top seam (y=0) joins flush under Border_BubbleFrame;
--    Neutral white (#FFFFFF) fill + cool slate (#CBD5E1) bevel + pure black
--    (#000000) comic outline so UMG TintColor works cleanly for light, dark,
--    and gold-drop bubble states!
-- 3. T_UI_BubbleTail_R (12x8 native -> 24x16 @ 2x)
--    Exact horizontal mirror (x -> 11 - x) pointing DOWN-RIGHT.
-- ============================================================================
local TAIL_LEFT_MAP = {
  "...KWWWWWWSK",
  "...KWWWWWSK.",
  "..KWWWWWSK..",
  "..KWWWSSK...",
  ".KWWWSKK....",
  ".KWWSK......",
  "KWSKK.......",
  "KKK.........",
}

-- Smooth 1px comic shadow weight along the 1:1 trailing curve so the entire
-- underside maintains an unbroken 2px-weighted comic swoop (11,11,10,9,8,6,4,2)
local TAIL_LEFT_SHADOW = {
  {11, 1}, {10, 2}, {9, 3}, {8, 4}, {6, 5},
}

local function buildBubbleTail(name, mirrorX)
  local W, H = 12, 8
  local spr, layers, imgs = createLayeredSprite(W, H)
  local shd, fill, bev, brd = imgs[1], imgs[2], imgs[3], imgs[4]

  local function mapX(x)
    return mirrorX and (W - 1 - x) or x
  end

  -- Layer 01_DropShadow
  for _, p in ipairs(TAIL_LEFT_SHADOW) do
    put(shd, mapX(p[1]), p[2], C_BLK)
  end

  -- Layers 02_FillAndDither, 03_BevelAndDetails, 04_PixelBorder
  for ry = 1, H do
    local row = TAIL_LEFT_MAP[ry]
    local y = ry - 1
    for rx = 1, W do
      local ch = row:sub(rx, rx)
      local x = mapX(rx - 1)
      if ch == "W" then
        put(fill, x, y, C_WHT)
      elseif ch == "S" then
        put(fill, x, y, C_WHT)
        put(bev,  x, y, C_SLATE_L)
      elseif ch == "K" then
        put(brd, x, y, C_BLK)
      end
    end
  end

  finalizeSprite(spr, layers, imgs, name, nil)
  print(string.format("Built Sprite  %-26s [ %2dx%-2d ] mirror=%s", name, W, H, tostring(mirrorX)))
end

buildBubbleTail("T_UI_BubbleTail_L", false)
buildBubbleTail("T_UI_BubbleTail_R", true)

print("ALL_3_V3_UI_ASSETS_COMPLETE")
