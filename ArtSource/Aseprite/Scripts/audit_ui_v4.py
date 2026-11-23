import subprocess
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

ASEPRITE_EXE = r"F:\Aseprite\aseprite\build\bin\aseprite.exe"
LUA_SCRIPT   = r"E:\SHIFT\ArtSource\Aseprite\Scripts\build_ui_kit_v4.lua"
PAL_FILE     = Path(r"E:\SHIFT\ArtSource\Aseprite\Palette\shift_comic48.pal")
UI_ASE_DIR   = Path(r"E:\SHIFT\ArtSource\Aseprite\UI")
PNG_DIR      = Path(r"E:\SHIFT\Saved\Imports\PixelUI_V2")

EXPECTED_LAYERS = [
    "01_DropShadow",
    "02_FillAndDither",
    "03_BevelAndDetails",
    "04_PixelBorder",
]

# Allowed translucent shadow pixel (ONLY rgba(11, 14, 26, 96) from 01_DropShadow!)
ALLOWED_SHADOW_RGBA = (11, 14, 26, 96)

# All 34 V4 de-weighted UI assets:
# (name, native_w, native_h, export_scale, slice_center_or_None)
V4_ASSETS = [
    ("T_UI_DialogFrame",        96,  96, 2, (20, 20, 56, 56)),
    ("T_UI_DialogFrame_Drop",   96,  96, 2, (20, 20, 56, 56)),
    ("T_UI_DialogFrame_Dark",   96,  96, 2, (20, 20, 56, 56)),
    ("T_UI_DesktopIMFrame",     96,  96, 2, (18, 18, 48, 66)),
    ("T_UI_HUDStripTop",        64,  48, 2, (14, 12, 36, 24)),
    ("T_UI_ClockHousing",       96,  48, 2, (18, 12, 60, 24)),
    ("T_UI_ModalHeader",        96,  32, 2, (18,  8, 60, 16)),
    ("T_UI_ModalHeader_Danger", 96,  32, 2, (18,  8, 60, 16)),
    ("T_UI_DarkVignetteCorner", 64,  64, 2, (24, 24, 16, 16)),
    ("T_UI_CardFront",          80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_CardFront_Hover",    80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_CardBack",           80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_CardBack_Hover",     80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_BubbleLight",        64,  64, 2, (14, 12, 36, 36)),
    ("T_UI_BubbleDark",         64,  64, 2, (14, 12, 36, 36)),
    ("T_UI_BubbleTail_L",       12,   8, 2, None),
    ("T_UI_BubbleTail_R",       12,   8, 2, None),
    ("T_UI_PortraitBox_Normal", 64,  64, 2, ( 8,  8, 48, 48)),
    ("T_UI_PortraitBox_Boss",   64,  64, 2, ( 8,  8, 48, 48)),
    ("T_UI_PortraitBox_Dark",   64,  64, 2, ( 8,  8, 48, 48)),
    ("T_UI_EndCard",            80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_EndCard_Hover",      80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_EndCardSafe",        80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_EndCardSafe_Hover",  80, 104, 2, (16, 18, 48, 68)),
    ("T_UI_KeycapNormal",       88,  22, 2, (16, 12, 56,  2)),
    ("T_UI_KeycapDark",         88,  22, 2, (16, 12, 56,  2)),
    ("T_UI_BadgeNormal",        64,  32, 2, (12,  8, 40, 16)),
    ("T_UI_BadgeTarget",        64,  32, 2, (12,  8, 40, 16)),
    ("T_UI_ChoiceKeep",         96,  48, 2, (16, 12, 64, 24)),
    ("T_UI_ChoiceShift",        96,  48, 2, (16, 12, 64, 24)),
    ("T_UI_BtnConfirm",         64,  32, 2, (14,  8, 36, 14)),
    ("T_UI_GaugeTrack",         48,  24, 1, ( 8,  6, 32, 12)),
    ("T_UI_ChipPill",           32,  20, 1, ( 8,  6, 16,  8)),
    ("T_UI_DividerDashed",      64,   6, 2, (12,  2, 40,  1)),
]


def load_palette_rgb(pal_path: Path):
    lines = [ln.strip() for ln in pal_path.read_text(encoding="utf-8").splitlines() if ln.strip()]
    assert lines[0] == "JASC-PAL", f"Unexpected palette header: {lines[0]}"
    count = int(lines[2])
    colors = set()
    for ln in lines[3:3 + count]:
        parts = [int(x) for x in ln.split()]
        r, g, b = parts[0], parts[1], parts[2]
        a = parts[3] if len(parts) >= 4 else 255
        if a == 255:
            colors.add((r, g, b))
    return colors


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


def upscale_v4_pngs():
    scaled_count = 0
    for name, nw, nh, scale, _ in V4_ASSETS:
        p = PNG_DIR / f"{name}.png"
        im = Image.open(p).convert("RGBA")
        if im.size != (nw, nh):
            sys.exit(f"{name}: expected native {nw}x{nh} before upscale, got {im.size}")
        if scale > 1:
            im2 = im.resize((nw * scale, nh * scale), Image.NEAREST)
            im2.save(p)
            scaled_count += 1
    print(f"Upscaled {scaled_count} V4 PNGs to exact 2x NEAREST (2 kept at 1x native) in {PNG_DIR}")


def audit_aseprite(ase_path: Path, require_slice: bool):
    if not ase_path.exists():
        return [f"{ase_path.name}: missing .aseprite file"]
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


def audit_png(png_path: Path, expected_w: int, expected_h: int, allowed_rgb: set, check_2x_blocks: bool):
    if not png_path.exists():
        return [f"{png_path.name}: missing .png file"]
    im = Image.open(png_path).convert("RGBA")
    arr = np.array(im)
    h, w, _ = arr.shape
    errs = []
    if (w, h) != (expected_w, expected_h):
        errs.append(f"{png_path.name}: size={w}x{h}, expected {expected_w}x{expected_h}")

    r = arr[:, :, 0].astype(int)
    g = arr[:, :, 1].astype(int)
    b = arr[:, :, 2].astype(int)
    a = arr[:, :, 3]

    opaque = a == 255
    semi_mask = (a > 0) & (a < 255)
    if semi_mask.any():
        semi_rgba = {tuple(int(v) for v in row) for row in np.unique(arr[semi_mask], axis=0)}
        bad_semi = semi_rgba - {ALLOWED_SHADOW_RGBA}
        if bad_semi:
            errs.append(f"{png_path.name}: disallowed semi-alpha colors found: {sorted(bad_semi)}")

    chroma_green = int((opaque & (g >= 230) & (r <= 40) & (b <= 40)).sum())
    chroma_magenta = int((opaque & (r >= 230) & (b >= 230) & (g <= 40)).sum())
    if chroma_green > 0:
        errs.append(f"{png_path.name}: chroma_green={chroma_green}")
    if chroma_magenta > 0:
        errs.append(f"{png_path.name}: chroma_magenta={chroma_magenta}")
    if not opaque.any():
        errs.append(f"{png_path.name}: completely empty!")

    unique_cols = {tuple(int(v) for v in row) for row in np.unique(arr[opaque][:, :3], axis=0)}
    off_palette = unique_cols - allowed_rgb
    if off_palette:
        errs.append(f"{png_path.name}: off-palette opaque colors found: {sorted(off_palette)}")

    if check_2x_blocks and (w % 2 == 0) and (h % 2 == 0):
        b00 = arr[0::2, 0::2]
        b01 = arr[0::2, 1::2]
        b10 = arr[1::2, 0::2]
        b11 = arr[1::2, 1::2]
        if not (np.array_equal(b00, b01) and np.array_equal(b00, b10) and np.array_equal(b00, b11)):
            errs.append(f"{png_path.name}: failed 2x2 NEAREST texel grid check")

    return errs


def audit_nine_slice_stretch_invariants(png_path: Path, cx: int, cy: int, cw: int, ch: int, scale: int):
    arr = np.array(Image.open(png_path).convert("RGBA"))
    x0, x1 = cx * scale, (cx + cw) * scale
    y0, y1 = cy * scale, (cy + ch) * scale
    errs = []

    h_strip = arr[:, x0:x1, :]
    if not np.all(h_strip == h_strip[:, 0:1, :]):
        bad_rows = np.where(~np.all(h_strip == h_strip[:, 0:1, :], axis=(1, 2)))[0]
        errs.append(f"{png_path.name}: horizontal 9-slice stretch band not uniform at rows {bad_rows[:8].tolist()}")

    v_strip = arr[y0:y1, :, :]
    if not np.all(v_strip == v_strip[0:1, :, :]):
        bad_cols = np.where(~np.all(v_strip == v_strip[0:1, :, :], axis=(0, 2)))[0]
        errs.append(f"{png_path.name}: vertical 9-slice stretch band not uniform at cols {bad_cols[:8].tolist()}")

    return errs


def audit_mirror_pair(left_path: Path, right_path: Path):
    a_l = np.array(Image.open(left_path).convert("RGBA"))
    a_r = np.array(Image.open(right_path).convert("RGBA"))
    if not np.array_equal(a_l[:, ::-1, :], a_r):
        return [f"{right_path.name}: not an exact horizontal mirror of {left_path.name}"]
    return []


def stretch_9slice(im: Image.Image, cx: int, cy: int, cw: int, ch: int, scale: int, out_w: int, out_h: int) -> Image.Image:
    fw, fh = im.size
    L = cx * scale
    T = cy * scale
    R = fw - (cx + cw) * scale
    B = fh - (cy + ch) * scale
    out = Image.new("RGBA", (out_w, out_h), (0, 0, 0, 0))
    out.paste(im.crop((0, 0, L, T)), (0, 0))
    out.paste(im.crop((fw - R, 0, fw, T)), (out_w - R, 0))
    out.paste(im.crop((0, fh - B, L, fh)), (0, out_h - B))
    out.paste(im.crop((fw - R, fh - B, fw, fh)), (out_w - R, out_h - B))
    cw_out = max(1, out_w - L - R)
    ch_out = max(1, out_h - T - B)
    out.paste(im.crop((L, 0, fw - R, T)).resize((cw_out, T), Image.NEAREST), (L, 0))
    out.paste(im.crop((L, fh - B, fw - R, fh)).resize((cw_out, B), Image.NEAREST), (L, out_h - B))
    out.paste(im.crop((0, T, L, fh - B)).resize((L, ch_out), Image.NEAREST), (0, T))
    out.paste(im.crop((fw - R, T, fw, fh - B)).resize((R, ch_out), Image.NEAREST), (out_w - R, T))
    out.paste(im.crop((L, T, fw - R, fh - B)).resize((cw_out, ch_out), Image.NEAREST), (L, T))
    return out


def make_contact_sheets():
    # 1. All 34 raw assets grid (2 sheets)
    def render_grid(items, cols, cell_w, cell_h, out_path):
        rows = (len(items) + cols - 1) // cols
        sheet = Image.new("RGBA", (cols * cell_w, rows * cell_h), (38, 46, 66, 255))
        draw = ImageDraw.Draw(sheet)
        for idx, (name, nw, nh, scale, _) in enumerate(items):
            p = PNG_DIR / f"{name}.png"
            im = Image.open(p).convert("RGBA")
            disp = im if scale == 2 and im.width >= 48 else im.resize((im.width * 2, im.height * 2), Image.NEAREST)
            r, c = divmod(idx, cols)
            x0, y0 = c * cell_w, r * cell_h
            # Light mid-slate checkerboard cell background so translucent shadows are clearly visible!
            draw.rectangle([x0 + 4, y0 + 4, x0 + cell_w - 5, y0 + cell_h - 5], fill=(64, 78, 108, 255), outline=(92, 110, 145, 255))
            px_x = x0 + (cell_w - disp.width) // 2
            px_y = y0 + 24 + (cell_h - 30 - disp.height) // 2
            sheet.alpha_composite(disp, (px_x, max(y0 + 20, px_y)))
            draw.text((x0 + 10, y0 + 7), f"{name} ({im.width}x{im.height})", fill=(255, 240, 190, 255))
        sheet.save(out_path)
        print(f"Saved contact sheet: {out_path}")

    render_grid(V4_ASSETS[:17], 5, 224, 246, PNG_DIR / "_sheet_v4_frames_1.png")
    render_grid(V4_ASSETS[17:], 5, 224, 246, PNG_DIR / "_sheet_v4_frames_2.png")

    # 2. Live 9-Slice Mockup Assembly Preview Sheet (real game sizes!)
    sheet = Image.new("RGBA", (1120, 620), (54, 74, 106, 255))
    draw = ImageDraw.Draw(sheet)
    draw.text((16, 12), "V4 DE-WEIGHTED LIVE 9-SLICE STRETCH PREVIEW (1:1 Runtime Sizes on Mid-Office Backdrop)", fill=(255, 243, 176, 255))

    meta = {row[0]: row for row in V4_ASSETS}
    def get_stretched(name, ow, oh):
        _, nw, nh, sc, sl = meta[name]
        im = Image.open(PNG_DIR / f"{name}.png").convert("RGBA")
        return stretch_9slice(im, sl[0], sl[1], sl[2], sl[3], sc, ow, oh)

    # A. DesktopIM window (380x215) + internal BubbleLight (340x86) + PortraitBox_Boss (72x72)
    im_win = get_stretched("T_UI_DesktopIMFrame", 380, 215)
    sheet.alpha_composite(im_win, (24, 42))
    im_p_boss = get_stretched("T_UI_PortraitBox_Boss", 72, 72)
    sheet.alpha_composite(im_p_boss, (42, 74))
    im_bub_in = get_stretched("T_UI_BubbleLight", 344, 82)
    sheet.alpha_composite(im_bub_in, (40, 152))
    draw.text((24, 264), "DesktopIM 380x215 + PortraitBox 72x72 + BubbleLight", fill=(230, 240, 255, 255))

    # B. Colleague Badges (Normal + Target, 118x48)
    sheet.alpha_composite(get_stretched("T_UI_BadgeNormal", 118, 48), (440, 60))
    sheet.alpha_composite(get_stretched("T_UI_BadgeTarget", 118, 48), (580, 60))
    draw.text((440, 118), "Badges 118x48 (Normal / Target)", fill=(230, 240, 255, 255))

    # C. Low-profile SHIFT Keycaps (Normal + Dark, 176x44 exact 1:1!)
    sheet.alpha_composite(get_stretched("T_UI_KeycapNormal", 176, 44), (440, 160))
    sheet.alpha_composite(get_stretched("T_UI_KeycapDark",   176, 44), (636, 160))
    draw.text((440, 212), "SHIFT Keycaps 176x44 (1:1 Native 2x)", fill=(230, 240, 255, 255))

    # D. Card Front (178x254) + Internal BubbleLight (156x146) + PortraitBox_Normal (40x40)
    card_f = get_stretched("T_UI_CardFront", 178, 254)
    sheet.alpha_composite(card_f, (24, 304))
    sheet.alpha_composite(get_stretched("T_UI_BubbleLight", 156, 148), (33, 342))
    sheet.alpha_composite(get_stretched("T_UI_PortraitBox_Normal", 40, 40), (146, 502))
    draw.text((24, 566), "CardFront 178x254 + Bubble + 40x40 Avatar", fill=(230, 240, 255, 255))

    # E. Card Front Hover (178x254)
    sheet.alpha_composite(get_stretched("T_UI_CardFront_Hover", 178, 254), (222, 304))
    sheet.alpha_composite(get_stretched("T_UI_BubbleLight", 156, 148), (231, 342))
    sheet.alpha_composite(get_stretched("T_UI_PortraitBox_Normal", 40, 40), (344, 502))
    draw.text((222, 566), "CardFront_Hover", fill=(255, 240, 180, 255))

    # F. Card Back (178x254) + BubbleDark + PortraitBox_Dark (40x40)
    sheet.alpha_composite(get_stretched("T_UI_CardBack", 178, 254), (420, 304))
    sheet.alpha_composite(get_stretched("T_UI_BubbleDark", 156, 148), (429, 342))
    sheet.alpha_composite(get_stretched("T_UI_PortraitBox_Dark", 40, 40), (542, 502))
    draw.text((420, 566), "CardBack + BubbleDark + 40x40", fill=(255, 190, 210, 255))

    # G. Slacking EndCard (162x246) + Safe EndCard (162x246) + Boba/ClockOut icons (64x64)
    sheet.alpha_composite(get_stretched("T_UI_EndCard", 162, 246), (620, 312))
    slacking_ico = Image.open(PNG_DIR / "T_Icon_Slacking.png").convert("RGBA").resize((64, 64), Image.NEAREST)
    sheet.alpha_composite(slacking_ico, (669, 368))
    draw.text((620, 566), "EndCard 162x246 + 64x64 Boba", fill=(255, 240, 180, 255))

    sheet.alpha_composite(get_stretched("T_UI_EndCardSafe", 162, 246), (802, 312))
    clock_ico = Image.open(PNG_DIR / "T_Icon_ClockOut.png").convert("RGBA").resize((64, 64), Image.NEAREST)
    sheet.alpha_composite(clock_ico, (851, 368))
    draw.text((802, 566), "EndCardSafe 162x246", fill=(180, 255, 200, 255))

    # H. ChoiceKeep + ChoiceShift + BtnConfirm
    sheet.alpha_composite(get_stretched("T_UI_ChoiceKeep",  240, 68), (850, 42))
    sheet.alpha_composite(get_stretched("T_UI_ChoiceShift", 240, 68), (850, 124))
    sheet.alpha_composite(get_stretched("T_UI_BtnConfirm",  220, 46), (860, 206))
    draw.text((850, 260), "ChoiceKeep / ChoiceShift / Confirm", fill=(230, 240, 255, 255))

    out_path = PNG_DIR / "_sheet_v4_stretch_test.png"
    sheet.save(out_path)
    print(f"Saved live 9-slice assembly preview: {out_path}")


def main():
    allowed_rgb = load_palette_rgb(PAL_FILE)
    print(f"Loaded {len(allowed_rgb)} opaque colors from {PAL_FILE.name}")

    run_build()
    upscale_v4_pngs()

    all_errors = []
    for name, nw, nh, scale, sl_center in V4_ASSETS:
        ase_p = UI_ASE_DIR / f"{name}.aseprite"
        png_p = PNG_DIR / f"{name}.png"
        all_errors += audit_aseprite(ase_p, require_slice=(sl_center is not None))
        all_errors += audit_png(png_p, nw * scale, nh * scale, allowed_rgb, check_2x_blocks=(scale == 2))
        if sl_center is not None:
            cx, cy, cw, ch = sl_center
            all_errors += audit_nine_slice_stretch_invariants(png_p, cx, cy, cw, ch, scale)

    all_errors += audit_mirror_pair(PNG_DIR / "T_UI_BubbleTail_L.png", PNG_DIR / "T_UI_BubbleTail_R.png")

    make_contact_sheets()

    if all_errors:
        print(f"V4 AUDIT FAILED ({len(all_errors)} issues):")
        for e in all_errors:
            print("  -", e)
        sys.exit(1)

    print(f"V4 AUDIT PASSED: {len(V4_ASSETS)}/{len(V4_ASSETS)} de-weighted UI assets verified!")
    print("  - 4 layers + NineSlice verified via Aseprite CLI")
    print("  - 100% shift_comic48.pal compliant (opaque body) + single pure rgba(11,14,26,96) shadow")
    print("  - Exact 2x2 NEAREST texel grid, exact 9-slice stretch invariants, exact L/R mirror")


if __name__ == "__main__":
    main()
