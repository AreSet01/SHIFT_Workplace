import subprocess
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

ASEPRITE_EXE = r"F:\Aseprite\aseprite\build\bin\aseprite.exe"
LUA_SCRIPT = r"E:\SHIFT\ArtSource\Aseprite\Scripts\build_ui_kit_v3.lua"
PAL_FILE = Path(r"E:\SHIFT\ArtSource\Aseprite\Palette\shift_comic48.pal")
UI_ASE_DIR = Path(r"E:\SHIFT\ArtSource\Aseprite\UI")
PNG_DIR = Path(r"E:\SHIFT\Saved\Imports\PixelUI_V2")

EXPECTED_LAYERS = [
    "01_DropShadow",
    "02_FillAndDither",
    "03_BevelAndDetails",
    "04_PixelBorder",
]

# V3 incremental assets: (name, native_w, native_h, export_scale, require_slice, slice_center)
V3_ASSETS = [
    ("T_UI_DesktopIMFrame", 96, 96, 2, True,  (18, 18, 48, 66)),
    ("T_UI_BubbleTail_L",   12,  8, 2, False, None),
    ("T_UI_BubbleTail_R",   12,  8, 2, False, None),
]

# Existing V2.1 Hover EndCards to cross-verify (read-only audit)
VERIFY_EXISTING = [
    ("T_UI_EndCard_Hover",     160, 208, True),
    ("T_UI_EndCardSafe_Hover", 160, 208, True),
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


def upscale_v3_pngs():
    for name, nw, nh, scale, _, _ in V3_ASSETS:
        p = PNG_DIR / f"{name}.png"
        im = Image.open(p).convert("RGBA")
        if im.size != (nw, nh):
            sys.exit(f"{name}: expected native {nw}x{nh} before upscale, got {im.size}")
        if scale > 1:
            im2 = im.resize((nw * scale, nh * scale), Image.NEAREST)
            im2.save(p)
    print(f"Upscaled {len(V3_ASSETS)} V3 PNGs to exact 2x NEAREST in {PNG_DIR}")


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


def audit_png(png_path: Path, expected_w: int, expected_h: int, allowed_rgb: set, check_2x_blocks: bool = True):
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
    semi_alpha = int(((a > 0) & (a < 255)).sum())
    chroma_green = int((opaque & (g >= 230) & (r <= 40) & (b <= 40)).sum())
    chroma_magenta = int((opaque & (r >= 230) & (b >= 230) & (g <= 40)).sum())

    if semi_alpha > 0:
        errs.append(f"{png_path.name}: semi_alpha={semi_alpha}")
    if chroma_green > 0:
        errs.append(f"{png_path.name}: chroma_green={chroma_green}")
    if chroma_magenta > 0:
        errs.append(f"{png_path.name}: chroma_magenta={chroma_magenta}")
    if not opaque.any():
        errs.append(f"{png_path.name}: completely empty!")

    # Verify 100% palette compliance against shift_comic48.pal
    unique_cols = {tuple(int(v) for v in row) for row in np.unique(arr[opaque][:, :3], axis=0)}
    off_palette = unique_cols - allowed_rgb
    if off_palette:
        errs.append(f"{png_path.name}: off-palette colors found: {sorted(off_palette)}")

    # Verify exact 2x NEAREST texel grid (every 2x2 block is uniform)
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

    # Horizontal stretch strip [x0..x1-1] must be horizontally constant for every row
    h_strip = arr[:, x0:x1, :]
    if not np.all(h_strip == h_strip[:, 0:1, :]):
        bad_rows = np.where(~np.all(h_strip == h_strip[:, 0:1, :], axis=(1, 2)))[0]
        errs.append(f"{png_path.name}: horizontal 9-slice stretch band not uniform at 2x rows {bad_rows[:8].tolist()}")

    # Vertical stretch strip [y0..y1-1] must be vertically constant for every column
    v_strip = arr[y0:y1, :, :]
    if not np.all(v_strip == v_strip[0:1, :, :]):
        bad_cols = np.where(~np.all(v_strip == v_strip[0:1, :, :], axis=(0, 2)))[0]
        errs.append(f"{png_path.name}: vertical 9-slice stretch band not uniform at 2x cols {bad_cols[:8].tolist()}")

    return errs


def audit_mirror_pair(left_path: Path, right_path: Path):
    a_l = np.array(Image.open(left_path).convert("RGBA"))
    a_r = np.array(Image.open(right_path).convert("RGBA"))
    if not np.array_equal(a_l[:, ::-1, :], a_r):
        return [f"{right_path.name}: not an exact horizontal mirror of {left_path.name}"]
    return []


def make_v3_preview_sheet():
    # Create an enlarged inspection contact sheet showing:
    # 1) T_UI_DesktopIMFrame at 2x (192x192) + simulated 380x240 9-slice stretch preview!
    # 2) T_UI_BubbleTail_L & R zoomed 6x (144x96) + tint previews (Ivory, Plum Dark, Navy, Brass)
    sheet = Image.new("RGBA", (860, 480), (26, 31, 46, 255))
    draw = ImageDraw.Draw(sheet)

    # Panel 1: Native 2x T_UI_DesktopIMFrame (192x192)
    im_frame = Image.open(PNG_DIR / "T_UI_DesktopIMFrame.png").convert("RGBA")
    draw.rectangle([12, 12, 232, 248], fill=(40, 48, 68, 255), outline=(80, 96, 130, 255))
    draw.text((20, 18), "T_UI_DesktopIMFrame (192x192)", fill=(255, 224, 130, 255))
    sheet.alpha_composite(im_frame, (26, 44))

    # Panel 2: Simulated 9-Slice stretch to 380x220 (actual WBP_DesktopIM size!)
    draw.rectangle([244, 12, 848, 268], fill=(40, 48, 68, 255), outline=(80, 96, 130, 255))
    draw.text((254, 18), "9-Slice Stretch Test (380x210, margins 36/36/60/24 px @ 2x)", fill=(153, 233, 242, 255))
    L, T, R, B = 36, 36, 60, 24
    sw, sh = 380, 210
    fw, fh = im_frame.size
    stretched = Image.new("RGBA", (sw, sh), (0, 0, 0, 0))
    # 4 corners
    stretched.paste(im_frame.crop((0, 0, L, T)), (0, 0))
    stretched.paste(im_frame.crop((fw - R, 0, fw, T)), (sw - R, 0))
    stretched.paste(im_frame.crop((0, fh - B, L, fh)), (0, sh - B))
    stretched.paste(im_frame.crop((fw - R, fh - B, fw, fh)), (sw - R, sh - B))
    # 4 edges
    stretched.paste(im_frame.crop((L, 0, fw - R, T)).resize((sw - L - R, T), Image.NEAREST), (L, 0))
    stretched.paste(im_frame.crop((L, fh - B, fw - R, fh)).resize((sw - L - R, B), Image.NEAREST), (L, sh - B))
    stretched.paste(im_frame.crop((0, T, L, fh - B)).resize((L, sh - T - B), Image.NEAREST), (0, T))
    stretched.paste(im_frame.crop((fw - R, T, fw, fh - B)).resize((R, sh - T - B), Image.NEAREST), (sw - R, T))
    # center
    stretched.paste(im_frame.crop((L, T, fw - R, fh - B)).resize((sw - L - R, sh - T - B), Image.NEAREST), (L, T))
    sheet.alpha_composite(stretched, (340, 44))

    # Panel 3: Bubble Tails zoomed 6x + tint previews
    draw.rectangle([12, 280, 848, 468], fill=(40, 48, 68, 255), outline=(80, 96, 130, 255))
    im_tl = Image.open(PNG_DIR / "T_UI_BubbleTail_L.png").convert("RGBA")
    im_tr = Image.open(PNG_DIR / "T_UI_BubbleTail_R.png").convert("RGBA")

    draw.text((22, 288), "T_UI_BubbleTail_L (24x16, 6x zoom)", fill=(255, 224, 130, 255))
    sheet.alpha_composite(im_tl.resize((im_tl.width * 6, im_tl.height * 6), Image.NEAREST), (30, 316))

    draw.text((230, 288), "T_UI_BubbleTail_R (24x16, 6x zoom)", fill=(255, 224, 130, 255))
    sheet.alpha_composite(im_tr.resize((im_tr.width * 6, im_tr.height * 6), Image.NEAREST), (238, 316))

    # Tint tests (Ivory Light, Plum Dark, Navy Dialog, Brass Drop)
    def tint(im_src, rgb):
        a = np.array(im_src).astype(float)
        a[:, :, 0] = a[:, :, 0] * (rgb[0] / 255.0)
        a[:, :, 1] = a[:, :, 1] * (rgb[1] / 255.0)
        a[:, :, 2] = a[:, :, 2] * (rgb[2] / 255.0)
        return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGBA")

    draw.text((450, 288), "TintColor Previews (4x zoom: Ivory / Plum / Navy / Brass)", fill=(153, 233, 242, 255))
    tints = [
        ("Ivory", (255, 253, 247)),
        ("Plum",  (59,  21,  51)),
        ("Navy",  (22,  27,  46)),
        ("Brass", (255, 202, 71)),
    ]
    for i, (label, rgb) in enumerate(tints):
        tx = 450 + i * 96
        draw.text((tx, 312), label, fill=(220, 228, 240, 255))
        sheet.alpha_composite(tint(im_tl, rgb).resize((72, 48), Image.NEAREST), (tx, 332))
        sheet.alpha_composite(tint(im_tr, rgb).resize((72, 48), Image.NEAREST), (tx, 392))

    out_path = PNG_DIR / "_sheet_v3_delta.png"
    sheet.save(out_path)
    print(f"Saved V3 inspection contact sheet: {out_path}")


def main():
    allowed_rgb = load_palette_rgb(PAL_FILE)
    print(f"Loaded {len(allowed_rgb)} opaque colors from {PAL_FILE.name}")

    run_build()
    upscale_v3_pngs()

    all_errors = []
    for name, nw, nh, scale, req_slice, sl_center in V3_ASSETS:
        ase_p = UI_ASE_DIR / f"{name}.aseprite"
        png_p = PNG_DIR / f"{name}.png"
        all_errors += audit_aseprite(ase_p, req_slice)
        all_errors += audit_png(png_p, nw * scale, nh * scale, allowed_rgb, check_2x_blocks=(scale == 2))
        if sl_center:
            cx, cy, cw, ch = sl_center
            all_errors += audit_nine_slice_stretch_invariants(png_p, cx, cy, cw, ch, scale)

    all_errors += audit_mirror_pair(PNG_DIR / "T_UI_BubbleTail_L.png", PNG_DIR / "T_UI_BubbleTail_R.png")

    for name, ew, eh, req_slice in VERIFY_EXISTING:
        ase_p = UI_ASE_DIR / f"{name}.aseprite"
        png_p = PNG_DIR / f"{name}.png"
        all_errors += audit_aseprite(ase_p, req_slice)
        all_errors += audit_png(png_p, ew, eh, allowed_rgb, check_2x_blocks=True)

    make_v3_preview_sheet()

    if all_errors:
        print(f"V3 AUDIT FAILED ({len(all_errors)} issues):")
        for e in all_errors:
            print("  -", e)
        sys.exit(1)

    print("V3 AUDIT PASSED: 3/3 new V3 assets + 2/2 existing EndCard Hover assets verified!")
    print("  - 4 layers + NineSlice verified via Aseprite CLI")
    print("  - 0 semi-alpha, 0 neon fringe, 100% shift_comic48.pal compliant")
    print("  - Exact 2x NEAREST texel grid, exact 9-slice stretch invariants, exact L/R mirror")


if __name__ == "__main__":
    main()
