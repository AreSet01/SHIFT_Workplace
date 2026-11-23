import os
import subprocess
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

ASEPRITE_EXE = r"F:\Aseprite\aseprite\build\bin\aseprite.exe"
LUA_SCRIPT = r"E:\SHIFT\ArtSource\Aseprite\Scripts\build_ui_kit_v2.lua"
UI_ASE_DIR = Path(r"E:\SHIFT\ArtSource\Aseprite\UI")
ICO_ASE_DIR = Path(r"E:\SHIFT\ArtSource\Aseprite\Icons")
PNG_DIR = Path(r"E:\SHIFT\Saved\Imports\PixelUI_V2")

EXPECTED_LAYERS = [
    "01_DropShadow",
    "02_FillAndDither",
    "03_BevelAndDetails",
    "04_PixelBorder",
]

NINE_SLICE_ASSETS = [
    "T_UI_DialogFrame", "T_UI_DialogFrame_Drop", "T_UI_DialogFrame_Dark",
    "T_UI_HUDStripTop", "T_UI_ClockHousing",
    "T_UI_ModalHeader", "T_UI_ModalHeader_Danger",
    "T_UI_DarkVignetteCorner",
    "T_UI_CardFront", "T_UI_CardFront_Hover",
    "T_UI_CardBack", "T_UI_CardBack_Hover",
    "T_UI_BubbleLight", "T_UI_BubbleDark",
    "T_UI_PortraitBox_Normal", "T_UI_PortraitBox_Boss", "T_UI_PortraitBox_Dark",
    "T_UI_EndCard", "T_UI_EndCard_Hover", "T_UI_EndCardSafe", "T_UI_EndCardSafe_Hover",
    "T_UI_KeycapNormal", "T_UI_KeycapDark",
    "T_UI_BadgeNormal", "T_UI_BadgeTarget",
    "T_UI_ChoiceKeep", "T_UI_ChoiceShift",
    "T_UI_BtnConfirm", "T_UI_GaugeTrack", "T_UI_ChipPill", "T_UI_DividerDashed",
]

ICON_ASSETS = [
    "T_UI_Pip_Energy", "T_UI_Pip_Blame", "T_UI_Pip_BlameCrit", "T_UI_Pip_KPI", "T_UI_Pip_Empty",
    "T_UI_PhaseDot_Done", "T_UI_PhaseDot_Now", "T_UI_PhaseDot_Todo",
    "T_UI_MiniPot_Empty", "T_UI_MiniPot_On", "T_UI_MiniPot_Warn",
    "T_Icon_Slacking", "T_Icon_ClockOut",
    "T_Icon_TargetCrosshair", "T_Icon_BoomWarn", "T_Icon_ShiftArrow", "T_Icon_CursorDown",
]


def ensure_no_bom(path: str):
    raw = Path(path).read_bytes()
    if raw.startswith(b"\xef\xbb\xbf"):
        Path(path).write_bytes(raw[3:])
        print(f"Stripped UTF-8 BOM from {path}")


def run_build():
    ensure_no_bom(LUA_SCRIPT)
    res = subprocess.run(
        [ASEPRITE_EXE, "-b", "--script", LUA_SCRIPT],
        capture_output=True, text=True, encoding="utf-8", errors="replace"
    )
    print(res.stdout.strip())
    if res.stderr.strip():
        print("STDERR:", res.stderr.strip())
    if res.returncode != 0:
        sys.exit(f"Aseprite build failed with exit code {res.returncode}")


def audit_aseprite(ase_path: Path, require_slice: bool):
    res = subprocess.run(
        [ASEPRITE_EXE, "-b", "--list-layers", "--list-slices", str(ase_path)],
        capture_output=True, text=True, encoding="utf-8", errors="replace"
    )
    if res.returncode != 0:
        return [f"{ase_path.name}: aseprite inspect exit={res.returncode}"]
    lines = [ln.strip() for ln in res.stdout.splitlines() if ln.strip()]
    errs = []
    for lyr in EXPECTED_LAYERS:
        if lyr not in lines:
            errs.append(f"{ase_path.name}: missing layer {lyr}")
    if require_slice and "NineSlice" not in lines:
        errs.append(f"{ase_path.name}: missing slice NineSlice")
    return errs


def audit_png(png_path: Path):
    arr = np.array(Image.open(png_path).convert("RGBA"))
    r = arr[:, :, 0].astype(int)
    g = arr[:, :, 1].astype(int)
    b = arr[:, :, 2].astype(int)
    a = arr[:, :, 3]
    opaque = a == 255
    semi_alpha = int(((a > 0) & (a < 255)).sum())
    # Pure chroma-key fringe check (pure #00FF00 green or #FF00FF magenta, excluding intentional emerald/violet palette colors)
    chroma_green = int((opaque & (g >= 230) & (r <= 40) & (b <= 40)).sum())
    chroma_magenta = int((opaque & (r >= 230) & (b >= 230) & (g <= 40)).sum())
    errs = []
    if semi_alpha > 0:
        errs.append(f"{png_path.name}: semi_alpha={semi_alpha}")
    if chroma_green > 0:
        errs.append(f"{png_path.name}: chroma_green={chroma_green}")
    if chroma_magenta > 0:
        errs.append(f"{png_path.name}: chroma_magenta={chroma_magenta}")
    if not opaque.any():
        errs.append(f"{png_path.name}: completely empty!")
    return arr.shape[1], arr.shape[0], errs


NINE_SLICE_2X_EXPORT = set(NINE_SLICE_ASSETS) - {"T_UI_GaugeTrack", "T_UI_ChipPill"}


def upscale_nine_slice_2x():
    # Keep .aseprite sources strictly 1x native for clean hand-editing,
    # while exporting 9-slice PNGs at exact 2x NEAREST so UE5 Slate Box margins
    # (which compute corner size from GPU texture pixels) lock onto the 2x texel grid!
    for name in sorted(NINE_SLICE_2X_EXPORT):
        p = PNG_DIR / f"{name}.png"
        im = Image.open(p).convert("RGBA")
        im2 = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
        im2.save(p)
    print(f"Upscaled {len(NINE_SLICE_2X_EXPORT)} 9-Slice PNGs to exact 2x NEAREST for UE5 Slate Box lock")


def make_contact_sheets():
    # Sheet 1: 9-Slice UI frames (already 2x except 1x small tracks/pills)
    def render_sheet(names, default_scale, cols, cell_w, cell_h, out_path):
        rows = (len(names) + cols - 1) // cols
        sheet = Image.new("RGBA", (cols * cell_w, rows * cell_h), (28, 32, 46, 255))
        draw = ImageDraw.Draw(sheet)
        for idx, name in enumerate(names):
            p = PNG_DIR / f"{name}.png"
            if not p.exists():
                continue
            im = Image.open(p).convert("RGBA")
            sc = 1 if name in NINE_SLICE_2X_EXPORT else default_scale
            z = im.resize((im.width * sc, im.height * sc), Image.NEAREST)
            r, c = divmod(idx, cols)
            x0, y0 = c * cell_w, r * cell_h
            draw.rectangle([x0 + 4, y0 + 4, x0 + cell_w - 5, y0 + cell_h - 5], fill=(42, 48, 66, 255), outline=(70, 82, 110, 255))
            px_x = x0 + (cell_w - z.width) // 2
            px_y = y0 + 24 + (cell_h - 32 - z.height) // 2
            sheet.alpha_composite(z, (px_x, max(y0 + 20, px_y)))
            draw.text((x0 + 10, y0 + 8), f"{name} ({im.width}x{im.height})", fill=(255, 224, 130, 255))
        sheet.save(out_path)
        print(f"Saved contact sheet: {out_path}")

    render_sheet(NINE_SLICE_ASSETS[:16], 2, 4, 240, 248, PNG_DIR / "_sheet_frames_1.png")
    render_sheet(NINE_SLICE_ASSETS[16:], 2, 4, 240, 248, PNG_DIR / "_sheet_frames_2.png")
    render_sheet(ICON_ASSETS, 4, 5, 200, 170, PNG_DIR / "_sheet_icons.png")


def main():
    run_build()
    upscale_nine_slice_2x()
    all_errors = []
    for name in NINE_SLICE_ASSETS:
        all_errors += audit_aseprite(UI_ASE_DIR / f"{name}.aseprite", True)
        w, h, pe = audit_png(PNG_DIR / f"{name}.png")
        all_errors += pe
    for name in ICON_ASSETS:
        all_errors += audit_aseprite(ICO_ASE_DIR / f"{name}.aseprite", False)
        w, h, pe = audit_png(PNG_DIR / f"{name}.png")
        all_errors += pe

    make_contact_sheets()

    total = len(NINE_SLICE_ASSETS) + len(ICON_ASSETS)
    if all_errors:
        print(f"AUDIT FAILED ({len(all_errors)} issues):")
        for e in all_errors:
            print("  -", e)
        sys.exit(1)
    print(f"AUDIT PASSED: {total}/{total} assets verified (4 layers, NineSlice, 0 semi-alpha, 0 neon fringe)")


if __name__ == "__main__":
    main()
