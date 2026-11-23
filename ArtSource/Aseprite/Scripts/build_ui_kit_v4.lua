-- ============================================================================
-- Shift Happens - V4 Pure De-Weighted Pixel UI Kit (Same Style, Same Structure)
-- 100% shift_comic48 palette + crisp 2x2 NEAREST texel lock
-- De-weighting rules:
--   1. Outer outline halved: 2px native (4px screen) -> 1px native (2px screen)
--      in deep indigo ink (#0B0E1A / #14071F) instead of harsh #000000.
--   2. No double-nested black armor casings; inner bevels halved to 1px native.
--   3. Comic speech bubbles + tails 100% preserved, refined to 1px native soft
--      indigo (#344269) or slim plum+crimson rim with dainty tails.
--   4. Solid 6px pure-black drop shadow slabs replaced by crisp stepped 2x2
--      pixel translucent deep-indigo shadows rgba(11, 14, 26, 96) on 01_DropShadow.
--   5. Slimmer PortraitBox (4px rim), Desk Badges (64x32 native), Low-profile
--      PBT SHIFT Keycap (88x22 native = 176x44 @ 2x), and cleaner Punch-Tickets.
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

-- Load authoritative 48-color palette strictly from shift_comic48.pal
local comicPal = Palette{ fromFile = PAL_FILE }

-- Palette shortcuts (100% from shift_comic48.pal)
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

-- Dedicated translucent hard-stepped pixel shadow (ONLY used on 01_DropShadow!)
-- Deep indigo #0B0E1A @ ~38% alpha (96/255): crisp pixel edges, airy over 3D scene!
local C_SHD       = px("#0B0E1A", 96)

-- ============================================================================
-- Drawing Helpers & 4x4 Ordered Bayer Halftone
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

-- Crisp pixel-stepped translucent shadow (only painted outside or under box cleanly)
local function drawSoftPixelShadow(shd, x0, y0, x1, y1, cut, sx, sy, c)
  local shdCol = c or C_SHD
  for y = y0 + sy, y1 + sy do
    for x = x0 + sx, x1 + sx do
      if insideChamfer(x, y, x0 + sx, y0 + sy, x1 + sx, y1 + sy, cut) then
        -- Only paint shadow outside the opaque foreground box silhouette
        if not insideChamfer(x, y, x0, y0, x1, y1, cut) then
          put(shd, x, y, shdCol)
        end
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

local function drawBolt2x2(img, x, y, hiPx, midPx, darkPx)
  put(img, x,     y,     hiPx)
  put(img, x + 1, y,     midPx)
  put(img, x,     y + 1, midPx)
  put(img, x + 1, y + 1, darkPx)
end

-- Sleek 2px-thick retro brass/crimson L-corner bracket (half V2's 4px weight!)
local function drawSlimCornerBracket(bev, brd, x0, y0, x1, y1, armLen, cHi, cMid, cInk)
  local corners = {
    { x0, y0,  1,  1, true  },
    { x1, y0, -1,  1, false },
    { x0, y1,  1, -1, false },
    { x1, y1, -1, -1, false },
  }
  for _, cr in ipairs(corners) do
    local ox, oy, sx, sy, isTL = cr[1], cr[2], cr[3], cr[4], cr[5]
    for d = 0, armLen - 1 do
      for t = 0, 1 do
        local hx, hy = ox + sx * d, oy + sy * t
        local vx, vy = ox + sx * t, oy + sy * d
        local function paint(pxX, pxY, along, depth)
          if along + depth < 1 then return end
          if along == armLen - 1 then
            put(bev, pxX, pxY, cInk)
          elseif depth == 0 then
            put(bev, pxX, pxY, isTL and cHi or cMid)
          else
            put(bev, pxX, pxY, cInk)
          end
        end
        paint(hx, hy, d, t)
        paint(vx, vy, d, t)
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

  if cx ~= nil then
    local sl = spr:newSlice(Rectangle(0, 0, w, h))
    sl.name = "NineSlice"
    sl.center = Rectangle(cx, cy, cw, ch)
    sl.color = col("#FFCA47", 255)
  end

  spr:saveAs(UI_ASE_DIR .. name .. ".aseprite")
  spr:saveCopyAs(PNG_OUT_DIR .. name .. ".png")
  spr:close()
  if cx ~= nil then
    print(string.format("Built V4 9-Slice %-26s [%3dx%-3d] center=(%2d,%2d,%2d,%2d)", name, w, h, cx, cy, cw, ch))
  else
    print(string.format("Built V4 Sprite  %-26s [%3dx%-3d]", name, w, h))
  end
end

-- ============================================================================
-- GROUP A: Major Dialog Frames, Desktop IM Window, HUD Islands, Modal Headers
-- ============================================================================

-- (1) T_UI_DialogFrame (96x96, center 20,20,56,56 -> 192x192 @ 2x)
buildNineSlice("T_UI_DialogFrame", 96, 96, 20, 20, 56, 56, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 93, 93, 3, 2, 2)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 93, 3, 1, 1, C_NAVY1, C_STEEL1, C_NAVY0, C_NAVY0)

  -- Slim 1px inner recessed hairline [2..91, 2..91]
  hline(bev, 4, 89, 2, C_NAVY2)
  vline(bev, 2, 4, 89, C_NAVY2)
  hline(bev, 4, 89, 91, C_NAVY3)
  vline(bev, 91, 4, 89, C_NAVY3)

  -- Subtle steel specular along top/left bevel
  hline(bev, 14, 79, 1, C_STEEL2)
  vline(bev, 1, 14, 79, C_STEEL2)

  -- Refined slim brass corner brackets & tiny corner bolts strictly inside 20x20 corners
  drawSlimCornerBracket(bev, brd, 1, 1, 92, 92, 11, C_BRASS_HI, C_BRASS_L, C_BRASS_M)
  drawBolt2x2(bev, 5,  5,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 87, 5,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 5,  87, C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 87, 87, C_BRASS_HI, C_BRASS_L, C_NAVY0)
end)

-- (2) T_UI_DialogFrame_Drop (96x96, center 20,20,56,56) - Crisp Gold Drop Target
buildNineSlice("T_UI_DialogFrame_Drop", 96, 96, 20, 20, 56, 56, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 93, 93, 3, 2, 2)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 93, 3, 1, 1, C_NAVY2, C_BRASS_HI, C_BRASS_M, C_NAVY0)

  -- Crisp 1px golden inner guideline (uniform across center for clean 9-slice!)
  hline(bev, 4, 89, 2, C_BRASS_L)
  vline(bev, 2, 4, 89, C_BRASS_L)
  hline(bev, 4, 89, 91, C_BRASS_M)
  vline(bev, 91, 4, 89, C_BRASS_M)
  hline(bev, 5, 88, 4, C_BRASS_L)
  hline(bev, 5, 88, 89, C_BRASS_L)
  vline(bev, 4, 5, 88, C_BRASS_L)
  vline(bev, 89, 5, 88, C_BRASS_L)

  drawSlimCornerBracket(bev, brd, 1, 1, 92, 92, 12, C_WHT, C_BRASS_HI, C_BRASS_L)
  -- Dainty inward corner arrows strictly inside 20x20 corners
  local function drawInArrow(ax, ay, sx, sy)
    for i = 0, 3 do
      put(bev, ax + sx * i, ay + sy * i, i == 3 and C_WHT or C_BRASS_L)
    end
    local tx, ty = ax + sx * 4, ay + sy * 4
    put(bev, tx, ty, C_BRASS_HI)
    put(bev, tx - sx, ty, C_BRASS_L)
    put(bev, tx, ty - sy, C_BRASS_L)
  end
  drawInArrow(6,  6,   1,  1)
  drawInArrow(87, 6,  -1,  1)
  drawInArrow(6,  87,  1, -1)
  drawInArrow(87, 87, -1, -1)
end)

-- (3) T_UI_DialogFrame_Dark (96x96, center 20,20,56,56) - Sleek 2nd-Stage Drama Frame
buildNineSlice("T_UI_DialogFrame_Dark", 96, 96, 20, 20, 56, 56, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 93, 93, 3, 2, 2)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 93, 3, 1, 1, C_PLUM0, C_RED_HI, C_RED_D, C_PLUM0)

  hline(bev, 4, 89, 2, C_PLUM2)
  vline(bev, 2, 4, 89, C_PLUM2)
  hline(bev, 4, 89, 91, C_RED_DD)
  vline(bev, 91, 4, 89, C_RED_DD)

  drawSlimCornerBracket(bev, brd, 1, 1, 92, 92, 11, C_PINK, C_RED_HI, C_RED_M)
  drawBolt2x2(bev, 5,  5,  C_BRASS_HI, C_RED_HI, C_RED_DD)
  drawBolt2x2(bev, 87, 5,  C_BRASS_HI, C_RED_HI, C_RED_DD)
  drawBolt2x2(bev, 5,  87, C_BRASS_HI, C_RED_HI, C_RED_DD)
  drawBolt2x2(bev, 87, 87, C_BRASS_HI, C_RED_HI, C_RED_DD)
end)

-- (4) T_UI_DesktopIMFrame (96x96, center 18,18,48,66 -> 192x192 @ 2x)
--     De-weighted Retro Win98 Corporate Messenger:
--     - Outer border: crisp 1px native (#0B0E1A) + 1px steel highlight (4px bezel vs V3's 8px!)
--     - Slimmer title bar y=1..11 (22px @ 2x vs V3's 28px), slimmer footer y=88..92 (10px)
--     - Sleek 2px native translucent deep-indigo pixel shadow
buildNineSlice("T_UI_DesktopIMFrame", 96, 96, 18, 18, 48, 66, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 93, 93, 2, 2, 2)

  for y = 0, 93 do
    for x = 0, 93 do
      if insideChamfer(x, y, 0, 0, 93, 93, 2) then
        local dx = math.min(x, 93 - x)
        local dy = math.min(y, 93 - y)
        local isOuter = (dx == 0) or (dy == 0) or ((dx + dy) == 2)
        if isOuter then
          put(brd, x, y, C_NAVY0)
        else
          if y <= 11 then
            -- Slim classic steel-ocean Win98 title bar [y=1..11]
            if y == 1 then
              put(fill, x, y, C_STEEL2)
            elseif y <= 6 then
              put(fill, x, y, C_OCEAN_M)
            elseif y <= 10 then
              put(fill, x, y, C_NAVY3)
            else
              put(fill, x, y, C_OCEAN_D)
            end
          elseif y == 12 then
            put(brd, x, y, C_NAVY0) -- Crisp 1px header divider
          elseif y <= 87 then
            put(fill, x, y, C_NAVY1) -- Clean dark navy message body
          elseif y == 88 then
            put(fill, x, y, C_NAVY0) -- Subtle footer groove
          elseif y == 89 then
            put(fill, x, y, C_NAVY3) -- 1px footer highlight
          elseif y <= 91 then
            put(fill, x, y, C_NAVY2) -- Slim status footer
          else
            put(fill, x, y, C_NAVY0)
          end
        end
      end
    end
  end

  -- Slim 1px metallic bezel (only 1px thick, eliminating V3's 4-layer heavy casing!)
  hline(bev, 2, 91, 1, C_STEEL2)
  vline(bev, 1, 2, 11, C_STEEL2)
  vline(bev, 1, 13, 91, C_STEEL1)
  vline(bev, 92, 2, 11, C_OCEAN_D)
  vline(bev, 92, 13, 91, C_NAVY2)
  hline(bev, 2, 91, 92, C_NAVY0)
  -- Subtle 1px inner top shadow under title bar (y=13, strictly < 18!)
  hline(bev, 2, 91, 13, C_NAVY0)

  -- Top-left 7x7 cyan corporate messenger app glyph [x=4..10, y=3..9] (strictly x < 18, y < 18)
  local appIcon = {
    ".NNNNN.",
    "NHHCCCN",
    "NHWCCWN",
    "NCCCCDN",
    "NCCCDNN",
    "NCNNN..",
    "NN.....",
  }
  for ry = 1, #appIcon do
    local row = appIcon[ry]
    for rx = 1, #row do
      local ch = row:sub(rx, rx)
      local gx, gy = 3 + rx, 2 + ry
      if ch == "N" then
        put(brd, gx, gy, C_NAVY0)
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
  -- Crisp emerald online dot at (12..13, 7..8) with light outline
  put(bev, 12, 7, C_GRN_HI); put(bev, 13, 7, C_GRN_M)
  put(bev, 12, 8, C_GRN_M);  put(bev, 13, 8, C_GRN_D)

  -- Top-right 3 sleek 6x6 Win98 buttons [x=70..89, y=3..8] (strictly x >= 66, y < 18)
  local function drawWinBtn(bx, by, cTL, cFace, cInnerBR, cGlyph, glyphRows)
    fillRect(bev, bx + 1, by + 1, bx + 4, by + 4, cFace)
    hline(bev, bx, bx + 4, by, cTL)
    vline(bev, bx, by, by + 4, cTL)
    hline(brd, bx, bx + 5, by + 5, C_NAVY0)
    vline(brd, bx + 5, by, by + 5, C_NAVY0)
    put(bev, bx + 4, by + 4, cInnerBR)
    for gy = 1, 3 do
      local grow = glyphRows[gy]
      for gx = 1, 3 do
        if grow:sub(gx, gx) == "X" then
          put(bev, bx + gx, by + gy, cGlyph)
        end
      end
    end
  end
  drawWinBtn(70, 3, C_WHT, C_SLATE_L, C_SLATE_M, C_NAVY0, { "...", "...", "XXX" })
  drawWinBtn(77, 3, C_WHT, C_SLATE_L, C_SLATE_M, C_NAVY0, { "XXX", "X.X", "XXX" })
  drawWinBtn(84, 3, C_PINK, C_RED_HI, C_RED_M, C_WHT,     { "X.X", ".X.", "X.X" })

  -- Bottom-left micro status LED [x=4..12, y=90] (strictly x < 18, y >= 84)
  put(bev, 4, 90, C_GRN_HI); put(bev, 5, 90, C_GRN_M)
  hline(bev, 8, 10, 90, C_STEEL1)

  -- Bottom-right crisp Win98 diagonal resize grip [x=86..90, y=89..91] (strictly x >= 66, y >= 84)
  local gripHi = { {90,89}, {89,90}, {88,91}, {87,90}, {86,91}, {90,91} }
  for _, p in ipairs(gripHi) do put(bev, p[1], p[2], C_STEEL1) end
end)

-- (5) T_UI_HUDStripTop (64x48, center 14,12,36,24)
buildNineSlice("T_UI_HUDStripTop", 64, 48, 14, 12, 36, 24, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 62, 46, 2, 1, 1)
  drawChamferBox(fill, bev, brd, 0, 0, 62, 46, 2, 1, 1, C_NAVY1, C_STEEL1, C_NAVY0, C_NAVY0)
  hline(bev, 4, 58, 1, C_STEEL2)
  hline(bev, 4, 8, 1, C_BRASS_L); hline(bev, 54, 58, 1, C_BRASS_M)
  put(bev, 3, 3, C_BRASS_L); put(bev, 59, 3, C_BRASS_L)
  put(bev, 3, 43, C_STEEL1); put(bev, 59, 43, C_STEEL1)
end)

-- (6) T_UI_ClockHousing (96x48, center 18,12,60,24)
buildNineSlice("T_UI_ClockHousing", 96, 48, 18, 12, 60, 24, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 94, 46, 2, 1, 1)
  drawChamferBox(fill, bev, brd, 0, 0, 94, 46, 2, 1, 1, C_NAVY2, C_STEEL2, C_NAVY0, C_NAVY0)
  fillRect(fill, 5, 5, 89, 41, C_NAVY0)
  hline(bev, 4, 90, 4, C_NAVY0); vline(bev, 4, 4, 42, C_NAVY0)
  hline(bev, 5, 90, 42, C_STEEL1); vline(bev, 90, 5, 42, C_STEEL1)
  hline(bev, 10, 84, 1, C_BRASS_L)
  put(bev, 2, 9, C_BRASS_L); put(bev, 92, 9, C_BRASS_L)
  put(bev, 2, 37, C_BRASS_L); put(bev, 92, 37, C_BRASS_L)
end)

-- (7) T_UI_ModalHeader (96x32, center 18,8,60,16)
buildNineSlice("T_UI_ModalHeader", 96, 32, 18, 8, 60, 16, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 94, 30, 2, 1, 1)
  drawChamferBox(fill, bev, brd, 0, 0, 94, 30, 2, 1, 1, C_NAVY2, C_BRASS_L, C_BRASS_D, C_NAVY0)
  hline(bev, 3, 91, 1, C_BRASS_HI)
  hline(bev, 3, 91, 29, C_BRASS_M)
  for _, x in ipairs({ 5, 8, 86, 89 }) do
    vline(bev, x, 5, 25, C_BRASS_M)
    put(bev, x, 5, C_BRASS_HI)
  end
  -- Bolts tucked cleanly inside top/bottom unstretched corners (y < 8 and y >= 24)
  drawBolt2x2(bev, 12, 4,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 81, 4,  C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 12, 25, C_BRASS_HI, C_BRASS_L, C_NAVY0)
  drawBolt2x2(bev, 81, 25, C_BRASS_HI, C_BRASS_L, C_NAVY0)
end)

-- (8) T_UI_ModalHeader_Danger (96x32, center 18,8,60,16)
buildNineSlice("T_UI_ModalHeader_Danger", 96, 32, 18, 8, 60, 16, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 94, 30, 2, 1, 1)
  drawChamferBox(fill, bev, brd, 0, 0, 94, 30, 2, 1, 1, C_RED_DD, C_RED_HI, C_RED_D, C_PLUM0)
  hline(bev, 3, 91, 1, C_PINK)
  hline(bev, 3, 91, 29, C_RED_M)
  -- Crisp vertical crimson/gold caution bars (100% vertically uniform across y=[8..23]!)
  for y = 4, 26 do
    for x = 4, 13 do
      put(bev, x, y, (((x - 4) % 4) < 2) and C_BRASS_L or C_RED_M)
    end
    for x = 81, 90 do
      put(bev, x, y, (((x - 81) % 4) < 2) and C_RED_M or C_BRASS_L)
    end
  end
end)

-- (9) T_UI_DarkVignetteCorner (64x64, center 24,24,16,16) - Lighter Crimson Drama Vignette
buildNineSlice("T_UI_DarkVignetteCorner", 64, 64, 24, 24, 16, 16, function(shd, fill, bev, brd)
  for x = 0, 63 do
    put(brd, x, 0, C_PLUM0); put(brd, x, 63, C_PLUM0)
    put(bev, x, 1, C_RED_HI); put(bev, x, 62, C_RED_HI)
  end
  for y = 0, 63 do
    put(brd, 0, y, C_PLUM0); put(brd, 63, y, C_PLUM0)
    put(bev, 1, y, C_RED_HI); put(bev, 62, y, C_RED_HI)
  end
  local corners = { {0, 0, 1, 1}, {63, 0, -1, 1}, {0, 63, 1, -1}, {63, 63, -1, -1} }
  for _, cr in ipairs(corners) do
    local ox, oy, sx, sy = cr[1], cr[2], cr[3], cr[4]
    for dy = 2, 20 do
      for dx = 2, 20 do
        local dist = math.sqrt(dx * dx + dy * dy)
        if dist < 19 then
          local t = 1.0 - (dist / 19.0)
          local pxX, pxY = ox + sx * dx, oy + sy * dy
          if t * 0.50 > bayer(pxX, pxY) then
            put(fill, pxX, pxY, dist < 10 and C_RED_DD or C_PLUM0)
          end
        end
      end
    end
    for d = 3, 14 do
      put(bev, ox + sx * d, oy + sy * 3, C_RED_HI)
      put(bev, ox + sx * d, oy + sy * 4, d < 7 and C_BRASS_L or C_RED_M)
      put(bev, ox + sx * 3, oy + sy * d, C_RED_HI)
      put(bev, ox + sx * 4, oy + sy * d, d < 7 and C_BRASS_L or C_RED_M)
    end
  end
end)

-- ============================================================================
-- GROUP B: Hand Cards (Front/Back + Hover), Speech Bubbles + Tails, Portrait Boxes
-- ============================================================================

-- Helper for De-Weighted Retro Stationery Card Front (80x104, center 16,18,48,68)
-- - Single crisp 1px native (#0B0E1A) outer outline (no double black casing!)
-- - Sleek dark-navy title bar [y=1..14] + 1px divider [y=15] + airy warm-cream paper [y=16..100]
-- - Sleek 2px native (+2,+2) translucent deep-indigo pixel shadow
local function drawCardFrontBase(shd, fill, bev, brd, isHover)
  drawSoftPixelShadow(shd, 0, 0, 77, 101, 2, 2, 2)

  -- Base chamfer silhouette [0..77, 0..101], 1px outer deep-navy ink outline
  for y = 0, 101 do
    for x = 0, 77 do
      if insideChamfer(x, y, 0, 0, 77, 101, 2) then
        local dx = math.min(x, 77 - x)
        local dy = math.min(y, 101 - y)
        local isOuter = (dx == 0) or (dy == 0) or ((dx + dy) == 2)
        if isOuter then
          put(brd, x, y, C_NAVY0)
        elseif y <= 14 then
          put(fill, x, y, C_NAVY1)
        elseif y == 15 then
          put(brd, x, y, C_NAVY0)
        else
          put(fill, x, y, C_PAPER_L)
        end
      end
    end
  end

  -- Title bar refined top bevel & bottom shade [y=1..14]
  hline(bev, 2, 75, 1, isHover and C_BRASS_HI or C_STEEL2)
  hline(bev, 1, 76, 2, isHover and C_BRASS_L  or C_NAVY3)
  hline(bev, 1, 76, 14, C_NAVY0)
  vline(bev, 1, 2, 14, isHover and C_BRASS_L or C_STEEL1)
  vline(bev, 76, 2, 14, isHover and C_BRASS_M or C_NAVY2)

  -- Slim left brass index bar strictly at x=4, y=5..10 (cleanly left of title text!)
  vline(bev, 4, 5, 10, C_BRASS_L)
  put(bev, 4, 5, C_BRASS_HI)

  -- Right 3 retro OS window dots strictly inside right 16px corner (x=65..73)
  fillRect(bev, 65, 7, 66, 8, C_CORAL)
  fillRect(bev, 68, 7, 69, 8, C_BRASS_L)
  fillRect(bev, 71, 7, 72, 8, C_GRN_M)

  -- Paper body delicate 1px bevel [x=1..76, y=16..100] (NO black inner box!)
  hline(bev, 1, 76, 16, C_PAPER_HI)
  vline(bev, 1, 16, 99, C_PAPER_HI)
  hline(bev, 2, 75, 100, C_PAPER_M)
  vline(bev, 76, 16, 99, C_PAPER_M)
  -- Delicate stationery rule line strictly in bottom unstretched margin (y=97)
  hline(fill, 4, 73, 97, C_PAPER_M)
  put(bev, 3, 98, C_BRASS_M)
  put(bev, 74, 98, C_BRASS_M)

  if isHover then
    -- Crisp 1px golden brass highlight ring strictly inside 1px outer ink outline
    for y = 1, 100 do
      for x = 1, 76 do
        if insideChamfer(x, y, 1, 1, 76, 100, 1) then
          local dx = math.min(x - 1, 76 - x)
          local dy = math.min(y - 1, 100 - y)
          if dx == 0 or dy == 0 or (dx + dy) == 1 then
            put(bev, x, y, (y <= 15 or x == 1 or y == 1) and C_BRASS_HI or C_BRASS_L)
          end
        end
      end
    end
    drawPixelSparkle(bev, 10, 6,  C_WHT, C_BRASS_HI)
    drawPixelSparkle(bev, 70, 95, C_WHT, C_BRASS_L)
  end
end

-- (10) T_UI_CardFront & (11) T_UI_CardFront_Hover (80x104, center 16,18,48,68)
buildNineSlice("T_UI_CardFront",       80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardFrontBase(s,f,v,b,false) end)
buildNineSlice("T_UI_CardFront_Hover", 80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardFrontBase(s,f,v,b,true)  end)

-- Helper for De-Weighted Dark Villain Dossier Card Back (80x104, center 16,18,48,68)
local function drawCardBackBase(shd, fill, bev, brd, isHover)
  drawSoftPixelShadow(shd, 0, 0, 77, 101, 2, 2, 2)

  for y = 0, 101 do
    for x = 0, 77 do
      if insideChamfer(x, y, 0, 0, 77, 101, 2) then
        local dx = math.min(x, 77 - x)
        local dy = math.min(y, 101 - y)
        local isOuter = (dx == 0) or (dy == 0) or ((dx + dy) == 2)
        if isOuter then
          put(brd, x, y, C_PLUM0)
        elseif y <= 14 then
          put(fill, x, y, C_RED_DD)
        elseif y == 15 then
          put(brd, x, y, C_PLUM0)
        else
          put(fill, x, y, C_PLUM1)
        end
      end
    end
  end

  -- Crisp 1px crimson (or brass on hover) inner edge highlight all around
  local cTopRim = isHover and C_BRASS_HI or C_RED_HI
  local cBotRim = isHover and C_RED_HI   or C_RED_D
  hline(bev, 2, 75, 1, cTopRim)
  vline(bev, 1, 2, 99, isHover and C_BRASS_L or C_RED_HI)
  vline(bev, 76, 2, 99, cBotRim)
  hline(bev, 2, 75, 100, cBotRim)
  hline(bev, 2, 75, 16, isHover and C_BRASS_L or C_RED_M)

  -- Slim left crimson-gold alert bar & right 3 warning dots
  vline(bev, 4, 5, 10, C_RED_HI)
  put(bev, 4, 5, C_BRASS_L)
  fillRect(bev, 65, 7, 66, 8, C_RED_HI)
  fillRect(bev, 68, 7, 69, 8, C_BRASS_L)
  fillRect(bev, 71, 7, 72, 8, C_RED_HI)

  -- Compact refined crimson corner ticks strictly inside bottom unstretched margin (y=96..98)
  for d = 0, 3 do
    put(bev, 3 + d, 98, C_RED_HI); put(bev, 3, 98 - d, C_RED_HI)
    put(bev, 74 - d, 98, C_RED_HI); put(bev, 74, 98 - d, C_RED_HI)
  end

  if isHover then
    drawPixelSparkle(bev, 10, 6,  C_WHT, C_BRASS_HI)
    drawPixelSparkle(bev, 70, 95, C_WHT, C_BRASS_HI)
  end
end

-- (12) T_UI_CardBack & (13) T_UI_CardBack_Hover (80x104, center 16,18,48,68)
buildNineSlice("T_UI_CardBack",       80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardBackBase(s,f,v,b,false) end)
buildNineSlice("T_UI_CardBack_Hover", 80, 104, 16, 18, 48, 68, function(s,f,v,b) drawCardBackBase(s,f,v,b,true)  end)

-- (14) T_UI_BubbleLight (64x64, center 14,12,36,36 -> 128x128 @ 2x)
--      100% Speech Bubble Preserved! Border halved from 2px native (4px) to crisp 1px native (2px)
--      soft slate-indigo (#344269), bottom shade reduced from 3px to 1px (#E2D9C2), dainty tail!
buildNineSlice("T_UI_BubbleLight", 64, 64, 14, 12, 36, 36, function(shd, fill, bev, brd)
  local cBubInk = C_NAVY3 -- Soft refined indigo ink (#344269), crisp on both cream cards & dark IM!
  for y = 0, 56 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 56, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 56 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, cBubInk)
        else
          put(fill, x, y, C_PAPER_HI)
          if y == 1 or x == 1 then
            put(bev, x, y, C_WHT)
          elseif y == 55 or x == 62 then
            put(bev, x, y, C_PAPER_M)
          end
        end
      end
    end
  end

  -- Open clean channel into dainty bottom-right speech tail (x=51..54, strictly inside right 14px!)
  for x = 51, 54 do
    put(brd, x, 56, 0)
    put(fill, x, 56, C_PAPER_HI)
    put(bev, x, 55, 0)
  end
  for x = 52, 54 do put(fill, x, 57, C_PAPER_HI) end
  for x = 53, 54 do put(fill, x, 58, C_PAPER_HI) end
  put(fill, 54, 59, C_PAPER_HI)
  put(bev, 54, 57, C_PAPER_M); put(bev, 54, 58, C_PAPER_M)

  -- Dainty 1px-native comic tail outline (half V2's chunky double outline!)
  local tailBrd = {
    {51,57}, {52,58}, {53,59}, {54,60}, {55,61},
    {55,57}, {55,58}, {55,59}, {55,60},
  }
  for _, p in ipairs(tailBrd) do put(brd, p[1], p[2], cBubInk) end
end)

-- (15) T_UI_BubbleDark (64x64, center 14,12,36,36 -> 128x128 @ 2x)
--      100% Dark Villain Speech Bubble Preserved!
--      Border slimmed from 4px black + 2px red (6px) to 2px deep-plum + 2px crimson hairline!
buildNineSlice("T_UI_BubbleDark", 64, 64, 14, 12, 36, 36, function(shd, fill, bev, brd)
  for y = 0, 56 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 56, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 56 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, C_PLUM0)
        elseif dx == 1 or dy == 1 or (dx + dy) == 3 then
          put(brd, x, y, C_RED_HI)
        else
          put(fill, x, y, C_PLUM2)
          if y == 54 then put(bev, x, y, C_PLUM0) end
        end
      end
    end
  end

  -- Dainty corner crimson micro-barbs strictly inside corners
  local barbs = { {3,2},{2,3}, {60,2},{61,3}, {3,54},{2,53}, {60,54} }
  for _, p in ipairs(barbs) do put(bev, p[1], p[2], C_RED_HI) end

  -- Open bottom-right tail channel
  for x = 51, 54 do
    put(brd, x, 55, 0); put(brd, x, 56, 0)
    put(fill, x, 55, C_PLUM2); put(fill, x, 56, C_PLUM2)
  end
  for x = 52, 54 do put(fill, x, 57, C_PLUM2) end
  for x = 53, 54 do put(fill, x, 58, C_PLUM2) end
  put(fill, 54, 59, C_PLUM2)

  -- Slim 1px crimson inner rim + 1px deep-plum outer tail contour
  local innerRim = { {51,56},{52,57},{53,58},{54,59}, {54,56},{54,57},{54,58} }
  for _, p in ipairs(innerRim) do put(brd, p[1], p[2], C_RED_HI) end
  local outerRim = { {50,56},{51,57},{52,58},{53,59},{54,60},{55,61}, {55,56},{55,57},{55,58},{55,59},{55,60} }
  for _, p in ipairs(outerRim) do put(brd, p[1], p[2], C_PLUM0) end
end)

-- (16) T_UI_BubbleTail_L & (17) T_UI_BubbleTail_R (12x8 native -> 24x16 @ 2x)
--      Refined 1px deep-indigo outline + subtle translucent shadow underneath
local TAIL_LEFT_MAP = {
  "...NWWWWWWSN",
  "...NWWWWWSN.",
  "..NWWWWWSN..",
  "..NWWWWSN...",
  ".NWWWSNN....",
  ".NWWSN......",
  "NWSNN.......",
  "NNN.........",
}
local TAIL_LEFT_SHADOW = { {11, 1}, {10, 2}, {9, 3}, {8, 4}, {6, 5}, {4, 6} }

local function buildBubbleTail(name, mirrorX)
  buildNineSlice(name, 12, 8, nil, nil, nil, nil, function(shd, fill, bev, brd)
    local function mapX(x) return mirrorX and (11 - x) or x end
    for _, p in ipairs(TAIL_LEFT_SHADOW) do
      put(shd, mapX(p[1]), p[2], C_SHD)
    end
    for ry = 1, 8 do
      local row = TAIL_LEFT_MAP[ry]
      local y = ry - 1
      for rx = 1, 12 do
        local ch = row:sub(rx, rx)
        local x = mapX(rx - 1)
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
end
buildBubbleTail("T_UI_BubbleTail_L", false)
buildBubbleTail("T_UI_BubbleTail_R", true)

-- Helper for Slim 4px-Rim Mugshot Portrait Frames (64x64, center 8,8,48,48 -> margin 0.125!)
-- Frame halved from V2's 8px armor down to crisp 4px (1px ink + 1px metallic bevel @ 2x)
-- Center [8..55] is 100% uniform for zero-distortion 9-slice even at 40x40 card thumbnail size!
local function drawPortrait64Base(fill, bev, brd, cInk, cRimTL, cRimBR, cTopBand, cMidFill, cBotBand)
  for y = 0, 63 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 63, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 63 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, cInk)
        elseif dx == 1 or dy == 1 or (dx + dy) == 3 then
          put(bev, x, y, (x < 62 and y < 62) and cRimTL or cRimBR)
        else
          -- Clean uniform mid backdrop inside [8..55], subtle depth bands strictly in top/bottom [2..7]/[56..61]
          if y <= 5 then
            put(fill, x, y, cTopBand)
          elseif y >= 58 then
            put(fill, x, y, cBotBand)
          else
            put(fill, x, y, cMidFill)
          end
        end
      end
    end
  end
end

-- (18) T_UI_PortraitBox_Normal (64x64, center 8,8,48,48)
buildNineSlice("T_UI_PortraitBox_Normal", 64, 64, 8, 8, 48, 48, function(shd, fill, bev, brd)
  drawPortrait64Base(fill, bev, brd, C_NAVY0, C_STEEL2, C_NAVY2, C_OCEAN_D, C_OCEAN_M, C_OCEAN_D)
  -- Dainty 2px corner brass ticks strictly inside 8x8 corners
  local function tick(x, y, sx, sy)
    put(bev, x, y, C_BRASS_HI); put(bev, x + sx, y, C_BRASS_L); put(bev, x, y + sy, C_BRASS_L)
  end
  tick(3, 3, 1, 1); tick(60, 3, -1, 1); tick(3, 60, 1, -1); tick(60, 60, -1, -1)
end)

-- (19) T_UI_PortraitBox_Boss (64x64, center 8,8,48,48)
buildNineSlice("T_UI_PortraitBox_Boss", 64, 64, 8, 8, 48, 48, function(shd, fill, bev, brd)
  drawPortrait64Base(fill, bev, brd, C_PLUM0, C_BRASS_L, C_RED_D, C_RED_DD, C_RED_M, C_RED_DD)
  local function tick(x, y, sx, sy)
    put(bev, x, y, C_BRASS_HI); put(bev, x + sx, y, C_CORAL); put(bev, x, y + sy, C_CORAL)
  end
  tick(3, 3, 1, 1); tick(60, 3, -1, 1); tick(3, 60, 1, -1); tick(60, 60, -1, -1)
end)

-- (20) T_UI_PortraitBox_Dark (64x64, center 8,8,48,48)
buildNineSlice("T_UI_PortraitBox_Dark", 64, 64, 8, 8, 48, 48, function(shd, fill, bev, brd)
  drawPortrait64Base(fill, bev, brd, C_PLUM0, C_RED_HI, C_VIO_D, C_PLUM0, C_VIO_D, C_PLUM0)
  local function tick(x, y, sx, sy)
    put(bev, x, y, C_BRASS_HI); put(bev, x + sx, y, C_RED_HI); put(bev, x, y + sy, C_RED_HI)
  end
  tick(3, 3, 1, 1); tick(60, 3, -1, 1); tick(3, 60, 1, -1); tick(60, 60, -1, -1)
end)

-- ============================================================================
-- GROUP C: De-Weighted Punch-Ticket EndCards, Low-Profile Keycaps, Slim Badges,
--          Choice Buttons, Confirm Button, Gauge Track, Chip Pill, Divider
-- ============================================================================

-- Helper for De-Weighted Retro Notched Punch-Ticket (80x104, center 16,18,48,68)
-- - Single crisp 1px native (#0B0E1A) outline (no double black-in-gold armor!)
-- - Calm warm butter-cream / soft mint-ivory face (replaces heavy noisy yellow checkerboard!)
-- - Sleek 12px orange/emerald header + crisp punch notches + slim 7px bottom tear stub
-- - 100% strict 9-slice stretch invariants across x=[16..63] and y=[18..85]!
local function drawPunchTicket(shd, fill, bev, brd, isSafe, isHover)
  drawSoftPixelShadow(shd, 0, 0, 77, 101, 2, 2, 2)

  local hdrCol   = isSafe and C_GRN_M  or C_ORG_M
  local hdrHi    = isSafe and C_GRN_HI or C_ORG_HI
  local hdrLo    = isSafe and C_GRN_D  or C_ORG_D
  local bodyFill = isHover and C_WHT or C_PAPER_HI
  local edgeTint = isSafe and C_MINT or C_BRASS_HI
  local edgeRim  = isSafe and C_GRN_HI or C_BRASS_L
  local stubCol  = isSafe and C_GRN_M or C_BRASS_L
  local stubDark = isSafe and C_GRN_D or C_BRASS_M

  -- Base silhouette [0..77, 0..101], 1px outer deep-navy ink outline
  for y = 0, 101 do
    for x = 0, 77 do
      if insideChamfer(x, y, 0, 0, 77, 101, 2) then
        local dx = math.min(x, 77 - x)
        local dy = math.min(y, 101 - y)
        local isOuter = (dx == 0) or (dy == 0) or ((dx + dy) == 2)
        if isOuter then
          put(brd, x, y, C_NAVY0)
        elseif y <= 12 then
          put(fill, x, y, hdrCol)
        elseif y == 13 then
          put(brd, x, y, C_NAVY0)
        elseif y <= 93 then
          put(fill, x, y, bodyFill)
        else
          put(fill, x, y, stubCol)
        end
      end
    end
  end

  -- Slim header bevel & subtle brass micro-pins strictly in top unstretched corners
  hline(bev, 2, 75, 1, hdrHi)
  hline(bev, 1, 76, 12, hdrLo)
  put(bev, 5,  6, C_BRASS_HI); put(bev, 72, 6, C_BRASS_HI)

  -- Calm warm inner ticket trim (1px soft butter/mint edge — airy & clean, zero noisy checkerboard!)
  hline(bev, 1, 76, 14, edgeTint)
  hline(bev, 1, 76, 15, edgeTint)
  hline(bev, 1, 76, 92, edgeTint)
  hline(bev, 1, 76, 93, edgeRim)
  vline(bev, 1, 14, 93, isHover and edgeRim or edgeTint)
  vline(bev, 2, 14, 93, edgeTint)
  vline(bev, 75, 14, 93, edgeTint)
  vline(bev, 76, 14, 93, isHover and edgeRim or edgeTint)

  -- Iconic retro ticket side punch-notches at y=12..14 (strictly inside top 18px!)
  for y = 12, 14 do
    local inner = (y == 13) and 2 or 1
    for dx = 0, inner do
      put(fill, dx, y, 0); put(bev, dx, y, 0); put(brd, dx, y, 0); put(shd, dx, y, 0)
      put(fill, 77 - dx, y, 0); put(bev, 77 - dx, y, 0); put(brd, 77 - dx, y, 0)
    end
    put(brd, inner + 1, y, C_NAVY0)
    put(brd, 77 - inner - 1, y, C_NAVY0)
    put(shd, 78, y + 2, 0); put(shd, 79, y + 2, 0)
  end

  -- Slim refined bottom tear-off stub [y=94..100] (14px @ 2x vs V2's 18px bulky stripe block!)
  -- Clean full-width recessed tear crease + tiny 1px side tear notches (zero distorted dots!)
  hline(bev, 1, 76, 94, stubDark)
  hline(bev, 1, 76, 95, C_PAPER_HI)
  put(fill, 0, 94, 0); put(bev, 0, 94, 0); put(brd, 0, 94, 0); put(brd, 1, 94, C_NAVY0)
  put(fill, 77, 94, 0); put(bev, 77, 94, 0); put(brd, 77, 94, 0); put(brd, 76, 94, C_NAVY0)
  hline(bev, 2, 75, 100, stubDark)

  if isHover then
    -- Crisp 1px glowing rim inside outer border + 4 dainty corner sparkles
    hline(bev, 2, 75, 1, C_WHT)
    vline(bev, 1, 14, 93, edgeRim)
    vline(bev, 76, 14, 93, edgeRim)
    drawPixelSparkle(bev, 8,  16, C_WHT, edgeRim)
    drawPixelSparkle(bev, 69, 16, C_WHT, edgeRim)
    drawPixelSparkle(bev, 8,  89, C_WHT, edgeRim)
    drawPixelSparkle(bev, 69, 89, C_WHT, edgeRim)
  end
end

-- (21..24) T_UI_EndCard & _Hover / T_UI_EndCardSafe & _Hover (80x104, center 16,18,48,68)
buildNineSlice("T_UI_EndCard",           80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,false,false) end)
buildNineSlice("T_UI_EndCard_Hover",     80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,false,true)  end)
buildNineSlice("T_UI_EndCardSafe",       80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,true, false) end)
buildNineSlice("T_UI_EndCardSafe_Hover", 80, 104, 16, 18, 48, 68, function(s,f,v,b) drawPunchTicket(s,f,v,b,true, true)  end)

-- (25) T_UI_KeycapNormal (88x22 native -> 176x44 @ 2x, exact 1:1 with Size_ShiftKeycap=176x44!)
--      center=(16, 12, 56, 2) -> margins=(0.18182, 0.54545, 0.18182, 0.36364)
--      LED sits strictly inside top-right unstretched corner (y=6..9 < 12) -> ZERO vertical distortion!
buildNineSlice("T_UI_KeycapNormal", 88, 22, 16, 12, 56, 2, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 86, 20, 2, 1, 1)
  -- Outer PBT keycap skirt [0..86, 0..20]
  for y = 0, 20 do
    for x = 0, 86 do
      if insideChamfer(x, y, 0, 0, 86, 20, 2) then
        local dx = math.min(x, 86 - x)
        local dy = math.min(y, 20 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, C_NAVY0)
        elseif y >= 17 or x >= 83 then
          put(bev, x, y, C_PAPER_D)
        else
          put(bev, x, y, C_PAPER_M)
        end
      end
    end
  end
  -- Raised tactile warm-ivory keycap top plateau [4..82, 2..15]
  for y = 2, 15 do
    for x = 4, 82 do
      if insideChamfer(x, y, 4, 2, 82, 15, 1) then
        put(fill, x, y, C_PAPER_L)
        put(bev, x, y, 0)
        if y == 2 or x == 4 then
          put(bev, x, y, C_PAPER_HI)
        elseif y == 15 or x == 82 then
          put(bev, x, y, C_PAPER_M)
        end
      end
    end
  end
  -- Subtle sculpted corner slope creases (strictly inside left/right 16px corners!)
  put(bev, 3, 16, C_PAPER_HI); put(bev, 2, 17, C_PAPER_HI); put(bev, 1, 18, C_PAPER_HI)
  put(bev, 83, 16, C_SLATE_D); put(bev, 84, 17, C_SLATE_D); put(bev, 85, 18, C_SLATE_D)
  put(bev, 2, 1, C_PAPER_HI); put(bev, 84, 1, C_PAPER_D)

  -- Crisp glowing cyan LED indicator strictly in top-right unstretched corner (x=75..79, y=6..9 < 12!)
  fillRect(bev, 75, 6, 79, 9, C_NAVY0)
  fillRect(bev, 76, 7, 78, 8, C_CYAN_M)
  put(bev, 76, 7, C_WHT); put(bev, 77, 7, C_CYAN_HI)
end)

-- (26) T_UI_KeycapDark (88x22 native -> 176x44 @ 2x, center=(16, 12, 56, 2))
--      Depressed (+2px) sleek crimson-gold PBT SHIFT keycap with glowing red LED (y=8..11 < 12)!
buildNineSlice("T_UI_KeycapDark", 88, 22, 16, 12, 56, 2, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 86, 20, 2, 1, 1)
  for y = 0, 20 do
    for x = 0, 86 do
      if insideChamfer(x, y, 0, 0, 86, 20, 2) then
        local dx = math.min(x, 86 - x)
        local dy = math.min(y, 20 - y)
        if dx == 0 or dy == 0 or (dx + dy) == 2 then
          put(brd, x, y, C_PLUM0)
        elseif y == 1 or x == 1 or x == 85 then
          put(bev, x, y, C_RED_HI) -- glowing crimson switch rim
        elseif y <= 3 then
          put(bev, x, y, C_RED_DD) -- depressed top recess
        elseif y >= 18 or x >= 83 then
          put(bev, x, y, C_BRASS_D)
        else
          put(bev, x, y, C_BRASS_M)
        end
      end
    end
  end
  -- Physically depressed (+2px down) blazing gold keycap face [4..82, 4..17]
  for y = 4, 17 do
    for x = 4, 82 do
      if insideChamfer(x, y, 4, 4, 82, 17, 1) then
        put(fill, x, y, C_BRASS_L)
        put(bev, x, y, 0)
        if y == 4 or x == 4 then
          put(bev, x, y, C_BRASS_HI)
        elseif y == 17 or x == 82 then
          put(bev, x, y, C_BRASS_M)
        end
      end
    end
  end
  put(bev, 3, 18, C_BRASS_HI); put(bev, 2, 19, C_BRASS_HI)
  put(bev, 83, 18, C_RED_DD);  put(bev, 84, 19, C_RED_DD)

  -- Blazing crimson-white active LED shifted +2px down (x=75..79, y=8..11 < 12!)
  fillRect(bev, 75, 8, 79, 11, C_RED_DD)
  fillRect(bev, 76, 9, 78, 10, C_RED_HI)
  put(bev, 76, 9, C_WHT); put(bev, 77, 9, C_BRASS_HI)
end)

-- (27) T_UI_BadgeNormal (64x32 native -> 128x64 @ 2x, center=(12, 8, 40, 16))
--      Slim sleek dark-navy corporate desk nameplate: 1px ink + 1px steel eyebrow, no bulky bolts!
buildNineSlice("T_UI_BadgeNormal", 64, 32, 12, 8, 40, 16, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 62, 30, 2, 1, 1)
  drawChamferBox(fill, bev, brd, 0, 0, 62, 30, 2, 1, 1, C_NAVY1, C_STEEL1, C_NAVY0, C_NAVY0)
  hline(bev, 3, 59, 1, C_STEEL2)
  hline(fill, 2, 60, 2, C_NAVY2)
  -- Tiny refined 1px corner micro-pins (strictly inside 12x8 corners, zero chunkiness!)
  put(bev, 3, 3, C_BRASS_L); put(bev, 59, 3, C_BRASS_L)
end)

-- (28) T_UI_BadgeTarget (64x32 native -> 128x64 @ 2x, center=(12, 8, 40, 16))
buildNineSlice("T_UI_BadgeTarget", 64, 32, 12, 8, 40, 16, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 62, 30, 2, 1, 1)
  drawChamferBox(fill, bev, brd, 0, 0, 62, 30, 2, 1, 1, C_RED_DD, C_BRASS_L, C_RED_HI, C_PLUM0)
  -- Dainty 3px crimson-gold target corner brackets strictly inside 12x8 corners
  for d = 0, 3 do
    local c = (d == 0) and C_BRASS_HI or C_RED_HI
    put(bev, 3 + d, 3, c);  put(bev, 3, 3 + d, c)
    put(bev, 59 - d, 3, c); put(bev, 59, 3 + d, c)
    put(bev, 3 + d, 27, c);  put(bev, 3, 27 - d, c)
    put(bev, 59 - d, 27, c); put(bev, 59, 27 - d, c)
  end
end)

-- (29) T_UI_ChoiceKeep (96x48, center 16,12,64,24)
buildNineSlice("T_UI_ChoiceKeep", 96, 48, 16, 12, 64, 24, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 93, 45, 2, 2, 2)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 45, 2, 1, 1, C_NAVY2, C_STEEL2, C_NAVY0, C_NAVY0)
  hline(bev, 4, 89, 1, C_CYAN_HI)
  hline(fill, 2, 91, 43, C_NAVY1)
  vline(bev, 3, 4, 41, C_CYAN_M)
  put(bev, 89, 4, C_CYAN_HI); put(bev, 89, 41, C_STEEL1)
end)

-- (30) T_UI_ChoiceShift (96x48, center 16,12,64,24)
buildNineSlice("T_UI_ChoiceShift", 96, 48, 16, 12, 64, 24, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 93, 45, 2, 2, 2)
  drawChamferBox(fill, bev, brd, 0, 0, 93, 45, 2, 1, 1, C_PLUM2, C_RED_HI, C_RED_DD, C_PLUM0)
  hline(bev, 4, 89, 1, C_BRASS_L)
  hline(fill, 2, 91, 43, C_PLUM0)
  vline(bev, 3, 4, 41, C_BRASS_L)
  vline(bev, 4, 4, 41, C_RED_HI)
  put(bev, 89, 4, C_BRASS_HI); put(bev, 89, 41, C_RED_HI)
end)

-- (31) T_UI_BtnConfirm (64x32, center 14,8,36,14)
buildNineSlice("T_UI_BtnConfirm", 64, 32, 14, 8, 36, 14, function(shd, fill, bev, brd)
  drawSoftPixelShadow(shd, 0, 0, 62, 30, 2, 1, 1)
  drawChamferBox(fill, bev, brd, 0, 0, 62, 30, 2, 1, 1, C_BRASS_L, C_BRASS_HI, C_BRASS_D, C_NAVY0)
  -- Sleeker 2px raised bottom lip (y=27..28, down from chunky 4px!)
  hline(bev, 2, 60, 27, C_BRASS_M)
  hline(bev, 2, 60, 28, C_BRASS_D)
  hline(bev, 3, 59, 1, C_WHT)
  put(bev, 4, 4, C_WHT); put(bev, 58, 4, C_WHT)
end)

-- (32) T_UI_GaugeTrack (48x24 @ 1x native, center 8,6,32,12)
buildNineSlice("T_UI_GaugeTrack", 48, 24, 8, 6, 32, 12, function(shd, fill, bev, brd)
  drawChamferBox(fill, bev, brd, 0, 0, 47, 23, 2, 1, 1, C_NAVY0, C_NAVY0, C_NAVY3, C_NAVY0)
  hline(bev, 2, 45, 1, C_NAVY1)
  hline(bev, 2, 45, 22, C_STEEL1)
end)

-- (33) T_UI_ChipPill (32x20 @ 1x native, center 8,6,16,8)
--      Softened 1px deep-navy (#161B2E) rim + clean white tintable face (no heavy bottom gray band!)
buildNineSlice("T_UI_ChipPill", 32, 20, 8, 6, 16, 8, function(shd, fill, bev, brd)
  drawChamferBox(fill, bev, brd, 0, 0, 31, 19, 2, 1, 0, C_WHT, C_WHT, C_SLATE_L, C_NAVY1)
  hline(bev, 3, 28, 18, C_SLATE_L)
end)

-- (34) T_UI_DividerDashed (64x6, center 12,2,40,1)
buildNineSlice("T_UI_DividerDashed", 64, 6, 12, 2, 40, 1, function(shd, fill, bev, brd)
  hline(bev, 5, 58, 2, C_BRASS_M)
  hline(bev, 10, 53, 2, C_BRASS_L)
  hline(bev, 5, 58, 3, C_NAVY2)
  local function drawEndCap(cx)
    put(bev, cx, 1, C_BRASS_HI)
    put(bev, cx - 1, 2, C_BRASS_L); put(bev, cx, 2, C_WHT); put(bev, cx + 1, 2, C_BRASS_M)
    put(bev, cx, 3, C_BRASS_D)
  end
  drawEndCap(4)
  drawEndCap(59)
end)

print("ALL_34_V4_DEWEIGHTED_UI_ASSETS_COMPLETE")
