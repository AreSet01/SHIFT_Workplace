-- ============================================================================
-- Shift Happens - GBA Ace Attorney / Kunio-kun 9-Slice Comic Pixel UI Kit
-- Generated via Aseprite CLI Lua 5.4 (UTF-8 without BOM)
-- ============================================================================

local PAL_DIR = "E:/SHIFT/ArtSource/Aseprite/Palette/"
local UI_ASE_DIR = "E:/SHIFT/ArtSource/Aseprite/UI/"
local PNG_OUT_DIR = "E:/SHIFT/Saved/Imports/PixelUI/"

app.fs.makeAllDirectories(PAL_DIR)
app.fs.makeAllDirectories(UI_ASE_DIR)
app.fs.makeAllDirectories(PNG_OUT_DIR)

local function parseHex(h)
  local s = h:gsub("#", "")
  local r = tonumber(s:sub(1, 2), 16)
  local g = tonumber(s:sub(3, 4), 16)
  local b = tonumber(s:sub(5, 6), 16)
  return r, g, b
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
-- 1. Unified 32-Color GBA Comic Neo-Brutalist Palette (shift_comic32)
-- ============================================================================
local PALETTE_HEX = {
  -- 00: Transparent
  { "#000000", 0 },
  -- 01: Pure Comic Ink
  { "#000000", 255 },
  -- 02..07: Deep Navy / Slate UI & Steel Highlights
  { "#0E1220", 255 },
  { "#1B2034", 255 },
  { "#2B334D", 255 },
  { "#495670", 255 },
  { "#536B9E", 255 },
  { "#6788B8", 255 },
  -- 08..11: Neutral Silver, Cool Metallic & Crisp Whites
  { "#64748B", 255 },
  { "#94A3B8", 255 },
  { "#DCE4F0", 255 },
  { "#FFFFFF", 255 },
  -- 12..14: GBA Mugshot Cyan-Blue & Sky Blue
  { "#1D3557", 255 },
  { "#3A7CA5", 255 },
  { "#41A6F6", 255 },
  -- 15..17: Emerald Ready Tones & Lime Glint
  { "#1F4E3D", 255 },
  { "#38B764", 255 },
  { "#A7F070", 255 },
  -- 18..20: Amber Gold & Comic Action Coral-Orange
  { "#D97706", 255 },
  { "#FFE066", 255 },
  { "#FF7F50", 255 },
  -- 21..24: Boss Rage Maroon, Crimson & Hazard Reds
  { "#4A0E17", 255 },
  { "#B81D24", 255 },
  { "#E43B44", 255 },
  { "#FF4D5E", 255 },
  -- 25..28: Toxic Dark-Shift Purples & Villain Plums
  { "#190B28", 255 },
  { "#241730", 255 },
  { "#3B1932", 255 },
  { "#5A189A", 255 },
  -- 29..31: Warm 3-Step GBA Comic Skin Tones
  { "#FFE2C6", 255 },
  { "#F0AD7E", 255 },
  { "#B86D4B", 255 },
}

local comicPal = Palette(#PALETTE_HEX)
for i, entry in ipairs(PALETTE_HEX) do
  comicPal:setColor(i - 1, col(entry[1], entry[2]))
end
comicPal:saveAs(PAL_DIR .. "shift_comic32.pal")
comicPal:saveAs(PAL_DIR .. "shift_comic32.aseprite")
print("Saved 32-color palette: shift_comic32.pal + shift_comic32.aseprite")

-- ============================================================================
-- 2. Pixel Drawing Primitives & Ordered Bayer 4x4 Halftone Helpers
-- ============================================================================
local B4 = {
  {  0,  8,  2, 10 },
  { 12,  4, 14,  6 },
  {  3, 11,  1,  9 },
  { 15,  7, 13,  5 },
}

local function bayerThreshold(x, y)
  return (B4[(y % 4) + 1][(x % 4) + 1] + 0.5) / 16.0
end

-- Seamless 2-color GBA Bayer 4x4 halftone gradient (zero mid-band seams!)
local function dither2(cTop, cBot, t, x, y)
  if t <= 0 then return cTop end
  if t >= 1 then return cBot end
  if t > bayerThreshold(x, y) then
    return cBot
  else
    return cTop
  end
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
              local isBottomOrRight = (dyB < bw + tw) or (dxR < bw + tw) or ((dxR + dyB) <= diagBevMax)
              local isTopOrLeft = (dyT < bw + tw) or (dxL < bw + tw) or ((dxL + dyT) <= diagBevMax)
              if isTopOrLeft and not isBottomOrRight then
                put(bevImg, x, y, tlBevPx)
              elseif isBottomOrRight and not isTopOrLeft then
                put(bevImg, x, y, brBevPx)
              else
                if dyT < dxR and dxL >= bw + tw then
                  put(bevImg, x, y, tlBevPx)
                elseif dxL < dyB and dyT >= bw + tw then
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
  put(img, x,     y + 1, midPx)
  put(img, x + 1, y + 1, midPx)
  put(img, x + 2, y + 1, darkPx)
  put(img, x + 1, y + 2, darkPx)
  put(img, x + 2, y + 2, darkPx)
  put(img, x + 2, y,     darkPx)
  put(img, x,     y + 2, darkPx)
end

local function drawBolt2x2(img, x, y, hiPx, midPx, darkPx)
  put(img, x,     y,     hiPx)
  put(img, x + 1, y,     midPx)
  put(img, x,     y + 1, midPx)
  put(img, x + 1, y + 1, darkPx)
end

local function buildUIAsset(name, w, h, cx, cy, cw, ch, builder)
  local spr = Sprite(w, h, ColorMode.RGB)
  spr:setPalette(comicPal)

  local lShadow = spr.layers[1]
  lShadow.name = "01_DropShadow"
  local lFill = spr:newLayer()
  lFill.name = "02_FillAndDither"
  local lBevel = spr:newLayer()
  lBevel.name = "03_BevelAndDetails"
  local lBorder = spr:newLayer()
  lBorder.name = "04_PixelBorder"

  local imgShd = Image(w, h, ColorMode.RGB)
  local imgFill = Image(w, h, ColorMode.RGB)
  local imgBev = Image(w, h, ColorMode.RGB)
  local imgBrd = Image(w, h, ColorMode.RGB)
  imgShd:clear(0)
  imgFill:clear(0)
  imgBev:clear(0)
  imgBrd:clear(0)

  builder(imgShd, imgFill, imgBev, imgBrd, w, h)

  spr:newCel(lShadow, 1, imgShd)
  spr:newCel(lFill,   1, imgFill)
  spr:newCel(lBevel,  1, imgBev)
  spr:newCel(lBorder, 1, imgBrd)

  local sl = spr:newSlice(Rectangle(0, 0, w, h))
  sl.name = "NineSlice"
  sl.center = Rectangle(cx, cy, cw, ch)
  sl.color = col("#41A6F6", 255)

  local asePath = UI_ASE_DIR .. name .. ".aseprite"
  local pngPath = PNG_OUT_DIR .. name .. ".png"
  spr:saveAs(asePath)
  spr:saveCopyAs(pngPath)
  spr:close()
  print(string.format("Built %-24s [%dx%d] slice=(%d,%d,%d,%d)", name, w, h, cx, cy, cw, ch))
end

local C_BLACK = px("#000000")
local C_WHITE = px("#FFFFFF")

-- ============================================================================
-- 3. Generate All 14 GBA Comic 9-Slice UI Assets
-- ============================================================================

-- (1) T_UI_DialogFrame (64x64, center 16,16,32,32 -> margin 0.25)
buildUIAsset("T_UI_DialogFrame", 64, 64, 16, 16, 32, 32, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 59, 59, 4, 4, 4, C_BLACK)
  drawChamferBox(
    fill, bev, brd,
    0, 0, 59, 59,
    4, 3, 2,
    px("#1B2034"),
    px("#536B9E"),
    px("#0E1220"),
    C_BLACK
  )
  -- Crisp top-left corner specular glint + miter joints
  local cGlint = px("#6788B8")
  local cMiter = px("#2B334D")
  hline(bev, 6, 13, 3, cGlint)
  vline(bev, 3, 6, 13, cGlint)
  put(bev, 5, 4, cGlint)
  put(bev, 4, 5, cGlint)
  put(bev, 55, 4, cMiter)
  put(bev, 4, 55, cMiter)

  -- Subtle horizontal courtroom CRT scanline trim near top & bottom
  local cTrimHi = px("#252D47")
  local cTrimLo = px("#131726")
  hline(fill, 5, 54, 6,  cTrimLo)
  hline(fill, 5, 54, 7,  cTrimHi)
  hline(fill, 5, 54, 9,  cTrimLo)
  hline(fill, 5, 54, 50, cTrimLo)
  hline(fill, 5, 54, 52, cTrimHi)
  hline(fill, 5, 54, 53, cTrimLo)

  -- Corner halftone accents strictly inside the 4 unstretched 16x16 corners
  for _, cy0 in ipairs({ 6, 51 }) do
    for x = 11, 14 do
      if (x + cy0) % 2 == 0 then put(fill, x, cy0 + 1, cMiter) end
    end
    for x = 45, 48 do
      if (x + cy0) % 2 == 0 then put(fill, x, cy0 + 1, cMiter) end
    end
  end

  -- 4 Corner Pixel Rivets (#FFE066 gold glint + #94A3B8 steel + #0E1220 socket)
  local rHi, rMid, rDark = px("#FFE066"), px("#94A3B8"), px("#0E1220")
  drawRivet3x3(bev, 7,  7,  rHi, rMid, rDark)
  drawRivet3x3(bev, 50, 7,  rHi, rMid, rDark)
  drawRivet3x3(bev, 7,  50, rHi, rMid, rDark)
  drawRivet3x3(bev, 50, 50, rHi, rMid, rDark)
end)

-- Helper for Recessed 48x48 Mugshot Portrait Boxes (center 9,9,30,30 -> margin 0.1875)
local function drawPortraitBase(fill, bev, brd, topHex, botHex, rimHex)
  local cTop = px(topHex)
  local cBot = px(botHex)
  for y = 0, 47 do
    for x = 0, 47 do
      if insideChamfer(x, y, 0, 0, 47, 47, 1) then
        local dx = math.min(x, 47 - x)
        local dy = math.min(y, 47 - y)
        if dx < 2 or dy < 2 or (dx + dy) <= 2 then
          put(brd, x, y, C_BLACK)
        else
          local t = (y - 3) / 41.0
          put(fill, x, y, dither2(cTop, cBot, t, x, y))
        end
      end
    end
  end
  -- Recessed 1px #0D1322 top/left inner shadow + 1px bottom/right rim
  local cShadow = px("#0D1322")
  local cRim = px(rimHex)
  hline(bev, 2, 45, 2, cShadow)
  vline(bev, 2, 2, 45, cShadow)
  put(bev, 3, 3, cShadow)
  hline(bev, 3, 45, 45, cRim)
  vline(bev, 45, 3, 45, cRim)
  put(bev, 44, 44, cRim)
end

-- (2) T_UI_PortraitBox_Normal (48x48, center 9,9,30,30)
buildUIAsset("T_UI_PortraitBox_Normal", 48, 48, 9, 9, 30, 30, function(shd, fill, bev, brd)
  drawPortraitBase(fill, bev, brd, "#1D3557", "#3A7CA5", "#6788B8")
  -- Subtle sky catchlight dither along very bottom 2px inside rim
  local cSky = px("#41A6F6")
  for x = 4, 43 do
    if (x % 2) == 0 then put(fill, x, 44, cSky) end
  end
  -- Crisp GBA courtroom corner reticle ticks inside unstretched 9x9 corners
  local cTick = px("#6788B8")
  local cHi   = px("#DCE4F0")
  put(bev, 4, 4, cHi);   put(bev, 5, 4, cTick);  put(bev, 4, 5, cTick)
  put(bev, 43, 4, cTick); put(bev, 42, 4, cTick); put(bev, 43, 5, cTick)
  put(bev, 4, 43, cTick); put(bev, 5, 43, cTick); put(bev, 4, 42, cTick)
  put(bev, 43, 43, cHi); put(bev, 42, 43, cTick); put(bev, 43, 42, cTick)
end)

-- (3) T_UI_PortraitBox_Boss (48x48, center 9,9,30,30)
buildUIAsset("T_UI_PortraitBox_Boss", 48, 48, 9, 9, 30, 30, function(shd, fill, bev, brd)
  drawPortraitBase(fill, bev, brd, "#4A0E17", "#B81D24", "#FF7F50")

  -- Fiery comic speedlines along left/right unstretched 9px bands & bottom hot glow
  local cRed = px("#E43B44")
  local cOrg = px("#FF7F50")
  local cYel = px("#FFE066")
  for x = 4, 43 do
    if (x % 2) == 0 then put(fill, x, 44, cRed) end
  end
  for _, y in ipairs({ 7, 13, 20, 27, 34, 40 }) do
    hline(fill, 3, 7, y, cRed)
    hline(fill, 40, 44, y + 1, cRed)
  end
  for _, y in ipairs({ 9, 23, 37 }) do
    hline(fill, 3, 5, y, cOrg)
    hline(fill, 42, 44, y, cOrg)
  end

  -- 4 Corner diagonal comic action ticks (#FF7F50 + #FFE066) strictly inside 9x9 corners
  for i = 0, 3 do
    put(bev, 4 + i,  4 + i,  i == 0 and cYel or cOrg)
    put(bev, 5 + i,  4 + i,  cRed)
    put(bev, 43 - i, 4 + i,  i == 0 and cYel or cOrg)
    put(bev, 42 - i, 4 + i,  cRed)
    put(bev, 4 + i,  43 - i, i == 0 and cYel or cOrg)
    put(bev, 5 + i,  43 - i, cRed)
    put(bev, 43 - i, 43 - i, i == 0 and cYel or cOrg)
    put(bev, 42 - i, 43 - i, cRed)
  end
end)

-- (4) T_UI_PortraitBox_Dark (48x48, center 9,9,30,30)
buildUIAsset("T_UI_PortraitBox_Dark", 48, 48, 9, 9, 30, 30, function(shd, fill, bev, brd)
  drawPortraitBase(fill, bev, brd, "#190B28", "#5A189A", "#5A189A")
  local cPink = px("#FF4D5E")
  local cVio  = px("#5A189A")
  hline(bev, 4, 6, 4, cPink);   vline(bev, 4, 4, 6, cPink);   put(bev, 5, 5, cVio)
  hline(bev, 41, 43, 4, cPink); vline(bev, 43, 4, 6, cPink);  put(bev, 42, 5, cVio)
  hline(bev, 4, 6, 43, cPink);  vline(bev, 4, 41, 43, cPink); put(bev, 5, 42, cVio)
  hline(bev, 41, 43, 43, cPink);vline(bev, 43, 41, 43, cPink);put(bev, 42, 42, cVio)
end)

-- (5) T_UI_CardFront (64x80, center 16,16,32,48 -> margin 0.25, 0.20, 0.25, 0.20)
buildUIAsset("T_UI_CardFront", 64, 80, 16, 16, 32, 48, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 60, 76, 3, 3, 3, C_BLACK)
  drawChamferBox(
    fill, bev, brd,
    0, 0, 60, 76,
    3, 2, 2,
    px("#DCE4F0"),
    C_WHITE,
    px("#8B9BB4"),
    C_BLACK
  )
  -- Subtle top center lanyard punch-slot pixel detail (strictly within y=3..5, above 7px text padding!)
  hline(bev, 25, 35, 3, px("#495670"))
  hline(bev, 26, 34, 4, px("#1B2034"))
  hline(bev, 25, 35, 5, C_WHITE)
  put(bev, 25, 4, px("#64748B"))
  put(bev, 35, 4, px("#64748B"))

  -- Tactile corner micro-rivets inside 16x16 corners
  local cDotHi, cDotLo = C_WHITE, px("#8B9BB4")
  put(bev, 5,  5,  cDotLo); put(bev, 6,  6,  cDotHi)
  put(bev, 55, 5,  cDotLo); put(bev, 54, 6,  cDotHi)
  put(bev, 5,  71, cDotLo); put(bev, 6,  70, cDotHi)
  put(bev, 55, 71, cDotLo); put(bev, 54, 70, cDotHi)
end)

-- (6) T_UI_CardBack (64x80, center 16,16,32,48)
buildUIAsset("T_UI_CardBack", 64, 80, 16, 16, 32, 48, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 60, 76, 3, 3, 3, C_BLACK)
  drawChamferBox(
    fill, bev, brd,
    0, 0, 60, 76,
    3, 2, 2,
    px("#241730"),
    px("#E43B44"),
    px("#B81D24"),
    C_BLACK
  )
  local cDarkDot = px("#190B28")
  for y = 4, 72 do
    for x = 4, 56 do
      if (y <= 6 or y >= 70) and ((x + y) % 2 == 0) then
        put(fill, x, y, cDarkDot)
      elseif (x <= 13 or x >= 47) and (y <= 13 or y >= 63) and bayerThreshold(x, y) < 0.25 then
        put(fill, x, y, cDarkDot)
      end
    end
  end

  local cHazRed = px("#E43B44")
  local cHazHi  = px("#FF4D5E")
  for dy = 0, 6 do
    for dx = 0, 6 - dy do
      local band = (dx + dy) % 3
      local c = (band == 0) and cHazHi or ((band == 1) and C_BLACK or cHazRed)
      put(bev, 4 + dx,  4 + dy,  c)
      put(bev, 56 - dx, 4 + dy,  c)
      put(bev, 4 + dx,  72 - dy, c)
      put(bev, 56 - dx, 72 - dy, c)
    end
  end
end)

-- (7) T_UI_BubbleLight (48x48, center 12,12,24,24 -> margin 0.25)
buildUIAsset("T_UI_BubbleLight", 48, 48, 12, 12, 24, 24, function(shd, fill, bev, brd)
  -- Main bubble body [0..47, 0..43] leaving bottom 4px (y=44..47) for crisp comic speech tail!
  local cShade = px("#DCE6F2")
  for y = 0, 43 do
    for x = 0, 47 do
      if insideChamfer(x, y, 0, 0, 47, 43, 3) then
        local dx = math.min(x, 47 - x)
        local dy = math.min(y, 43 - y)
        if dx < 2 or dy < 2 or (dx + dy) <= 4 then
          put(brd, x, y, C_BLACK)
        else
          put(fill, x, y, C_WHITE)
          if y >= 40 or (x == 45 and y >= 37) or ((47 - x) + (43 - y) <= 6) then
            put(bev, x, y, cShade)
          end
        end
      end
    end
  end

  -- Cute diagonal comic speech tail notch at bottom-right (x=36..43, y=42..47, strictly inside right 12px corner!)
  -- Clear bottom border opening at x=37..40, y=42..43
  for x = 37, 40 do
    put(brd, x, 42, 0); put(fill, x, 42, C_WHITE); put(bev, x, 42, cShade)
  end
  for x = 38, 40 do
    put(brd, x, 43, 0); put(fill, x, 43, C_WHITE); put(bev, x, 43, cShade)
  end
  for x = 39, 40 do
    put(fill, x, 44, C_WHITE); put(bev, x, 44, cShade)
  end
  put(fill, 40, 45, C_WHITE); put(bev, 40, 45, cShade)

  -- Crisp 2px #000000 tail walls converging to bottom-right tip (41..42, 47)
  put(brd, 36, 44, C_BLACK); put(brd, 37, 44, C_BLACK)
  put(brd, 37, 45, C_BLACK); put(brd, 38, 45, C_BLACK); put(brd, 39, 45, C_BLACK)
  put(brd, 39, 46, C_BLACK); put(brd, 40, 46, C_BLACK)
  put(brd, 41, 44, C_BLACK); put(brd, 42, 44, C_BLACK)
  put(brd, 41, 45, C_BLACK); put(brd, 42, 45, C_BLACK)
  put(brd, 41, 46, C_BLACK); put(brd, 42, 46, C_BLACK)
  put(brd, 40, 47, C_BLACK); put(brd, 41, 47, C_BLACK); put(brd, 42, 47, C_BLACK)
end)

-- (8) T_UI_BubbleDark (48x48, center 12,12,24,24 -> margin 0.25)
buildUIAsset("T_UI_BubbleDark", 48, 48, 12, 12, 24, 24, function(shd, fill, bev, brd)
  local cBody  = px("#3B1932")
  local cShade = px("#240E1F")
  local cRim   = px("#FF4D5E")

  for y = 0, 43 do
    for x = 0, 47 do
      if insideChamfer(x, y, 0, 0, 47, 43, 3) then
        local dx = math.min(x, 47 - x)
        local dy = math.min(y, 43 - y)
        if dx < 2 or dy < 2 or (dx + dy) <= 4 then
          put(brd, x, y, C_BLACK)
        else
          put(fill, x, y, cBody)
          if y >= 39 then
            put(bev, x, y, cShade)
          end
          if dx == 2 or dy == 2 or (dx + dy) == 5 then
            put(brd, x, y, cRim)
          end
        end
      end
    end
  end

  -- Villain jagged spike notches on #FF4D5E inner rim inside the 4 unstretched 12x12 corners
  local spikes = {
    {4, 3}, {5, 4}, {3, 6}, {7, 3},
    {43, 3}, {42, 4}, {44, 6}, {40, 3},
    {4, 40}, {5, 39}, {3, 37}, {7, 40},
    {43, 40}, {44, 37},
  }
  for _, p in ipairs(spikes) do
    put(brd, p[1], p[2], cRim)
  end

  -- Villain bottom-right speech tail notch (matching clean 45-deg geometry + continuous #FF4D5E inner rim!)
  for x = 37, 40 do
    put(brd, x, 41, 0); put(brd, x, 42, 0); put(brd, x, 43, 0)
    put(fill, x, 42, cBody); put(bev, x, 42, cShade)
  end
  for x = 38, 40 do
    put(fill, x, 43, cBody); put(bev, x, 43, cShade)
  end
  for x = 39, 40 do
    put(fill, x, 44, cBody); put(bev, x, 44, cShade)
  end
  put(fill, 40, 45, cBody); put(bev, 40, 45, cShade)

  -- Continuous 1px #FF4D5E inner rim hugging inside of tail walls cleanly
  put(brd, 37, 42, cRim); put(brd, 38, 43, cRim); put(brd, 39, 44, cRim); put(brd, 40, 45, cRim)
  put(brd, 41, 42, cRim); put(brd, 41, 43, cRim); put(brd, 41, 44, cRim)

  -- Outer 2px #000000 tail border
  put(brd, 36, 43, C_BLACK); put(brd, 37, 43, C_BLACK)
  put(brd, 37, 44, C_BLACK); put(brd, 38, 44, C_BLACK)
  put(brd, 38, 45, C_BLACK); put(brd, 39, 45, C_BLACK)
  put(brd, 39, 46, C_BLACK); put(brd, 40, 46, C_BLACK)
  put(brd, 42, 43, C_BLACK); put(brd, 43, 43, C_BLACK)
  put(brd, 42, 44, C_BLACK); put(brd, 43, 44, C_BLACK)
  put(brd, 41, 45, C_BLACK); put(brd, 42, 45, C_BLACK)
  put(brd, 41, 46, C_BLACK); put(brd, 42, 46, C_BLACK)
  put(brd, 40, 47, C_BLACK); put(brd, 41, 47, C_BLACK); put(brd, 42, 47, C_BLACK)
end)

-- (9) T_UI_KeycapNormal (64x32, center 12,8,40,16 -> margin 0.1875, 0.25, 0.1875, 0.25)
buildUIAsset("T_UI_KeycapNormal", 64, 32, 12, 8, 40, 16, function(shd, fill, bev, brd)
  local cTop    = px("#F8FAFC")
  local cSpec   = C_WHITE
  local cSkirtL = px("#94A3B8")
  local cSkirtD = px("#64748B")
  local cLip    = px("#DCE4F0")

  for y = 0, 31 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 31, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 31 - y)
        if dx < 2 or dy < 2 or (dx + dy) <= 3 then
          put(brd, x, y, C_BLACK)
        else
          if y >= 27 or x >= 58 then
            put(bev, x, y, cSkirtD)
          else
            put(bev, x, y, cSkirtL)
          end
        end
      end
    end
  end

  for y = 2, 24 do
    for x = 5, 58 do
      if insideChamfer(x, y, 5, 2, 58, 24, 2) then
        put(fill, x, y, cTop)
        put(bev, x, y, 0)
        if y <= 3 or x == 5 then
          put(bev, x, y, cSpec)
        elseif y == 24 or x == 58 then
          put(bev, x, y, cLip)
        end
      end
    end
  end

  put(bev, 5, 25, cSpec); put(bev, 4, 26, cSpec); put(bev, 3, 27, cLip); put(bev, 2, 28, cLip)
  put(bev, 58, 25, px("#495670")); put(bev, 59, 26, px("#495670")); put(bev, 60, 27, px("#495670")); put(bev, 61, 28, px("#495670"))
  put(bev, 3, 2, cSpec); put(bev, 4, 3, cSpec)
  put(bev, 60, 2, cSkirtD); put(bev, 59, 3, cSkirtD)
end)

-- (10) T_UI_KeycapDark (64x32, center 12,8,40,16 -> margin 0.1875, 0.25, 0.1875, 0.25)
buildUIAsset("T_UI_KeycapDark", 64, 32, 12, 8, 40, 16, function(shd, fill, bev, brd)
  local cCap   = px("#FFE066")
  local cSpec  = px("#FFF9DB")
  local cSkirt = px("#D97706")
  local cDeep  = px("#9A3412")
  local cAlert = px("#E43B44")
  local cWell  = px("#4A0E17")

  -- 1px #000000 outer outline + 1px #E43B44 glowing crimson outer alert rim + depressed amber turbo cap
  for y = 0, 31 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 31, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 31 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, C_BLACK)
        elseif dx == 1 or dy == 1 or (dx + dy) == 3 then
          put(brd, x, y, cAlert)
        elseif y == 2 then
          put(bev, x, y, cWell)
        elseif y >= 28 or x >= 58 then
          put(bev, x, y, cDeep)
        else
          put(bev, x, y, cSkirt)
        end
      end
    end
  end

  -- Depressed glowing #FFE066 top cap face [x=5..58, y=3..25] (center y=8..23 is 100% pure #FFE066!)
  for y = 3, 25 do
    for x = 5, 58 do
      if insideChamfer(x, y, 5, 3, 58, 25, 2) then
        put(fill, x, y, cCap)
        put(bev, x, y, 0)
        if y == 3 or x == 5 then
          put(bev, x, y, cSpec)
        elseif y == 25 or x == 58 then
          put(bev, x, y, px("#F59E0B"))
        end
      end
    end
  end

  -- Clean sculpted 3D diagonal corner creases matching KeycapNormal
  put(bev, 3, 3, cSpec); put(bev, 4, 4, cSpec)
  put(bev, 60, 3, cWell); put(bev, 59, 4, cWell)
  put(bev, 5, 26, cSpec); put(bev, 4, 27, cCap); put(bev, 3, 28, cSkirt)
  put(bev, 58, 26, cWell); put(bev, 59, 27, cWell); put(bev, 60, 28, cWell)
end)

-- (11) T_UI_BadgeNormal (48x48, center 10,10,28,28 -> margin 0.2083)
buildUIAsset("T_UI_BadgeNormal", 48, 48, 10, 10, 28, 28, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 45, 45, 2, 2, 2, C_BLACK)
  drawChamferBox(
    fill, bev, brd,
    0, 0, 45, 45,
    2, 2, 2,
    px("#23283B"),
    px("#495670"),
    px("#11131D"),
    C_BLACK
  )
  hline(bev, 4, 9, 2, px("#6788B8"))
  vline(bev, 2, 4, 9, px("#6788B8"))

  local bHi, bMid, bLo = px("#DCE4F0"), px("#94A3B8"), px("#0E1220")
  drawBolt2x2(bev, 5,  5,  bHi, bMid, bLo)
  drawBolt2x2(bev, 39, 5,  bHi, bMid, bLo)
  drawBolt2x2(bev, 5,  39, bHi, bMid, bLo)
  drawBolt2x2(bev, 39, 39, bHi, bMid, bLo)
end)

-- (12) T_UI_BadgeTarget (48x48, center 10,10,28,28 -> margin 0.2083)
buildUIAsset("T_UI_BadgeTarget", 48, 48, 10, 10, 28, 28, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 45, 45, 2, 2, 2, C_BLACK)
  drawChamferBox(
    fill, bev, brd,
    0, 0, 45, 45,
    2, 2, 2,
    px("#381624"),
    px("#FFE066"),
    px("#FFE066"),
    C_BLACK
  )
  local cRed = px("#E43B44")
  local cYel = px("#FFE066")
  for i = 2, 9 do
    local c = (i % 2 == 0) and cRed or cYel
    put(bev, i, 2, c); put(bev, i, 3, c); put(bev, 2, i, c); put(bev, 3, i, c)
    put(bev, 45 - i, 2, c); put(bev, 45 - i, 3, c); put(bev, 43, i, c); put(bev, 42, i, c)
    put(bev, i, 43, c); put(bev, i, 42, c); put(bev, 2, 45 - i, c); put(bev, 3, 45 - i, c)
    put(bev, 45 - i, 43, c); put(bev, 45 - i, 42, c); put(bev, 43, 45 - i, c); put(bev, 42, 45 - i, c)
  end
  hline(bev, 5, 8, 5, cRed);   vline(bev, 5, 5, 8, cRed)
  hline(bev, 37, 40, 5, cRed); vline(bev, 40, 5, 8, cRed)
  hline(bev, 5, 8, 40, cRed);  vline(bev, 5, 37, 40, cRed)
  hline(bev, 37, 40, 40, cRed);vline(bev, 40, 37, 40, cRed)
end)

-- (13) T_UI_EndCard (64x80, center 16,16,32,48 -> margin 0.25, 0.20, 0.25, 0.20)
buildUIAsset("T_UI_EndCard", 64, 80, 16, 16, 32, 48, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 60, 76, 3, 3, 3, C_BLACK)
  drawChamferBox(
    fill, bev, brd,
    0, 0, 60, 76,
    3, 2, 2,
    px("#2B334D"),
    px("#536B9E"),
    px("#141828"),
    C_BLACK
  )
  fillRect(fill, 11, 11, 49, 65, px("#21273D"))
  hline(bev, 10, 50, 10, px("#0E1220"))
  vline(bev, 10, 10, 66, px("#0E1220"))
  hline(bev, 11, 50, 66, px("#495670"))
  vline(bev, 50, 11, 66, px("#495670"))

  local rHi, rMid, rLo = px("#DCE4F0"), px("#94A3B8"), px("#0E1220")
  drawBolt2x2(bev, 6,  6,  rHi, rMid, rLo)
  drawBolt2x2(bev, 53, 6,  rHi, rMid, rLo)
  drawBolt2x2(bev, 6,  69, rHi, rMid, rLo)
  drawBolt2x2(bev, 53, 69, rHi, rMid, rLo)
end)

-- (14) T_UI_EndCardSafe (64x80, center 16,16,32,48 -> margin 0.25, 0.20, 0.25, 0.20)
buildUIAsset("T_UI_EndCardSafe", 64, 80, 16, 16, 32, 48, function(shd, fill, bev, brd)
  drawHardShadow(shd, 0, 0, 60, 76, 3, 3, 3, C_BLACK)
  drawChamferBox(
    fill, bev, brd,
    0, 0, 60, 76,
    3, 2, 2,
    px("#1F4E3D"),
    px("#38B764"),
    px("#0E261E"),
    C_BLACK
  )
  hline(bev, 5, 13, 2, px("#A7F070"))
  vline(bev, 2, 5, 13, px("#A7F070"))

  fillRect(fill, 11, 11, 49, 65, px("#173B2E"))
  hline(bev, 10, 50, 10, px("#0B1F18"))
  vline(bev, 10, 10, 66, px("#0B1F18"))
  hline(bev, 11, 50, 66, px("#38B764"))
  vline(bev, 50, 11, 66, px("#38B764"))

  local rHi, rMid, rLo = C_WHITE, px("#FFE066"), px("#0E261E")
  drawBolt2x2(bev, 6,  6,  rHi, rMid, rLo)
  drawBolt2x2(bev, 53, 6,  rHi, rMid, rLo)
  drawBolt2x2(bev, 6,  69, rHi, rMid, rLo)
  drawBolt2x2(bev, 53, 69, rHi, rMid, rLo)
end)

print("ALL_14_UI_ASSETS_COMPLETE")
