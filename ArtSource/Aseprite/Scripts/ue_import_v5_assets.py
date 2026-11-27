# ue_import_v5_assets.py
# Run inside Unreal Editor Python (via unreal-mcp or -ExecutePythonScript)
# Imports V5 pixel art PNGs from E:/SHIFT/Saved/Imports/PixelUI into /Game/UI/PixelArt
# with strict crisp pixel settings, refreshes DA_ShiftUITheme, and saves all assets to disk.

import os
import unreal

SRC_DIR = r"E:\SHIFT\Saved\Imports\PixelUI"
DEST_PATH = "/Game/UI/PixelArt"

V5_PORTRAIT_NAMES = [
    "T_Spr_Li", "T_Spr_Li_High",
    "T_Spr_Zhang", "T_Spr_Zhang_High",
    "T_Spr_Chen", "T_Spr_Chen_High",
    "T_Spr_Me", "T_Spr_Me_High",
    "T_Spr_MeDark", "T_Spr_MeDark_High",
    "T_Spr_Boss", "T_Spr_Boss_Angry",
    "T_Spr_HR", "T_Spr_HR_Angry",
]

V5_CHIP_ICON_NAMES = [
    "T_Icon_Chip_KPI",
    "T_Icon_Chip_San",
    "T_Icon_Chip_Blame",
]

V5_CARD_ICON_NAMES = [f"T_Icon_Card{i:02d}_Dark" for i in range(1, 15)]

V5_PERK_ICON_NAMES = [
    "T_Icon_Perk_Oscar",
    "T_Icon_Perk_SlapCandy",
    "T_Icon_Perk_RedFlower",
    "T_Icon_Perk_TalkBook",
    "T_Icon_Perk_PrivacyFilm",
    "T_Icon_Perk_BigDrawer",
    "T_Icon_Perk_TripleCoffee",
    "T_Icon_Perk_PieMaster",
    "T_Icon_Perk_TeamTicket",
    "T_Icon_Perk_PotPaint",
    "T_Icon_Perk_SprintShoe",
    "T_Icon_Perk_BossPie",
    "T_Icon_Perk_MilkTeaBox",
    "T_Icon_Perk_Shredder",
    "T_Icon_Perk_RecallHook",
    "T_Icon_Perk_Extinguisher",
    "T_Icon_Perk_RedBullBox",
]

V5_CORE_ICON_NAMES = [
    "T_Icon_TargetCrosshair",
    "T_Icon_BoomWarn",
    "T_Icon_ShiftArrow",
]


def import_v5_textures(asset_names):
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    present_names = []
    for name in asset_names:
        png_path = os.path.join(SRC_DIR, f"{name}.png")
        if not os.path.isfile(png_path):
            continue
        task = unreal.AssetImportTask()
        task.filename = png_path
        task.destination_path = DEST_PATH
        task.destination_name = name
        task.automated = True
        task.replace_existing = True
        task.save = False
        tasks.append(task)
        present_names.append(name)

    if not tasks:
        print("V5_IMPORT: No matching PNG files found.")
        return 0

    asset_tools.import_asset_tasks(tasks)

    saved_count = 0
    for name in present_names:
        obj_path = f"{DEST_PATH}/{name}.{name}"
        tex = unreal.load_object(None, obj_path)
        if not tex:
            unreal.log_error(f"V5_IMPORT: Failed to load imported texture {obj_path}")
            continue

        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
        tex.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("srgb", True)

        if unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False):
            saved_count += 1
        else:
            unreal.log_error(f"V5_IMPORT: Failed to save {obj_path}")

    # Refresh and persist DA_ShiftUITheme so new UPROPERTY slots bind immediately
    theme = unreal.load_object(None, "/Game/Blueprint/UI/DA_ShiftUITheme.DA_ShiftUITheme")
    if theme:
        theme.ensure_default_assets_loaded()
        unreal.EditorAssetLibrary.save_loaded_asset(theme, only_if_is_dirty=False)
        print("V5_IMPORT: Refreshed and saved DA_ShiftUITheme.")

    print(f"V5_IMPORT_DONE: {saved_count}/{len(present_names)} textures imported & saved.")
    return saved_count


if __name__ == "__main__":
    import_v5_textures(
        V5_PORTRAIT_NAMES
        + V5_CHIP_ICON_NAMES
        + V5_CARD_ICON_NAMES
        + V5_PERK_ICON_NAMES
        + V5_CORE_ICON_NAMES
    )
