-- ============================================================================
-- Shift Happens - V2 Retro Corporate Stationery x Comic Pixel UI Kit
-- Unified 48-color palette (shift_comic48), 2x Texel Lock 9-Slice + Icons
-- Generated via Aseprite CLI Lua 5.4 (UTF-8 without BOM)
-- ============================================================================

local PAL_DIR     = "E:/SHIFT/ArtSource/Aseprite/Palette/"
local UI_ASE_DIR  = "E:/SHIFT/ArtSource/Aseprite/UI/"
local ICO_ASE_DIR = "E:/SHIFT/ArtSource/Aseprite/Icons/"
local PNG_OUT_DIR = "E:/SHIFT/Saved/Imports/PixelUI_V2/"

app.fs.makeAllDirectories(PAL_DIR)
app.fs.makeAllDirectories(UI_ASE_DIR)
app.fs.makeAllDirectories(ICO_ASE_DIR)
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

-- ============================================================================
-- 1. Unified 48-Color Retro Corporate Stationery Comic Palette (shift_comic48)
-- ============================================================================
local PALETTE_HEX = {
  -- 00..01: Transparent & Pure Comic Ink
  { "#000000", 0 },
  { "#000000", 255 },
  -- 02..07: Deep Navy Steel & Terminal Highlights (6 steps)
  { "#0B0E1A", 255 },
  { "#161B2E", 255 },
  { "#222B45", 255 },
  { "#344269", 255 },
  { "#5A78A8", 255 },
  { "#8AB4E8", 255 },
  -- 08..11: Warm Stationery Cream Paper (4 steps)
  { "#B8AA8E", 255 },
  { "#E2D9C2", 255 },
  { "#F5EFE0", 255 },
  { "#FFFDF7", 255 },
  -- 12..15: Vintage Brass Gold & Punch-Clock Amber (4 steps)
  { "#7C4308", 255 },
  { "#D97706", 255 },
  { "#FFCA47", 255 },
  { "#FFF3B0", 255 },
  -- 16..18: Energy Cyan-Sky LED (3 steps)
  { "#164E63", 255 },
  { "#22B8CF", 255 },
  { "#99E9F2", 255 },
  -- 19..21: KPI Emerald Neon LED (3 steps)
  { "#14532D", 255 },
  { "#38B764", 255 },
  { "#A7F070", 255 },
  -- 22..24: Blame Fiery Orange LED (3 steps)
  { "#7C2D12", 255 },
  { "#F76707", 255 },
  { "#FFC078", 255 },
  -- 25..29: Boss / Hazard Crimson Reds (5 steps)
  { "#450B16", 255 },
  { "#8A1428", 255 },
  { "#C91F37", 255 },
  { "#FF3B5C", 255 },
  { "#FF8FA3", 255 },
  -- 30..35: Dark-Face Villain Plum & Electric Violet (6 steps)
  { "#14071F", 255 },
  { "#241034", 255 },
  { "#3B1533", 255 },
  { "#5E189C", 255 },
  { "#9B5DE5", 255 },
  { "#C77DFF", 255 },
  -- 36..39: Cool Neutral Slate & Pure White (4 steps)
  { "#475569", 255 },
  { "#8B9BB4", 255 },
  { "#CBD5E1", 255 },
  { "#FFFFFF", 255 },
  -- 40..42: GBA Mugshot Ocean-Blue Ramp (3 steps)
  { "#183153", 255 },
  { "#2E6A96", 255 },
  { "#48A9E6", 255 },
  -- 43..45: Warm Milk-Tea / Coffee / Wood Accents (3 steps)
  { "#4A2C1D", 255 },
  { "#8C5A3C", 255 },
  { "#D9A773", 255 },
  -- 46..47: Accent Coral & Soft Mint (2 steps)
  { "#FF7F50", 255 },
  { "#5EEAD4", 255 },
}

local comicPal = Palette(#PALETTE_HEX)
for i, entry in ipairs(PALETTE_HEX) do
  comicPal:setColor(i - 1, col(entry[1], entry[2]))
end
comicPal:saveAs(PAL_DIR .. "shift_comic48.pal")
comicPal:saveAs(PAL_DIR .. "shift_comic48.aseprite")
print("Saved 48-color palette: shift_comic48.pal + shift_comic48.aseprite")

-- ============================================================================
-- 2. Pixel Drawing Primitives & Ordered Bayer 4x4 Halftone
-- ============================================================================
local B4 = {
  {  0,  8,  2, 10 },
  { 12,  4, 14,  6 },
  {  3, 11,  1,  9 },
  { 15,  7, 13,  5 },
}

local function bayer(x, y)
  return (B4[(y % 4) + 1][(x % 4) + 1] + 0.5) / 16.0
end

local function dither2(cTop, cBot, t, x, y)
  if t <= 0 then return cTop end
  if t >= 1 then return cBot end
  return (t > bayer(x, y)) and cBot or cTop
end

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

local function drawChamferBox(fillImg, bevImg, brdImg, x0, y0, x1, y1, cut, bw, tw, fillPx, tlBevPx, brBevPx, brdPx)
  local diagBrdMax = cut + bw - 1
  local diagBevMax = diagBrdMax + tw
  for y = y0, y1 do
    for x = x0, x1 do
      if insideChamfer(x, y, x0, y0, x1, y1, cut) then
        local dxL = x - x0
        local dxR = x1 - x
        local dyT = y - y0
        local dyB = y1 - y
        local dx = math.min(dxL, dxR)
        local dy = math.min(dyT, dyB)

        local isBorder = (dx < bw) or (dy < bw) or ((dx + dy) <= diagBrdMax)
        if isBorder then
          put(brdImg, x, y, brdPx)
        else
          put(fillImg, x, y, fillPx)
          if tw > 0 then
            local isBev = (dx < bw + tw) or (dy < bw + tw) or ((dx + dy) <= diagBevMax)
            if isBev then
              local isBR = (dyB < bw + tw) or (dxR < bw + tw) or ((dxR + dyB) <= diagBevMax)
              local isTL = (dyT < bw + tw) or (dxL < bw + tw) or ((dxL + dyT) <= diagBevMax)
              if isTL and not isBR then
                put(bevImg, x, y, tlBevPx)
              elseif isBR and not isTL then
                put(bevImg, x, y, brBevPx)
              else
                if (dyT < dxR and dxL >= bw + tw) or (dxL < dyB and dyT >= bw + tw) then
                  put(bevImg, x, y, tlBevPx)
                else
                  put(bevImg, x, y, brBevPx)
                end
              end
            end
          end
        end
      end
    end
  end
end

local function drawRivet3x3(img, x, y, hiPx, midPx, darkPx)
  put(img, x,     y,     hiPx)
  put(img, x + 1, y,     midPx)
  put(img, x + 2, y,     darkPx)
  put(img, x,     y + 1, midPx)
  put(img, x + 1, y + 1, midPx)
  put(img, x + 2, y + 1, darkPx)
  put(img, x,     y + 2, darkPx)
  put(img, x + 1, y + 2, darkPx)
  put(img, x + 2, y + 2, darkPx)
end

local function drawBolt2x2(img, x, y, hiPx, midPx, darkPx)
  put(img, x,     y,     hiPx)
  put(img, x + 1, y,     midPx)
  put(img, x,     y + 1, midPx)
  put(img, x + 1, y + 1, darkPx)
end

-- Draw an L-shaped retro brass/metallic corner bracket inside an unstretched corner
local function drawCornerBracket(bev, brd, x0, y0, x1, y1, armLen, thick, cHi, cMid, cLo, cInk)
  -- Helper draws one corner with (ox, oy) origin and (sx, sy) direction (+1 or -1)
  local corners = {
    { x0, y0,  1,  1, true  },
    { x1, y0, -1,  1, false },
    { x0, y1,  1, -1, false },
    { x1, y1, -1, -1, false },
  }
  for _, cr in ipairs(corners) do
    local ox, oy, sx, sy, isTopLeft = cr[1], cr[2], cr[3], cr[4], cr[5]
    for d = 0, armLen - 1 do
      for t = 0, thick - 1 do
        local hx, hy = ox + sx * d, oy + sy * t
        local vx, vy = ox + sx * t, oy + sy * d
        local function paintBracketPx(pxX, pxY, along, depth)
          if along + depth < 2 then return end -- respect outer chamfer
          if depth == thick - 1 or along == armLen - 1 then
            put(brd, pxX, pxY, cInk)
          elseif depth == 0 then
            put(bev, pxX, pxY, isTopLeft and cHi or cMid)
          elseif depth == 1 then
            put(bev, pxX, pxY, (sy > 0 or sx > 0) and cHi or cMid)
          else
            put(bev, pxX, pxY, cLo)
          end
        end
        paintBracketPx(hx, hy, d, t)
        paintBracketPx(vx, vy, d, t)
      end
    end
  end
end

local function drawPixelSparkle(img, cx, cy, cCore, cArm)
  put(img, cx, cy, cCore)
  put(img, cx - 1, cy, cArm); put(img, cx + 1, cy, cArm)
  put(img, cx, cy - 1, cArm); put(img, cx, cy + 1, cArm)
end

local function buildNineSlice(name, w, h, cx, cy, cw, ch, builder)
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

  builder(imgShd, imgFill, imgBev, imgBrd, w, h)

  spr:newCel(lShadow, 1, imgShd)
  spr:newCel(lFill,   1, imgFill)
  spr:newCel(lBevel,  1, imgBev)
  spr:newCel(lBorder, 1, imgBrd)

  local sl = spr:newSlice(Rectangle(0, 0, w, h))
  sl.name = "NineSlice"
  sl.center = Rectangle(cx, cy, cw, ch)
  sl.color = col("#FFCA47", 255)

  spr:saveAs(UI_ASE_DIR .. name .. ".aseprite")
  spr:saveCopyAs(PNG_OUT_DIR .. name .. ".png")
  spr:close()
  print(string.format("Built 9-Slice %-26s [%3dx%-3d] center=(%2d,%2d,%2d,%2d)", name, w, h, cx, cy, cw, ch))
end

local function buildIcon(name, w, h, builder)
  local spr = Sprite(w, h, ColorMode.RGB)
  spr:setPalette(comicPal)

  local lAura   = spr.layers[1]; lAura.name   = "01_DropShadow"
  local lBody   = spr:newLayer(); lBody.name  = "02_FillAndDither"
  local lDetail = spr:newLayer(); lDetail.name = "03_BevelAndDetails"
  local lOut    = spr:newLayer(); lOut.name   = "04_PixelBorder"

  local imgShd  = Image(w, h, ColorMode.RGB); imgShd:clear(0)
  local imgBody = Image(w, h, ColorMode.RGB); imgBody:clear(0)
  local imgDet  = Image(w, h, ColorMode.RGB); imgDet:clear(0)
  local imgOut  = Image(w, h, ColorMode.RGB); imgOut:clear(0)

  builder(imgShd, imgBody, imgDet, imgOut, w, h)

  spr:newCel(lAura,   1, imgShd)
  spr:newCel(lBody,   1, imgBody)
  spr:newCel(lDetail, 1, imgDet)
  spr:newCel(lOut,    1, imgOut)

  spr:saveAs(ICO_ASE_DIR .. name .. ".aseprite")
  spr:saveCopyAs(PNG_OUT_DIR .. name .. ".png")
  spr:close()
  print(string.format("Built Icon    %-26s [%3dx%-3d]", name, w, h))
end

-- Auto 1px 4-connected #000000 silhouette outline helper for icons
local function addAutoOutline(bodyImg, detImg, outImg)
  local w, h = bodyImg.width, bodyImg.height
  local black = px("#000000")
  local function filled(x, y)
    if x < 0 or x >= w or y < 0 or y >= h then return false end
    return app.pixelColor.rgbaA(bodyImg:getPixel(x, y)) > 0 or app.pixelColor.rgbaA(detImg:getPixel(x, y)) > 0
  end
  for y = 0, h - 1 do
    for x = 0, w - 1 do
      if not filled(x, y) and app.pixelColor.rgbaA(outImg:getPixel(x, y)) == 0 then
        if filled(x - 1, y) or filled(x + 1, y) or filled(x, y - 1) or filled(x, y + 1) then
          put(outImg, x, y, black)
        end
      end
    end
  end
end

-- Palette shortcuts
local C_BLK       = px("#000000")
local C_WHT       = px("#FFFFFF")
local C_NAVY0     = px("#0B0E1A")
local C_NAVY1     = px("#161B2E")
local C_NAVY2     = px("#222B45")
local C_NAVY3     = px("#344269")
local C_STEEL1    = px("#5A78A8")
local C_STEEL2    = px("#8AB4E8")

local C_PAPER_D   = px("#B8AA8E")
local C_PAPER_M   = px("#E2D9C2")
local C_PAPER_L   = px("#F5EFE0")
local C_PAPER_HI  = px("#FFFDF7")

local C_BRASS_D   = px("#7C4308")
local C_BRASS_M   = px("#D97706")
local C_BRASS_L   = px("#FFCA47")
local C_BRASS_HI  = px("#FFF3B0")

local C_CYAN_D    = px("#164E63")
local C_CYAN_M    = px("#22B8CF")
local C_CYAN_HI   = px("#99E9F2")

local C_GRN_D     = px("#14532D")
local C_GRN_M     = px("#38B764")
local C_GRN_HI    = px("#A7F070")

local C_ORG_D     = px("#7C2D12")
local C_ORG_M     = px("#F76707")
local C_ORG_HI    = px("#FFC078")

local C_RED_DD    = px("#450B16")
local C_RED_D     = px("#8A1428")
local C_RED_M     = px("#C91F37")
local C_RED_HI    = px("#FF3B5C")
local C_PINK      = px("#FF8FA3")

local C_PLUM0     = px("#14071F")
local C_PLUM1     = px("#241034")
local C_PLUM2     = px("#3B1533")
local C_VIO_D     = px("#5E189C")
local C_VIO_M     = px("#9B5DE5")
local C_VIO_HI    = px("#C77DFF")

local C_SLATE_D   = px("#475569")
local C_SLATE_M   = px("#8B9BB4")
local C_SLATE_L   = px("#CBD5E1")

local C_OCEAN_D   = px("#183153")
local C_OCEAN_M   = px("#2E6A96")
local C_OCEAN_HI  = px("#48A9E6")

local C_COFFEE_D  = px("#4A2C1D")
local C_COFFEE_M  = px("#8C5A3C")
local C_COFFEE_L  = px("#D9A773")
local C_CORAL     = px("#FF7F50")
local C_MINT      = px("#5EEAD4")

-- ============================================================================
-- 3. GROUP A: Major Dialog Frames, HUD Islands, Clock, Modal Banners, Dark Vignette
-- ============================================================================

-- (1) T_UI_DialogFrame (96x96, center 20,20,56,56 -> margin 0.2083, 2x = 40px crisp corners)
buildNineSlice("T_UI_DialogFrame", 96, 96, 20, 20, 56, 56, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 92, 92, 4, 3, 3, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 92, 92, 4, 2, 2, C_NAVY1, C_STEEL1, C_NAVY0, C_BLK)

  -- Inner recessed industrial framing [5..87, 5..87]
  hline(bev, 6, 86, 4, C_NAVY2)
  vline(bev, 4, 6, 86, C_NAVY2)
  hline(bev, 6, 86, 5, C_NAVY0)
  vline(bev, 5, 6, 86, C_NAVY0)
  hline(bev, 6, 86, 87, C_NAVY3)
  vline(bev, 87, 6, 86, C_NAVY3)
  hline(bev, 6, 86, 88, C_NAVY0)
  vline(bev, 88, 6, 86, C_NAVY0)

  -- Subtle steel specular strips along top & left bevel
  hline(bev, 14, 78, 2, C_STEEL2)
  vline(bev, 2, 14, 78, C_STEEL2)

  -- Gentle top & bottom horizontal terminal scanline grooves (uniform across center!)
  hline(fill, 6, 86, 7,  C_NAVY2)
  hline(fill, 6, 86, 9,  C_NAVY0)
  hline(fill, 6, 86, 83, C_NAVY0)
  hline(fill, 6, 86, 85, C_NAVY2)

  -- Subtle corner halftone vignette strictly inside the 4 unstretched 20x20 corners
  for _, cy0 in ipairs({ 6, 78 }) do
    for y = cy0, cy0 + 8 do
      for x = 6, 18 do
        if bayer(x, y) < 0.25 then put(fill, x, y, C_NAVY0) end
      end
      for x = 74, 86 do
        if bayer(x, y) < 0.25 then put(fill, x, y, C_NAVY0) end
      end
    end
  end

  -- Signature Vintage Brass Corner Brackets (strictly inside 20x20 corners!)
  drawCornerBracket(bev, brd, 2, 2, 90, 90, 14, 4, C_BRASS_HI, C_BRASS_L, C_BRASS_M, C_BRASS_D)

  -- 4 Corner Brass Rivets nestled cleanly inside corners
  drawRivet3x3(bev, 8,  8,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawRivet3x3(bev, 81, 8,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawRivet3x3(bev, 8,  81, C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawRivet3x3(bev, 81, 81, C_BRASS_HI, C_BRASS_L, C_NAVY0)
end)

-- (2) T_UI_DialogFrame_Drop (96x96, center 20,20,56,56) - Glowing Gold Drag-Drop Target!
buildNineSlice("T_UI_DialogFrame_Drop", 96, 96, 20, 20, 56, 56, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 92, 92, 4, 3, 3, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 92, 92, 4, 2, 3, C_NAVY2, C_BRASS_L, C_BRASS_M, C_BLK)

  -- Blazing brass specular outer top-left highlight
  hline(bev, 6, 86, 2, C_BRASS_HI)
  vline(bev, 2, 6, 86, C_BRASS_HI)

  -- Inner dark groove + bright gold dashed target guideline along center edges
  hline(bev, 6, 86, 5, C_NAVY0)
  vline(bev, 5, 6, 86, C_NAVY0)
  hline(bev, 6, 86, 87, C_NAVY0)
  vline(bev, 87, 6, 86, C_NAVY0)

  for x = 20, 75 do
    if (x % 6) < 4 then
      put(bev, x, 7,  C_BRASS_L)
      put(bev, x, 85, C_BRASS_L)
    end
  end
  for y = 20, 75 do
    if (y % 6) < 4 then
      put(bev, 7,  y, C_BRASS_L)
      put(bev, 85, y, C_BRASS_L)
    end
  end

  -- Bold Brass Corner Brackets + 4 inward-pointing golden corner arrowheads (inside 20x20!)
  drawCornerBracket(bev, brd, 2, 2, 90, 90, 15, 4, C_BRASS_HI, C_BRASS_L, C_BRASS_M, C_BRASS_D)
  local function drawInArrow(ax, ay, sx, sy)
    for i = 0, 4 do
      put(bev, ax + sx * i, ay + sy * i, i == 4 and C_BRASS_HI or C_BRASS_L)
      put(bev, ax + sx * (i + 1), ay + sy * i, C_BRASS_M)
    end
    -- arrowhead tip
    local tx, ty = ax + sx * 5, ay + sy * 5
    put(bev, tx, ty, C_BRASS_HI)
    put(bev, tx - sx, ty, C_BRASS_L); put(bev, tx - sx * 2, ty, C_BRASS_L)
    put(bev, tx, ty - sy, C_BRASS_L); put(bev, tx, ty - sy * 2, C_BRASS_L)
  end
  drawInArrow(8,  8,   1,  1)
  drawInArrow(84, 8,  -1,  1)
  drawInArrow(8,  84,  1, -1)
  drawInArrow(84, 84, -1, -1)
end)

-- (3) T_UI_DialogFrame_Dark (96x96, center 20,20,56,56) - 2nd-Stage Interrogation / Drama Frame
buildNineSlice("T_UI_DialogFrame_Dark", 96, 96, 20, 20, 56, 56, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 92, 92, 4, 3, 3, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 92, 92, 4, 2, 2, C_PLUM0, C_RED_HI, C_RED_D, C_BLK)

  -- Subtle inner dark violet bevel and crimson hairline scanlines
  hline(bev, 6, 86, 4, C_PLUM2)
  vline(bev, 4, 6, 86, C_PLUM2)
  hline(bev, 6, 86, 5, C_BLK)
  vline(bev, 5, 6, 86, C_BLK)
  hline(bev, 6, 86, 87, C_RED_DD)
  vline(bev, 87, 6, 86, C_RED_DD)
  hline(fill, 6, 86, 7,  C_PLUM1)
  hline(fill, 6, 86, 85, C_PLUM1)

  -- Halftone crimson-violet shadows strictly inside 20x20 corners
  for _, cy0 in ipairs({ 6, 78 }) do
    for y = cy0, cy0 + 8 do
      for x = 6, 18 do
        if bayer(x, y) < 0.35 then put(fill, x, y, C_PLUM2) end
      end
      for x = 74, 86 do
        if bayer(x, y) < 0.35 then put(fill, x, y, C_PLUM2) end
      end
    end
  end

  -- Crimson & Brass-Warn Corner Brackets + Glowing Red Corner LEDs
  drawCornerBracket(bev, brd, 2, 2, 90, 90, 14, 4, C_PINK, C_RED_HI, C_RED_M, C_RED_DD)
  drawRivet3x3(bev, 8,  8,  C_BRASS_HI, C_RED_HI, C_RED_DD)
  drawRivet3x3(bev, 81, 8,  C_BRASS_HI, C_RED_HI, C_RED_DD)
  drawRivet3x3(bev, 8,  81, C_BRASS_HI, C_RED_HI, C_RED_DD)
  drawRivet3x3(bev, 81, 81, C_BRASS_HI, C_RED_HI, C_RED_DD)
end)

-- (4) T_UI_HUDStripTop (64x48, center 14,12,36,24) - Floating Top Island Plaque
buildNineSlice("T_UI_HUDStripTop", 64, 48, 14, 12, 36, 24, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 61, 45, 3, 2, 2, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 61, 45, 3, 2, 2, C_NAVY1, C_STEEL1, C_NAVY0, C_BLK)
  hline(bev, 6, 55, 2, C_STEEL2)
  hline(bev, 5, 56, 4, C_NAVY2)
  hline(bev, 5, 56, 41, C_NAVY0)
  -- Subtle brass accent corner caps (strictly inside 14x12 corners)
  hline(bev, 4, 9, 2, C_BRASS_L); vline(bev, 2, 4, 8, C_BRASS_L)
  hline(bev, 52, 57, 2, C_BRASS_M); vline(bev, 59, 4, 8, C_BRASS_M)
  drawBolt2x2(bev, 5,  5,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 55, 5,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 5,  39, C_STEEL2,   C_STEEL1,  C_NAVY0)
  drawBolt2x2(bev, 55, 39, C_STEEL2,   C_STEEL1,  C_NAVY0)
end)

-- (5) T_UI_ClockHousing (96x48, center 18,12,60,24) - Vintage Office Punch-Clock Housing
buildNineSlice("T_UI_ClockHousing", 96, 48, 18, 12, 60, 24, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 93, 45, 3, 2, 2, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 45, 3, 2, 2, C_NAVY2, C_STEEL2, C_NAVY0, C_BLK)

  -- Recessed dark LCD digital screen face [7..86, 6..39]
  fillRect(fill, 7, 6, 86, 39, C_NAVY0)
  hline(bev, 6, 87, 5, C_BLK)
  vline(bev, 6, 5, 40, C_BLK)
  hline(bev, 7, 87, 40, C_STEEL1)
  vline(bev, 87, 6, 40, C_STEEL1)
  -- Subtle top LCD glass glint bar
  hline(fill, 8, 85, 7, C_NAVY1)

  -- Vintage brass visor trim along top edge & side screws (inside left/right 18px)
  hline(bev, 10, 83, 2, C_BRASS_L)
  hline(bev, 14, 79, 3, C_BRASS_M)
  drawBolt2x2(bev, 3,  10, C_BRASS_HI, C_BRASS_L, C_BRASS_D)
  drawBolt2x2(bev, 89, 10, C_BRASS_HI, C_BRASS_L, C_BRASS_D)
  drawBolt2x2(bev, 3,  34, C_BRASS_HI, C_BRASS_L, C_BRASS_D)
  drawBolt2x2(bev, 89, 34, C_BRASS_HI, C_BRASS_L, C_BRASS_D)
end)

-- (6) T_UI_ModalHeader (96x32, center 18,8,60,16) - Corporate Brass Notice Banner
buildNineSlice("T_UI_ModalHeader", 96, 32, 18, 8, 60, 16, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 93, 29, 2, 2, 2, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 29, 2, 2, 2, C_NAVY2, C_BRASS_L, C_BRASS_D, C_BLK)
  -- Rich brass-gold trim strips top and bottom
  hline(bev, 4, 89, 2, C_BRASS_HI)
  hline(bev, 4, 89, 3, C_BRASS_L)
  hline(bev, 4, 89, 26, C_BRASS_M)
  hline(bev, 4, 89, 27, C_BRASS_D)
  -- Decorative corner pinstripes inside 18px margins
  for _, x in ipairs({ 6, 8, 10, 83, 85, 87 }) do
    vline(bev, x, 7, 22, C_BRASS_M)
    put(bev, x, 7, C_BRASS_HI)
  end
  drawBolt2x2(bev, 13, 14, C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 79, 14, C_BRASS_HI, C_BRASS_L, C_NAVY0)
end)

-- (7) T_UI_ModalHeader_Danger (96x32, center 18,8,60,16) - Crimson Warning / Dismissal Banner
buildNineSlice("T_UI_ModalHeader_Danger", 96, 32, 18, 8, 60, 16, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 93, 29, 2, 2, 2, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 29, 2, 2, 2, C_RED_DD, C_RED_HI, C_RED_D, C_BLK)
  hline(bev, 4, 89, 2, C_PINK)
  hline(bev, 4, 89, 3, C_RED_HI)
  hline(bev, 4, 89, 26, C_RED_M)
  -- Diagonal hazard stripes strictly inside left/right 16px corners
  for y = 5, 24 do
    for x = 4, 15 do
      if ((x + y) % 6) < 3 then put(bev, x, y, C_BRASS_L) else put(bev, x, y, C_RED_M) end
    end
    for x = 78, 89 do
      if ((x - y) % 6 + 6) % 6 < 3 then put(bev, x, y, C_BRASS_L) else put(bev, x, y, C_RED_M) end
    end
  end
end)

-- (8) T_UI_DarkVignetteCorner (64x64, center 24,24,16,16 -> margin 0.375) - Transparent center, dramatic corners!
buildNineSlice("T_UI_DarkVignetteCorner", 64, 64, 24, 24, 16, 16, function(shd, fill, bev, brd)
  -- Crisp 1px black + 2px crimson comic edge frame all around (center stays 100% alpha=0!)
  for x = 0, 63 do
    put(brd, x, 0, C_BLK); put(brd, x, 63, C_BLK)
    put(bev, x, 1, C_RED_HI); put(bev, x, 2, C_RED_D)
    put(bev, x, 62, C_RED_HI); put(bev, x, 61, C_RED_D)
  end
  for y = 0, 63 do
    put(brd, 0, y, C_BLK); put(brd, 63, y, C_BLK)
    put(bev, 1, y, C_RED_HI); put(bev, 2, y, C_RED_D)
    put(bev, 62, y, C_RED_HI); put(bev, 61, y, C_RED_D)
  end

  -- Sparse comic Bayer halftone crimson dark vignette strictly inside the 4 24x24 corners
  local corners = { {0, 0, 1, 1}, {63, 0, -1, 1}, {0, 63, 1, -1}, {63, 63, -1, -1} }
  for _, cr in ipairs(corners) do
    local ox, oy, sx, sy = cr[1], cr[2], cr[3], cr[4]
    for dy = 3, 22 do
      for dx = 3, 22 do
        local dist = math.sqrt(dx * dx + dy * dy)
        if dist < 21 then
          local t = 1.0 - (dist / 21.0)
          local pxX, pxY = ox + sx * dx, oy + sy * dy
          if t * 0.65 > bayer(pxX, pxY) then
            put(fill, pxX, pxY, dist < 11 and C_RED_DD or C_PLUM0)
          end
        end
      end
    end
    -- Bold angular crimson + brass viewfinder corner brackets
    for d = 3, 16 do
      put(bev, ox + sx * d, oy + sy * 3, C_RED_HI)
      put(bev, ox + sx * d, oy + sy * 4, d < 8 and C_BRASS_L or C_RED_M)
      put(brd, ox + sx * d, oy + sy * 5, C_BLK)
      put(bev, ox + sx * 3, oy + sy * d, C_RED_HI)
      put(bev, ox + sx * 4, oy + sy * d, d < 8 and C_BRASS_L or C_RED_M)
      put(brd, ox + sx * 5, oy + sy * d, C_BLK)
    end
  end
end)

-- ============================================================================
-- 4. GROUP B: Hand Cards (Front/Back + Hover), Speech Bubbles, Portrait Boxes
-- ============================================================================

-- Helper for Retro Stationery Card Front (80x104, center 16,18,48,68)
-- Upgraded V2.1: Layered navy-steel outer casing + tactile cream stationery sheet + brass pins + clean header margin
local function drawCardFrontBase(shd, fill, bev, brd, isHover)
  drawHardShadow(shd, 0, 0, 76, 100, 3, 3, 3, C_BLK)
  local casingTL = isHover and C_BRASS_HI or C_STEEL2
  local casingBR = isHover and C_BRASS_M  or C_NAVY1
  local casingFill = isHover and C_BRASS_L or C_NAVY2

  -- Outer dark-steel (or glowing brass on hover) protective card casing
  drawChamferBox(fill, bev, brd, 0, 0, 76, 100, 3, 2, 1, casingFill, casingTL, casingBR, C_BLK)

  -- Inner warm cream stationery card body [4..72, 17..96] with crisp hollow 1px ink outline & paper bevel
  hline(brd, 3, 73, 16, C_BLK)
  hline(brd, 3, 73, 97, C_BLK)
  vline(brd, 3, 16, 97, C_BLK)
  vline(brd, 73, 16, 97, C_BLK)
  fillRect(fill, 4, 17, 72, 96, C_PAPER_L)
  -- Paper top-left bright highlight & bottom-right parchment thickness bevel
  hline(bev, 4, 72, 17, C_PAPER_HI)
  vline(bev, 4, 17, 95, C_PAPER_HI)
  hline(bev, 4, 72, 95, C_PAPER_M)
  hline(bev, 4, 72, 96, C_PAPER_D)
  vline(bev, 72, 18, 96, C_PAPER_M)

  -- Delicate stationery inner rule frame strictly hugging borders (clean, airy, tactile!)
  hline(fill, 6, 70, 92, C_PAPER_M)
  for x = 6, 14, 2 do put(fill, x, 93, C_PAPER_D) end
  for x = 62, 70, 2 do put(fill, x, 93, C_PAPER_D) end

  -- Subtle warm halftone depth strictly inside bottom corners (unstretched margins)
  for y = 90, 94 do
    for x = 5, 13 do
      if bayer(x, y) < 0.25 then put(fill, x, y, C_PAPER_M) end
    end
    for x = 63, 71 do
      if bayer(x, y) < 0.25 then put(fill, x, y, C_PAPER_M) end
    end
  end

  -- TOP DARK-NAVY CORPORATE IM / WORK-ORDER TITLE BAND [3..73, 3..15]
  fillRect(fill, 3, 3, 73, 15, C_NAVY1)
  hline(bev, 4, 72, 3,  isHover and C_BRASS_HI or C_STEEL2)
  hline(bev, 3, 73, 4,  isHover and C_BRASS_L  or C_NAVY3)
  hline(bev, 3, 73, 15, C_NAVY0)
  hline(brd, 2, 74, 16, C_BLK)

  -- Compact left brass index tab strictly at x=5..6 (2x = x=10..13px, cleanly left of title text!)
  fillRect(bev, 5, 6, 6, 12, C_BRASS_L)
  put(bev, 5, 6, C_BRASS_HI)
  put(bev, 6, 12, C_BRASS_M)

  -- Right 3 crisp retro OS window status dots strictly inside right 16px corner (x=63..71)
  fillRect(bev, 63, 8, 64, 9, C_CORAL)
  fillRect(bev, 66, 8, 67, 9, C_BRASS_L)
  fillRect(bev, 69, 8, 70, 9, C_GRN_M)

  -- Tactile corner brass micro-rivets on card casing (strictly inside unstretched corners)
  put(bev, 5,  95, C_BRASS_M); put(bev, 5,  94, C_BRASS_HI)
  put(bev, 71, 95, C_BRASS_M); put(bev, 71, 94, C_BRASS_HI)

  if isHover then
    -- Blazing golden outer highlight ring inside 2px black border
    for y = 2, 98 do
      for x = 2, 74 do
        if insideChamfer(x, y, 2, 2, 74, 98, 2) then
          local dx = math.min(x - 2, 74 - x)
          local dy = math.min(y - 2, 98 - y)
          if dx == 0 or dy == 0 or (dx + dy) == 2 then
            put(bev, x, y, C_BRASS_HI)
          elseif dx == 1 or dy == 1 then
            put(bev, x, y, C_BRASS_L)
          end
        end
      end
    end
    drawPixelSparkle(bev, 10, 7,  C_WHT, C_BRASS_HI)
    drawPixelSparkle(bev, 67, 93, C_WHT, C_BRASS_HI)
  end
end

-- (9) T_UI_CardFront & (10) T_UI_CardFront_Hover (80x104, center 16,18,48,68)
buildNineSlice("T_UI_CardFront",       80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardFrontBase(s,f,v,b,false) end)
buildNineSlice("T_UI_CardFront_Hover", 80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardFrontBase(s,f,v,b,true)  end)

-- Helper for Dark Villain Dossier Card Back (80x104, center 16,18,48,68)
local function drawCardBackBase(shd, fill, bev, brd, isHover)
  drawHardShadow(shd, 0, 0, 76, 100, 3, 3, 3, C_BLK)
  local tlBev = isHover and C_BRASS_L or C_RED_HI
  local brBev = isHover and C_RED_HI or C_RED_D
  drawChamferBox(fill, bev, brd, 0, 0, 76, 100, 3, 2, 2, C_PLUM1, tlBev, brBev, C_BLK)

  if isHover then
    for y = 2, 98 do
      for x = 2, 74 do
        if insideChamfer(x, y, 2, 2, 74, 98, 2) then
          local dx = math.min(x - 2, 74 - x)
          local dy = math.min(y - 2, 98 - y)
          if dx < 2 or dy < 2 or (dx + dy) <= 2 then
            put(bev, x, y, (dx == 0 or dy == 0) and C_BRASS_HI or C_RED_HI)
          end
        end
      end
    end
  end

  -- TOP DARK-CRIMSON CONFIDENTIAL HEADER BAND (cleanly separated from card body!)
  local xL = isHover and 4 or 2
  local xR = isHover and 72 or 74
  local yTop = isHover and 4 or 2
  fillRect(fill, xL, yTop, xR, 15, C_RED_DD)
  hline(bev, xL + 1, xR - 1, yTop,     isHover and C_BRASS_HI or C_RED_HI)
  hline(bev, xL,     xR,     yTop + 1, C_RED_D)
  hline(brd, 2, 74, 16, C_BLK)
  hline(bev, xL, xR, 17, isHover and C_BRASS_L or C_RED_M)

  -- Left crimson-gold alert bar & Right 3 warning status dots
  fillRect(bev, 5, 6, 6, 13, C_RED_HI)
  put(bev, 5, 6, C_BRASS_L)
  fillRect(bev, 64, 8, 65, 9, C_RED_HI)
  fillRect(bev, 67, 8, 68, 9, C_BRASS_L)
  fillRect(bev, 70, 8, 71, 9, C_RED_HI)

  -- Restrained dark halftone strictly hugging the inner 3px edge (zero text clutter!)
  for y = 18, 96 do
    for x = 4, 72 do
      local nearEdge = (y <= 21 or y >= 93 or x <= 6 or x >= 70)
      if nearEdge and bayer(x, y) < 0.30 then
        put(fill, x, y, C_PLUM0)
      end
    end
  end

  -- Sharp compact crimson corner fangs strictly inside bottom corners (y=92..96)
  for d = 0, 4 do
    put(bev, 4 + d,  96, C_RED_HI); put(bev, 4,  96 - d, C_RED_HI)
    put(bev, 72 - d, 96, C_RED_HI); put(bev, 72, 96 - d, C_RED_HI)
  end

  if isHover then
    drawPixelSparkle(bev, 11, 7,  C_WHT, C_BRASS_HI)
    drawPixelSparkle(bev, 68, 94, C_WHT, C_BRASS_HI)
  end
end

-- (11) T_UI_CardBack & (12) T_UI_CardBack_Hover (80x104, center 16,18,48,68)
buildNineSlice("T_UI_CardBack",       80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardBackBase(s,f,v,b,false) end)
buildNineSlice("T_UI_CardBack_Hover", 80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardBackBase(s,f,v,b,true)  end)

-- (13) T_UI_BubbleLight (64x64, center 14,12,36,36 -> bottom 16px holds crisp tail!)
-- Upgraded V2.1: Refined warm ivory ink border (#161B2E) + soft parchment inner shading
buildNineSlice("T_UI_BubbleLight", 64, 64, 14, 12, 36, 36, function(shd, fill, bev, brd)
  -- Main rounded bubble [0..63, 0..56] leaving y=57..63 for crisp diagonal tail!
  for y = 0, 56 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 56, 3) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 56 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 3 then
          put(brd, x, y, C_NAVY1)
        elseif dx == 1 or dy == 1 or (dx + dy) == 4 then
          put(brd, x, y, C_NAVY2)
        else
          put(fill, x, y, C_PAPER_HI)
          if y == 2 or x == 2 then
            put(bev, x, y, C_WHT)
          elseif y >= 53 or x == 61 or ((63 - x) + (56 - y) <= 6) then
            put(bev, x, y, C_PAPER_M)
          elseif y == 52 or x == 60 then
            put(bev, x, y, C_PAPER_L)
          end
        end
      end
    end
  end

  -- Clean speech tail at bottom-right (x=49..58, y=55..63, strictly inside right 14px & bottom 16px!)
  for x = 50, 54 do
    put(brd, x, 55, 0); put(brd, x, 56, 0)
    put(fill, x, 55, C_PAPER_HI); put(bev, x, 55, C_PAPER_M)
    put(fill, x, 56, C_PAPER_HI); put(bev, x, 56, C_PAPER_M)
  end
  for x = 51, 54 do put(fill, x, 57, C_PAPER_HI); put(bev, x, 57, C_PAPER_M) end
  for x = 52, 54 do put(fill, x, 58, C_PAPER_HI); put(bev, x, 58, C_PAPER_M) end
  for x = 53, 54 do put(fill, x, 59, C_PAPER_HI); put(bev, x, 59, C_PAPER_M) end
  put(fill, 54, 60, C_PAPER_HI); put(bev, 54, 60, C_PAPER_M)

  -- Crisp dark-navy comic tail outline
  local tailBrd = {
    {49,57},{50,57},{50,58},{51,58},{51,59},{52,59},{52,60},{53,60},{53,61},{54,61},
    {55,57},{56,57},{55,58},{56,58},{55,59},{56,59},{55,60},{56,60},{55,61},{56,61},
    {54,62},{55,62},{56,62},{55,63},{56,63},
  }
  for _, p in ipairs(tailBrd) do put(brd, p[1], p[2], C_NAVY1) end
end)

-- (14) T_UI_BubbleDark (64x64, center 14,12,36,36) - Villain Neon-Crimson Jagged Bubble
buildNineSlice("T_UI_BubbleDark", 64, 64, 14, 12, 36, 36, function(shd, fill, bev, brd)
  for y = 0, 56 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 56, 3) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 56 - y)
        if dx < 2 or dy < 2 or (dx + dy) <= 4 then
          put(brd, x, y, C_BLK)
        else
          put(fill, x, y, C_PLUM2)
          if y >= 52 then put(bev, x, y, C_PLUM0) end
          if dx == 2 or dy == 2 or (dx + dy) == 5 then
            put(brd, x, y, C_RED_HI)
          end
        end
      end
    end
  end

  -- Subtle corner crimson barbs strictly inside corners
  local barbs = {
    {4,3},{5,4},{3,6},{8,3},
    {59,3},{58,4},{60,6},{55,3},
    {4,53},{5,52},{3,50},{8,53},
    {59,53},{60,50},
  }
  for _, p in ipairs(barbs) do put(brd, p[1], p[2], C_RED_HI) end

  -- Open bottom-right tail channel
  for x = 50, 54 do
    put(brd, x, 54, 0); put(brd, x, 55, 0); put(brd, x, 56, 0)
    put(fill, x, 54, C_PLUM2); put(fill, x, 55, C_PLUM2); put(fill, x, 56, C_PLUM2)
  end
  for x = 51, 54 do put(fill, x, 57, C_PLUM2) end
  for x = 52, 54 do put(fill, x, 58, C_PLUM2) end
  for x = 53, 54 do put(fill, x, 59, C_PLUM2) end
  put(fill, 54, 60, C_PLUM2)

  -- Continuous 1px crimson inner rim into tail
  local innerRim = {
    {50,55},{51,56},{52,57},{53,58},{54,59},{54,60},
    {54,55},{54,56},{54,57},{54,58},
  }
  for _, p in ipairs(innerRim) do put(brd, p[1], p[2], C_RED_HI) end

  local tailBrd = {
    {49,56},{49,57},{50,57},{50,58},{51,58},{51,59},{52,59},{52,60},{53,60},{53,61},{54,61},
    {55,56},{56,56},{55,57},{56,57},{55,58},{56,58},{55,59},{56,59},{55,60},{56,60},{55,61},{56,61},
    {54,62},{55,62},{56,62},{55,63},{56,63},
  }
  for _, p in ipairs(tailBrd) do put(brd, p[1], p[2], C_BLK) end
end)

-- Helper for Upgraded 64x64 Mugshot Portrait Frames (center 12,12,40,40 -> margin 0.1875)
local function drawPortrait64Base(fill, bev, brd, cTop, cBot, cRim, cOuterBevel)
  for y = 0, 63 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 63, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 63 - y)
        if dx < 2 or dy < 2 or (dx + dy) <= 3 then
          put(brd, x, y, C_BLK)
        elseif dx == 2 or dy == 2 or (dx + dy) == 4 then
          put(bev, x, y, (x < 61 and y < 61) and cOuterBevel or C_NAVY0)
        elseif dx == 3 or dy == 3 then
          put(bev, x, y, (x <= 3 or y <= 3) and C_NAVY0 or cRim)
        else
          local t = (y - 4) / 55.0
          put(fill, x, y, dither2(cTop, cBot, t, x, y))
        end
      end
    end
  end
end

-- (15) T_UI_PortraitBox_Normal (64x64)
buildNineSlice("T_UI_PortraitBox_Normal", 64, 64, 12, 12, 40, 40, function(shd, fill, bev, brd)
  drawPortrait64Base(fill, bev, brd, C_OCEAN_D, C_OCEAN_M, C_STEEL2, C_BRASS_L)
  for x = 5, 58 do
    if (x % 2) == 0 then put(fill, x, 58, C_OCEAN_HI) end
    if (x % 4) == 1 then put(fill, x, 57, C_OCEAN_HI) end
  end
  -- Corner brass viewfinder ticks & tiny glass catchlight inside 12x12 corners
  local function tick(x, y, sx, sy)
    put(bev, x, y, C_BRASS_HI)
    put(bev, x + sx, y, C_BRASS_L); put(bev, x + sx * 2, y, C_STEEL2)
    put(bev, x, y + sy, C_BRASS_L); put(bev, x, y + sy * 2, C_STEEL2)
  end
  tick(5, 5, 1, 1); tick(58, 5, -1, 1); tick(5, 58, 1, -1); tick(58, 58, -1, -1)
  -- Subtle diagonal glass sheen strictly in top-left 10x10
  put(bev, 7, 10, C_CYAN_HI); put(bev, 8, 9, C_CYAN_HI); put(bev, 9, 8, C_CYAN_HI); put(bev, 10, 7, C_CYAN_HI)
end)

-- (16) T_UI_PortraitBox_Boss (64x64)
buildNineSlice("T_UI_PortraitBox_Boss", 64, 64, 12, 12, 40, 40, function(shd, fill, bev, brd)
  drawPortrait64Base(fill, bev, brd, C_RED_DD, C_RED_M, C_CORAL, C_BRASS_L)
  for x = 5, 58 do
    if (x % 2) == 0 then put(fill, x, 58, C_RED_HI) end
  end
  -- Comic speedlines strictly inside left/right 12px bands
  for _, y in ipairs({ 9, 16, 24, 32, 40, 48, 54 }) do
    hline(fill, 4, 10, y, C_RED_HI)
    hline(fill, 53, 59, y + 1, C_RED_HI)
  end
  for _, y in ipairs({ 12, 28, 44 }) do
    hline(fill, 4, 8, y, C_CORAL)
    hline(fill, 55, 59, y, C_CORAL)
  end
  -- Fiery diagonal corner impact ticks
  for i = 0, 4 do
    local c = (i == 0) and C_BRASS_HI or ((i <= 2) and C_BRASS_L or C_CORAL)
    put(bev, 5 + i,  5 + i,  c); put(bev, 6 + i,  5 + i,  C_RED_HI)
    put(bev, 58 - i, 5 + i,  c); put(bev, 57 - i, 5 + i,  C_RED_HI)
    put(bev, 5 + i,  58 - i, c); put(bev, 6 + i,  58 - i, C_RED_HI)
    put(bev, 58 - i, 58 - i, c); put(bev, 57 - i, 58 - i, C_RED_HI)
  end
end)

-- (17) T_UI_PortraitBox_Dark (64x64)
buildNineSlice("T_UI_PortraitBox_Dark", 64, 64, 12, 12, 40, 40, function(shd, fill, bev, brd)
  drawPortrait64Base(fill, bev, brd, C_PLUM0, C_VIO_D, C_VIO_HI, C_RED_HI)
  for x = 5, 58 do
    if (x % 2) == 0 then put(fill, x, 58, C_VIO_M) end
  end
  -- Glowing pink-crimson corner brackets strictly inside 12x12 corners
  local corners = { {5,5,1,1}, {58,5,-1,1}, {5,58,1,-1}, {58,58,-1,-1} }
  for _, cr in ipairs(corners) do
    local ox, oy, sx, sy = cr[1], cr[2], cr[3], cr[4]
    for d = 0, 4 do
      put(bev, ox + sx * d, oy, d == 0 and C_BRASS_HI or C_RED_HI)
      put(bev, ox, oy + sy * d, d == 0 and C_BRASS_HI or C_RED_HI)
    end
    put(bev, ox + sx * 2, oy + sy * 2, C_VIO_HI)
  end
end)

-- ============================================================================
-- 5. GROUP C: Punch-Ticket EndCard, PBT Keycaps, Lanyard Badges, Choice Buttons,
--    Confirm Button, Gauge Track, Beveled Chip Pill, Dashed Divider
-- ============================================================================

-- Helper for High-Visibility Notched Punch-Ticket End-Phase Action Card (80x104, center 16,18,48,68)
-- Upgraded V2.1: Bright Golden-Amber Slacking Pass (normal) & Luminous Emerald Clock-Out Pass (safe)
-- Pops boldly off the dark 3D office background with unmistakably interactive ticket presence!
local function drawPunchTicket(shd, fill, bev, brd, isSafe, isHover)
  drawHardShadow(shd, 0, 0, 76, 100, 3, 3, 3, C_BLK)

  local outerFrame = isSafe and (isHover and C_GRN_HI or C_GRN_M)    or (isHover and C_BRASS_HI or C_BRASS_L)
  local bevTL      = isSafe and (isHover and C_WHT    or C_GRN_HI)   or (isHover and C_WHT      or C_BRASS_HI)
  local bevBR      = isSafe and C_GRN_D                              or C_BRASS_D
  local hdrCol     = isSafe and C_GRN_M                              or C_ORG_M
  local hdrHi      = isSafe and C_GRN_HI                             or C_ORG_HI
  local ticketBody = isSafe and (isHover and C_PAPER_HI or C_MINT)   or (isHover and C_PAPER_HI or C_BRASS_HI)
  local ticketEdge = isSafe and C_GRN_HI                             or C_BRASS_L
  local stubCol    = isSafe and C_GRN_M                              or C_BRASS_L
  local stubDark   = isSafe and C_GRN_D                              or C_BRASS_M

  -- Bold outer metallic-amber / emerald ticket casing
  drawChamferBox(fill, bev, brd, 0, 0, 76, 100, 3, 2, 2, outerFrame, bevTL, bevBR, C_BLK)

  -- Top Ticket Header Ribbon (strictly inside y=2..15!)
  fillRect(fill, 2, 2, 74, 14, hdrCol)
  hline(bev, 4, 72, 2, hdrHi)
  hline(bev, 3, 73, 3, hdrHi)
  hline(bev, 3, 73, 14, isSafe and C_GRN_D or C_ORG_D)
  hline(brd, 2, 74, 15, C_BLK)

  -- Bright luminous inner punch-ticket face [5..71, 18..87] (HIGH CONTRAST vs dark office!)
  hline(brd, 4, 72, 17, C_BLK)
  hline(brd, 4, 72, 88, C_BLK)
  vline(brd, 4, 17, 88, C_BLK)
  vline(brd, 72, 17, 88, C_BLK)
  fillRect(fill, 5, 18, 71, 87, ticketBody)
  -- Inner warm highlight & crisp ticket bevel
  hline(bev, 5, 71, 18, C_WHT)
  vline(bev, 5, 18, 86, C_PAPER_HI)
  hline(bev, 5, 71, 86, ticketEdge)
  hline(bev, 5, 71, 87, stubDark)
  vline(bev, 71, 19, 87, ticketEdge)

  -- Subtle comic Bayer halftone glow along top/bottom edge of inner ticket (never obscures text!)
  for y = 19, 85 do
    for x = 6, 70 do
      local nearEdge = (y <= 22 or y >= 82 or x <= 8 or x >= 68)
      if nearEdge and bayer(x, y) < 0.35 then
        put(fill, x, y, ticketEdge)
      end
    end
  end

  -- Ticket side punch-notches on left/right at y=13..16 (strictly inside top 18px corners!)
  for y = 13, 16 do
    local inner = (y == 14 or y == 15) and 2 or 1
    for dx = 0, inner do
      put(fill, dx, y, 0); put(bev, dx, y, 0); put(brd, dx, y, 0); put(shd, dx, y, 0)
      put(fill, 76 - dx, y, 0); put(bev, 76 - dx, y, 0); put(brd, 76 - dx, y, 0)
    end
    put(brd, inner + 1, y, C_BLK); put(brd, inner + 2, y, C_BLK)
    put(brd, 76 - inner - 1, y, C_BLK); put(brd, 76 - inner - 2, y, C_BLK)
    put(shd, 77, y + 3, 0); put(shd, 78, y + 3, 0); put(shd, 79, y + 3, 0)
  end

  -- Bottom perforated tear-off stub band [4..72, 89..97] (strictly inside bottom 18px!)
  fillRect(fill, 4, 89, 72, 97, stubCol)
  hline(bev, 4, 72, 97, stubDark)
  -- Crisp dark tear perforation holes along y=90
  for x = 7, 69, 4 do
    put(brd, x, 90, C_BLK)
    put(brd, x + 1, 90, C_BLK)
    put(bev, x, 91, C_WHT)
  end
  -- Diagonal caution/ticket accents strictly inside bottom-left & bottom-right corners (x=6..14 & x=62..70)
  for y = 93, 96 do
    for x = 6, 13 do
      if ((x + y) % 4) < 2 then put(bev, x, y, stubDark) end
    end
    for x = 63, 70 do
      if ((x - y) % 4 + 4) % 4 < 2 then put(bev, x, y, stubDark) end
    end
  end

  -- Corner brass rivets inside top & bottom corners
  drawBolt2x2(bev, 6,  6,  C_WHT, C_BRASS_HI, C_BLK)
  drawBolt2x2(bev, 69, 6,  C_WHT, C_BRASS_HI, C_BLK)

  if isHover then
    drawPixelSparkle(bev, 10, 22, C_WHT, isSafe and C_GRN_HI or C_BRASS_L)
    drawPixelSparkle(bev, 66, 22, C_WHT, isSafe and C_GRN_HI or C_BRASS_L)
    drawPixelSparkle(bev, 10, 82, C_WHT, isSafe and C_GRN_HI or C_BRASS_L)
    drawPixelSparkle(bev, 66, 82, C_WHT, isSafe and C_GRN_HI or C_BRASS_L)
  end
end

-- (18) T_UI_EndCard & Hover / (19) T_UI_EndCardSafe & Hover
buildNineSlice("T_UI_EndCard",           80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,false,false) end)
buildNineSlice("T_UI_EndCard_Hover",     80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,false,true)  end)
buildNineSlice("T_UI_EndCardSafe",       80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,true, false) end)
buildNineSlice("T_UI_EndCardSafe_Hover", 80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,true, true)  end)

-- (20) T_UI_KeycapNormal (88x40, center 16,10,56,16 -> margin 0.1818, 0.25, 0.1818, 0.35)
buildNineSlice("T_UI_KeycapNormal", 88, 40, 16, 10, 56, 16, function(shd, fill, bev, brd)
  -- Sculpted vintage PBT keyboard outer body [0..87, 0..39]
  for y = 0, 39 do
    for x = 0, 87 do
      if insideChamfer(x, y, 0, 0, 87, 39, 3) then
        local dx = math.min(x, 87 - x)
        local dy = math.min(y, 39 - y)
        if dx < 2 or dy < 2 or (dx + dy) <= 4 then
          put(brd, x, y, C_BLK)
        elseif y >= 33 or x >= 81 then
          put(bev, x, y, C_PAPER_D)
        else
          put(bev, x, y, C_PAPER_M)
        end
      end
    end
  end
  -- Raised tactile warm-ivory keycap top plateau [6..81, 3..29]
  for y = 3, 29 do
    for x = 6, 81 do
      if insideChamfer(x, y, 6, 3, 81, 29, 2) then
        put(fill, x, y, C_PAPER_L)
        put(bev, x, y, 0)
        if y <= 4 or x == 6 then
          put(bev, x, y, C_PAPER_HI)
        elseif y == 29 or x == 81 then
          put(bev, x, y, C_PAPER_M)
        end
      end
    end
  end
  -- Crisp 3D sculpted corner slope creases
  for i = 0, 3 do
    put(bev, 6 - i, 30 + i, C_PAPER_HI)
    put(bev, 81 + i, 30 + i, C_SLATE_D)
  end
  put(bev, 3, 2, C_PAPER_HI); put(bev, 4, 3, C_PAPER_HI)
  put(bev, 84, 2, C_PAPER_D); put(bev, 83, 3, C_PAPER_D)

  -- Embedded cool-cyan mechanical keyboard LED pill on right margin (x=73..78, y=13..18)
  -- Hollow 1px dark housing on bev + glowing cyan-white LED center on top!
  fillRect(bev, 73, 13, 78, 18, C_NAVY0)
  fillRect(bev, 74, 14, 77, 17, C_CYAN_M)
  hline(bev, 74, 76, 14, C_CYAN_HI)
  put(bev, 74, 14, C_WHT)
end)

-- (21) T_UI_KeycapDark (88x40, center 16,10,56,16) - Depressed Turbo Crimson/Gold SHIFT Keycap!
buildNineSlice("T_UI_KeycapDark", 88, 40, 16, 10, 56, 16, function(shd, fill, bev, brd)
  for y = 0, 39 do
    for x = 0, 87 do
      if insideChamfer(x, y, 0, 0, 87, 39, 3) then
        local dx = math.min(x, 87 - x)
        local dy = math.min(y, 39 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 3 then
          put(brd, x, y, C_BLK)
        elseif dx == 1 or dy == 1 or (dx + dy) == 4 then
          put(brd, x, y, C_RED_HI) -- glowing crimson switch housing rim!
        elseif y <= 4 then
          put(bev, x, y, C_RED_DD) -- deep depressed top well shadow
        elseif y >= 35 or x >= 81 then
          put(bev, x, y, C_BRASS_D)
        else
          put(bev, x, y, C_BRASS_M)
        end
      end
    end
  end
  -- Physically depressed (+3px down) blazing gold keycap face [6..81, 6..32]
  for y = 6, 32 do
    for x = 6, 81 do
      if insideChamfer(x, y, 6, 6, 81, 32, 2) then
        put(fill, x, y, C_BRASS_L)
        put(bev, x, y, 0)
        if y == 6 or x == 6 then
          put(bev, x, y, C_BRASS_HI)
        elseif y == 32 or x == 81 then
          put(bev, x, y, C_BRASS_M)
        end
      end
    end
  end
  for i = 0, 3 do
    put(bev, 6 - i, 33 + i, C_BRASS_HI)
    put(bev, 81 + i, 33 + i, C_RED_DD)
  end
  -- Blazing crimson-white active LED bead (shifted +3px down to match cap!)
  fillRect(bev, 73, 16, 78, 21, C_RED_DD)
  fillRect(bev, 74, 17, 77, 20, C_RED_HI)
  hline(bev, 74, 76, 17, C_BRASS_HI)
  put(bev, 74, 17, C_WHT)
end)

-- (22) T_UI_BadgeNormal (64x48, center 14,12,36,24) - Employee Security ID Card
buildNineSlice("T_UI_BadgeNormal", 64, 48, 14, 12, 36, 24, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 61, 45, 2, 2, 2, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 61, 45, 2, 2, 2, C_NAVY1, C_STEEL1, C_NAVY0, C_BLK)
  -- Crisp top ID-card header stripe (uniform across center!)
  hline(bev, 4, 57, 2, C_STEEL2)
  hline(bev, 4, 57, 3, C_STEEL1)
  hline(fill, 4, 57, 4, C_NAVY2)
  -- Brass corner bolts
  drawBolt2x2(bev, 5,  5,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 55, 5,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 5,  39, C_STEEL2,   C_STEEL1,  C_NAVY0)
  drawBolt2x2(bev, 55, 39, C_STEEL2,   C_STEEL1,  C_NAVY0)
end)

-- (23) T_UI_BadgeTarget (64x48, center 14,12,36,24) - Blame-Targeted Warning ID Card
buildNineSlice("T_UI_BadgeTarget", 64, 48, 14, 12, 36, 24, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 61, 45, 2, 2, 2, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 61, 45, 2, 2, 2, C_RED_DD, C_BRASS_L, C_RED_HI, C_BLK)
  -- Alternating crimson & gold warning corners inside 14x12
  for i = 2, 11 do
    local c = (i % 2 == 0) and C_RED_HI or C_BRASS_L
    put(bev, i, 2, c); put(bev, i, 3, c); put(bev, 2, i, c); put(bev, 3, i, c)
    put(bev, 61 - i, 2, c); put(bev, 61 - i, 3, c); put(bev, 59, i, c); put(bev, 58, i, c)
    put(bev, i, 43, c); put(bev, i, 42, c); put(bev, 2, 45 - i, c); put(bev, 3, 45 - i, c)
    put(bev, 61 - i, 43, c); put(bev, 61 - i, 42, c); put(bev, 59, 45 - i, c); put(bev, 58, 45 - i, c)
  end
  -- Crisp inner red crosshair corners
  hline(bev, 6, 10, 6, C_RED_HI);   vline(bev, 6, 6, 10, C_RED_HI)
  hline(bev, 51, 55, 6, C_RED_HI);  vline(bev, 55, 6, 10, C_RED_HI)
  hline(bev, 6, 10, 39, C_RED_HI);  vline(bev, 6, 35, 39, C_RED_HI)
  hline(bev, 51, 55, 39, C_RED_HI); vline(bev, 55, 35, 39, C_RED_HI)
end)

-- (24) T_UI_ChoiceKeep (96x48, center 16,12,64,24) - 2nd-Stage Keep Attitude Steel Button
buildNineSlice("T_UI_ChoiceKeep", 96, 48, 16, 12, 64, 24, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 92, 44, 3, 3, 3, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 92, 44, 3, 2, 2, C_NAVY2, C_STEEL2, C_NAVY0, C_BLK)
  hline(bev, 5, 87, 2, C_CYAN_HI)
  hline(bev, 5, 87, 3, C_STEEL1)
  hline(fill, 4, 88, 40, C_NAVY1)
  hline(fill, 4, 88, 41, C_NAVY1)
  -- Left cyan accent rail & corner pins
  vline(bev, 5, 6, 38, C_CYAN_M)
  drawBolt2x2(bev, 86, 6,  C_CYAN_HI, C_STEEL1, C_NAVY0)
  drawBolt2x2(bev, 86, 37, C_STEEL2,  C_STEEL1, C_NAVY0)
end)

-- (25) T_UI_ChoiceShift (96x48, center 16,12,64,24) - 2nd-Stage SHIFT Instant Face-Change Button
buildNineSlice("T_UI_ChoiceShift", 96, 48, 16, 12, 64, 24, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 92, 44, 3, 3, 3, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 92, 44, 3, 2, 2, C_PLUM2, C_RED_HI, C_RED_DD, C_BLK)
  hline(bev, 5, 87, 2, C_BRASS_L)
  hline(bev, 5, 87, 3, C_RED_HI)
  hline(fill, 4, 88, 40, C_PLUM0)
  hline(fill, 4, 88, 41, C_PLUM0)
  -- Subtle corner halftone strictly inside left/right 15px corners
  for y = 5, 39 do
    for x = 5, 14 do if bayer(x, y) < 0.25 then put(fill, x, y, C_PLUM0) end end
    for x = 78, 87 do if bayer(x, y) < 0.25 then put(fill, x, y, C_PLUM0) end end
  end
  -- Blazing gold-crimson alert rail on left & corner fangs on right
  vline(bev, 5, 6, 38, C_BRASS_L)
  vline(bev, 6, 6, 38, C_RED_HI)
  drawBolt2x2(bev, 86, 6,  C_BRASS_HI, C_RED_HI, C_RED_DD)
  drawBolt2x2(bev, 86, 37, C_BRASS_HI, C_RED_HI, C_RED_DD)
end)

-- (26) T_UI_BtnConfirm (64x32, center 14,8,36,14) - Chunky 3D Raised Brass Confirm Button
buildNineSlice("T_UI_BtnConfirm", 64, 32, 14, 8, 36, 14, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 61, 29, 2, 2, 2, C_BLK)
  drawChamferBox(fill, bev, brd, 0, 0, 61, 29, 2, 2, 2, C_BRASS_L, C_BRASS_HI, C_BRASS_D, C_BLK)
  -- Thick 3D raised bottom button lip (y=24..27)
  fillRect(bev, 3, 24, 58, 25, C_BRASS_M)
  fillRect(bev, 3, 26, 58, 27, C_BRASS_D)
  hline(bev, 4, 57, 2, C_WHT)
  hline(bev, 4, 57, 3, C_BRASS_HI)
  -- Corner specular studs
  put(bev, 5,  6, C_WHT); put(bev, 56, 6, C_WHT)
end)

-- (27) T_UI_GaugeTrack (48x24, center 8,6,32,12) - Recessed Glass Meter Housing
buildNineSlice("T_UI_GaugeTrack", 48, 24, 8, 6, 32, 12, function(shd, fill, bev, brd)
  drawChamferBox(fill, bev, brd, 0, 0, 47, 23, 2, 2, 1, C_NAVY0, C_BLK, C_NAVY3, C_BLK)
  -- Subtle glass top inner shadow & bottom steel rim
  hline(bev, 3, 44, 2, C_BLK)
  hline(bev, 3, 44, 3, C_NAVY1)
  hline(bev, 3, 44, 21, C_STEEL1)
  put(bev, 3, 20, C_NAVY3); put(bev, 44, 20, C_NAVY3)
end)

-- (28) T_UI_ChipPill (32x20, center 8,6,16,8) - Neutral White Base Beveled Pixel Capsule (Tintable!)
buildNineSlice("T_UI_ChipPill", 32, 20, 8, 6, 16, 8, function(shd, fill, bev, brd)
  drawChamferBox(fill, bev, brd, 0, 0, 31, 19, 2, 1, 1, C_WHT, C_WHT, C_SLATE_L, C_BLK)
  -- Subtle 1px bottom bevel shade (tinted cleanly by Brush.TintColor)
  hline(bev, 3, 28, 17, C_SLATE_L)
  vline(bev, 29, 3, 17, C_SLATE_L)
end)

-- (29) T_UI_DividerDashed (64x6, center 12,1,40,4) - Ornate 9-Slice Brass Double-Rule Divider
buildNineSlice("T_UI_DividerDashed", 64, 6, 12, 1, 40, 4, function(shd, fill, bev, brd)
  -- Continuous stretchable double metallic rule across center [6..57]
  hline(bev, 6, 57, 1, C_STEEL1)
  hline(fill, 6, 57, 2, C_BRASS_M)
  hline(brd, 6, 57, 3, C_NAVY0)
  hline(bev, 12, 51, 2, C_BRASS_L)
  -- Ornate brass diamond end-caps strictly inside left/right 12px margins
  local function drawEndCap(cx)
    put(brd, cx, 0, C_BLK); put(brd, cx, 4, C_BLK)
    put(brd, cx - 2, 2, C_BLK); put(brd, cx + 2, 2, C_BLK)
    put(bev, cx, 1, C_BRASS_HI)
    put(bev, cx - 1, 2, C_BRASS_L); put(bev, cx, 2, C_WHT); put(bev, cx + 1, 2, C_BRASS_M)
    put(bev, cx, 3, C_BRASS_D)
  end
  drawEndCap(4)
  drawEndCap(59)
end)

-- ============================================================================
-- 6. GROUP D: Beveled LED Gauge Pips, Phase Dots, Mini Cast-Iron Blame Pots,
--    and 6 Functional Pixel Icons (Eliminating ALL ASCII Text Icons!)
-- ============================================================================

-- Helper for Beveled LED Gauge Pip (7x9 native -> 2x = 14x18 crisp!)
local function buildGaugePip(name, cDark, cMid, cHi, isEmpty)
  buildIcon(name, 7, 9, function(shd, body, det, out)
    -- 1px outer black frame [0..6, 0..8]
    for y = 0, 8 do
      for x = 0, 6 do
        if x == 0 or x == 6 or y == 0 or y == 8 then
          put(out, x, y, C_BLK)
        else
          put(body, x, y, cMid)
        end
      end
    end
    if isEmpty then
      hline(det, 1, 5, 1, cDark)
      vline(det, 1, 1, 7, cDark)
      put(det, 5, 7, cHi)
    else
      -- Top 1px bright specular + 1x1 white glint + bottom 2px shadow
      hline(det, 1, 5, 1, cHi)
      vline(det, 1, 1, 6, cHi)
      put(det, 2, 2, C_WHT)
      hline(det, 1, 5, 7, cDark)
      vline(det, 5, 2, 7, cDark)
    end
  end)
end

buildGaugePip("T_UI_Pip_Energy",    C_CYAN_D, C_CYAN_M, C_CYAN_HI, false)
buildGaugePip("T_UI_Pip_Blame",     C_ORG_D,  C_ORG_M,  C_ORG_HI,  false)
buildGaugePip("T_UI_Pip_BlameCrit", C_RED_D,  C_RED_HI, C_BRASS_HI, false)
buildGaugePip("T_UI_Pip_KPI",       C_GRN_D,  C_GRN_M,  C_GRN_HI,  false)
buildGaugePip("T_UI_Pip_Empty",     C_NAVY0,  C_NAVY1,  C_NAVY2,   true)

-- Phase LED Dots (8x6 native -> 2x = 16x12)
local function buildPhaseDot(name, cDark, cMid, cHi)
  buildIcon(name, 8, 6, function(shd, body, det, out)
    for y = 0, 5 do
      for x = 0, 7 do
        if x == 0 or x == 7 or y == 0 or y == 5 then
          put(out, x, y, C_BLK)
        else
          put(body, x, y, cMid)
        end
      end
    end
    hline(det, 1, 6, 1, cHi)
    put(det, 2, 2, C_WHT)
    hline(det, 1, 6, 4, cDark)
  end)
end

buildPhaseDot("T_UI_PhaseDot_Done", C_GRN_D,   C_GRN_M,   C_GRN_HI)
buildPhaseDot("T_UI_PhaseDot_Now",  C_BRASS_D, C_BRASS_L, C_BRASS_HI)
buildPhaseDot("T_UI_PhaseDot_Todo", C_NAVY0,   C_NAVY2,   C_NAVY3)

-- Mini Cast-Iron Blame Pots (16x16 native -> rendered 1x = 16x16 in Colleague Badges!)
local function buildMiniPot(name, mode)
  -- mode: "empty", "on", "warn"
  buildIcon(name, 16, 16, function(shd, body, det, out)
    local cBody  = (mode == "empty") and C_NAVY2 or ((mode == "warn") and C_RED_D or C_PLUM1)
    local cHi    = (mode == "empty") and C_NAVY3 or ((mode == "warn") and C_RED_HI or C_VIO_M)
    local cGlint = (mode == "empty") and C_NAVY3 or ((mode == "warn") and C_BRASS_HI or C_VIO_HI)
    local cDeep  = (mode == "empty") and C_NAVY0 or ((mode == "warn") and C_RED_DD or C_PLUM0)

    -- Rounded iron pot belly [3..12, 6..13]
    for y = 6, 13 do
      for x = 3, 12 do
        local dx = (x - 7.5) / 5.0
        local dy = (y - 9.5) / 4.2
        if dx * dx + dy * dy <= 1.05 then
          put(body, x, y, cBody)
        end
      end
    end
    -- Pot neck collar [6..9, 5]
    hline(body, 6, 9, 5, cHi)
    -- Two iconic cast-iron side ear handles!
    put(body, 1, 8, cHi); put(body, 2, 8, cBody); put(body, 1, 9, cBody); put(body, 2, 10, cDeep)
    put(body, 14, 8, cHi); put(body, 13, 8, cBody); put(body, 14, 9, cBody); put(body, 13, 10, cDeep)

    -- Specular sheen & bottom shade on belly
    put(det, 5, 7, cGlint); put(det, 6, 7, cHi); put(det, 5, 8, cHi)
    hline(det, 5, 10, 12, cDeep); hline(det, 6, 9, 13, cDeep)

    -- Fuse / Spark on top!
    if mode == "empty" then
      put(det, 7, 4, C_NAVY3); put(det, 8, 3, C_NAVY3)
    elseif mode == "on" then
      put(body, 7, 4, C_COFFEE_L); put(body, 8, 3, C_COFFEE_L); put(body, 9, 2, C_BRASS_L)
      put(det, 10, 2, C_VIO_HI)
    else -- "warn": roaring burning fuse & red-hot sparks!
      put(body, 7, 4, C_COFFEE_L); put(body, 8, 3, C_BRASS_L)
      put(det, 9, 2, C_ORG_M); put(det, 10, 1, C_RED_HI); put(det, 10, 2, C_BRASS_HI)
      put(det, 11, 2, C_ORG_M); put(det, 9, 1, C_BRASS_L); put(det, 11, 3, C_RED_HI)
      put(det, 8, 9, C_RED_HI); put(det, 9, 9, C_BRASS_L)
    end

    addAutoOutline(body, det, out)
  end)
end

buildMiniPot("T_UI_MiniPot_Empty", "empty")
buildMiniPot("T_UI_MiniPot_On",    "on")
buildMiniPot("T_UI_MiniPot_Warn",  "warn")

-- (30) T_Icon_Slacking (32x32 -> rendered 2x = 64x64 on EndCard!)
-- Steaming Office Boba / Coffee Slacking Cup with Straw, Pearls & Warm Steam!
buildIcon("T_Icon_Slacking", 32, 32, function(shd, body, det, out)
  -- Hard ground shadow under cup
  fillRect(shd, 9, 28, 22, 30, C_NAVY0)

  -- Diagonal coral-red boba straw [x=16..20, y=3..11]
  for i = 0, 8 do
    local sx = 18 + math.floor((8 - i) * 0.35)
    local sy = 3 + i
    put(body, sx, sy, C_CORAL)
    put(body, sx + 1, sy, C_RED_HI)
    put(det, sx, sy, (i % 2 == 0) and C_PINK or C_CORAL)
  end

  -- Cute rising warm pixel steam wisps on left (drawn AFTER auto-outline so they stay airy!)
  -- Domed plastic lid [8..23, 9..12]
  for y = 9, 12 do
    local inset = (y == 9) and 3 or ((y == 10) and 1 or 0)
    for x = 8 + inset, 23 - inset do
      put(body, x, y, C_PAPER_HI)
    end
  end
  hline(det, 9, 22, 12, C_STEEL2)
  hline(det, 11, 16, 10, C_WHT)

  -- Tapered transparent boba cup body [9..22 -> 11..20, y=13..27]
  for y = 13, 27 do
    local t = (y - 13) / 14.0
    local x0 = math.floor(9 + t * 2.2)
    local x1 = math.floor(22 - t * 2.2)
    for x = x0, x1 do
      if y <= 16 then
        put(body, x, y, C_PAPER_L)     -- milk foam layer
      elseif y <= 23 then
        put(body, x, y, C_COFFEE_L)    -- warm milk-tea layer
      else
        put(body, x, y, C_COFFEE_M)    -- caramelized brown-sugar base
      end
    end
    -- Left glossy glass highlight stripe & right shadow edge
    put(det, x0 + 1, y, C_PAPER_HI)
    put(det, x1,     y, C_COFFEE_D)
  end

  -- Office paper cup sleeve band [y=18..21] in deep navy with brass star!
  for y = 18, 21 do
    local t = (y - 13) / 14.0
    local x0 = math.floor(9 + t * 2.2)
    local x1 = math.floor(22 - t * 2.2)
    hline(body, x0, x1, y, C_NAVY2)
    put(det, x0, y, C_STEEL1)
    put(det, x1, y, C_NAVY0)
  end
  -- Tiny brass icon on cup sleeve
  put(det, 15, 19, C_BRASS_HI); put(det, 16, 19, C_BRASS_L)
  put(det, 15, 20, C_BRASS_L);  put(det, 16, 20, C_BRASS_M)

  -- Tapioca boba pearls nestled at bottom of cup!
  local pearls = { {12,25}, {15,26}, {18,25}, {14,24}, {17,24} }
  for _, p in ipairs(pearls) do
    fillRect(det, p[1], p[2], p[1] + 1, p[2] + 1, C_NAVY0)
    put(det, p[1], p[2], C_COFFEE_D)
  end

  addAutoOutline(body, det, out)

  -- Soft airy pixel sparkles & steam wisps added on detail layer without heavy black outline
  drawPixelSparkle(det, 9, 5, C_WHT, C_BRASS_HI)
  put(det, 13, 4, C_PAPER_HI); put(det, 12, 5, C_PAPER_L); put(det, 13, 6, C_PAPER_L)
end)

-- (31) T_Icon_ClockOut (32x32 -> rendered 2x = 64x64 on EndCardSafe!)
-- Glowing Emerald Double-Chevron Punch-Out Stamp + Sparkles!
buildIcon("T_Icon_ClockOut", 32, 32, function(shd, body, det, out)
  -- Two bold interlocking comic fast-forward / clock-out chevrons
  local function drawChevron(ox, cMain, cHi, cShade)
    for y = 7, 24 do
      local dist = math.abs(y - 15.5)
      local xStart = ox + math.floor(8 - dist)
      for dx = 0, 5 do
        local x = xStart + dx
        put(shd, x + 2, y + 2, C_NAVY0)
        put(body, x, y, cMain)
        if dx == 0 or y <= 9 then
          put(det, x, y, cHi)
        elseif dx == 5 or y >= 22 then
          put(det, x, y, cShade)
        end
      end
    end
  end
  drawChevron(4,  C_GRN_M,  C_GRN_HI,  C_GRN_D)
  drawChevron(14, C_GRN_HI, C_BRASS_HI, C_GRN_M)

  -- Sparkle stars around the clock-out chevrons
  drawPixelSparkle(det, 7,  6,  C_WHT, C_BRASS_HI)
  drawPixelSparkle(det, 26, 8,  C_WHT, C_GRN_HI)
  drawPixelSparkle(det, 25, 24, C_WHT, C_BRASS_L)

  addAutoOutline(body, det, out)
end)

-- (32) T_Icon_TargetCrosshair (16x16 -> Crisp Blame-Target Reticle!)
buildIcon("T_Icon_TargetCrosshair", 16, 16, function(shd, body, det, out)
  -- Circular crimson target ring (r = 5)
  for y = 1, 14 do
    for x = 1, 14 do
      local d = math.sqrt((x - 7.5)^2 + (y - 7.5)^2)
      if d >= 4.2 and d <= 5.8 then
        put(body, x, y, C_RED_HI)
      end
    end
  end
  -- Four brass crosshair spokes + center bullseye dot
  hline(det, 1, 4, 7, C_BRASS_L); hline(det, 1, 4, 8, C_BRASS_M)
  hline(det, 11, 14, 7, C_BRASS_L); hline(det, 11, 14, 8, C_BRASS_M)
  vline(det, 7, 1, 4, C_BRASS_L); vline(det, 8, 1, 4, C_BRASS_M)
  vline(det, 7, 11, 14, C_BRASS_L); vline(det, 8, 11, 14, C_BRASS_M)
  fillRect(det, 7, 7, 8, 8, C_BRASS_HI)
  addAutoOutline(body, det, out)
end)

-- (33) T_Icon_BoomWarn (16x16 -> Hazard Exclamation Triangle!)
buildIcon("T_Icon_BoomWarn", 16, 16, function(shd, body, det, out)
  for y = 2, 13 do
    local halfW = math.floor((y - 2) * 0.58)
    for x = 7 - halfW, 8 + halfW do
      put(body, x, y, (y <= 5) and C_BRASS_HI or C_BRASS_L)
      if y == 13 then put(det, x, y, C_ORG_M) end
    end
  end
  -- Bold dark exclamation mark inside triangle
  fillRect(det, 7, 5, 8, 9, C_RED_DD)
  fillRect(det, 7, 11, 8, 12, C_RED_DD)
  addAutoOutline(body, det, out)
end)

-- (34) T_Icon_ShiftArrow (16x16 -> Crisp Mechanical Keycap Up-Arrow Glyph!)
buildIcon("T_Icon_ShiftArrow", 16, 16, function(shd, body, det, out)
  -- Arrowhead [y=2..8]
  for y = 2, 8 do
    local hw = y - 2
    for x = 7 - hw, 8 + hw do
      put(body, x, y, C_NAVY1)
      if y == 3 or x == 7 - hw then put(det, x, y, C_STEEL1) end
    end
  end
  -- Stem [x=5..10, y=9..13]
  fillRect(body, 5, 9, 10, 13, C_NAVY1)
  vline(det, 5, 9, 13, C_STEEL1)
  hline(det, 5, 10, 13, C_NAVY0)
  addAutoOutline(body, det, out)
end)

-- (35) T_Icon_CursorDown (14x12 -> Rendered 2x = 28x24 Juicy Golden Hover Pointer!)
buildIcon("T_Icon_CursorDown", 14, 12, function(shd, body, det, out)
  -- Stem [x=5..8, y=1..4]
  fillRect(body, 5, 1, 8, 4, C_BRASS_L)
  hline(det, 5, 8, 1, C_BRASS_HI)
  -- Wide downward triangle head [y=5..10]
  for row = 0, 5 do
    local y = 5 + row
    local x0 = 1 + row
    local x1 = 12 - row
    for x = x0, x1 do
      put(body, x, y, (row <= 1) and C_BRASS_HI or C_BRASS_L)
      if x == x1 or row >= 4 then put(det, x, y, C_BRASS_M) end
    end
  end
  addAutoOutline(body, det, out)
end)

print("ALL_35_V2_UI_ASSETS_COMPLETE")
