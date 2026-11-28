"""
build_posters_en.py
Builds English 3D office posters:
  - E:/SHIFT/ArtSource/Blender/Textures/T_Poster_Align_EN.png (128x160)
  - E:/SHIFT/ArtSource/Blender/Textures/T_Poster_KPI_EN.png (128x160)
Preserves exact pixel borders, hazard stripes, central Blame Pot / rising KPI bar chart,
and exact 10-color poster palette from the original T_Poster_Align.png and T_Poster_KPI.png.
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

TEX_DIR = Path(r"E:/SHIFT/ArtSource/Blender/Textures")
FONT_PATH = Path(r"E:/SHIFT/Saved/Imports/PixelUI_EN/F_ShiftPixel_EN.ttf")

# Exact colors used by the original 3D posters
C_INK    = (14, 18, 32, 255)    # #0E1220
C_BG     = (27, 32, 52, 255)    # #1B2034
C_SLATE  = (43, 51, 77, 255)    # #2B334D
C_YELLOW = (255, 224, 102, 255) # #FFE066
C_RED_HI = (228, 59, 68, 255)   # #E43B44
C_RED_DK = (184, 29, 36, 255)   # #B81D24
C_WHITE  = (255, 255, 255, 255) # #FFFFFF
C_SILVER = (220, 228, 240, 255) # #DCE4F0

# Crisp 2x-scaled 4x7 block pixel display glyphs (14px tall at 2x)
HEADER_FONT_4X7 = {
    "O": [".##.", "#..#", "#..#", "#..#", "#..#", "#..#", ".##."],
    "F": ["####", "#...", "#...", "###.", "#...", "#...", "#..."],
    "I": ["###",  ".#.",  ".#.",  ".#.",  ".#.",  ".#.",  "###"],
    "C": [".###", "#...", "#...", "#...", "#...", "#...", ".###"],
    "E": ["####", "#...", "#...", "###.", "#...", "#...", "####"],
    "R": ["###.", "#..#", "#..#", "###.", "#.#.", "#..#", "#..#"],
    "U": ["#..#", "#..#", "#..#", "#..#", "#..#", "#..#", ".##."],
    "L": ["#...", "#...", "#...", "#...", "#...", "#...", "####"],
    "S": [".###", "#...", "#...", ".##.", "...#", "...#", "###."],
}

# Crisp 2x-scaled 4x8 block pixel display glyphs for tall KPI header (16px tall at 2x, matches original KPI!)
HEADER_FONT_4X8 = {
    "K": ["#..#", "#..#", "#.#.", "##..", "##..", "#.#.", "#..#", "#..#"],
    "P": ["###.", "#..#", "#..#", "###.", "#...", "#...", "#...", "#..."],
    "I": ["###",  ".#.",  ".#.",  ".#.",  ".#.",  ".#.",  ".#.",  "###"],
    "S": [".###", "#...", "#...", ".##.", "...#", "...#", "...#", "###."],
    "R": ["###.", "#..#", "#..#", "###.", "#.#.", "#..#", "#..#", "#..#"],
    "N": ["#..#", "##.#", "##.#", "#.##", "#.##", "#..#", "#..#", "#..#"],
    "T": ["#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."],
    "!": ["#",    "#",    "#",    "#",    "#",    "#",    ".",    "#"],
}


def draw_outlined_bitmap(arr: np.ndarray, mask: np.ndarray, ox: int, oy: int, fg_rgba, outline_rgba=C_INK, outline_diag: bool = True) -> None:
    mh, mw = mask.shape
    h, w, _ = arr.shape
    offsets = [(-1, 0), (1, 0), (0, -1), (0, 1)]
    if outline_diag:
        offsets += [(-1, -1), (1, -1), (-1, 1), (1, 1)]
    for y in range(mh):
        for x in range(mw):
            if mask[y, x]:
                continue
            hit = False
            for dx, dy in offsets:
                nx, ny = x + dx, y + dy
                if 0 <= nx < mw and 0 <= ny < mh and mask[ny, nx]:
                    hit = True
                    break
            if hit:
                px, py = ox + x, oy + y
                if 0 <= px < w and 0 <= py < h:
                    arr[py, px] = outline_rgba
    for y in range(mh):
        for x in range(mw):
            if mask[y, x]:
                px, py = ox + x, oy + y
                if 0 <= px < w and 0 <= py < h:
                    arr[py, px] = fg_rgba


def render_ttf_mask(text: str, size: int) -> np.ndarray:
    font = ImageFont.truetype(str(FONT_PATH), size)
    canvas = Image.new("1", (size * max(4, len(text) + 4), size * 2), 0)
    draw = ImageDraw.Draw(canvas)
    draw.fontmode = "1"
    draw.text((4, 4), text, font=font, fill=1)
    bbox = canvas.getbbox()
    if not bbox:
        return np.zeros((1, 1), dtype=bool)
    cropped = canvas.crop(bbox)
    return np.array(cropped, dtype=bool)


def render_block_2x_mask(font_map: dict[str, list[str]], text: str, scale_x: int = 2, scale_y: int = 2, letter_gap: int = 2, space_w: int = 6) -> np.ndarray:
    h_rows = len(next(iter(font_map.values())))
    cols = []
    for idx, ch in enumerate(text):
        if ch == " ":
            cols.append(np.zeros((h_rows * scale_y, space_w), dtype=bool))
            continue
        rows = font_map[ch]
        g = np.array([[c == "#" for c in r] for r in rows], dtype=bool)
        g = np.repeat(np.repeat(g, scale_y, axis=0), scale_x, axis=1)
        cols.append(g)
        if idx < len(text) - 1 and text[idx + 1] != " ":
            cols.append(np.zeros((h_rows * scale_y, letter_gap), dtype=bool))
    return np.hstack(cols)


def build_align_poster() -> Path:
    src = Image.open(TEX_DIR / "T_Poster_Align.png").convert("RGBA")
    arr = np.array(src)

    # 1. Clear old Chinese header text area (y=18..42, x=4..123)
    arr[18:43, 4:124] = C_BG

    # 2. Clear old Chinese red banner interior (y=115..135, x=11..116) preserving yellow border
    arr[115:136, 11:117] = C_RED_DK

    # 3. Header: "OFFICE RULES" (crisp 2x block display, 14px tall, clear word gap)
    hdr_mask = render_block_2x_mask(HEADER_FONT_4X7, "OFFICE RULES", scale_x=2, scale_y=2, letter_gap=1, space_w=6)
    mh, mw = hdr_mask.shape
    hx = (128 - mw) // 2
    hy = 18 + (25 - mh) // 2
    draw_outlined_bitmap(arr, hdr_mask, hx, hy, C_YELLOW, C_INK, outline_diag=True)

    # 4. Red banner: "PASS THE POT" (crisp 1:1 12px F_ShiftPixel_EN.ttf inside x=11..116, y=115..135)
    ban_mask = render_ttf_mask("PASS THE POT", 12)
    bh, bw = ban_mask.shape
    bx = 11 + (106 - bw) // 2
    by = 115 + (21 - bh) // 2
    draw_outlined_bitmap(arr, ban_mask, bx, by, C_WHITE, C_INK, outline_diag=True)

    out_path = TEX_DIR / "T_Poster_Align_EN.png"
    Image.fromarray(arr, mode="RGBA").save(out_path)
    print(f"Built {out_path}: hdr={mw}x{mh} at ({hx},{hy}), banner={bw}x{bh} at ({bx},{by})")
    return out_path


def build_kpi_poster() -> Path:
    src = Image.open(TEX_DIR / "T_Poster_KPI.png").convert("RGBA")
    arr = np.array(src)

    # 1. Clear old Chinese header text inside red header box (y=6..35, x=6..121)
    arr[6:36, 6:122] = C_RED_HI

    # 2. Clear old Chinese middle strip interior (y=120..138, x=8..119)
    arr[120:139, 8:120] = C_SLATE

    # 3. Clear old Chinese bottom strip (y=139..153, x=6..121)
    arr[139:154, 6:122] = C_BG

    # 4. Header: "KPI SPRINT!" (crisp 2x 4x8 block display, 16px tall with clear word gap)
    hdr_mask = render_block_2x_mask(HEADER_FONT_4X8, "KPI SPRINT!", scale_x=2, scale_y=2, letter_gap=2, space_w=6)
    mh, mw = hdr_mask.shape
    hx = 6 + (116 - mw) // 2
    hy = 6 + (30 - mh) // 2
    draw_outlined_bitmap(arr, hdr_mask, hx, hy, C_YELLOW, C_INK, outline_diag=True)

    # 5. Middle strip: "ALIGN · HUSTLE" (12px F_ShiftPixel_EN.ttf words + crisp 2x2 middle dot matching original)
    left_m  = render_ttf_mask("ALIGN", 12)
    right_m = render_ttf_mask("HUSTLE", 12)
    dot_m   = np.ones((2, 2), dtype=bool)
    mh_t = max(left_m.shape[0], right_m.shape[0])
    gap = 4
    total_w = left_m.shape[1] + gap + 2 + gap + right_m.shape[1]
    mid_mask = np.zeros((mh_t, total_w), dtype=bool)
    mid_mask[:left_m.shape[0], :left_m.shape[1]] = left_m
    dot_x = left_m.shape[1] + gap
    dot_y = (mh_t - 2) // 2
    mid_mask[dot_y:dot_y + 2, dot_x:dot_x + 2] = dot_m
    rx = dot_x + 2 + gap
    mid_mask[:right_m.shape[0], rx:rx + right_m.shape[1]] = right_m

    mdh, mdw = mid_mask.shape
    mdx = 8 + (112 - mdw) // 2
    mdy = 120 + (19 - mdh) // 2
    draw_outlined_bitmap(arr, mid_mask, mdx, mdy, C_SILVER, C_INK, outline_diag=True)

    # 6. Bottom strip: "24/7 GRIND" (crisp 1:1 12px F_ShiftPixel_EN.ttf inside x=6..121, y=139..153)
    bot_mask = render_ttf_mask("24/7 GRIND", 12)
    bth, btw = bot_mask.shape
    btx = 6 + (116 - btw) // 2
    bty = 139 + (15 - bth) // 2
    draw_outlined_bitmap(arr, bot_mask, btx, bty, C_YELLOW, C_INK, outline_diag=True)

    out_path = TEX_DIR / "T_Poster_KPI_EN.png"
    Image.fromarray(arr, mode="RGBA").save(out_path)
    print(f"Built {out_path}: hdr={mw}x{mh} at ({hx},{hy}), mid={mdw}x{mdh} at ({mdx},{mdy}), bot={btw}x{bth} at ({btx},{bty})")
    return out_path


def main() -> None:
    build_align_poster()
    build_kpi_poster()


if __name__ == "__main__":
    main()
