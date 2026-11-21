#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
process_sprites.py
Track A: GBA <<Ace Attorney>> / <<Kunio-kun>> Character Portrait (64x64) & Arcade Status Icon (32x32)
Chroma-key despill, tight silhouette framing, crisp Ridge-NMS dark-ink-preserving downsampling,
24-color cel quantization, and Aseprite 4-layer (.aseprite + RGBA8 .png) packaging pipeline.
"""

import os
import shutil
import subprocess
import sys
import tempfile
from collections import deque
from typing import Dict, List, Optional, Tuple

import numpy as np
from PIL import Image

ASEPRITE_EXE = r"F:\Aseprite\aseprite\build\bin\aseprite.exe"
SCRIPT_DIR = r"E:\SHIFT\ArtSource\Aseprite\Scripts"
LUA_SCRIPT = os.path.join(SCRIPT_DIR, "build_sprites.lua")
CHAR_ASE_DIR = r"E:\SHIFT\ArtSource\Aseprite\Characters"
ICON_ASE_DIR = r"E:\SHIFT\ArtSource\Aseprite\Icons"
PNG_OUT_DIR = r"E:\SHIFT\Saved\Imports\PixelUI"

RAW_BRAIN_DIR = r"C:\Users\19096\.gemini\antigravity\brain\03a44eeb-805e-4e96-b4ae-5e6da2dd5c91"
RAW_SOURCES = {
    "sheet_me": os.path.join(RAW_BRAIN_DIR, "office_worker_shift_sheet_1795246690098.jpg"),
    "li": os.path.join(RAW_BRAIN_DIR, "xiao_li_portrait_1795243872865.jpg"),
    "zhang": os.path.join(RAW_BRAIN_DIR, "old_zhang_bust_1795246699758.jpg"),
    "chen": os.path.join(RAW_BRAIN_DIR, "brother_chen_bust_1795246694511.jpg"),
    "boss": os.path.join(RAW_BRAIN_DIR, "director_wang_portrait_1795246697372.jpg"),
    "hr": os.path.join(RAW_BRAIN_DIR, "hr_director_portrait_1795246699275.jpg"),
    "icons": os.path.join(RAW_BRAIN_DIR, "pixel_icons_sheet_1795246702620.jpg"),
}

INK_COLOR = np.array([20, 20, 28], dtype=np.uint8)  # #14141C


def binary_dilate4(mask: np.ndarray, iterations: int = 1) -> np.ndarray:
    out = mask.copy()
    for _ in range(iterations):
        nxt = out.copy()
        nxt[1:, :] |= out[:-1, :]
        nxt[:-1, :] |= out[1:, :]
        nxt[:, 1:] |= out[:, :-1]
        nxt[:, :-1] |= out[:, 1:]
        out = nxt
    return out


def binary_erode4(mask: np.ndarray, iterations: int = 1) -> np.ndarray:
    return ~binary_dilate4(~mask, iterations)


def flood_fill_bool(allowed: np.ndarray, seeds: np.ndarray) -> np.ndarray:
    """Fast morphological iterative flood-fill in pure vectorized NumPy."""
    visited = seeds & allowed
    while True:
        nxt = binary_dilate4(visited, 4) & allowed
        if np.array_equal(nxt, visited):
            break
        visited = nxt
    return visited


def remove_small_components(mask: np.ndarray, min_pixels: int = 35) -> np.ndarray:
    H, W = mask.shape
    visited = np.zeros((H, W), dtype=bool)
    out = mask.copy()
    # Fast pre-filter: interior pixels inside large solid blocks cannot belong to tiny specks
    eroded = binary_erode4(mask, 3)
    if eroded.any():
        large_core = flood_fill_bool(mask, eroded)
    else:
        large_core = np.zeros((H, W), dtype=bool)

    candidates = mask & (~large_core)
    ys, xs = np.where(candidates)
    for sy, sx in zip(ys.tolist(), xs.tolist()):
        if visited[sy, sx]:
            continue
        comp = [(sy, sx)]
        visited[sy, sx] = True
        q = deque([(sy, sx)])
        touches_large = False
        while q:
            y, x = q.popleft()
            for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
                if 0 <= ny < H and 0 <= nx < W:
                    if large_core[ny, nx]:
                        touches_large = True
                    elif candidates[ny, nx] and not visited[ny, nx]:
                        visited[ny, nx] = True
                        q.append((ny, nx))
                        comp.append((ny, nx))
        if (not touches_large) and len(comp) < min_pixels:
            for cy, cx in comp:
                out[cy, cx] = False
    return out


def chroma_key_and_despill(img_rgb: np.ndarray, key_mode: str = "auto") -> Tuple[np.ndarray, np.ndarray, str]:
    """
    Step A: Full-resolution chroma-key background removal (edge flood-fill + interior hole detection),
    2px anti-aliased fringe stripping, and boundary spill suppression.
    """
    H, W, _ = img_rgb.shape
    arr = img_rgb.astype(np.int32)
    R, G, B = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]

    if key_mode == "auto":
        corners = np.concatenate([
            arr[:16, :16].reshape(-1, 3),
            arr[:16, -16:].reshape(-1, 3),
            arr[-16:, :16].reshape(-1, 3),
            arr[-16:, -16:].reshape(-1, 3),
        ], axis=0)
        mr, mg, mb = corners.mean(axis=0)
        key_mode = "green" if (mg - max(mr, mb) > 50) else "magenta"

    edges = np.zeros((H, W), dtype=bool)
    edges[0, :] = True
    edges[-1, :] = True
    edges[:, 0] = True
    edges[:, -1] = True

    if key_mode == "green":
        max_rb = np.maximum(R, B)
        chroma_loose = (G > 125) & ((G - max_rb) > 32)
        interior_seeds = (G > 165) & ((G - max_rb) > 45)
        bg = flood_fill_bool(chroma_loose, edges | interior_seeds)
        fg = ~bg

        fg_eroded = binary_erode4(fg, iterations=2)
        near_bg = binary_dilate4(~fg_eroded, iterations=3)
        green_fringe = near_bg & ((G - max_rb) > 16) & (G > 55)
        fg_clean = remove_small_components(fg_eroded & (~green_fringe), min_pixels=40)

        out = arr.copy()
        despill_zone = binary_dilate4(~fg_clean, iterations=6) & fg_clean
        mask_ds = despill_zone & (G > max_rb)
        out[:, :, 1] = np.where(mask_ds, max_rb, G)

        neon_g = fg_clean & (out[:, :, 1] > 155) & ((out[:, :, 1] - max_rb) > 40)
        out[:, :, 1] = np.where(neon_g, max_rb, out[:, :, 1])
    else:
        min_rb = np.minimum(R, B)
        chroma_loose = (R > 125) & (B > 125) & ((min_rb - G) > 38) & (np.abs(R - B) < 68)
        interior_seeds = (R > 165) & (B > 165) & ((min_rb - G) > 55) & (np.abs(R - B) < 58)
        bg = flood_fill_bool(chroma_loose, edges | interior_seeds)
        fg = ~bg

        fg_eroded = binary_erode4(fg, iterations=2)
        near_bg = binary_dilate4(~fg_eroded, iterations=3)
        mag_fringe = near_bg & ((min_rb - G) > 20) & (min_rb > 60) & (np.abs(R - B) < 65)
        fg_clean = remove_small_components(fg_eroded & (~mag_fringe), min_pixels=40)

        out = arr.copy()
        despill_zone = binary_dilate4(~fg_clean, iterations=6) & fg_clean
        mask_eq = despill_zone & (min_rb > G) & (np.abs(R - B) < 65)
        out[:, :, 0] = np.where(mask_eq, G, out[:, :, 0])
        out[:, :, 2] = np.where(mask_eq, G, out[:, :, 2])
        mask_b_bleed = despill_zone & (R > 180) & (B > G + 25) & ((R - B) >= 45)
        out[:, :, 2] = np.where(mask_b_bleed, G, out[:, :, 2])

        neon_m = fg_clean & (out[:, :, 0] > 155) & (out[:, :, 2] > 155) & (
            (np.minimum(out[:, :, 0], out[:, :, 2]) - out[:, :, 1]) > 45
        ) & (np.abs(out[:, :, 0] - out[:, :, 2]) < 55)
        out[:, :, 0] = np.where(neon_m, out[:, :, 1], out[:, :, 0])
        out[:, :, 2] = np.where(neon_m, out[:, :, 1], out[:, :, 2])

    return out.clip(0, 255).astype(np.uint8), fg_clean, key_mode


def strip_raw_outer_outline(rgb: np.ndarray, fg: np.ndarray, strip_iters: int = 7) -> np.ndarray:
    """
    Peel off the raw ~10px black outline ONLY where colored interior pixels exist nearby,
    preventing double-thick outlines on sweat drops/hands/icons while keeping black hair spikes intact.
    """
    max_rgb = rgb.max(axis=2)
    colored_interior = fg & (max_rgb >= 54)
    protect_zone = binary_dilate4(colored_interior, iterations=strip_iters + 5)

    fg_work = fg.copy()
    for _ in range(strip_iters):
        boundary = fg_work & binary_dilate4(~fg_work, 1)
        removable = boundary & (max_rgb < 52) & protect_zone
        if not removable.any():
            break
        fg_work = fg_work & (~removable)
    return remove_small_components(fg_work, min_pixels=25)


def kmeans_quantize_cel(pixels: np.ndarray, n_colors: int = 23, seed: int = 42) -> np.ndarray:
    N = len(pixels)
    if N == 0:
        return pixels
    uniq = np.unique(pixels, axis=0)
    if len(uniq) <= n_colors:
        return pixels

    rng = np.random.default_rng(seed)
    pts_f = pixels.astype(np.float32)
    uniq_f = uniq.astype(np.float32)

    centers = np.empty((n_colors, 3), dtype=np.float32)
    centers[0] = uniq_f[int(rng.integers(0, len(uniq_f)))]
    min_d2 = np.sum((uniq_f - centers[0]) ** 2, axis=1)

    for c in range(1, n_colors):
        total = float(min_d2.sum())
        if total <= 1e-6:
            centers[c] = uniq_f[int(rng.integers(0, len(uniq_f)))]
        else:
            probs = min_d2 / total
            centers[c] = uniq_f[int(rng.choice(len(uniq_f), p=probs))]
        min_d2 = np.minimum(min_d2, np.sum((uniq_f - centers[c]) ** 2, axis=1))

    labels = np.zeros(N, dtype=np.int32)
    for _ in range(18):
        dists = np.sum((pts_f[:, None, :] - centers[None, :, :]) ** 2, axis=2)
        new_labels = np.argmin(dists, axis=1)
        if np.array_equal(new_labels, labels):
            break
        labels = new_labels
        for c in range(n_colors):
            members = pts_f[labels == c]
            if len(members) > 0:
                centers[c] = members.mean(axis=0)

    snapped_centers = np.zeros((n_colors, 3), dtype=np.uint8)
    for c in range(n_colors):
        members = pixels[labels == c]
        if len(members) > 0:
            d = np.sum((members.astype(np.float32) - centers[c]) ** 2, axis=1)
            snapped_centers[c] = members[np.argmin(d)]
        else:
            snapped_centers[c] = np.clip(np.round(centers[c]), 0, 255).astype(np.uint8)

    return snapped_centers[labels]


def pick_medoid(rgb_pts: np.ndarray) -> np.ndarray:
    med = np.median(rgb_pts, axis=0)
    d2 = np.sum((rgb_pts.astype(np.float32) - med) ** 2, axis=1)
    return rgb_pts[int(np.argmin(d2))]


def downsample_and_quantize(
    rgb: np.ndarray,
    fg: np.ndarray,
    target_size: int,
    touches_bottom: bool,
    fixed_bbox: Optional[Tuple[int, int, int, int]] = None,
    fixed_scale: Optional[float] = None,
    head_center_x: Optional[float] = None,
) -> np.ndarray:
    """
    Step B & C: Tight silhouette crop, 2-pass Ridge-NMS dark-ink-preserving block sampling,
    outer-boundary comb-tooth suppression, and 24-color cel quantization.
    """
    if fixed_bbox is not None:
        x0, y0, x1, y1 = fixed_bbox
    else:
        ys, xs = np.where(fg)
        x0, x1 = int(xs.min()), int(xs.max())
        y0, y1 = int(ys.min()), int(ys.max())

    crop_rgb = rgb[y0:y1 + 1, x0:x1 + 1]
    crop_fg = fg[y0:y1 + 1, x0:x1 + 1]
    ch, cw = crop_fg.shape

    if touches_bottom:
        max_w = target_size - 2
        max_h = target_size - 2
    else:
        max_w = target_size - 4
        max_h = target_size - 4

    scale = fixed_scale if fixed_scale is not None else min(max_w / cw, max_h / ch)
    dst_w = max(1, min(max_w, int(round(cw * scale))))
    dst_h = max(1, min(max_h, int(round(ch * scale))))

    if head_center_x is not None:
        rel_cx = (head_center_x - x0) * (dst_w / cw)
        ox = int(round(target_size / 2.0 - rel_cx))
        ox = max(1, min(target_size - 1 - dst_w, ox))
    else:
        ox = (target_size - dst_w) // 2

    oy = (target_size - dst_h) if touches_bottom else ((target_size - dst_h) // 2)

    r32 = crop_rgb[:, :, 0].astype(np.int32)
    g32 = crop_rgb[:, :, 1].astype(np.int32)
    b32 = crop_rgb[:, :, 2].astype(np.int32)
    luma_map = (r32 * 299 + g32 * 587 + b32 * 114) // 1000
    max_map = np.maximum(np.maximum(r32, g32), b32)
    min_map = np.minimum(np.minimum(r32, g32), b32)
    chroma_map = max_map - min_map

    ink_map = (max_map < 42) & (luma_map < 34)
    white_map = (min_map > 228) & (chroma_map < 28)
    accent_map = (chroma_map > 105) & (max_map > 135)

    # Pass 1: compute opaque grid, ink score grid, white ratio grid, and non-ink medoid color per cell
    opaque_grid = np.zeros((dst_h, dst_w), dtype=bool)
    core_ink_grid = np.zeros((dst_h, dst_w), dtype=np.float32)
    full_ink_grid = np.zeros((dst_h, dst_w), dtype=np.float32)
    white_ratio_grid = np.zeros((dst_h, dst_w), dtype=np.float32)
    base_col_grid = np.zeros((dst_h, dst_w, 3), dtype=np.uint8)

    for dy in range(dst_h):
        sy0 = int(dy * ch / dst_h)
        sy1 = max(sy0 + 1, int((dy + 1) * ch / dst_h))
        bh = sy1 - sy0
        cy0 = sy0 + int(bh * 0.20)
        cy1 = max(cy0 + 1, sy1 - int(bh * 0.20))

        for dx in range(dst_w):
            sx0 = int(dx * cw / dst_w)
            sx1 = max(sx0 + 1, int((dx + 1) * cw / dst_w))
            bw = sx1 - sx0
            cx0 = sx0 + int(bw * 0.20)
            cx1 = max(cx0 + 1, sx1 - int(bw * 0.20))

            cell_fg = crop_fg[sy0:sy1, sx0:sx1]
            core_fg = crop_fg[cy0:cy1, cx0:cx1]

            if cell_fg.mean() < 0.38 and core_fg.mean() < 0.50:
                continue

            opaque_grid[dy, dx] = True
            use_core = core_fg.sum() >= 4
            use_mask = core_fg if use_core else cell_fg
            y_sl = slice(cy0, cy1) if use_core else slice(sy0, sy1)
            x_sl = slice(cx0, cx1) if use_core else slice(sx0, sx1)

            c_rgb = crop_rgb[y_sl, x_sl][use_mask]
            c_ink = ink_map[y_sl, x_sl][use_mask]
            c_white = white_map[y_sl, x_sl][use_mask]
            c_accent = accent_map[y_sl, x_sl][use_mask]
            c_chroma = chroma_map[y_sl, x_sl][use_mask]

            core_ink_grid[dy, dx] = float(c_ink.mean())
            full_ink_grid[dy, dx] = float(ink_map[sy0:sy1, sx0:sx1][cell_fg].mean())
            white_ratio_grid[dy, dx] = float(c_white.mean())

            non_ink_mask = ~c_ink
            if non_ink_mask.any():
                pool_rgb = c_rgb[non_ink_mask]
                pool_white = c_white[non_ink_mask]
                pool_accent = c_accent[non_ink_mask]
                pool_chroma = c_chroma[non_ink_mask]
            else:
                # Fallback to full cell non-ink if center core was pure ink, else INK_COLOR
                f_rgb = crop_rgb[sy0:sy1, sx0:sx1][cell_fg]
                f_ink = ink_map[sy0:sy1, sx0:sx1][cell_fg]
                if (~f_ink).any():
                    pool_rgb = f_rgb[~f_ink]
                    pool_white = white_map[sy0:sy1, sx0:sx1][cell_fg][~f_ink]
                    pool_accent = accent_map[sy0:sy1, sx0:sx1][cell_fg][~f_ink]
                    pool_chroma = chroma_map[sy0:sy1, sx0:sx1][cell_fg][~f_ink]
                else:
                    base_col_grid[dy, dx] = INK_COLOR
                    continue

            if float(pool_accent.mean()) >= 0.25 and float(np.median(pool_chroma)) < 65:
                base_col_grid[dy, dx] = pick_medoid(pool_rgb[pool_accent])
            elif float(pool_white.mean()) >= 0.40:
                base_col_grid[dy, dx] = pick_medoid(pool_rgb[pool_white])
            else:
                base_col_grid[dy, dx] = pick_medoid(pool_rgb)

    opaque_grid = remove_small_components(opaque_grid, min_pixels=2)

    # Identify outer boundary pixels of 02_CharacterBody (which already receive 1px #000000 on 03_Outline1px)
    pad_op = np.pad(opaque_grid, 1, mode="constant", constant_values=False)
    interior_op = pad_op[1:-1, 1:-1] & pad_op[:-2, 1:-1] & pad_op[2:, 1:-1] & pad_op[1:-1, :-2] & pad_op[1:-1, 2:]
    if touches_bottom:
        # Bottom row y = dst_h - 1 has no bottom outline, treat as interior if left/right/top are opaque
        b_row = dst_h - 1
        interior_op[b_row, :] = (
            pad_op[b_row + 1, 1:-1]
            & pad_op[b_row, 1:-1]
            & pad_op[b_row + 1, :-2]
            & pad_op[b_row + 1, 2:]
        )
    outer_rim = opaque_grid & (~interior_op)

    # Pass 2: Ridge Non-Maximum Suppression (NMS) for crisp, unbroken 1px interior ink lines
    score = 0.65 * core_ink_grid + 0.35 * full_ink_grid
    body = np.zeros((target_size, target_size, 4), dtype=np.uint8)

    for dy in range(dst_h):
        for dx in range(dst_w):
            if not opaque_grid[dy, dx]:
                continue

            ci = core_ink_grid[dy, dx]
            fi = full_ink_grid[dy, dx]
            wr = white_ratio_grid[dy, dx]
            sc = score[dy, dx]

            if outer_rim[dy, dx]:
                # On outer silhouette rim, only mark ink if solid black hair/suit (never residual outline comb teeth!)
                is_ink = (ci >= 0.68 and fi >= 0.62)
            else:
                if ci >= 0.50:
                    # Solid dark interior (black hair, eyebrows, pupils) unless crisp white eye glint
                    is_ink = not (wr >= 0.44 and ci < 0.58)
                elif fi >= 0.21 or ci >= 0.24:
                    # Thin comic line: keep 1px ridge peaks horizontally or vertically (never oscillates!)
                    up = score[dy - 1, dx] if dy > 0 else 0.0
                    dn = score[dy + 1, dx] if dy + 1 < dst_h else 0.0
                    lf = score[dy, dx - 1] if dx > 0 else 0.0
                    rt = score[dy, dx + 1] if dx + 1 < dst_w else 0.0

                    vert_ridge = (sc >= up) and (sc > dn or (sc == dn and dy % 2 == 0))
                    horz_ridge = (sc >= lf) and (sc > rt or (sc == rt and dx % 2 == 0))
                    is_ink = (vert_ridge or horz_ridge) and (wr < 0.52)
                else:
                    is_ink = False

            col = INK_COLOR if is_ink else base_col_grid[dy, dx]
            body[oy + dy, ox + dx, :3] = col
            body[oy + dy, ox + dx, 3] = 255

    # Quantize non-ink pixels to 23 cel colors + #14141C ink = 24 crisp colors
    opaque = body[:, :, 3] > 0
    is_ink_px = (
        opaque
        & (body[:, :, 0] == INK_COLOR[0])
        & (body[:, :, 1] == INK_COLOR[1])
        & (body[:, :, 2] == INK_COLOR[2])
    )
    non_ink = opaque & (~is_ink_px)
    if non_ink.any():
        body[non_ink, :3] = kmeans_quantize_cel(body[non_ink, :3], n_colors=23, seed=42)

    return body


def build_aura_layer(body: np.ndarray, touches_bottom: bool, mode: str) -> np.ndarray:
    """
    Build Layer 01_Aura: clean 1px rim segments hugging 03_Outline1px (zero detached dust pixels!).
    """
    H, W, _ = body.shape
    aura = np.zeros((H, W, 4), dtype=np.uint8)
    if mode == "none":
        return aura

    opaque = body[:, :, 3] > 0
    outline = binary_dilate4(opaque, 1) & (~opaque)
    if touches_bottom:
        outline[-1, :] = False

    occ = opaque | outline
    ring1 = binary_dilate4(occ, 1) & (~occ)

    if mode == "medark":
        c_deep = np.array([58, 16, 108, 255], dtype=np.uint8)   # #3A106C
        c_mid = np.array([90, 24, 154, 255], dtype=np.uint8)    # #5A189A
        for y in range(2, H - 6):
            for x in range(1, W - 1):
                if ring1[y, x]:
                    band = ((y + x) // 3) % 3
                    if band == 0:
                        aura[y, x] = c_mid if ((x + y) % 2 == 0) else c_deep
    elif mode == "boss":
        c_red = np.array([214, 40, 40, 255], dtype=np.uint8)    # #D62828
        c_amb = np.array([247, 127, 0, 255], dtype=np.uint8)    # #F77F00
        for y in range(2, H - 14):
            for x in range(1, W - 1):
                if ring1[y, x]:
                    band = ((y * 2 + x) // 3) % 4
                    if band == 0:
                        aura[y, x] = c_red if (y % 2 == 0) else c_amb

    # Ensure no isolated 1px aura specks survive
    aura_op = remove_small_components(aura[:, :, 3] > 0, min_pixels=2)
    aura[~aura_op] = 0
    return aura


def build_comic_fx_layer(body: np.ndarray, sprite_name: str) -> np.ndarray:
    """
    Build Layer 04_ComicFX: editable top layer with crisp pure-white specular glints.
    """
    H, W, _ = body.shape
    fx = np.zeros((H, W, 4), dtype=np.uint8)
    opaque = body[:, :, 3] > 0
    r, g, b = body[:, :, 0].astype(np.int32), body[:, :, 1].astype(np.int32), body[:, :, 2].astype(np.int32)
    min_c = np.minimum(np.minimum(r, g), b)
    max_c = np.maximum(np.maximum(r, g), b)

    bright = opaque & (min_c >= 236) & ((max_c - min_c) <= 20)
    visited = np.zeros((H, W), dtype=bool)
    ys, xs = np.where(bright)
    for sy, sx in zip(ys.tolist(), xs.tolist()):
        if visited[sy, sx]:
            continue
        comp = [(sy, sx)]
        visited[sy, sx] = True
        q = deque([(sy, sx)])
        while q:
            y, x = q.popleft()
            for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
                if 0 <= ny < H and 0 <= nx < W and bright[ny, nx] and not visited[ny, nx]:
                    visited[ny, nx] = True
                    q.append((ny, nx))
                    comp.append((ny, nx))
        if 1 <= len(comp) <= 4 and sy < int(H * 0.78):
            cy, cx = comp[0]
            fx[cy, cx] = [255, 255, 255, 255]
    return fx


def extract_palette_hex(aura: np.ndarray, body: np.ndarray, fx: np.ndarray) -> List[str]:
    hex_list = ["000000", "14141C"]
    seen = {"000000", "14141C"}
    for layer in (body, aura, fx):
        op = layer[:, :, 3] > 0
        if op.any():
            uniq = np.unique(layer[op, :3], axis=0)
            for r, g, b in uniq.tolist():
                hx = f"{r:02X}{g:02X}{b:02X}"
                if hx not in seen:
                    seen.add(hx)
                    hex_list.append(hx)
    return hex_list


def split_me_sheet(raw_rgb: np.ndarray) -> Tuple[Dict, Dict]:
    rgb_clean, fg_clean, _ = chroma_key_and_despill(raw_rgb, key_mode="green")
    fg_stripped = strip_raw_outer_outline(rgb_clean, fg_clean, strip_iters=6)

    H, W = fg_stripped.shape
    col_counts = fg_stripped.sum(axis=0)
    mid_lo, mid_hi = int(W * 0.38), int(W * 0.62)
    mid_empty = np.where(col_counts[mid_lo:mid_hi] == 0)[0] + mid_lo
    split_x = int(mid_empty[len(mid_empty) // 2])

    fg_me = fg_stripped.copy()
    fg_me[:, split_x:] = False
    fg_dark = fg_stripped.copy()
    fg_dark[:, :split_x] = False

    ys_me, xs_me = np.where(fg_me)
    ys_dk, xs_dk = np.where(fg_dark)

    shared_y0 = min(int(ys_me.min()), int(ys_dk.min()))
    shared_y1 = int(ys_dk.max())
    fg_me[shared_y1 + 1:, :] = False

    shared_h = shared_y1 - shared_y0 + 1
    shared_scale = 62.0 / shared_h

    head_y_end = shared_y0 + int(shared_h * 0.48)
    _, hxs_me = np.where(fg_me[shared_y0:head_y_end, :])
    _, hxs_dk = np.where(fg_dark[shared_y0:head_y_end, :])
    head_cx_me = 0.5 * (float(hxs_me.min()) + float(hxs_me.max()))
    head_cx_dk = 0.5 * (float(hxs_dk.min()) + float(hxs_dk.max()))

    spec_me = {
        "name": "T_Spr_Me",
        "rgb": rgb_clean,
        "fg": fg_me,
        "size": 64,
        "touches_bottom": True,
        "bbox": (int(xs_me.min()), shared_y0, int(xs_me.max()), shared_y1),
        "scale": shared_scale,
        "head_cx": head_cx_me,
        "aura": "none",
        "is_icon": False,
    }
    spec_dark = {
        "name": "T_Spr_MeDark",
        "rgb": rgb_clean,
        "fg": fg_dark,
        "size": 64,
        "touches_bottom": True,
        "bbox": (int(xs_dk.min()), shared_y0, int(xs_dk.max()), shared_y1),
        "scale": shared_scale,
        "head_cx": head_cx_dk,
        "aura": "medark",
        "is_icon": False,
    }
    return spec_me, spec_dark


def split_icons_sheet(raw_rgb: np.ndarray) -> List[Dict]:
    rgb_clean, fg_clean, _ = chroma_key_and_despill(raw_rgb, key_mode="magenta")
    fg_stripped = strip_raw_outer_outline(rgb_clean, fg_clean, strip_iters=8)

    H, W = fg_stripped.shape
    col_counts = fg_stripped.sum(axis=0)
    segs = []
    in_seg = False
    s0 = 0
    for x in range(W):
        if col_counts[x] > 0 and not in_seg:
            s0 = x
            in_seg = True
        elif col_counts[x] == 0 and in_seg:
            if x - s0 >= 30:
                segs.append((s0, x - 1))
            in_seg = False
    if in_seg and (W - s0) >= 30:
        segs.append((s0, W - 1))

    if len(segs) != 3:
        raise RuntimeError(f"Expected 3 icon segments, found {len(segs)}: {segs}")

    names = ["T_Icon_San", "T_Icon_Blame", "T_Icon_KPI"]
    specs = []
    for name, (ix0, ix1) in zip(names, segs):
        ifg = np.zeros_like(fg_stripped)
        ifg[:, ix0:ix1 + 1] = fg_stripped[:, ix0:ix1 + 1]
        specs.append({
            "name": name,
            "rgb": rgb_clean,
            "fg": ifg,
            "size": 32,
            "touches_bottom": False,
            "bbox": None,
            "scale": None,
            "head_cx": None,
            "aura": "none",
            "is_icon": True,
        })
    return specs


def make_single_char_spec(name: str, raw_path: str, aura: str = "none") -> Dict:
    raw_rgb = np.array(Image.open(raw_path).convert("RGB"))
    rgb_clean, fg_clean, _ = chroma_key_and_despill(raw_rgb, key_mode="green")
    fg_stripped = strip_raw_outer_outline(rgb_clean, fg_clean, strip_iters=7)
    return {
        "name": name,
        "rgb": rgb_clean,
        "fg": fg_stripped,
        "size": 64,
        "touches_bottom": True,
        "bbox": None,
        "scale": None,
        "head_cx": None,
        "aura": aura,
        "is_icon": False,
    }


def verify_zero_chroma_fringe(png_path: str, is_icon: bool) -> None:
    im = Image.open(png_path).convert("RGBA")
    arr = np.array(im, dtype=np.int32)
    op = arr[:, :, 3] > 0
    r, g, b = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]

    if not is_icon:
        bad_green = op & (g > 160) & ((g - np.maximum(r, b)) > 40)
        if bad_green.any():
            raise RuntimeError(f"Green fringe detected in {png_path}: {int(bad_green.sum())} px")
    bad_mag = op & (r > 160) & (b > 160) & ((np.minimum(r, b) - g) > 50) & (np.abs(r - b) < 50)
    if bad_mag.any():
        raise RuntimeError(f"Magenta fringe detected in {png_path}: {int(bad_mag.sum())} px")


def main() -> int:
    os.makedirs(SCRIPT_DIR, exist_ok=True)
    os.makedirs(CHAR_ASE_DIR, exist_ok=True)
    os.makedirs(ICON_ASE_DIR, exist_ok=True)
    os.makedirs(PNG_OUT_DIR, exist_ok=True)

    print("[1/4] Chroma-keying & splitting source sheets...")
    me_raw = np.array(Image.open(RAW_SOURCES["sheet_me"]).convert("RGB"))
    spec_me, spec_dark = split_me_sheet(me_raw)

    char_specs = [
        spec_me,
        spec_dark,
        make_single_char_spec("T_Spr_Li", RAW_SOURCES["li"], aura="none"),
        make_single_char_spec("T_Spr_Zhang", RAW_SOURCES["zhang"], aura="none"),
        make_single_char_spec("T_Spr_Chen", RAW_SOURCES["chen"], aura="none"),
        make_single_char_spec("T_Spr_Boss", RAW_SOURCES["boss"], aura="boss"),
        make_single_char_spec("T_Spr_HR", RAW_SOURCES["hr"], aura="none"),
    ]

    icons_raw = np.array(Image.open(RAW_SOURCES["icons"]).convert("RGB"))
    icon_specs = split_icons_sheet(icons_raw)

    all_specs = char_specs + icon_specs

    tmp_dir = tempfile.mkdtemp(prefix="shift_ase_sprites_")
    try:
        manifest_lines = ["# Manifest generated by process_sprites.py"]
        print("[2/4] Downsampling & quantizing 10 sprites...")

        for sp in all_specs:
            name = sp["name"]
            size = sp["size"]
            tb = sp["touches_bottom"]

            body = downsample_and_quantize(
                rgb=sp["rgb"],
                fg=sp["fg"],
                target_size=size,
                touches_bottom=tb,
                fixed_bbox=sp["bbox"],
                fixed_scale=sp["scale"],
                head_center_x=sp["head_cx"],
            )
            aura = build_aura_layer(body, tb, sp["aura"])
            fx = build_comic_fx_layer(body, name)
            pal_hex = extract_palette_hex(aura, body, fx)

            p_aura = os.path.join(tmp_dir, f"{name}_aura.png").replace("\\", "/")
            p_body = os.path.join(tmp_dir, f"{name}_body.png").replace("\\", "/")
            p_fx = os.path.join(tmp_dir, f"{name}_fx.png").replace("\\", "/")

            Image.fromarray(aura, mode="RGBA").save(p_aura)
            Image.fromarray(body, mode="RGBA").save(p_body)
            Image.fromarray(fx, mode="RGBA").save(p_fx)

            ase_dir = ICON_ASE_DIR if sp["is_icon"] else CHAR_ASE_DIR
            ase_out = os.path.join(ase_dir, f"{name}.aseprite").replace("\\", "/")
            png_out = os.path.join(PNG_OUT_DIR, f"{name}.png").replace("\\", "/")

            tb_flag = "1" if tb else "0"
            manifest_lines.append(
                f"SPRITE|{name}|{size}|{size}|{tb_flag}|{p_aura}|{p_body}|{p_fx}|{ase_out}|{png_out}|{','.join(pal_hex)}"
            )

        manifest_path = os.path.join(tmp_dir, "manifest.txt")
        with open(manifest_path, "w", encoding="utf-8") as f:
            f.write("\n".join(manifest_lines) + "\n")

        print("[3/4] Running Aseprite CLI 4-layer packaging...")
        cmd = [
            ASEPRITE_EXE,
            "-b",
            "--script-param",
            f"manifest={manifest_path}",
            "--script",
            LUA_SCRIPT,
        ]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.stdout:
            print(res.stdout.strip())
        if res.stderr:
            print(res.stderr.strip(), file=sys.stderr)
        if res.returncode != 0:
            raise RuntimeError(f"Aseprite exited with code {res.returncode}")

        print("[4/4] Auditing exported .aseprite layers and RGBA8 .png fringes...")
        for sp in all_specs:
            name = sp["name"]
            ase_dir = ICON_ASE_DIR if sp["is_icon"] else CHAR_ASE_DIR
            ase_path = os.path.join(ase_dir, f"{name}.aseprite")
            png_path = os.path.join(PNG_OUT_DIR, f"{name}.png")

            if not os.path.isfile(ase_path) or os.path.getsize(ase_path) == 0:
                raise RuntimeError(f"Missing or empty .aseprite: {ase_path}")
            if not os.path.isfile(png_path) or os.path.getsize(png_path) == 0:
                raise RuntimeError(f"Missing or empty .png: {png_path}")

            verify_zero_chroma_fringe(png_path, is_icon=sp["is_icon"])

            chk = subprocess.run([ASEPRITE_EXE, "-b", "--list-layers", ase_path], capture_output=True, text=True)
            layers = [ln.strip() for ln in chk.stdout.splitlines() if ln.strip()]
            expected = ["01_Aura", "02_CharacterBody", "03_Outline1px", "04_ComicFX"]
            if layers != expected:
                raise RuntimeError(f"Layer mismatch on {ase_path}: got {layers}, expected {expected}")

        print("ALL 10 SPRITES & ICONS PACKAGED AND VERIFIED SUCCESSFULLY!")
    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)

    return 0


if __name__ == "__main__":
    sys.exit(main())
