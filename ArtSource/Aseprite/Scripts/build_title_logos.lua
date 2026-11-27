-- build_title_logos.lua
-- Generates dual-state pixel Title Logos for Shift Happens in Aseprite CLI:
--   1. T_UI_TitleLogo_Normal (320x120 -> 2x 640x240) - "我爱上班" Retro Corporate Honor Plaque
--   2. T_UI_TitleLogo_Dark   (320x120 -> 2x 640x240) - "谁爱上谁上！" Comic Starburst Rebellion Plaque
-- Palette: E:/SHIFT/ArtSource/Aseprite/Palette/shift_comic48.pal (strict 48-color indexed palette)

local PALETTE_PATH = "E:/SHIFT/ArtSource/Aseprite/Palette/shift_comic48.pal"
local GLYPHS_PATH  = "E:/SHIFT/ArtSource/Aseprite/Scripts/title_logo_glyphs.lua"
local SRC_OUT_DIR  = "E:/SHIFT/ArtSource/Aseprite/UI"
local PNG_OUT_DIR  = "E:/SHIFT/Saved/Imports/PixelUI_V2"

local GLYPHS = dofile(GLYPHS_PATH)

local comicPal = Palette{ fromFile = PALETTE_PATH }

local function palRGBA(idx)
  if idx == 0 then return 0 end
  local col = comicPal:getColor(idx)
  return app.pixelColor.rgba(col.red, col.green, col.blue, col.alpha)
end

-- Exact RGBA pixel values pulled 1:1 from shift_comic48.pal (0-based indices)
local C = {
  TRANS        = palRGBA(0),
  BLACK        = palRGBA(1),
  INK_DARK     = palRGBA(2),   -- #0B0E1A
  PANEL_BG     = palRGBA(3),   -- #161B2E
  PANEL_MID    = palRGBA(4),   -- #222B45
  PANEL_LIGHT  = palRGBA(5),   -- #344269
  STEEL_LIGHT  = palRGBA(6),   -- #5A78A8
  STEEL_HI     = palRGBA(7),   -- #8AB4E8
  PAPER_DARK   = palRGBA(8),   -- #B8AA8E
  PAPER_SHADE  = palRGBA(9),   -- #E2D9C2
  PAPER_CREAM  = palRGBA(10),  -- #F5EFE0
  PAPER_HI     = palRGBA(11),  -- #FFFDF7
  BRASS_DARK   = palRGBA(12),  -- #7C4308
  BRASS_MID    = palRGBA(13),  -- #D97706
  BRASS_GOLD   = palRGBA(14),  -- #FFCA47
  BRASS_HI     = palRGBA(15),  -- #FFF3B0
  SKY_DARK     = palRGBA(16),  -- #164E63
  SKY          = palRGBA(17),  -- #22B8CF
  SKY_LIGHT    = palRGBA(18),  -- #99E9F2
  GREEN_DARK   = palRGBA(19),  -- #14532D
  GREEN        = palRGBA(20),  -- #38B764
  LIME         = palRGBA(21),  -- #A7F070
  ORANGE_DARK  = palRGBA(22),  -- #7C2D12
  ORANGE       = palRGBA(23),  -- #F76707
  ORANGE_LIGHT = palRGBA(24),  -- #FFC078
  CRIMSON_DEEP = palRGBA(25),  -- #450B16
  CRIMSON_DARK = palRGBA(26),  -- #8A1428
  CRIMSON      = palRGBA(27),  -- #C91F37
  RED          = palRGBA(28),  -- #FF3B5C
  PINK         = palRGBA(29),  -- #FF8FA3
  PLUM_DEEP    = palRGBA(30),  -- #14071F
  PLUM_BG      = palRGBA(31),  -- #241034
  PLUM_MID     = palRGBA(32),  -- #3B1533
  VIOLET_DARK  = palRGBA(33),  -- #5E189C
  PURPLE       = palRGBA(34),  -- #9B5DE5
  VIOLET_HI    = palRGBA(35),  -- #C77DFF
  DIM          = palRGBA(36),  -- #475569
  MUTED        = palRGBA(37),  -- #8B9BB4
  SLATE_LIGHT  = palRGBA(38),  -- #CBD5E1
  WHITE        = palRGBA(39),  -- #FFFFFF
  OCEAN_DARK   = palRGBA(40),  -- #183153
  OCEAN_BLUE   = palRGBA(41),  -- #2E6A96
  OCEAN_HI     = palRGBA(42),  -- #48A9E6
  COFFEE_DARK  = palRGBA(43),  -- #4A2C1D
  COFFEE_MID   = palRGBA(44),  -- #8C5A3C
  COFFEE_LIGHT = palRGBA(45),  -- #D9A773
  CORAL        = palRGBA(46),  -- #FF7F50
  MINT         = palRGBA(47),  -- #5EEAD4
}

-- Drawing primitives
local function pset(img, x, y, col)
  local ix = math.floor(x)
  local iy = math.floor(y)
  if ix >= 0 and ix < img.width and iy >= 0 and iy < img.height then
    img:drawPixel(ix, iy, col)
  end
end

local function pget(img, x, y)
  local ix = math.floor(x)
  local iy = math.floor(y)
  if ix >= 0 and ix < img.width and iy >= 0 and iy < img.height then
    return img:getPixel(ix, iy)
  end
  return 0
end

local function fillRect(img, x, y, w, h, col)
  for py = y, y + h - 1 do
    for px = x, x + w - 1 do
      pset(img, px, py, col)
    end
  end
end

local function fillChamferRect(img, x, y, w, h, cut, col)
  local x2 = x + w - 1
  local y2 = y + h - 1
  for py = y, y2 do
    for px = x, x2 do
      local dxL = px - x
      local dxR = x2 - px
      local dyT = py - y
      local dyB = y2 - py
      local ok = true
      if dxL + dyT < cut then ok = false end
      if dxR + dyT < cut then ok = false end
      if dxL + dyB < cut then ok = false end
      if dxR + dyB < cut then ok = false end
      if ok then
        pset(img, px, py, col)
      end
    end
  end
end

local function fillDitherRect(img, x, y, w, h, colA, colB)
  for py = y, y + h - 1 do
    for px = x, x + w - 1 do
      if ((px + py) % 2) == 0 then
        pset(img, px, py, colA)
      else
        pset(img, px, py, colB)
      end
    end
  end
end

local function drawLine(img, x0, y0, x1, y1, col, thickness)
  thickness = thickness or 1
  local dx = math.abs(x1 - x0)
  local sx = x0 < x1 and 1 or -1
  local dy = -math.abs(y1 - y0)
  local sy = y0 < y1 and 1 or -1
  local err = dx + dy
  local r = math.floor((thickness - 1) / 2)
  while true do
    if thickness <= 1 then
      pset(img, x0, y0, col)
    else
      fillRect(img, x0 - r, y0 - r, thickness, thickness, col)
    end
    if x0 == x1 and y0 == y1 then break end
    local e2 = 2 * err
    if e2 >= dy then err = err + dy; x0 = x0 + sx end
    if e2 <= dx then err = err + dx; y0 = y0 + sy end
  end
end

local function fillCircle(img, cx, cy, r, col)
  local r2 = r * r
  for py = math.floor(cy - r), math.ceil(cy + r) do
    for px = math.floor(cx - r), math.ceil(cx + r) do
      local dx = px - cx
      local dy = py - cy
      if dx * dx + dy * dy <= r2 then
        pset(img, px, py, col)
      end
    end
  end
end

local function fillPoly(img, pts, col)
  local minY, maxY = 9999, -9999
  for _, p in ipairs(pts) do
    if p[2] < minY then minY = p[2] end
    if p[2] > maxY then maxY = p[2] end
  end
  minY = math.max(0, math.floor(minY))
  maxY = math.min(img.height - 1, math.ceil(maxY))
  local n = #pts
  for y = minY, maxY do
    local nodes = {}
    local j = n
    for i = 1, n do
      local yi, yj = pts[i][2], pts[j][2]
      local xi, xj = pts[i][1], pts[j][1]
      if (yi < y and yj >= y) or (yj < y and yi >= y) then
        local x = xi + (y - yi) / (yj - yi) * (xj - xi)
        table.insert(nodes, x)
      end
      j = i
    end
    table.sort(nodes)
    for k = 1, #nodes, 2 do
      if nodes[k + 1] then
        local xStart = math.max(0, math.ceil(nodes[k]))
        local xEnd   = math.min(img.width - 1, math.floor(nodes[k + 1]))
        for x = xStart, xEnd do
          pset(img, x, y, col)
        end
      end
    end
  end
end

-- Outlines all non-zero pixels of srcImg onto dstImg (with radius 1 or 2), skipping pixels covered by clipImg if provided
local function addOutlineFromImage(srcImg, dstImg, outlineCol, radius, clipImg)
  radius = radius or 1
  local w, h = srcImg.width, srcImg.height
  local offsets = {}
  for dy = -radius, radius do
    for dx = -radius, radius do
      if not (dx == 0 and dy == 0) then
        if radius == 1 or (dx * dx + dy * dy <= radius * radius + 1) then
          table.insert(offsets, {dx, dy})
        end
      end
    end
  end
  for y = 0, h - 1 do
    for x = 0, w - 1 do
      if srcImg:getPixel(x, y) == 0 and (not clipImg or clipImg:getPixel(x, y) == 0) then
        local touch = false
        for _, off in ipairs(offsets) do
          local nx, ny = x + off[1], y + off[2]
          if nx >= 0 and nx < w and ny >= 0 and ny < h then
            if srcImg:getPixel(nx, ny) ~= 0 then
              touch = true
              break
            end
          end
        end
        if touch then
          pset(dstImg, x, y, outlineCol)
        end
      end
    end
  end
end

-- Helper to draw a monochrome glyph mask with 3D extrusion, outline, gradient fill, and top specular bevel
local function drawStylizedGlyph(img, rows, ox, oy, opts)
  local gh = #rows
  local gw = (gh > 0) and #rows[1] or 0
  if gw == 0 or gh == 0 then return end

  local function isSet(gx, gy)
    if gy < 1 or gy > gh or gx < 1 or gx > gw then return false end
    return rows[gy]:sub(gx, gx) == "#"
  end

  local extX = opts.extX or 2
  local extY = opts.extY or 3
  local outR = opts.outlineR or 2
  local outlineCol = opts.outlineCol or C.INK_DARK
  local extrudeCol = opts.extrudeCol or C.PANEL_BG
  local extrudeCol2 = opts.extrudeCol2 or extrudeCol

  -- 1. Build silhouette mask (body + extrusion) for clean crisp outer ink contour
  local minX = -outR
  local maxX = gw + math.max(0, extX) + outR
  local minY = -outR
  local maxY = gh + math.max(0, extY) + outR

  local solid = {}
  local function setSolid(x, y)
    solid[y * 1024 + x] = true
  end
  local function getSolid(x, y)
    return solid[y * 1024 + x] == true
  end

  for gy = 1, gh do
    for gx = 1, gw do
      if isSet(gx, gy) then
        setSolid(gx, gy)
        for s = 1, math.max(math.abs(extX), math.abs(extY)) do
          local sx = gx + math.floor(extX * s / math.max(1, math.max(math.abs(extX), math.abs(extY))) + 0.5)
          local sy = gy + math.floor(extY * s / math.max(1, math.max(math.abs(extX), math.abs(extY))) + 0.5)
          setSolid(sx, sy)
        end
      end
    end
  end

  -- Paint ink outline
  for y = minY, maxY do
    for x = minX, maxX do
      if not getSolid(x, y) then
        local hit = false
        for dy = -outR, outR do
          for dx = -outR, outR do
            if (dx * dx + dy * dy <= outR * outR + 1) and getSolid(x + dx, y + dy) then
              hit = true
              break
            end
          end
          if hit then break end
        end
        if hit then
          pset(img, ox + x - 1, oy + y - 1, outlineCol)
        end
      end
    end
  end

  -- 2. Paint 3D extrusion block
  local steps = math.max(math.abs(extX), math.abs(extY))
  for s = steps, 1, -1 do
    local col = (s >= steps) and extrudeCol2 or extrudeCol
    local dx = math.floor(extX * s / math.max(1, steps) + 0.5)
    local dy = math.floor(extY * s / math.max(1, steps) + 0.5)
    for gy = 1, gh do
      for gx = 1, gw do
        if isSet(gx, gy) then
          pset(img, ox + gx - 1 + dx, oy + gy - 1 + dy, col)
        end
      end
    end
  end

  -- 3. Paint foreground face with gradient + crisp top bevel highlight
  for gy = 1, gh do
    local t = (gy - 1) / math.max(1, gh - 1)
    for gx = 1, gw do
      if isSet(gx, gy) then
        local col = opts.fillFn(gx, gy, t, isSet)
        pset(img, ox + gx - 1, oy + gy - 1, col)
      end
    end
  end
end

local function drawMaskSimple(img, rows, ox, oy, col, shadowCol)
  local gh = #rows
  local gw = (gh > 0) and #rows[1] or 0
  if shadowCol then
    for gy = 1, gh do
      for gx = 1, gw do
        if rows[gy]:sub(gx, gx) == "#" then
          pset(img, ox + gx, oy + gy, shadowCol)
        end
      end
    end
  end
  for gy = 1, gh do
    for gx = 1, gw do
      if rows[gy]:sub(gx, gx) == "#" then
        pset(img, ox + gx - 1, oy + gy - 1, col)
      end
    end
  end
end

-- Create 4-layer RGB sprite aligned to shift_comic48.pal (draw first, commit cels on save)
local function createLogoSprite(w, h)
  local spr = Sprite(w, h, ColorMode.RGB)
  spr:setPalette(comicPal)

  local l1 = spr.layers[1]; l1.name = "01_DropShadow"
  local l2 = spr:newLayer(); l2.name = "02_FillAndDither"
  local l3 = spr:newLayer(); l3.name = "03_BevelAndDetails"
  local l4 = spr:newLayer(); l4.name = "04_PixelBorder"

  local imgs = {}
  for idx = 1, 4 do
    local img = Image(w, h, ColorMode.RGB)
    img:clear(0)
    imgs[idx] = img
  end
  return { spr = spr, layers = {l1, l2, l3, l4}, imgs = imgs }, imgs[1], imgs[2], imgs[3], imgs[4]
end

local function saveAndExport2x(ctx, baseName)
  local spr = ctx.spr
  for idx = 1, 4 do
    spr:newCel(ctx.layers[idx], 1, ctx.imgs[idx])
  end
  local srcPath = SRC_OUT_DIR .. "/" .. baseName .. ".aseprite"
  local pngPath = PNG_OUT_DIR .. "/" .. baseName .. ".png"
  spr:saveAs(srcPath)

  spr:resize(spr.width * 2, spr.height * 2)
  spr:saveCopyAs(pngPath)
  spr:close()
  print("Exported " .. baseName .. " -> " .. pngPath)
end

-- =============================================================================
-- 1. T_UI_TitleLogo_Normal: "我爱上班" Retro Corporate Honor Plaque (320x120)
-- =============================================================================
local function buildNormalLogo()
  local W, H = 320, 120
  local spr, imgShadow, imgFill, imgDetail, imgBorder = createLogoSprite(W, H)

  -- Main corporate brass honor plaque bounds
  local px, py, pw, ph = 22, 23, 276, 86

  -- 01_DropShadow: crisp solid dark indigo drop shadow (+4, +5) + top badge shadow
  fillChamferRect(imgShadow, px + 4, py + 5, pw, ph, 7, C.INK_DARK)
  fillChamferRect(imgShadow, 96 + 3, 6 + 3, 128, 22, 4, C.INK_DARK)

  -- 02_FillAndDither: Brass outer frame + cream corporate stationery plaque interior
  fillChamferRect(imgFill, px, py, pw, ph, 7, C.BRASS_DARK)
  fillChamferRect(imgFill, px + 2, py + 2, pw - 4, ph - 4, 6, C.BRASS_MID)
  fillChamferRect(imgFill, px + 3, py + 3, pw - 6, ph - 6, 5, C.BRASS_GOLD)
  -- Top bright brass highlight strip
  fillRect(imgFill, px + 8, py + 3, pw - 16, 2, C.BRASS_HI)
  -- Bottom shaded brass edge
  fillRect(imgFill, px + 8, py + ph - 5, pw - 16, 2, C.BRASS_MID)

  -- Inner deep-ink trim & warm paper fill
  fillChamferRect(imgFill, px + 7, py + 7, pw - 14, ph - 14, 4, C.PANEL_BG)
  fillChamferRect(imgFill, px + 9, py + 9, pw - 18, ph - 18, 3, C.PAPER_CREAM)
  -- Warm cream top shine & bottom Bayer dither shading
  fillRect(imgFill, px + 12, py + 10, pw - 24, 5, C.PAPER_HI)
  fillDitherRect(imgFill, px + 11, py + ph - 22, pw - 22, 10, C.PAPER_CREAM, C.PAPER_SHADE)
  fillRect(imgFill, px + 11, py + ph - 13, pw - 22, 4, C.PAPER_SHADE)
  -- Subtle horizontal stationery ledger lines (very light warm shade)
  for ly = py + 24, py + ph - 24, 12 do
    for lx = px + 14, px + pw - 15 do
      if (lx % 2) == 0 then
        pset(imgFill, lx, ly, C.PAPER_SHADE)
      end
    end
  end

  -- 03_BevelAndDetails:
  -- (a) Decorative corner rivets on brass frame
  local rivets = {
    {px + 12, py + 12}, {px + pw - 14, py + 12},
    {px + 12, py + ph - 14}, {px + pw - 14, py + ph - 14},
  }
  for _, rv in ipairs(rivets) do
    fillRect(imgDetail, rv[1] - 1, rv[2] - 1, 4, 4, C.BRASS_DARK)
    fillRect(imgDetail, rv[1], rv[2], 2, 2, C.BRASS_GOLD)
    pset(imgDetail, rv[1], rv[2], C.BRASS_HI)
  end

  -- (b) Top "SHIFT HAPPENS" steel-navy nameplate badge
  local bx, by, bw, bh = 96, 6, 128, 22
  fillChamferRect(imgDetail, bx, by, bw, bh, 4, C.INK_DARK)
  fillChamferRect(imgDetail, bx + 2, by + 2, bw - 4, bh - 4, 3, C.PANEL_MID)
  fillRect(imgDetail, bx + 5, by + 2, bw - 10, 2, C.STEEL_LIGHT)
  fillRect(imgDetail, bx + 5, by + bh - 4, bw - 10, 2, C.PANEL_BG)
  -- Little brass studs flanking subtitle
  fillRect(imgDetail, bx + 7, by + 9, 3, 3, C.BRASS_GOLD)
  pset(imgDetail, bx + 7, by + 9, C.BRASS_HI)
  fillRect(imgDetail, bx + bw - 10, by + 9, 3, 3, C.BRASS_GOLD)
  pset(imgDetail, bx + bw - 10, by + 9, C.BRASS_HI)

  local subRows = GLYPHS["subtitle"]
  local subW = #subRows[1]
  local subH = #subRows
  drawMaskSimple(imgDetail, subRows, bx + math.floor((bw - subW) / 2), by + math.floor((bh - subH) / 2) - 1, C.BRASS_HI, C.INK_DARK)

  -- (c) Hero lettering: "我 爱 上 班" (48px Zpix glyphs)
  local normKeys = {"norm_0", "norm_1", "norm_2", "norm_3"}
  local gap = 7
  local totalW = 0
  for i, k in ipairs(normKeys) do
    totalW = totalW + #GLYPHS[k][1]
    if i < #normKeys then totalW = totalW + gap end
  end
  local curX = math.floor((W - totalW) / 2)
  local baseY = 43

  for idx, k in ipairs(normKeys) do
    local rows = GLYPHS[k]
    local isLove = (idx == 2) -- "爱" rendered in exuberant propaganda crimson-red!
    local yOff = (idx == 2) and -2 or 0
    drawStylizedGlyph(imgDetail, rows, curX, baseY + yOff, {
      extX = 2,
      extY = 3,
      outlineR = 2,
      outlineCol = C.PANEL_BG,
      extrudeCol = isLove and C.CRIMSON_DARK or C.OCEAN_DARK,
      extrudeCol2 = C.INK_DARK,
      fillFn = function(gx, gy, t, isSet)
        -- Top pixel bevel
        if not isSet(gx, gy - 1) then
          return isLove and C.PINK or C.STEEL_HI
        end
        if isLove then
          if t < 0.35 then return C.RED
          elseif t < 0.78 then return C.CRIMSON
          else return C.CRIMSON_DARK end
        else
          if t < 0.32 then return C.OCEAN_HI
          elseif t < 0.72 then return C.OCEAN_BLUE
          else return C.OCEAN_DARK end
        end
      end,
    })
    curX = curX + #rows[1] + gap
  end

  -- (d) Bottom corporate merit ribbon accent (centered under plaque)
  local rx, ry, rw, rh = 112, 102, 96, 13
  fillChamferRect(imgDetail, rx, ry, rw, rh, 3, C.INK_DARK)
  fillChamferRect(imgDetail, rx + 2, ry + 2, rw - 4, rh - 4, 2, C.GREEN_DARK)
  fillRect(imgDetail, rx + 4, ry + 2, rw - 8, 2, C.GREEN)
  -- Three bright gold excellence stars inside bottom pill
  local starXs = {132, 160, 188}
  for _, sx in ipairs(starXs) do
    local sy = ry + 6
    fillRect(imgDetail, sx - 1, sy - 1, 3, 3, C.BRASS_GOLD)
    pset(imgDetail, sx, sy - 2, C.BRASS_HI)
    pset(imgDetail, sx, sy + 2, C.BRASS_MID)
    pset(imgDetail, sx - 2, sy, C.BRASS_GOLD)
    pset(imgDetail, sx + 2, sy, C.BRASS_GOLD)
    pset(imgDetail, sx, sy, C.PAPER_HI)
  end
  -- Flanking brass chevrons inside ribbon
  for i = 0, 2 do
    pset(imgDetail, rx + 8 + i * 2, ry + 6, C.LIME)
    pset(imgDetail, rx + rw - 9 - i * 2, ry + 6, C.LIME)
  end

  -- (e) Left decorative "小红花" (Little Red Merit Flower) pinned at top-left corner!
  local fx, fy = 26, 26
  -- Green leaves underneath
  fillCircle(imgDetail, fx - 5, fy + 9, 5, C.INK_DARK)
  fillCircle(imgDetail, fx - 5, fy + 9, 3, C.GREEN)
  pset(imgDetail, fx - 6, fy + 8, C.LIME)
  fillCircle(imgDetail, fx + 7, fy + 9, 5, C.INK_DARK)
  fillCircle(imgDetail, fx + 7, fy + 9, 3, C.GREEN)
  pset(imgDetail, fx + 6, fy + 8, C.LIME)
  -- 5 petals (ink outline first, then bright red petals)
  local petals = {
    {0, -8}, {8, -2}, {5, 7}, {-5, 7}, {-8, -2}
  }
  for _, pt in ipairs(petals) do
    fillCircle(imgDetail, fx + pt[1], fy + pt[2], 6, C.INK_DARK)
  end
  for _, pt in ipairs(petals) do
    fillCircle(imgDetail, fx + pt[1], fy + pt[2], 4, C.CRIMSON)
    fillCircle(imgDetail, fx + pt[1] - 1, fy + pt[2] - 1, 2, C.RED)
    pset(imgDetail, fx + pt[1] - 1, fy + pt[2] - 2, C.PINK)
  end
  -- Smiling yellow flower center
  fillCircle(imgDetail, fx, fy, 5, C.BRASS_DARK)
  fillCircle(imgDetail, fx, fy, 4, C.BRASS_GOLD)
  pset(imgDetail, fx - 1, fy - 2, C.BRASS_HI)
  pset(imgDetail, fx - 2, fy - 1, C.INK_DARK) -- tiny cute eye
  pset(imgDetail, fx + 2, fy - 1, C.INK_DARK) -- tiny cute eye
  pset(imgDetail, fx - 1, fy + 1, C.INK_DARK)
  pset(imgDetail, fx,     fy + 2, C.INK_DARK)
  pset(imgDetail, fx + 1, fy + 1, C.INK_DARK)

  -- (f) Right decorative gleaming pixel thumbs-up / gold medal star at top-right corner
  local mx, my = 294, 27
  -- Ribbon tails
  fillRect(imgDetail, mx - 6, my + 7, 5, 11, C.INK_DARK)
  fillRect(imgDetail, mx - 5, my + 8, 3, 8, C.CRIMSON)
  fillRect(imgDetail, mx + 2, my + 7, 5, 11, C.INK_DARK)
  fillRect(imgDetail, mx + 3, my + 8, 3, 8, C.RED)
  -- Gold seal circle
  fillCircle(imgDetail, mx, my, 11, C.INK_DARK)
  fillCircle(imgDetail, mx, my, 9, C.BRASS_MID)
  fillCircle(imgDetail, mx, my, 7, C.BRASS_GOLD)
  fillCircle(imgDetail, mx - 1, my - 1, 5, C.BRASS_HI)
  -- Crisp check mark inside gold seal
  drawLine(imgDetail, mx - 4, my, mx - 1, my + 3, C.GREEN_DARK, 2)
  drawLine(imgDetail, mx - 1, my + 3, mx + 5, my - 3, C.GREEN_DARK, 2)
  drawLine(imgDetail, mx - 4, my - 1, mx - 1, my + 2, C.GREEN, 1)
  drawLine(imgDetail, mx - 1, my + 2, mx + 4, my - 3, C.GREEN, 1)

  -- Subtle sparkle glints on plaque corners
  local sparkles = {{50, 34}, {268, 92}, {304, 52}}
  for _, sp in ipairs(sparkles) do
    pset(imgDetail, sp[1], sp[2], C.WHITE)
    pset(imgDetail, sp[1] - 1, sp[2], C.BRASS_HI)
    pset(imgDetail, sp[1] + 1, sp[2], C.BRASS_HI)
    pset(imgDetail, sp[1], sp[2] - 1, C.BRASS_HI)
    pset(imgDetail, sp[1], sp[2] + 1, C.BRASS_HI)
  end

  -- 04_PixelBorder: outer crisp 2px silhouette ink border around plaque outer shell (clipped behind foreground ornaments)
  local mask = Image(W, H, ColorMode.RGB); mask:clear(0)
  fillChamferRect(mask, px, py, pw, ph, 7, C.WHITE)
  addOutlineFromImage(mask, imgBorder, C.INK_DARK, 2, imgDetail)

  saveAndExport2x(spr, "T_UI_TitleLogo_Normal")
end

-- =============================================================================
-- 2. T_UI_TitleLogo_Dark: "谁爱上谁上！" Comic Starburst Rebellion Plaque (320x120)
-- =============================================================================
local function buildDarkLogo()
  local W, H = 320, 120
  local spr, imgShadow, imgFill, imgDetail, imgBorder = createLogoSprite(W, H)

  -- Build jagged explosive comic starburst polygon centered at (160, 64)
  local cx, cy = 160, 64
  local outerPts = {}
  local midPts   = {}
  local innerPts = {}
  local spikeCount = 22
  for i = 0, spikeCount * 2 - 1 do
    local angle = (i / (spikeCount * 2)) * math.pi * 2.0 - math.pi / 2.0
    local isTip = (i % 2 == 0)
    -- Elongate horizontally to frame the wide 6-char slogan nicely
    local jitter = (((i * 37) % 7) - 3) * 0.018
    local rx = isTip and (150 + ((i % 4 == 0) and 6 or -2)) or 126
    local ry = isTip and (53 + ((i % 4 == 0) and 4 or -2)) or 41
    local ox = cx + math.cos(angle + jitter) * rx
    local oy = cy + math.sin(angle + jitter) * ry
    table.insert(outerPts, {ox, oy})

    local mrx = isTip and (rx - 7) or (rx - 4)
    local mry = isTip and (ry - 5) or (ry - 3)
    table.insert(midPts, {cx + math.cos(angle + jitter) * mrx, cy + math.sin(angle + jitter) * mry})

    local irx = isTip and (rx - 14) or (rx - 8)
    local iry = isTip and (ry - 10) or (ry - 6)
    table.insert(innerPts, {cx + math.cos(angle + jitter) * irx, cy + math.sin(angle + jitter) * iry})
  end

  local shadowPts = {}
  for _, p in ipairs(outerPts) do
    table.insert(shadowPts, {p[1] + 4, p[2] + 5})
  end

  -- 01_DropShadow
  fillPoly(imgShadow, shadowPts, C.PLUM_DEEP)

  -- 02_FillAndDither: Blazing crimson-red jagged outer rim + deep crimson mid + dark plum core
  fillPoly(imgFill, outerPts, C.RED)
  fillPoly(imgFill, midPts, C.CRIMSON)
  fillPoly(imgFill, innerPts, C.PLUM_BG)

  -- Comic radial halftone/dither energy ring inside inner core
  for y = 16, 112 do
    for x = 18, 302 do
      if imgFill:getPixel(x, y) == C.PLUM_BG then
        local nx = (x - cx) / 118.0
        local ny = (y - cy) / 36.0
        local d = math.sqrt(nx * nx + ny * ny)
        if d > 0.72 then
          if ((x + y) % 2) == 0 then
            pset(imgFill, x, y, C.PLUM_MID)
          end
        elseif d > 0.56 and ((x % 2 == 0) and (y % 2 == 0)) then
          pset(imgFill, x, y, C.PLUM_MID)
        end
      end
    end
  end

  -- Dynamic comic speed slashes inside dark core (violet & dark crimson)
  drawLine(imgFill, 42, 46, 86, 36, C.VIOLET_DARK, 2)
  drawLine(imgFill, 232, 34, 276, 46, C.VIOLET_DARK, 2)
  drawLine(imgFill, 48, 88, 92, 96, C.CRIMSON_DARK, 2)
  drawLine(imgFill, 224, 96, 274, 86, C.CRIMSON_DARK, 2)

  -- 03_BevelAndDetails:
  -- (a) Top crimson jagged "SHIFT HAPPENS" badge (exact same Y=6..28 as Normal so zero jump!)
  local bx, by, bw, bh = 96, 6, 128, 22
  fillChamferRect(imgDetail, bx, by, bw, bh, 4, C.INK_DARK)
  fillChamferRect(imgDetail, bx + 2, by + 2, bw - 4, bh - 4, 3, C.CRIMSON_DEEP)
  fillRect(imgDetail, bx + 5, by + 2, bw - 10, 2, C.RED)
  fillRect(imgDetail, bx + 5, by + bh - 4, bw - 10, 2, C.PLUM_DEEP)
  -- Electric violet sparks flanking subtitle
  fillRect(imgDetail, bx + 6, by + 9, 4, 3, C.BRASS_GOLD)
  pset(imgDetail, bx + 7, by + 8, C.WHITE)
  fillRect(imgDetail, bx + bw - 10, by + 9, 4, 3, C.BRASS_GOLD)
  pset(imgDetail, bx + bw - 9, by + 8, C.WHITE)

  local subRows = GLYPHS["subtitle"]
  local subW = #subRows[1]
  local subH = #subRows
  drawMaskSimple(imgDetail, subRows, bx + math.floor((bw - subW) / 2), by + math.floor((bh - subH) / 2) - 1, C.BRASS_GOLD, C.INK_DARK)

  -- (b) Hero lettering: "谁 爱 上 谁 上" (36px Zpix, bouncy comic stagger) + giant custom comic "！"
  local darkKeys = {"dark_0", "dark_1", "dark_2", "dark_3", "dark_4"}
  local yJitter  = {-3, 2, -2, 3, -2}
  local gap = 4
  local exclW = 16
  local totalW = exclW
  for i, k in ipairs(darkKeys) do
    totalW = totalW + #GLYPHS[k][1] + gap
  end
  local curX = math.floor((W - totalW) / 2) - 1
  local baseY = 48

  for idx, k in ipairs(darkKeys) do
    local rows = GLYPHS[k]
    drawStylizedGlyph(imgDetail, rows, curX, baseY + yJitter[idx], {
      extX = 3,
      extY = 4,
      outlineR = 2,
      outlineCol = C.INK_DARK,
      extrudeCol = C.CRIMSON_DARK,
      extrudeCol2 = C.CRIMSON_DEEP,
      fillFn = function(gx, gy, t, isSet)
        if not isSet(gx, gy - 1) then
          return C.WHITE
        end
        if t < 0.22 then return C.BRASS_HI
        elseif t < 0.54 then return C.BRASS_GOLD
        elseif t < 0.80 then return C.ORANGE
        else return C.RED end
      end,
    })
    curX = curX + #rows[1] + gap
  end

  -- Hand-crafted huge tilted comic "！" exclamation mark right beside "上"
  local exMask = Image(W, H, ColorMode.RGB); exMask:clear(0)
  local exX = curX + 2
  local exY = 41
  -- Top wedge bar (tilted right slightly)
  local exclBar = {
    {exX + 3, exY},
    {exX + 15, exY + 2},
    {exX + 9, exY + 28},
    {exX + 2, exY + 27},
  }
  fillPoly(exMask, exclBar, C.WHITE)
  -- Bottom punchy square-dot
  fillRect(exMask, exX + 1, exY + 32, 8, 8, C.WHITE)

  -- Draw outline + extrusion + blazing red-gold fill for "！"
  local exclExt = Image(W, H, ColorMode.RGB); exclExt:clear(0)
  for y = 38, 90 do
    for x = exX - 3, exX + 22 do
      if exMask:getPixel(x, y) ~= 0 then
        pset(exclExt, x, y, C.WHITE)
        pset(exclExt, x + 2, y + 3, C.WHITE)
        pset(exclExt, x + 3, y + 4, C.WHITE)
      end
    end
  end
  addOutlineFromImage(exclExt, imgDetail, C.INK_DARK, 2)
  for y = 38, 90 do
    for x = exX - 3, exX + 22 do
      if exMask:getPixel(x, y) ~= 0 then
        pset(imgDetail, x + 3, y + 4, C.CRIMSON_DEEP)
        pset(imgDetail, x + 2, y + 3, C.CRIMSON_DARK)
      end
    end
  end
  for y = 38, 90 do
    for x = exX - 3, exX + 22 do
      if exMask:getPixel(x, y) ~= 0 then
        local t = (y - exY) / 40.0
        local col
        if exMask:getPixel(x, y - 1) == 0 then
          col = C.WHITE
        elseif t < 0.24 then
          col = C.BRASS_HI
        elseif t < 0.56 then
          col = C.BRASS_GOLD
        elseif t < 0.80 then
          col = C.ORANGE
        else
          col = C.RED
        end
        pset(imgDetail, x, y, col)
      end
    end
  end

  -- (c) Left satirical "铸铁黑锅" (Cast-Iron Blame Pot) + crisp pixel comic anger vein!
  local potX, potY = 30, 31
  -- Pot handle sticking up-left
  drawLine(imgDetail, potX - 10, potY - 8, potX - 3, potY - 2, C.INK_DARK, 5)
  drawLine(imgDetail, potX - 10, potY - 8, potX - 3, potY - 2, C.DIM, 3)
  drawLine(imgDetail, potX - 9,  potY - 9, potX - 4, potY - 4, C.SLATE_LIGHT, 1)
  -- Pot body (angled oval cast-iron pan)
  fillCircle(imgDetail, potX, potY, 12, C.INK_DARK)
  fillCircle(imgDetail, potX, potY, 10, C.PANEL_BG)
  fillCircle(imgDetail, potX, potY, 8, C.PANEL_MID)
  fillCircle(imgDetail, potX - 1, potY - 1, 6, C.DIM)
  -- Metallic rim specular arc
  drawLine(imgDetail, potX - 5, potY - 5, potX + 3, potY - 6, C.SLATE_LIGHT, 1)
  pset(imgDetail, potX - 3, potY - 4, C.WHITE)
  -- Crisp 1px comic anger vein (4 separated L-corners with dark ink outline)
  local ax, ay = potX + 13, potY - 10
  local veinMask = Image(W, H, ColorMode.RGB); veinMask:clear(0)
  local veinPts = {
    -- Top-left corner
    {-4, -2}, {-3, -2}, {-2, -2}, {-2, -3}, {-2, -4},
    -- Top-right corner
    { 2, -4}, { 2, -3}, { 2, -2}, { 3, -2}, { 4, -2},
    -- Bottom-left corner
    {-4,  2}, {-3,  2}, {-2,  2}, {-2,  3}, {-2,  4},
    -- Bottom-right corner
    { 2,  4}, { 2,  3}, { 2,  2}, { 3,  2}, { 4,  2},
  }
  for _, vp in ipairs(veinPts) do pset(veinMask, ax + vp[1], ay + vp[2], C.WHITE) end
  addOutlineFromImage(veinMask, imgDetail, C.INK_DARK, 1)
  for _, vp in ipairs(veinPts) do pset(imgDetail, ax + vp[1], ay + vp[2], C.RED) end

  -- (d) Right dramatic lightning bolt (purple/gold comic crack)
  local boltPts = {
    {292, 18}, {299, 18}, {291, 30}, {298, 30}, {284, 48}, {289, 34}, {283, 34}
  }
  local boltMask = Image(W, H, ColorMode.RGB); boltMask:clear(0)
  fillPoly(boltMask, boltPts, C.WHITE)
  addOutlineFromImage(boltMask, imgDetail, C.INK_DARK, 2)
  fillPoly(imgDetail, boltPts, C.VIOLET_HI)
  drawLine(imgDetail, 293, 20, 287, 32, C.WHITE, 1)
  drawLine(imgDetail, 293, 32, 286, 44, C.BRASS_HI, 1)

  -- (e) Bottom rebellious ribbon accent (centered at same Y as Normal's green pill!)
  local rx, ry, rw, rh = 112, 102, 96, 13
  fillChamferRect(imgDetail, rx, ry, rw, rh, 3, C.INK_DARK)
  fillChamferRect(imgDetail, rx + 2, ry + 2, rw - 4, rh - 4, 2, C.CRIMSON_DEEP)
  fillRect(imgDetail, rx + 4, ry + 2, rw - 8, 2, C.RED)
  -- Three electric diamond sparks
  local sparkXs = {132, 160, 188}
  for _, sx in ipairs(sparkXs) do
    local sy = ry + 6
    fillRect(imgDetail, sx - 1, sy - 1, 3, 3, C.RED)
    pset(imgDetail, sx, sy - 2, C.BRASS_GOLD)
    pset(imgDetail, sx, sy + 2, C.BRASS_GOLD)
    pset(imgDetail, sx - 2, sy, C.VIOLET_HI)
    pset(imgDetail, sx + 2, sy, C.VIOLET_HI)
    pset(imgDetail, sx, sy, C.WHITE)
  end

  -- Flying sparks & pixel shatter debris around starburst
  local debris = {
    {22, 86, C.BRASS_GOLD}, {34, 96, C.VIOLET_HI}, {296, 86, C.RED},
    {284, 98, C.BRASS_HI}, {64, 14, C.RED}, {254, 14, C.VIOLET_HI},
  }
  for _, d in ipairs(debris) do
    fillRect(imgDetail, d[1] - 1, d[2] - 1, 4, 4, C.INK_DARK)
    fillRect(imgDetail, d[1], d[2], 2, 2, d[3])
  end

  -- 04_PixelBorder: outer crisp 2px ink contour around starburst (clipped behind foreground ornaments)
  addOutlineFromImage(imgFill, imgBorder, C.INK_DARK, 2, imgDetail)

  saveAndExport2x(spr, "T_UI_TitleLogo_Dark")
end

buildNormalLogo()
buildDarkLogo()
print("ALL_TITLE_LOGOS_BUILT_OK")
