"""
import_shift_sfx.py
Imports the 17 procedural WAV files from ArtSource/Audio/Generated/ into /Game/Audio/SFX/
as USoundWave assets and wires every SFX_* slot on /Game/Blueprint/UI/DA_ShiftUITheme.

Run:
    E:/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe E:/SHIFT/shift.uproject -run=pythonscript -script="E:/SHIFT/ArtSource/Audio/import_shift_sfx.py"
"""
import os
import unreal

SRC_DIR = r"E:/SHIFT/ArtSource/Audio/Generated"
DEST = "/Game/Audio/SFX"
THEME_PATH = "/Game/Blueprint/UI/DA_ShiftUITheme"

# (wav_asset_name, optional DA_ShiftUITheme python editor property name)
AUDIO_SLOTS = [
    ("SW_SFX_CardPlay",       "sfx_card_play"),
    ("SW_SFX_GlobalFlip",     "sfx_global_flip"),
    ("SW_SFX_CardFlipSingle", "sfx_card_flip_single"),
    ("SW_SFX_KeepReply",      "sfx_keep_reply"),
    ("SW_SFX_Mismatch",       "sfx_mismatch"),
    ("SW_SFX_ShiftObjection", "sfx_shift_objection"),
    ("SW_SFX_BlameHit",       "sfx_blame_hit"),
    ("SW_SFX_ColleagueBoom",  "sfx_colleague_boom"),
    ("SW_SFX_CardDeal",       "sfx_card_deal"),
    ("SW_SFX_HandShuffle",    "sfx_hand_shuffle"),
    ("SW_SFX_CardHover",      "sfx_card_hover"),
    ("SW_SFX_CardPickup",     "sfx_card_pickup"),
    ("SW_SFX_IMNotify",       "sfx_im_notify"),
    ("SW_SFX_Backfire",       "sfx_backfire"),
    ("SW_SFX_UIConfirm",      "sfx_ui_confirm"),
    ("SW_SFX_DayVictory",     "sfx_day_victory"),
    ("SW_SFX_GameOver",       "sfx_game_over"),
    ("SW_SFX_UIHover",        None),
    ("SW_SFX_UIClick",        None),
    ("SW_SFX_UICancel",       None),
    ("SW_SFX_ClockPunch",     None),
    ("SW_SFX_ShiftCharge",    "sfx_shift_charge"),
    ("SW_SFX_ComboBonus",     "sfx_combo_bonus"),
]

tasks = []
for asset_name, _ in AUDIO_SLOTS:
    wav_path = f"{SRC_DIR}/{asset_name}.wav"
    if not os.path.exists(wav_path):
        unreal.log_error(f"[ShiftAudio] Missing WAV file: {wav_path}")
        continue
    t = unreal.AssetImportTask()
    t.filename = wav_path
    t.destination_path = DEST
    t.destination_name = asset_name
    t.replace_existing = True
    t.automated = True
    t.save = False
    tasks.append(t)

if tasks:
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

eal = unreal.EditorAssetLibrary
loaded_sounds = {}
for asset_name, prop_name in AUDIO_SLOTS:
    asset_path = f"{DEST}/{asset_name}"
    sw = eal.load_asset(asset_path)
    if not sw:
        unreal.log_error(f"[ShiftAudio] Failed to load imported SoundWave: {asset_path}")
        continue
    try:
        sw.set_editor_property("looping", False)
    except Exception:
        pass
    eal.save_asset(asset_path, only_if_is_dirty=False)
    if prop_name:
        loaded_sounds[prop_name] = sw
    unreal.log(f"[ShiftAudio] Imported & saved {asset_path}")

theme = eal.load_asset(THEME_PATH)
if theme:
    wired_count = 0
    theme_total = sum(1 for _, p in AUDIO_SLOTS if p)
    for asset_name, prop_name in AUDIO_SLOTS:
        if not prop_name:
            continue
        sw = loaded_sounds.get(prop_name)
        if not sw:
            continue
        try:
            theme.set_editor_property(prop_name, sw)
            wired_count += 1
        except Exception as exc:
            unreal.log_error(f"[ShiftAudio] Failed setting {prop_name} on {THEME_PATH}: {exc}")
    eal.save_asset(THEME_PATH, only_if_is_dirty=False)
    unreal.log(f"[ShiftAudio] Wired {wired_count}/{theme_total} SFX slots on {THEME_PATH}")
else:
    unreal.log_error(f"[ShiftAudio] Theme asset not found at {THEME_PATH}")

unreal.log("[ShiftAudio] DONE")
