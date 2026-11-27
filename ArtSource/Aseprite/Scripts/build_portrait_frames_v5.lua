-- build_portrait_frames_v5.lua
-- Refined V5 9-Slice Portrait Frames (64x64, center 8,8,48,48):
-- Uniform sleek 3px crisp pixel bezel on all 4 sides (eliminates chunky top/bottom letterbox bands
-- that clashed with portrait hair & collars) + recessed backdrop + tiny refined inner corner rivets.

local ASE_OUT = "E:/SHIFT/ArtSource/Aseprite/UI"
local PNG_OUT = "E:/SHIFT/Saved/Imports/PixelUI"
local PNG_V2  = "E:/SHIFT/Saved/Imports/PixelUI_V2"

local function hex(s)
  s = s:gsub("#", "")
  return Color{
    r = tonumber(s:sub(1, 2), 16),
    g = tonumber(s:sub(3, 4), 16),
    b = tonumber(s:sub(5, 6), 16),
    a = 255
  }
end

local C_NAVY0    = hex("#0B0E1A")
local C_NAVY1    = hex("#141B2D")
local C_NAVY2    = hex("#1D2B48")
local C_STEEL2   = hex("#7BA4CE")
local C_OCEAN_D  = hex("#1F3A58")
local C_OCEAN_M  = hex("#2B5074")
local C_OCEAN_H  = hex("#355F88")
local C_BRASS_HI = hex("#FFE082")
local C_BRASS_L  = hex("#F4B41B")
local C_CORAL    = hex("#FF7E67")
local C_RED_HI   = hex("#FF4D6D")
local C_RED_M    = hex("#9E2232")
local C_RED_D    = hex("#6E1422")
local C_RED_DD   = hex("#450C16")
local C_PLUM0    = hex("#14091F")
local C_VIO_D    = hex("#3B1668")
local C_VIO_M    = hex("#53228C")
local C_VIO_L    = hex("#6A32A8")

local function put(img, x, y, col)
  if x >= 0 and x < img.width and y >= 0 and y < img.height then
    img:drawPixel(x, y, col)
  end
end

local function insideChamfer(x, y, x0, y0, x1, y1, ch)
  if x < x0 or x > x1 or y < y0 or y > y1 then return false end
  local dl = x - x0
  local dr = x1 - x
  local dt = y - y0
  local db = y1 - y
  if dl + dt < ch then return false end
  if dr + dt < ch then return false end
  if dl + db < ch then return false end
  if dr + db < ch then return false end
  return true
end

local function buildPortraitFrame(name, cInk, cRimTL, cRimBR, cInnerLip, cTopShadow, cMidFill, cBotGlow, cPinHi, cPinLo)
  local spr = Sprite(64, 64, ColorMode.RGB)
  local lShd  = spr.layers[1]; lShd.name = "01_Shadow"
  local lFill = spr:newLayer(); lFill.name = "02_Fill"
  local lBev  = spr:newLayer(); lBev.name = "03_BevelHighlight"
  local lBrd  = spr:newLayer(); lBrd.name = "04_Border1px"

  local imgFill = Image(64, 64, ColorMode.RGB)
  local imgBev  = Image(64, 64, ColorMode.RGB)
  local imgBrd  = Image(64, 64, ColorMode.RGB)

  for y = 0, 63 do
    for x = 0, 63 do
      if insideChamfer(x, y, 0, 0, 63, 63, 2) then
        local dx = math.min(x, 63 - x)
        local dy = math.min(y, 63 - y)
        local cornerSum = dx + dy
        if dx == 0 or dy == 0 or cornerSum == 2 then
          put(imgBrd, x, y, cInk)
        elseif dx == 1 or dy == 1 or cornerSum == 3 then
          local isTL = (y == 1 and x < 62) or (x == 1 and y < 62) or (x == 2 and y == 2)
          put(imgBev, x, y, isTL and cRimTL or cRimBR)
        elseif dx == 2 or dy == 2 then
          put(imgBrd, x, y, cInnerLip)
        else
          -- Clean recessed interior with gentle 2px top inner shadow & 1px bottom bounce (strictly inside 8..55 center!)
          if y <= 4 then
            put(imgFill, x, y, cTopShadow)
          elseif y == 60 then
            put(imgFill, x, y, cBotGlow)
          else
            put(imgFill, x, y, cMidFill)
          end
        end
      end
    end
  end

  -- Refined 2px inner corner bracket pins tucked cleanly inside the 8x8 corners (never clash with portrait!)
  local function pin(x, y, sx, sy)
    put(imgBev, x, y, cPinHi)
    put(imgBev, x + sx, y, cPinLo)
    put(imgBev, x, y + sy, cPinLo)
  end
  pin(4, 4, 1, 1)
  pin(59, 4, -1, 1)
  pin(4, 59, 1, -1)
  pin(59, 59, -1, -1)

  spr:newCel(lFill, 1, imgFill)
  spr:newCel(lBev,  1, imgBev)
  spr:newCel(lBrd,  1, imgBrd)

  local sl = spr:newSlice(Rectangle(0, 0, 64, 64))
  sl.name = name
  sl.center = Rectangle(8, 8, 48, 48)

  spr:saveAs(ASE_OUT .. "/" .. name .. ".aseprite")
  spr:saveCopyAs(PNG_OUT .. "/" .. name .. ".png")
  spr:saveCopyAs(PNG_V2  .. "/" .. name .. ".png")
  spr:close()
  print("[OK] Built " .. name .. " (64x64 sleek 3px uniform bezel)")
end

-- Normal (Cool Steel Blue Recessed Frame)
buildPortraitFrame("T_UI_PortraitBox_Normal",
  C_NAVY0, C_STEEL2, C_NAVY2, C_NAVY1, C_OCEAN_D, C_OCEAN_M, C_OCEAN_H, C_BRASS_HI, C_BRASS_L)

-- Boss / High-Alert (Warm Gold-Crimson Recessed Frame)
buildPortraitFrame("T_UI_PortraitBox_Boss",
  C_PLUM0, C_BRASS_L, C_RED_D, C_RED_DD, C_RED_D, C_RED_M, C_CORAL, C_BRASS_HI, C_CORAL)

-- Dark / Shift Mode (Deep Violet-Crimson Recessed Frame)
buildPortraitFrame("T_UI_PortraitBox_Dark",
  C_PLUM0, C_RED_HI, C_VIO_D, C_PLUM0, C_VIO_D, C_VIO_M, C_VIO_L, C_BRASS_HI, C_RED_HI)
