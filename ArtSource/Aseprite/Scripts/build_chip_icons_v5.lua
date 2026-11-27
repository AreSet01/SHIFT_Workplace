-- build_chip_icons_v5.lua
-- Track B: 3 ultra-crisp 16x16 micro pixel icons for ShiftCardWidget 14~16px stat pills
-- Prevents TF_Nearest aliasing when 64x64 core icons are shrunk to 14px pills.
-- Output: 4-layer .aseprite in ArtSource/Aseprite/Icons/ + RGBA8 .png in Saved/Imports/PixelUI/

local ICON_ASE_DIR = "E:/SHIFT/ArtSource/Aseprite/Icons/"
local PNG_OUT_DIR  = "E:/SHIFT/Saved/Imports/PixelUI/"
app.fs.makeAllDirectories(ICON_ASE_DIR)
app.fs.makeAllDirectories(PNG_OUT_DIR)

local function px(hex, a)
  local s = hex:gsub("#", "")
  local r = tonumber(s:sub(1, 2), 16)
  local g = tonumber(s:sub(3, 4), 16)
  local b = tonumber(s:sub(5, 6), 16)
  return app.pixelColor.rgba(r, g, b, a or 255)
end

local function col(hex, a)
  local s = hex:gsub("#", "")
  return Color{
    r = tonumber(s:sub(1, 2), 16),
    g = tonumber(s:sub(3, 4), 16),
    b = tonumber(s:sub(5, 6), 16),
    a = a or 255,
  }
end

local C_OUT = px("#0B0E1A")

-- Build a 4-layer 16x16 pixel icon from an ASCII grid + color map
local function buildChipIcon(name, grid, cmap, fxGrid)
  local w, h = 16, 16
  local spr = Sprite(w, h, ColorMode.RGB)

  local lAura = spr.layers[1]; lAura.name = "01_Aura"
  local lBody = spr:newLayer(); lBody.name = "02_CharacterBody"
  local lOut  = spr:newLayer(); lOut.name  = "03_Outline1px"
  local lFx   = spr:newLayer(); lFx.name   = "04_ComicFX"

  local imgAura = Image(w, h, ColorMode.RGB)
  local imgBody = Image(w, h, ColorMode.RGB)
  local imgOut  = Image(w, h, ColorMode.RGB)
  local imgFx   = Image(w, h, ColorMode.RGB)

  for y = 1, h do
    local row = grid[y]
    for x = 1, w do
      local ch = row:sub(x, x)
      if ch ~= "." then
        local c = cmap[ch]
        if c then
          imgBody:drawPixel(x - 1, y - 1, c)
        end
      end
    end
  end

  -- 4-connected 1px dark outline around opaque body pixels
  local function isOp(x, y)
    if x < 0 or x >= w or y < 0 or y >= h then return false end
    return app.pixelColor.rgbaA(imgBody:getPixel(x, y)) > 0
  end
  for y = 0, h - 1 do
    for x = 0, w - 1 do
      if not isOp(x, y) then
        if isOp(x - 1, y) or isOp(x + 1, y) or isOp(x, y - 1) or isOp(x, y + 1) then
          imgOut:drawPixel(x, y, C_OUT)
        end
      end
    end
  end

  if fxGrid then
    for y = 1, h do
      local row = fxGrid[y]
      for x = 1, w do
        local ch = row:sub(x, x)
        if ch ~= "." and cmap[ch] then
          imgFx:drawPixel(x - 1, y - 1, cmap[ch])
        end
      end
    end
  end

  spr:newCel(lAura, 1, imgAura)
  spr:newCel(lBody, 1, imgBody)
  spr:newCel(lOut,  1, imgOut)
  spr:newCel(lFx,   1, imgFx)

  local palList = { Color{ r = 0, g = 0, b = 0, a = 0 }, col("#0B0E1A") }
  for _, hexVal in pairs(cmap) do
    local r = app.pixelColor.rgbaR(hexVal)
    local g = app.pixelColor.rgbaG(hexVal)
    local b = app.pixelColor.rgbaB(hexVal)
    table.insert(palList, Color{ r = r, g = g, b = b, a = 255 })
  end
  local pal = Palette(#palList)
  for i, c in ipairs(palList) do
    pal:setColor(i - 1, c)
  end
  spr:setPalette(pal)

  local asePath = ICON_ASE_DIR .. name .. ".aseprite"
  local pngPath = PNG_OUT_DIR .. name .. ".png"
  spr:saveCopyAs(asePath)
  spr:saveCopyAs(pngPath)
  spr:close()
  print("[OK] Built 16x16 chip icon: " .. name)
end

-- 1. T_Icon_Chip_KPI: Ascending 3-bar chart + rising golden arrow spark
buildChipIcon("T_Icon_Chip_KPI", {
  "................",
  "..........YYY...",
  "...........YY...",
  ".........YY.Y...",
  "........YY......",
  ".......YY..GG...",
  "......YY...GG...",
  "...........GG...",
  "......BB...GG...",
  "......BB...GG...",
  "..CC..BB...GG...",
  "..CC..BB...GG...",
  "..CC..BB...GG...",
  "..cc..bb...gg...",
  "..DDDDDDDDDDD...",
  "................",
}, {
  Y = px("#FFE066"),
  G = px("#A7F070"),
  g = px("#38B764"),
  B = px("#41A6F6"),
  b = px("#3A7CA5"),
  C = px("#FFE066"),
  c = px("#D97706"),
  D = px("#DCE4F0"),
  W = px("#FFFFFF"),
}, {
  "................",
  "............W...",
  "................",
  "................",
  "................",
  "...........W....",
  "................",
  "................",
  "......W.........",
  "................",
  "..W.............",
  "................",
  "................",
  "................",
  "................",
  "................",
})

-- 2. T_Icon_Chip_San: Electrified Coffee Mug (cyan lightning + cream mug)
buildChipIcon("T_Icon_Chip_San", {
  "................",
  "......CC........",
  ".....CC.........",
  "....CCCC........",
  "......CC........",
  ".....CC.........",
  "...MMMMMMMM.....",
  "...MbbbbbbM.....",
  "...MWWWWWWMmm...",
  "...MWWWWWWM.m...",
  "...MWWWWWWM.m...",
  "...MWWWWWWMmm...",
  "...MWssssWM.....",
  "....MssssM......",
  ".....MMMM.......",
  "................",
}, {
  C = px("#73EFF7"),
  M = px("#DCE4F0"),
  W = px("#FFFFFF"),
  s = px("#94A3B8"),
  m = px("#DCE4F0"),
  b = px("#9A4A26"),
  Y = px("#FFE066"),
}, {
  "................",
  "......W.........",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "....W...........",
  "....W...........",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
})

-- 3. T_Icon_Chip_Blame: Cast-Iron Blame Pot with burning spark fuse
buildChipIcon("T_Icon_Chip_Blame", {
  "................",
  ".........YY.....",
  "........YOOY....",
  ".........RR.....",
  "........R.......",
  "......sssss.....",
  "....ssDDDDDss...",
  "..hhDDDDDDDDDhh.",
  "...DDDDHhDDDD...",
  "...DDDHhhDDDD...",
  "...DDDDDDDDDD...",
  "...DDDDddDDDD...",
  "....DDddddDD....",
  ".....dddddd.....",
  "................",
  "................",
}, {
  Y = px("#FFE066"),
  O = px("#FF7F50"),
  R = px("#E43B44"),
  s = px("#64748B"),
  h = px("#94A3B8"),
  H = px("#DCE4F0"),
  D = px("#2B334D"),
  d = px("#1B2034"),
  W = px("#FFFFFF"),
}, {
  "................",
  ".........W......",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  ".......W........",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
})

print("ALL_3_CHIP_ICONS_V5_COMPLETE")
