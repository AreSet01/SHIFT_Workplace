-- build_sprites.lua
-- Aseprite 4-Layer GBA Comic Character Portrait (64x64) & Status Icon (32x32) Builder
-- Invoked by process_sprites.py via:
--   aseprite.exe -b --script-param manifest="<path>" --script build_sprites.lua

local manifestPath = app.params["manifest"]
if not manifestPath or manifestPath == "" then
  error("Missing --script-param manifest=<path>")
end

local fh = io.open(manifestPath, "r")
if not fh then
  error("Cannot open manifest file: " .. tostring(manifestPath))
end

local function trim(s)
  return (s:gsub("^%s+", ""):gsub("%s+$", ""))
end

local function parseHexColor(hex)
  hex = hex:gsub("^#", "")
  local r = tonumber(hex:sub(1, 2), 16) or 0
  local g = tonumber(hex:sub(3, 4), 16) or 0
  local b = tonumber(hex:sub(5, 6), 16) or 0
  local a = 255
  if #hex >= 8 then
    a = tonumber(hex:sub(7, 8), 16) or 255
  end
  return Color{ r = r, g = g, b = b, a = a }
end

-- Manifest line-based TSV format (simple, zero JSON escaping issues in Lua):
-- SPRITE|<name>|<width>|<height>|<touches_bottom:0/1>|<aura_png>|<body_png>|<fx_png>|<ase_out>|<png_out>|<hex1,hex2,...>
local count = 0
for rawLine in fh:lines() do
  local line = trim(rawLine)
  if line ~= "" and line:sub(1, 1) ~= "#" then
    local parts = {}
    for token in string.gmatch(line .. "|", "([^|]*)|") do
      table.insert(parts, token)
    end
    if parts[1] == "SPRITE" then
      local name = parts[2]
      local w = tonumber(parts[3])
      local h = tonumber(parts[4])
      local touchesBottom = (parts[5] == "1")
      local auraPng = parts[6]
      local bodyPng = parts[7]
      local fxPng = parts[8]
      local aseOut = parts[9]
      local pngOut = parts[10]
      local palCsv = parts[11] or ""

      local spr = Sprite(w, h, ColorMode.RGB)

      -- Layer 1: 01_Aura
      local l1 = spr.layers[1]
      l1.name = "01_Aura"
      local imgAura = Image{ fromFile = auraPng }
      spr:newCel(l1, 1, imgAura)

      -- Layer 2: 02_CharacterBody
      local l2 = spr:newLayer()
      l2.name = "02_CharacterBody"
      local imgBody = Image{ fromFile = bodyPng }
      spr:newCel(l2, 1, imgBody)

      -- Layer 3: 03_Outline1px (4-connected crisp #000000 outer silhouette around 02_CharacterBody)
      local l3 = spr:newLayer()
      l3.name = "03_Outline1px"
      local imgOut = Image(w, h, ColorMode.RGB)
      local blackPx = app.pixelColor.rgba(0, 0, 0, 255)

      local function isBodyOpaque(px, py)
        if px < 0 or px >= w or py < 0 or py >= h then
          return false
        end
        return app.pixelColor.rgbaA(imgBody:getPixel(px, py)) > 0
      end

      for y = 0, h - 1 do
        local skipBottom = (touchesBottom and y == h - 1)
        if not skipBottom then
          for x = 0, w - 1 do
            if not isBodyOpaque(x, y) then
              if isBodyOpaque(x - 1, y) or isBodyOpaque(x + 1, y) or
                 isBodyOpaque(x, y - 1) or isBodyOpaque(x, y + 1) then
                imgOut:drawPixel(x, y, blackPx)
              end
            end
          end
        end
      end
      spr:newCel(l3, 1, imgOut)

      -- Layer 4: 04_ComicFX
      local l4 = spr:newLayer()
      l4.name = "04_ComicFX"
      local imgFx = Image{ fromFile = fxPng }
      spr:newCel(l4, 1, imgFx)

      -- Build clean sprite palette
      local colors = {}
      for hex in string.gmatch(palCsv, "([^,]+)") do
        table.insert(colors, parseHexColor(hex))
      end
      local pal = Palette(#colors + 1)
      pal:setColor(0, Color{ r = 0, g = 0, b = 0, a = 0 })
      for i, col in ipairs(colors) do
        pal:setColor(i, col)
      end
      spr:setPalette(pal)

      spr:saveCopyAs(aseOut)
      spr:saveCopyAs(pngOut)
      spr:close()

      count = count + 1
      print(string.format("[OK] Built %s (%dx%d) -> %s & %s", name, w, h, aseOut, pngOut))
    end
  end
end

fh:close()
print(string.format("Completed building %d sprites.", count))
