#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_spotlight_scrim.py
Generates T_UI_SpotlightScrim.png (640x360 RGBA) for Scheme B (Spotlight Focus).
Creates an organic, soft theatrical focus scrim that:
  - Smoothly dims the upper/outer office background (posters, night windows, desks, idle coworkers)
  - Softly preserves legibility over the bottom-left 3D status monitor (Energy / Blame)
    and center-top 3D whiteboard (Schedule / Daily KPI) without harsh flashlight circles.
"""

from pathlib import Path
import numpy as np
from PIL import Image

OUT_PATH = Path(r"E:\SHIFT\Saved\Imports\PixelUI_V2\T_UI_SpotlightScrim.png")


def soft_box_window(nx, ny, x0, y0, x1, y1, feather_x, feather_y):
    dx = np.maximum(0.0, np.maximum(x0 - nx, nx - x1)) / feather_x
    dy = np.maximum(0.0, np.maximum(y0 - ny, ny - y1)) / feather_y
    d = np.sqrt(dx * dx + dy * dy)
    t = np.clip(d, 0.0, 1.0)
    return 1.0 - (t * t * (3.0 - 2.0 * t))


def main():
    OUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    W, H = 640, 360
    xs = (np.arange(W, dtype=np.float32) + 0.5) / W
    ys = (np.arange(H, dtype=np.float32) + 0.5) / H
    nx, ny = np.meshgrid(xs, ys)

    # Smooth theatrical top-and-sides vignette (strongest on upper posters/blinds/corners, calmer toward lower foreground)
    vx = (nx - 0.50) / 0.54
    vy = (ny - 0.58) / 0.58
    radial = np.sqrt(vx * vx + vy * vy)
    top_weight = np.clip((0.68 - ny) / 0.68, 0.0, 1.0)

    base_alpha = 0.34 + 0.16 * np.clip(radial, 0.0, 1.2) + 0.10 * (top_weight ** 1.4)

    # Soft rounded-box relief over bottom-left 3D status monitor (x=0.01..0.24, y=0.61..0.89)
    monitor_win = soft_box_window(nx, ny, 0.01, 0.62, 0.23, 0.88, feather_x=0.14, feather_y=0.16)
    # Gentle subtle relief over center 3D whiteboard (x=0.39..0.61, y=0.22..0.46) - broad feathering so zero hard halo
    whiteboard_win = soft_box_window(nx, ny, 0.40, 0.23, 0.60, 0.45, feather_x=0.16, feather_y=0.18)
    # Subtle relief over bottom-center hand tray zone
    hand_win = soft_box_window(nx, ny, 0.20, 0.66, 0.80, 0.99, feather_x=0.16, feather_y=0.14)

    alpha = base_alpha * (1.0 - 0.82 * monitor_win)
    alpha = alpha * (1.0 - 0.42 * whiteboard_win)
    alpha = alpha * (1.0 - 0.20 * hand_win)
    alpha = np.clip(alpha, 0.0, 0.66)

    # Deep cool midnight slate (#080C18)
    rgba = np.zeros((H, W, 4), dtype=np.uint8)
    rgba[:, :, 0] = 8
    rgba[:, :, 1] = 12
    rgba[:, :, 2] = 24
    rgba[:, :, 3] = np.round(alpha * 255.0).astype(np.uint8)

    Image.fromarray(rgba, mode="RGBA").save(OUT_PATH)
    print(f"Saved {OUT_PATH} ({W}x{H}), alpha range=[{rgba[:,:,3].min()}, {rgba[:,:,3].max()}]")


if __name__ == "__main__":
    main()
