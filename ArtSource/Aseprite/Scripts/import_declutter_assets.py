"""
import_declutter_assets.py
Imports 14 card icons + spotlight scrim into /Game/UI/PixelArt with pixel-art texture settings,
then wires them into DA_ShiftUITheme (CardIconMap + UI_SpotlightScrim).
Run: UnrealEditor-Cmd.exe shift.uproject -run=pythonscript -script="<this file>"
"""
import unreal

SRC_DIR = r"E:/SHIFT/Saved/Imports/PixelUI_V2"
DEST = "/Game/UI/PixelArt"

names = [f"T_Icon_Card{i:02d}" for i in range(1, 15)] + ["T_UI_SpotlightScrim"]

tasks = []
for n in names:
    t = unreal.AssetImportTask()
    t.filename = f"{SRC_DIR}/{n}.png"
    t.destination_path = DEST
    t.destination_name = n
    t.replace_existing = True
    t.automated = True
    t.save = False
    tasks.append(t)

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

eal = unreal.EditorAssetLibrary
for n in names:
    path = f"{DEST}/{n}"
    tex = eal.load_asset(path)
    if not tex:
        unreal.log_error(f"[Declutter] Failed to import {n}")
        continue
    is_scrim = (n == "T_UI_SpotlightScrim")
    tex.set_editor_property("filter", unreal.TextureFilter.TF_BILINEAR if is_scrim else unreal.TextureFilter.TF_NEAREST)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI if is_scrim else unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("srgb", True)
    eal.save_asset(path, only_if_is_dirty=False)
    unreal.log(f"[Declutter] Imported {path}")

theme = eal.load_asset("/Game/Blueprint/UI/DA_ShiftUITheme")
if theme:
    icon_map = {}
    for i in range(1, 15):
        tex = eal.load_asset(f"{DEST}/T_Icon_Card{i:02d}")
        if tex:
            icon_map[unreal.Name(f"card_{i:02d}")] = tex
    theme.set_editor_property("card_icon_map", icon_map)
    scrim = eal.load_asset(f"{DEST}/T_UI_SpotlightScrim")
    if scrim:
        theme.set_editor_property("ui_spotlight_scrim", scrim)
    eal.save_asset("/Game/Blueprint/UI/DA_ShiftUITheme", only_if_is_dirty=False)
    unreal.log(f"[Declutter] Theme wired: {len(icon_map)} card icons")
else:
    unreal.log_warning("[Declutter] DA_ShiftUITheme not found; runtime fallback loading will be used")

unreal.log("[Declutter] DONE")
