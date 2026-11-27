-- ============================================================================
-- Shift Happens - V5 Juice & Ace-Attorney-Inspired Comic Impact VFX Kit
-- Palette: shift_comic48.pal | Strict 2x pixel lock | Zero semi-transparency
-- Assets:
--   1. T_VFX_ShiftStampBurst (180x88 -> 360x176 @ 2x)  Spiky comic shout burst
--   2. T_VFX_ImpactLines_A   (160x90 -> 320x180 @ 2x)  Edge speedlines frame A
--   3. T_VFX_ImpactLines_B   (160x90 -> 320x180 @ 2x)  Edge speedlines frame B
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

local comicPal = Palette{ fromFile = PAL_FILE }

local C_BLACK     = px("#0B0E1A")
local C_PLUM0     = px("#14071F")
local C_RED_HI    = px("#FF3B5C")
local C_RED_M     = px("#C91F37")
local C_RED_D     = px("#8A1428")
local C_ORANGE    = px("#F76707")
local C_GOLD      = px("#FFCA47")
local C_GOLD_HI   = px("#FFF3B0")
local C_WHT       = px("#FFFDF7")
local C_TRUE_WHT  = px("#FFFFFF")

local BAYER4 = {
  {  0,  8,  2, 10 },
  { 12,  4, 14,  6 },
  {  3, 11,  1,  9 },
  { 15,  7, 13,  5 },
}

local function bayerThreshold(x, y)
  return BAYER4[(y % 4) + 1][(x % 4) + 1] / 16.0
end

local function put(img, x, y, c)
  if x >= 0 and x < img.width and y >= 0 and y < img.height then
    img:drawPixel(x, y, c)
  end
end

local function isOpaque(img, x, y)
  if x < 0 or x >= img.width or y < 0 or y >= img.height then return false end
  return app.pixelColor.rgbaA(img:getPixel(x, y)) > 0
end

local function buildSprite2x(name, w, h, builder)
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

  spr:saveAs(UI_ASE_DIR .. name .. ".aseprite")

  -- Export strict 2x nearest-neighbor PNG matching PixelUI_V2 pipeline
  spr:resize(w * 2, h * 2)
  spr:saveCopyAs(PNG_OUT_DIR .. name .. ".png")
  spr:close()
  print(string.format("Built %-24s native=%dx%d export=%dx%d", name, w, h, w * 2, h * 2))
end

-- ============================================================================
-- 1. T_VFX_ShiftStampBurst (180x88 -> 360x176 @ 2x)
--    Asymmetric 18-spike Ace-Attorney-style jagged comic explosion bubble:
--    - Thick crisp #0B0E1A pixel outer border + hard offset shadow
--    - Vibrant crimson spiky outer ring (#FF3B5C / #C91F37)
--    - Luminous brass-gold inner core (#FFCA47 -> #FFF3B0 center) with clean text room
-- ============================================================================
local function pointInPoly(px0, py0, poly)
  local inside = false
  local n = #poly
  local j = n
  for i = 1, n do
    local xi, yi = poly[i][1], poly[i][2]
    local xj, yj = poly[j][1], poly[j][2]
    local intersect = ((yi > py0) ~= (yj > py0)) and
      (px0 < (xj - xi) * (py0 - yi) / ((yj - yi) + 1e-9) + xi)
    if intersect then inside = not inside end
    j = i
  end
  return inside
end

local function makeBurstPoly(cx, cy, rxOut, ryOut, rxIn, ryIn, spikes, seedPhase)
  local poly = {}
  local total = spikes * 2
  for i = 0, total - 1 do
    local a = (i / total) * math.pi * 2.0 + seedPhase
    local isPeak = (i % 2 == 0)
    -- Subtle controlled asymmetry so it feels hand-inked comic rather than sterile gear
    local jitter = 1.0 + 0.08 * math.sin(i * 2.7 + seedPhase * 3.0)
    local horizBoost = 1.0 + 0.07 * math.abs(math.cos(a))
    local rx = (isPeak and rxOut or rxIn) * jitter * horizBoost
    local ry = (isPeak and ryOut or ryIn) * jitter
    table.insert(poly, { cx + math.cos(a) * rx, cy + math.sin(a) * ry })
  end
  return poly
end

buildSprite2x("T_VFX_ShiftStampBurst", 180, 88, function(shd, fill, bev, brd)
  local cx, cy = 88.5, 42.5
  local outerPoly = makeBurstPoly(cx, cy, 80.0, 38.0, 62.0, 26.5, 16, 0.12)
  local midPoly   = makeBurstPoly(cx, cy, 71.0, 32.5, 57.5, 24.0, 16, 0.12)
  local corePoly  = makeBurstPoly(cx, cy, 64.0, 28.0, 53.5, 22.0, 16, 0.12)

  local maskOuter = Image(180, 88, ColorMode.RGB); maskOuter:clear(0)

  -- Fill outer crimson burst + orange-gold inner burst + cream-gold bright center
  for y = 0, 87 do
    for x = 0, 179 do
      if pointInPoly(x + 0.5, y + 0.5, outerPoly) then
        put(maskOuter, x, y, C_BLACK)
        local inCore = pointInPoly(x + 0.5, y + 0.5, corePoly)
        local inMid  = pointInPoly(x + 0.5, y + 0.5, midPoly)
        if inCore then
          local nx = (x - cx) / 56.0
          local ny = (y - cy) / 22.0
          local dist = math.sqrt(nx * nx + ny * ny)
          if dist < 0.62 then
            put(fill, x, y, C_GOLD_HI)
          elseif dist < 0.86 then
            if bayerThreshold(x, y) < (0.86 - dist) / 0.24 then
              put(fill, x, y, C_GOLD_HI)
            else
              put(fill, x, y, C_GOLD)
            end
          else
            put(fill, x, y, C_GOLD)
          end
        elseif inMid then
          if bayerThreshold(x, y) < 0.35 then
            put(fill, x, y, C_ORANGE)
          else
            put(fill, x, y, C_RED_HI)
          end
        else
          -- Outer spikes: bright crimson top/left, deeper crimson bottom/right
          if (y - cy) > 8 then
            put(fill, x, y, C_RED_M)
          else
            put(fill, x, y, C_RED_HI)
          end
        end
      end
    end
  end

  -- Crisp 2px hard-pixel drop shadow offset (+3, +3) strictly opaque (0 semi-alpha!)
  for y = 0, 87 do
    for x = 0, 179 do
      if isOpaque(maskOuter, x, y) then
        put(shd, x + 3, y + 3, C_BLACK)
        put(shd, x + 2, y + 2, C_PLUM0)
      end
    end
  end

  -- Crisp 2px thick black comic silhouette border around outer starburst
  for y = 0, 87 do
    for x = 0, 179 do
      if not isOpaque(maskOuter, x, y) then
        local touch1 = isOpaque(maskOuter, x-1, y) or isOpaque(maskOuter, x+1, y) or
                       isOpaque(maskOuter, x, y-1) or isOpaque(maskOuter, x, y+1)
        local touch2 = isOpaque(maskOuter, x-2, y) or isOpaque(maskOuter, x+2, y) or
                       isOpaque(maskOuter, x, y-2) or isOpaque(maskOuter, x, y+2) or
                       isOpaque(maskOuter, x-1, y-1) or isOpaque(maskOuter, x+1, y-1) or
                       isOpaque(maskOuter, x-1, y+1) or isOpaque(maskOuter, x+1, y+1)
        if touch1 or touch2 then
          put(brd, x, y, C_BLACK)
        end
      end
    end
  end

  -- Crisp 1px inner ink ring along the gold/crimson seam for graphic punch
  for y = 1, 86 do
    for x = 1, 178 do
      if pointInPoly(x + 0.5, y + 0.5, corePoly) then
        local edge = (not pointInPoly(x - 0.5, y + 0.5, corePoly)) or
                     (not pointInPoly(x + 1.5, y + 0.5, corePoly)) or
                     (not pointInPoly(x + 0.5, y - 0.5, corePoly)) or
                     (not pointInPoly(x + 0.5, y + 1.5, corePoly))
        if edge then
          put(bev, x, y, C_BLACK)
        end
      end
    end
  end

  -- Crisp white comic highlight glints on upper-left inner edge + 4 dynamic floating spark diamonds
  local sparks = {
    { 12, 10, C_GOLD_HI },
    { 167, 12, C_WHT },
    { 16, 75, C_RED_HI },
    { 164, 74, C_GOLD },
  }
  for _, sp in ipairs(sparks) do
    local sx, sy, sc = sp[1], sp[2], sp[3]
    put(bev, sx, sy, sc)
    put(bev, sx - 1, sy, sc); put(bev, sx + 1, sy, sc)
    put(bev, sx, sy - 1, sc); put(bev, sx, sy + 1, sc)
    put(brd, sx - 2, sy, C_BLACK); put(brd, sx + 2, sy, C_BLACK)
    put(brd, sx, sy - 2, C_BLACK); put(brd, sx, sy + 2, C_BLACK)
    put(brd, sx - 1, sy - 1, C_BLACK); put(brd, sx + 1, sy - 1, C_BLACK)
    put(brd, sx - 1, sy + 1, C_BLACK); put(brd, sx + 1, sy + 1, C_BLACK)
  end
end)

-- ============================================================================
-- 2 & 3. T_VFX_ImpactLines_A / T_VFX_ImpactLines_B (320x180 -> 640x360 @ 2x)
--    16:9 razor-sharp edge-only radial manga speedlines (hollow 78% center keeps
--    colleagues, whiteboard, desktop IM & player portrait cleanly unobstructed!)
--    Alternating 2 frames with crisp opaque black/crimson/gold tapered needles.
-- ============================================================================
local function buildImpactLines(name, phaseOffset)
  buildSprite2x(name, 320, 180, function(shd, fill, bev, brd)
    local cx, cy = 159.5, 89.5
    local rayCount = 44

    for y = 0, 179 do
      for x = 0, 319 do
        local dx = (x + 0.5) - cx
        local dy = (y + 0.5) - cy
        -- Elliptical normalized distance from screen center (1.0 = screen edge)
        local ex = dx / 160.0
        local ey = dy / 90.0
        local r = math.sqrt(ex * ex + ey * ey)

        -- Keep central 78% completely transparent so characters, IM & whiteboard stay unobstructed!
        if r >= 0.78 then
          local ang = math.atan(dy, dx) -- -pi..pi
          if ang < 0 then ang = ang + math.pi * 2.0 end
          local sector = (ang / (math.pi * 2.0)) * rayCount + phaseOffset
          local idx = math.floor(sector)
          local frac = sector - idx -- 0..1 inside ray cell
          local distFromRayCenter = math.abs(frac - 0.5) * 2.0 -- 0 at spike tip, 1 at gap

          -- Per-ray deterministic variation in reach & thickness
          local h1 = math.sin(idx * 12.9898 + phaseOffset * 41.3) * 43758.5453
          local randVal = h1 - math.floor(h1)
          local reachStart = 0.78 + randVal * 0.18 -- needle starts between r=0.78..0.96

          if r >= reachStart then
            local t = (r - reachStart) / math.max(0.08, 1.40 - reachStart) -- 0 at tip -> 1 at corner
            local halfWidth = 0.08 + t * 0.44 -- sleek razor-sharp manga needle widening toward border

            if distFromRayCenter <= halfWidth then
              -- Color alternation: crisp ink black, vivid crimson, bright gold accent
              local mod5 = idx % 5
              if mod5 == 0 then
                put(fill, x, y, C_RED_HI)
                if distFromRayCenter > halfWidth - 0.12 then
                  put(brd, x, y, C_BLACK)
                end
              elseif mod5 == 2 then
                put(fill, x, y, C_GOLD)
                if distFromRayCenter > halfWidth - 0.14 then
                  put(brd, x, y, C_BLACK)
                end
              elseif mod5 == 4 then
                put(fill, x, y, C_RED_D)
              else
                put(fill, x, y, C_BLACK)
                if t > 0.65 and distFromRayCenter < 0.10 then
                  put(bev, x, y, C_TRUE_WHT)
                end
              end
            end
          end
        end
      end
    end
  end)
end

buildImpactLines("T_VFX_ImpactLines_A", 0.0)
buildImpactLines("T_VFX_ImpactLines_B", 0.52)

print("V5_JUICE_VFX_DONE")
