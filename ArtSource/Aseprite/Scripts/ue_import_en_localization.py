# ue_import_en_localization.py
# Run inside Unreal Editor Python via:
#   E:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe "E:\SHIFT\shift.uproject"
#     -ExecutePythonScript="E:\SHIFT\ArtSource\Aseprite\Scripts\ue_import_en_localization.py"
#     -unattended -nopause -NullRHI
#
# Imports:
#   a) F_ShiftPixel_EN (UFontFace) + Font_ShiftPixel_EN (UFont with F_ShiftPixel fallback)
#   b) EN TitleLogos -> /Game/UI/PixelArt/ & EN Posters -> /Game/Art/Stage3D/Textures/
#   c) All 8 DT_Shift*_EN.csv -> /Game/Table/EN/
#   d) Wires & saves /Game/Blueprint/Data/DA_ShiftConfig
#   e) Wires & saves /Game/Blueprint/UI/DA_ShiftUITheme

import os
import unreal

FONT_TTF_PATH = r"E:\SHIFT\Saved\Imports\PixelUI_EN\F_ShiftPixel_EN.ttf"
FONT_DEST_DIR = "/Game/UI/Fonts"
ZH_FONT_FACE_PATH = "/Game/UI/Fonts/F_ShiftPixel.F_ShiftPixel"
ZH_FONT_ASSET_PATH = "/Game/UI/Fonts/Font_ShiftPixel.Font_ShiftPixel"
EN_FONT_FACE_ASSET = "/Game/UI/Fonts/F_ShiftPixel_EN"
EN_FONT_ASSET = "/Game/UI/Fonts/Font_ShiftPixel_EN"

TEXTURE_SPECS = [
    (r"E:\SHIFT\Saved\Imports\PixelUI_EN\T_UI_TitleLogo_Normal_EN.png", "/Game/UI/PixelArt", "T_UI_TitleLogo_Normal_EN"),
    (r"E:\SHIFT\Saved\Imports\PixelUI_EN\T_UI_TitleLogo_Dark_EN.png",   "/Game/UI/PixelArt", "T_UI_TitleLogo_Dark_EN"),
    (r"E:\SHIFT\ArtSource\Blender\Textures\T_Poster_Align_EN.png",       "/Game/Art/Stage3D/Textures", "T_Poster_Align_EN"),
    (r"E:\SHIFT\ArtSource\Blender\Textures\T_Poster_KPI_EN.png",         "/Game/Art/Stage3D/Textures", "T_Poster_KPI_EN"),
]

CSV_DIR = r"E:\SHIFT\DesignData\EN"
TABLE_DEST_DIR = "/Game/Table/EN"

TABLE_SPECS = [
    ("DT_ShiftColleagues_EN",      "ShiftColleagueDefinition",      3,  "colleague_table_en"),
    ("DT_ShiftCards_EN",           "ShiftCardDefinition",           14, "card_table_en"),
    ("DT_ShiftEvents_EN",          "ShiftEventDefinition",          21, "event_table_en"),
    ("DT_ShiftReplies_EN",         "ShiftReplyBranch",              56, "reply_table_en"),
    ("DT_ShiftPerks_EN",           "ShiftPerkDefinition",           17, "perk_table_en"),
    ("DT_ShiftMorningStory_EN",    "ShiftMorningLineDefinition",    29, "morning_story_table_en"),
    ("DT_ShiftRichKeywords_EN",    "ShiftRichKeywordRule",          97, "rich_keyword_table_en"),
    ("DT_ShiftPlaystyleTitles_EN", "ShiftPlaystyleTitleDefinition", 15, "playstyle_title_table_en"),
]

CONFIG_ASSET_PATH = "/Game/Blueprint/Data/DA_ShiftConfig.DA_ShiftConfig"
THEME_ASSET_PATH = "/Game/Blueprint/UI/DA_ShiftUITheme.DA_ShiftUITheme"


def fail(msg):
    unreal.log_error(f"EN_IMPORT_ERROR: {msg}")
    raise RuntimeError(msg)


def inspect_and_import_fonts():
    eal = unreal.EditorAssetLibrary
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    # Inspect reference ZH font assets first
    zh_face = unreal.load_object(None, ZH_FONT_FACE_PATH)
    zh_font = unreal.load_object(None, ZH_FONT_ASSET_PATH)
    if not zh_face or not zh_font:
        fail(f"Missing reference ZH font assets: face={zh_face}, font={zh_font}")

    zh_hinting = zh_face.get_editor_property("hinting")
    zh_loading_policy = zh_face.get_editor_property("loading_policy")
    zh_layout_method = zh_face.get_editor_property("layout_method")
    zh_cache_type = zh_font.get_editor_property("font_cache_type")
    zh_legacy_size = zh_font.get_editor_property("legacy_font_size")
    zh_legacy_name = zh_font.get_editor_property("legacy_font_name")
    zh_cf = zh_font.get_editor_property("composite_font")
    unreal.log(
        f"EN_IMPORT: Inspected F_ShiftPixel -> hinting={zh_hinting}, "
        f"loading_policy={zh_loading_policy}, layout_method={zh_layout_method}"
    )
    unreal.log(
        f"EN_IMPORT: Inspected Font_ShiftPixel -> cache_type={zh_cache_type}, "
        f"legacy_size={zh_legacy_size}, legacy_name={zh_legacy_name}, cf={zh_cf.export_text()}"
    )

    if not os.path.isfile(FONT_TTF_PATH):
        fail(f"Font file not found: {FONT_TTF_PATH}")

    # Import F_ShiftPixel_EN.ttf as UFontFace only (do not auto-spawn F_ShiftPixel_EN_Font)
    font_factory = unreal.FontFileImportFactory()
    font_factory.set_editor_property("batch_create_font_asset", unreal.BatchCreateFontAsset.NO)

    task = unreal.AssetImportTask()
    task.filename = FONT_TTF_PATH
    task.destination_path = FONT_DEST_DIR
    task.destination_name = "F_ShiftPixel_EN"
    task.automated = True
    task.replace_existing = True
    task.save = False
    task.factory = font_factory
    asset_tools.import_asset_tasks([task])

    en_face = unreal.load_object(None, f"{EN_FONT_FACE_ASSET}.F_ShiftPixel_EN")
    if not en_face or not isinstance(en_face, unreal.FontFace):
        fail(f"Failed to load imported UFontFace at {EN_FONT_FACE_ASSET}: {en_face}")

    en_face.modify()
    en_face.set_editor_property("hinting", unreal.FontHinting.NONE)
    en_face.set_editor_property("loading_policy", zh_loading_policy)
    en_face.set_editor_property("layout_method", zh_layout_method)
    if not eal.save_loaded_asset(en_face, only_if_is_dirty=False):
        fail(f"Failed to save {EN_FONT_FACE_ASSET}")
    unreal.log(
        f"EN_IMPORT: Saved {EN_FONT_FACE_ASSET} (hinting={en_face.get_editor_property('hinting')}, "
        f"loading_policy={en_face.get_editor_property('loading_policy')})"
    )

    # Duplicate Font_ShiftPixel -> Font_ShiftPixel_EN so all base settings match,
    # then swap DefaultTypeface to F_ShiftPixel_EN and FallbackTypeface to F_ShiftPixel.
    if eal.does_asset_exist(EN_FONT_ASSET):
        eal.delete_asset(EN_FONT_ASSET)

    en_font = eal.duplicate_asset("/Game/UI/Fonts/Font_ShiftPixel", EN_FONT_ASSET)
    if not en_font or not isinstance(en_font, unreal.Font):
        fail(f"Failed to duplicate /Game/UI/Fonts/Font_ShiftPixel -> {EN_FONT_ASSET}")

    cf_text = (
        '(DefaultTypeface=(Fonts=('
        '(Name="Regular",Font=(FontFaceAsset="/Script/Engine.FontFace\'/Game/UI/Fonts/F_ShiftPixel_EN.F_ShiftPixel_EN\'")),'
        '(Name="Bold",Font=(FontFaceAsset="/Script/Engine.FontFace\'/Game/UI/Fonts/F_ShiftPixel_EN.F_ShiftPixel_EN\'"))'
        ')),'
        'FallbackTypeface=(Typeface=(Fonts=('
        '(Name="Regular",Font=(FontFaceAsset="/Script/Engine.FontFace\'/Game/UI/Fonts/F_ShiftPixel.F_ShiftPixel\'"))'
        ')),ScalingFactor=1.000000),'
        'SubTypefaces=,'
        'bEnableAscentDescentOverride=True)'
    )
    cf = en_font.get_editor_property("composite_font")
    cf.import_text(cf_text)
    en_font.modify()
    en_font.set_editor_property("composite_font", cf)

    if not eal.save_loaded_asset(en_font, only_if_is_dirty=False):
        fail(f"Failed to save {EN_FONT_ASSET}")

    verify_cf = en_font.get_editor_property("composite_font").export_text()
    if "F_ShiftPixel_EN.F_ShiftPixel_EN" not in verify_cf or "F_ShiftPixel.F_ShiftPixel" not in verify_cf:
        fail(f"CompositeFont verification failed on {EN_FONT_ASSET}: {verify_cf}")

    unreal.log(f"EN_IMPORT: Saved {EN_FONT_ASSET} -> {verify_cf}")
    return en_face, en_font


def import_textures():
    eal = unreal.EditorAssetLibrary
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    tasks = []
    for src_file, dest_dir, asset_name in TEXTURE_SPECS:
        if not os.path.isfile(src_file):
            fail(f"Missing texture PNG: {src_file}")
        task = unreal.AssetImportTask()
        task.filename = src_file
        task.destination_path = dest_dir
        task.destination_name = asset_name
        task.automated = True
        task.replace_existing = True
        task.save = False
        tasks.append(task)

    asset_tools.import_asset_tasks(tasks)

    imported = {}
    for _, dest_dir, asset_name in TEXTURE_SPECS:
        obj_path = f"{dest_dir}/{asset_name}.{asset_name}"
        tex = unreal.load_object(None, obj_path)
        if not tex or not isinstance(tex, unreal.Texture2D):
            fail(f"Failed to load imported Texture2D: {obj_path}")

        tex.modify()
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
        tex.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("srgb", True)

        if not eal.save_loaded_asset(tex, only_if_is_dirty=False):
            fail(f"Failed to save Texture2D: {obj_path}")

        imported[asset_name] = tex
        unreal.log(
            f"EN_IMPORT: Saved texture {dest_dir}/{asset_name} "
            f"({tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()})"
        )

    return imported


def import_datatables():
    eal = unreal.EditorAssetLibrary
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    imported_tables = {}

    for table_name, struct_name, expected_rows, config_prop in TABLE_SPECS:
        csv_path = os.path.join(CSV_DIR, f"{table_name}.csv")
        if not os.path.isfile(csv_path):
            fail(f"Missing CSV file: {csv_path}")

        row_struct_cls = getattr(unreal, struct_name, None)
        if row_struct_cls is None:
            fail(f"Missing unreal struct class: {struct_name}")
        row_struct = row_struct_cls.static_struct()

        factory = unreal.CSVImportFactory()
        settings = factory.get_editor_property("automated_import_settings")
        settings.set_editor_property("import_type", unreal.CSVImportType.ECSV_DATA_TABLE)
        settings.set_editor_property("import_row_struct", row_struct)
        factory.set_editor_property("automated_import_settings", settings)

        task = unreal.AssetImportTask()
        task.filename = csv_path
        task.destination_path = TABLE_DEST_DIR
        task.destination_name = table_name
        task.automated = True
        task.replace_existing = True
        task.save = False
        task.factory = factory
        asset_tools.import_asset_tasks([task])

        dt_obj_path = f"{TABLE_DEST_DIR}/{table_name}.{table_name}"
        dt = unreal.load_object(None, dt_obj_path)
        if not dt or not isinstance(dt, unreal.DataTable):
            fail(f"Failed to load imported DataTable: {dt_obj_path}")

        row_names = unreal.DataTableFunctionLibrary.get_data_table_row_names(dt)
        actual_count = len(row_names)
        if actual_count != expected_rows:
            fail(
                f"Row count mismatch for {table_name}: expected {expected_rows}, got {actual_count}"
            )

        actual_struct = unreal.DataTableFunctionLibrary.get_data_table_row_struct(dt)
        if actual_struct != row_struct:
            fail(
                f"RowStruct mismatch for {table_name}: expected {row_struct.get_name()}, got {actual_struct}"
            )

        if not eal.save_loaded_asset(dt, only_if_is_dirty=False):
            fail(f"Failed to save DataTable: {dt_obj_path}")

        imported_tables[config_prop] = dt
        unreal.log(f"EN_IMPORT: Saved DataTable {TABLE_DEST_DIR}/{table_name} ({actual_count} rows, struct={struct_name})")

    return imported_tables


def wire_config_asset(imported_tables):
    eal = unreal.EditorAssetLibrary
    cfg = unreal.load_object(None, CONFIG_ASSET_PATH)
    if not cfg:
        fail(f"Failed to load {CONFIG_ASSET_PATH}")

    cfg.modify()
    for _, _, _, prop_name in TABLE_SPECS:
        dt = imported_tables[prop_name]
        cfg.set_editor_property(prop_name, dt)
        bound = cfg.get_editor_property(prop_name)
        if bound != dt:
            fail(f"Failed verifying {prop_name} on DA_ShiftConfig")

    cfg.load_or_init_data()

    if not eal.save_loaded_asset(cfg, only_if_is_dirty=False):
        fail(f"Failed to save {CONFIG_ASSET_PATH}")

    unreal.log("EN_IMPORT: Wired all 8 *_EN tables, ran load_or_init_data(), and saved DA_ShiftConfig.")


def wire_theme_asset(en_font, imported_textures):
    eal = unreal.EditorAssetLibrary
    theme = unreal.load_object(None, THEME_ASSET_PATH)
    if not theme:
        fail(f"Failed to load {THEME_ASSET_PATH}")

    poster_align_zh = unreal.load_object(None, "/Game/Art/Stage3D/Textures/T_Poster_Align.T_Poster_Align")
    poster_kpi_zh = unreal.load_object(None, "/Game/Art/Stage3D/Textures/T_Poster_KPI.T_Poster_KPI")
    if not poster_align_zh or not poster_kpi_zh:
        fail(f"Missing ZH poster textures: align={poster_align_zh}, kpi={poster_kpi_zh}")

    theme.modify()
    theme.set_editor_property("pixel_font_asset_en", en_font)
    theme.set_editor_property("ui_title_logo_normal_en", imported_textures["T_UI_TitleLogo_Normal_EN"])
    theme.set_editor_property("ui_title_logo_dark_en", imported_textures["T_UI_TitleLogo_Dark_EN"])
    theme.set_editor_property("poster_align_zh", poster_align_zh)
    theme.set_editor_property("poster_align_en", imported_textures["T_Poster_Align_EN"])
    theme.set_editor_property("poster_kpi_zh", poster_kpi_zh)
    theme.set_editor_property("poster_kpi_en", imported_textures["T_Poster_KPI_EN"])

    theme.ensure_default_assets_loaded()

    required_props = [
        "pixel_font_asset_en",
        "ui_title_logo_normal_en",
        "ui_title_logo_dark_en",
        "poster_align_zh",
        "poster_align_en",
        "poster_kpi_zh",
        "poster_kpi_en",
    ]
    for prop_name in required_props:
        if not theme.get_editor_property(prop_name):
            fail(f"DA_ShiftUITheme.{prop_name} is None after ensure_default_assets_loaded()")

    if not eal.save_loaded_asset(theme, only_if_is_dirty=False):
        fail(f"Failed to save {THEME_ASSET_PATH}")

    unreal.log("EN_IMPORT: Wired font/logos/posters, ran ensure_default_assets_loaded(), and saved DA_ShiftUITheme.")


def main():
    unreal.log("EN_IMPORT: Starting English localization asset import...")
    _, en_font = inspect_and_import_fonts()
    imported_textures = import_textures()
    imported_tables = import_datatables()
    wire_config_asset(imported_tables)
    wire_theme_asset(en_font, imported_textures)
    unreal.log("EN_IMPORT_ALL_DONE: All EN fonts, textures, DataTables, and DataAssets imported & saved cleanly.")


if __name__ == "__main__":
    main()
