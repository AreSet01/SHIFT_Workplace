#!/usr/bin/env python3
"""
generate_shift_sfx.py  (V2 — Tactile 16-bit + Office Foley Overhaul)
Procedural SFX synthesizer for <Shift Happens> (SHIFT).

Generates 21 punchy, characterful, loudness-balanced 44.1 kHz / 16-bit PCM Mono WAV
files into ArtSource/Audio/Generated/ for UE5 (/Game/Audio/SFX/):
  - 9 original core gameplay cues (upgraded with richer transient/FM/Karplus-Strong DSP)
  - 8 extended gameplay & UI cues (upgraded for comedy & punch)
  - 4 dedicated tactile UI/office cues (UIHover, UIClick, UICancel, ClockPunch)

Usage:
    python ArtSource/Audio/generate_shift_sfx.py
"""

from __future__ import annotations

import math
import wave
from pathlib import Path
import numpy as np

SR = 44100
OUT_DIR = Path(__file__).resolve().parent / "Generated"


# =============================================================================
# Core DSP Engine (pure numpy, zero external deps beyond numpy)
# =============================================================================

def make_time(duration: float) -> np.ndarray:
    n = max(1, int(round(duration * SR)))
    return np.arange(n, dtype=np.float64) / SR


def midi_to_hz(midi: float) -> float:
    return 440.0 * (2.0 ** ((midi - 69.0) / 12.0))


def soft_clip(x: np.ndarray, drive: float = 1.0) -> np.ndarray:
    if drive <= 0.0:
        return x
    return np.tanh(x * drive) / math.tanh(drive)


def biquad_filter(x: np.ndarray, kind: str, fc: float, q: float = 0.707) -> np.ndarray:
    """Direct Form II Transposed biquad filter (lowpass / highpass / bandpass / peak)."""
    fc = float(np.clip(fc, 22.0, SR * 0.46))
    q = max(0.15, float(q))
    w0 = 2.0 * math.pi * fc / SR
    cw = math.cos(w0)
    sw = math.sin(w0)
    alpha = sw / (2.0 * q)

    if kind == "lowpass":
        b0, b1, b2 = (1.0 - cw) * 0.5, 1.0 - cw, (1.0 - cw) * 0.5
        a0, a1, a2 = 1.0 + alpha, -2.0 * cw, 1.0 - alpha
    elif kind == "highpass":
        b0, b1, b2 = (1.0 + cw) * 0.5, -(1.0 + cw), (1.0 + cw) * 0.5
        a0, a1, a2 = 1.0 + alpha, -2.0 * cw, 1.0 - alpha
    elif kind == "bandpass":
        b0, b1, b2 = alpha, 0.0, -alpha
        a0, a1, a2 = 1.0 + alpha, -2.0 * cw, 1.0 - alpha
    else:
        raise ValueError(f"Unknown filter kind: {kind}")

    b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0
    y = np.empty_like(x, dtype=np.float64)
    z1 = 0.0
    z2 = 0.0
    for i in range(len(x)):
        xi = float(x[i])
        yi = b0 * xi + z1
        z1 = b1 * xi - a1 * yi + z2
        z2 = b2 * xi - a2 * yi
        y[i] = yi
    return y


def svf_time_varying(
    x: np.ndarray,
    fc_arr: np.ndarray,
    q: float = 2.0,
    mode: str = "lowpass",
) -> np.ndarray:
    """Chamberlin State-Variable Filter with per-sample cutoff frequency (great for wah-wah / sweeps)."""
    n = len(x)
    y = np.empty(n, dtype=np.float64)
    low = 0.0
    band = 0.0
    damp = 1.0 / max(0.5, float(q))
    fc_clamped = np.clip(fc_arr, 35.0, SR * 0.24)
    f_arr = 2.0 * np.sin(math.pi * fc_clamped / SR)
    for i in range(n):
        f = float(f_arr[i])
        xi = float(x[i])
        # 2x oversampled step for stability at higher cutoff
        low += f * band
        high = xi - low - damp * band
        band += f * high
        if mode == "lowpass":
            y[i] = low
        elif mode == "bandpass":
            y[i] = band
        else:
            y[i] = high
    return y


def karplus_pluck(
    freq: float,
    duration: float,
    brightness: float = 0.65,
    decay: float = 0.992,
    rng: np.random.Generator | None = None,
) -> np.ndarray:
    """Karplus-Strong physical pluck (crisp wood/marimba/acrylic tactile transients)."""
    if rng is None:
        rng = np.random.default_rng(7)
    n = max(1, int(round(duration * SR)))
    delay = max(2, int(round(SR / max(40.0, freq))))
    buf = rng.standard_normal(delay)
    # Shape initial excitation for brightness
    if brightness < 0.98:
        buf = biquad_filter(buf, "lowpass", 600.0 + brightness * 9000.0, 0.8)
    buf -= np.mean(buf)
    peak = float(np.max(np.abs(buf)))
    if peak > 1e-9:
        buf /= peak

    out = np.zeros(n, dtype=np.float64)
    idx = 0
    prev = float(buf[-1])
    lp_mix = 0.5 * (1.0 - np.clip(brightness, 0.0, 1.0)) + 0.25
    for i in range(n):
        cur = float(buf[idx])
        out[i] = cur
        nxt = decay * ((1.0 - lp_mix) * cur + lp_mix * prev)
        prev = cur
        buf[idx] = nxt
        idx = (idx + 1) % delay
    fade = min(n, int(0.008 * SR))
    if fade > 1:
        out[-fade:] *= np.linspace(1.0, 0.0, fade)
    return out


def sweep_bandpass_noise(
    duration: float,
    f_start: float,
    f_end: float,
    q: float = 2.4,
    rng: np.random.Generator | None = None,
) -> np.ndarray:
    """Smooth time-varying SVF bandpass noise (silky cardstock swooshes without zipper static)."""
    if rng is None:
        rng = np.random.default_rng(42)
    n = max(1, int(round(duration * SR)))
    raw = rng.standard_normal(n)
    fc = np.geomspace(max(80.0, f_start), max(80.0, f_end), n)
    return svf_time_varying(raw, fc, q=q, mode="bandpass")


def osc_sine_sweep(t: np.ndarray, f0: float, f1: float, curve: float = 1.0) -> np.ndarray:
    u = np.linspace(0.0, 1.0, len(t)) ** curve
    freqs = f0 * ((f1 / f0) ** u) if (f0 > 0 and f1 > 0) else (f0 + (f1 - f0) * u)
    phase = 2.0 * math.pi * np.cumsum(freqs) / SR
    return np.sin(phase)


def osc_triangle_phase(phase: np.ndarray) -> np.ndarray:
    return (2.0 / math.pi) * np.arcsin(np.sin(phase))


def osc_pulse_phase(phase: np.ndarray, duty: float = 0.5) -> np.ndarray:
    frac = (phase / (2.0 * math.pi)) % 1.0
    return np.where(frac < duty, 1.0, -1.0)


def osc_saw_phase(phase: np.ndarray) -> np.ndarray:
    frac = (phase / (2.0 * math.pi)) % 1.0
    return 2.0 * frac - 1.0


def phase_from_freq(freq: np.ndarray | float, n: int) -> np.ndarray:
    if np.ndim(freq) == 0:
        return 2.0 * math.pi * float(freq) * np.arange(n, dtype=np.float64) / SR
    return 2.0 * math.pi * np.cumsum(np.asarray(freq, dtype=np.float64)) / SR


def env_ad(n: int, attack_s: float, decay_curve: float = 2.2) -> np.ndarray:
    a_n = max(1, int(round(attack_s * SR)))
    env = np.zeros(n, dtype=np.float64)
    a_end = min(n, a_n)
    env[:a_end] = np.linspace(0.0, 1.0, a_end)
    if a_end < n:
        env[a_end:] = np.linspace(1.0, 0.0, n - a_end) ** decay_curve
    return env


def env_exp(t: np.ndarray, attack_s: float, tau_s: float) -> np.ndarray:
    att = np.clip(t / max(1e-5, attack_s), 0.0, 1.0)
    dec = np.exp(-np.maximum(0.0, t - attack_s) / max(1e-5, tau_s))
    return att * dec


def place(buf: np.ndarray, seg: np.ndarray, start_s: float, gain: float = 1.0) -> None:
    idx = int(round(start_s * SR))
    if idx >= len(buf) or idx + len(seg) <= 0:
        return
    src_start = max(0, -idx)
    dst_start = max(0, idx)
    length = min(len(seg) - src_start, len(buf) - dst_start)
    if length > 0:
        buf[dst_start : dst_start + length] += seg[src_start : src_start + length] * gain


def add_room_verb(buf: np.ndarray, wet: float = 0.14, bright_hz: float = 4200.0) -> np.ndarray:
    """Lush short office/arcade studio reflection matrix (adds polish & 3D presence)."""
    out = buf.copy()
    taps = [
        (0.009, 0.55), (0.017, 0.44), (0.029, 0.34),
        (0.043, 0.25), (0.061, 0.18), (0.083, 0.12),
        (0.111, 0.08),
    ]
    lp = biquad_filter(buf, "lowpass", bright_hz, 0.707)
    for d_s, g in taps:
        d = int(round(d_s * SR))
        if d < len(out):
            out[d:] += lp[:-d] * (wet * g)
    return out


def fm_tone(
    freq: float,
    duration: float,
    mod_ratio: float = 2.0,
    mod_index_start: float = 2.8,
    mod_index_end: float = 0.3,
    index_tau_s: float = 0.045,
    amp_tau_s: float = 0.16,
    attack_s: float = 0.002,
    pitch_bend_start: float = 1.0,
    bend_tau_s: float = 0.018,
) -> np.ndarray:
    """Expressive 2-op FM tone (classic 16-bit Capcom/Sega/SNES punchy brass, bells & electric keys)."""
    t = make_time(duration)
    n = len(t)
    f_arr = freq * (1.0 + (pitch_bend_start - 1.0) * np.exp(-t / max(1e-4, bend_tau_s)))
    ph_c = phase_from_freq(f_arr, n)
    ph_m = phase_from_freq(f_arr * mod_ratio, n)
    idx = mod_index_end + (mod_index_start - mod_index_end) * np.exp(-t / max(1e-4, index_tau_s))
    sig = np.sin(ph_c + idx * np.sin(ph_m))
    env = env_exp(t, attack_s, amp_tau_s)
    fade = min(n, int(0.012 * SR))
    if fade > 1:
        env[-fade:] *= np.linspace(1.0, 0.0, fade)
    return sig * env


def punchy_brass(
    freq: float,
    duration: float,
    attack_s: float = 0.005,
    tau_s: float = 0.24,
    scoop_ratio: float = 0.91,
    scoop_tau: float = 0.020,
    detune_cents: float = 7.0,
) -> np.ndarray:
    """Rich detuned 16-bit courtroom brass with dynamic filter bite."""
    t = make_time(duration)
    n = len(t)
    f_base = freq * (1.0 + (scoop_ratio - 1.0) * np.exp(-t / max(1e-4, scoop_tau)))
    d_fac = 2.0 ** (detune_cents / 1200.0)
    ph0 = phase_from_freq(f_base, n)
    ph1 = phase_from_freq(f_base * d_fac, n)
    ph2 = phase_from_freq(f_base / d_fac, n)

    raw = (
        0.42 * osc_saw_phase(ph0)
        + 0.28 * osc_saw_phase(ph1)
        + 0.28 * osc_saw_phase(ph2)
        + 0.32 * osc_pulse_phase(ph0, 0.26)
        + 0.28 * osc_triangle_phase(ph0 * 0.5)  # Warm sub-octave weight
    )
    # Brass filter envelope: bright brassy bark at attack, warming down
    fc_env = np.clip(freq * (2.6 + 5.8 * np.exp(-t / 0.085)), 400.0, 7600.0)
    filt = svf_time_varying(raw, fc_env, q=1.25, mode="lowpass")
    env = env_exp(t, attack_s, tau_s)
    fade = min(n, int(0.014 * SR))
    if fade > 1:
        env[-fade:] *= np.linspace(1.0, 0.0, fade)
    return soft_clip(filt * env, 1.35)


def mech_keycap_thock(rng: np.random.Generator, pitch_scale: float = 1.0) -> np.ndarray:
    """Authentic tactile mechanical keyboard keycap 'THOCK-TICK' (Holy Panda style)."""
    buf = np.zeros(int(0.095 * SR), dtype=np.float64)
    # 1. Tactile bump click (0ms)
    t1 = make_time(0.018)
    click = biquad_filter(rng.standard_normal(len(t1)), "bandpass", 4400.0 * pitch_scale, 2.8)
    click *= env_exp(t1, 0.0003, 0.0028)
    place(buf, click, 0.0, 0.85)

    # 2. Deep PBT keycap bottom-out THOCK (4ms)
    t2 = make_time(0.045)
    thock_body = osc_sine_sweep(t2, 420.0 * pitch_scale, 138.0 * pitch_scale, 0.55) * env_exp(t2, 0.0006, 0.012)
    thock_wood = karplus_pluck(290.0 * pitch_scale, 0.045, brightness=0.35, decay=0.91, rng=rng)
    thock_snap = biquad_filter(rng.standard_normal(len(t2)), "bandpass", 1750.0 * pitch_scale, 1.8) * env_exp(t2, 0.0004, 0.006)
    place(buf, soft_clip(thock_body * 0.95 + thock_wood * 0.45 + thock_snap * 0.65, 1.35), 0.004, 1.0)

    # 3. Subtle spring upstroke return tick (36ms)
    t3 = make_time(0.016)
    up = biquad_filter(rng.standard_normal(len(t3)), "bandpass", 5200.0 * pitch_scale, 3.0) * env_exp(t3, 0.0003, 0.0025)
    place(buf, up, 0.036, 0.28)
    return buf


def glossy_card_snap(rng: np.random.Generator, freq_scale: float = 1.0, pip_midi: float | None = None) -> np.ndarray:
    """Balatro/casino crisp glossy cardstock snap (no gritty static hiss)."""
    buf = np.zeros(int(0.095 * SR), dtype=np.float64)
    # Short air-flick chirp (0..38ms)
    sw = sweep_bandpass_noise(0.042, 1800.0 * freq_scale, 5200.0 * freq_scale, q=2.6, rng=rng)
    sw *= env_ad(len(sw), 0.003, 2.5)
    place(buf, sw, 0.0, 0.72)

    # Crisp edge snap transient (10ms)
    t_s = make_time(0.032)
    snap_n = biquad_filter(rng.standard_normal(len(t_s)), "bandpass", 3100.0 * freq_scale, 2.2) * env_exp(t_s, 0.0003, 0.0045)
    snap_b = osc_sine_sweep(t_s, 480.0 * freq_scale, 175.0 * freq_scale, 0.6) * env_exp(t_s, 0.0005, 0.008)
    place(buf, snap_n * 0.85 + snap_b * 0.65, 0.010, 0.90)

    if pip_midi is not None:
        pip = karplus_pluck(midi_to_hz(pip_midi), 0.065, brightness=0.58, decay=0.955, rng=rng)
        place(buf, pip, 0.010, 0.36)
    return buf


def finalize_audio(buf: np.ndarray, target_peak_db: float = -1.8) -> np.ndarray:
    """DC removal, rumble cut, edge micro-fades, gentle warmth, and exact peak normalization."""
    x = buf.astype(np.float64)
    x = x - np.mean(x)
    x = biquad_filter(x, "highpass", 30.0, 0.707)

    # Gentle bus glue saturation on loud peaks
    peak_raw = float(np.max(np.abs(x)))
    if peak_raw < 1e-9:
        return np.zeros_like(x)
    x = x / peak_raw
    x = soft_clip(x, 1.15)

    fi = min(len(x), int(0.0012 * SR))
    if fi > 1:
        x[:fi] *= np.linspace(0.0, 1.0, fi)
    fo = min(len(x), int(0.010 * SR))
    if fo > 1:
        x[-fo:] *= np.linspace(1.0, 0.0, fo)

    peak = float(np.max(np.abs(x)))
    target_amp = 10.0 ** (target_peak_db / 20.0)
    x = x * (target_amp / max(1e-9, peak))
    return np.clip(x, -0.99, 0.99)


def write_wav(path: Path, samples: np.ndarray) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = np.round(np.clip(samples, -1.0, 1.0) * 32767.0).astype(np.int16)
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm.tobytes())


# =============================================================================
# 21 Signature SFX Recipes for <Shift Happens> V2
# =============================================================================

def gen_ui_hover() -> np.ndarray:
    """NEW: Ultra-crisp tactile Balatro/Persona UI hover micro-tick (silky, zero fatigue)."""
    rng = np.random.default_rng(201)
    buf = np.zeros(int(0.044 * SR), dtype=np.float64)

    # Crisp tiny wooden/acrylic pip (E6 Karplus-Strong short pluck)
    pip = karplus_pluck(midi_to_hz(88), 0.036, brightness=0.52, decay=0.92, rng=rng)
    place(buf, pip, 0.0, 0.72)

    # Whisper-light switch click transient
    t_c = make_time(0.012)
    clk = biquad_filter(rng.standard_normal(len(t_c)), "bandpass", 4200.0, 3.2) * env_exp(t_c, 0.0002, 0.0022)
    place(buf, clk, 0.0, 0.42)

    return finalize_audio(buf, target_peak_db=-8.5)


def gen_ui_click() -> np.ndarray:
    """NEW: Juicy lubed mechanical office keycap THOCK-CLACK + crisp bright pop."""
    rng = np.random.default_rng(202)
    buf = np.zeros(int(0.11 * SR), dtype=np.float64)

    place(buf, mech_keycap_thock(rng, pitch_scale=1.08), 0.0, 1.0)
    # Subtle warm musical accent (G5 short FM marimba)
    pip = fm_tone(midi_to_hz(79), 0.065, mod_ratio=3.0, mod_index_start=1.4, mod_index_end=0.1,
                  index_tau_s=0.015, amp_tau_s=0.022, pitch_bend_start=0.94, bend_tau_s=0.010)
    place(buf, pip, 0.004, 0.34)

    return finalize_audio(add_room_verb(buf, 0.07), target_peak_db=-3.5)


def gen_ui_cancel() -> np.ndarray:
    """NEW: Crisp mechanical click + warm descending 'close / back / dismiss' swoop."""
    rng = np.random.default_rng(203)
    buf = np.zeros(int(0.145 * SR), dtype=np.float64)

    place(buf, mech_keycap_thock(rng, pitch_scale=0.86), 0.0, 0.72)
    # Quick descending woody double-pip: E5 -> B4
    n1 = fm_tone(midi_to_hz(76), 0.06, mod_ratio=2.0, mod_index_start=1.1, mod_index_end=0.1,
                 index_tau_s=0.015, amp_tau_s=0.022)
    n2 = fm_tone(midi_to_hz(71), 0.095, mod_ratio=2.0, mod_index_start=0.8, mod_index_end=0.1,
                 index_tau_s=0.020, amp_tau_s=0.036, pitch_bend_start=1.05, bend_tau_s=0.018)
    place(buf, n1, 0.004, 0.42)
    place(buf, n2, 0.044, 0.48)

    return finalize_audio(add_room_verb(buf, 0.08), target_peak_db=-4.2)


def gen_clock_punch() -> np.ndarray:
    """NEW: Authentic retro office timecard punch machine ('KA-CHUNK! ... DING!')."""
    rng = np.random.default_rng(204)
    buf = np.zeros(int(0.38 * SR), dtype=np.float64)

    # 1. Heavy mechanical card-slot latch + stamp bite (0..90ms)
    t_m = make_time(0.095)
    gear = biquad_filter(rng.standard_normal(len(t_m)), "bandpass", 2600.0, 2.0) * env_exp(t_m, 0.0005, 0.010)
    clunk = osc_sine_sweep(t_m, 260.0, 72.0, 0.55) * env_exp(t_m, 0.001, 0.024)
    place(buf, soft_clip(gear * 0.9 + clunk * 1.1, 1.6), 0.0, 0.85)

    # Second steel punch snap (36ms — "ka-CHUNK!")
    t_s = make_time(0.08)
    metal_snap = biquad_filter(rng.standard_normal(len(t_s)), "bandpass", 3900.0, 2.4) * env_exp(t_s, 0.0004, 0.008)
    punch_thud = osc_sine_sweep(t_s, 185.0, 58.0, 0.50) * env_exp(t_s, 0.0008, 0.026)
    place(buf, soft_clip(metal_snap * 0.95 + punch_thud * 1.2, 1.7), 0.036, 1.0)

    # 2. Bright vintage brass timeclock bell "DING!" (92ms)
    t_b = make_time(0.28)
    f_bell = midi_to_hz(91)  # Bright G6 service/timeclock bell
    bell = (
        1.00 * np.sin(phase_from_freq(f_bell, len(t_b))) * env_exp(t_b, 0.0005, 0.13)
        + 0.45 * np.sin(phase_from_freq(f_bell * 2.01, len(t_b))) * env_exp(t_b, 0.0005, 0.075)
        + 0.28 * np.sin(phase_from_freq(f_bell * 2.98, len(t_b))) * env_exp(t_b, 0.0005, 0.042)
        + 0.18 * np.sin(phase_from_freq(f_bell * 4.17, len(t_b))) * env_exp(t_b, 0.0003, 0.022)
    )
    place(buf, bell, 0.092, 0.55)

    return finalize_audio(add_room_verb(buf, 0.14), target_peak_db=-2.2)


def gen_ui_confirm() -> np.ndarray:
    """UPGRADED: Crisp tactile snap + sparkling 16-bit perk/confirm harp-bell cascade."""
    rng = np.random.default_rng(205)
    buf = np.zeros(int(0.32 * SR), dtype=np.float64)

    place(buf, mech_keycap_thock(rng, pitch_scale=1.18), 0.0, 0.65)
    # Rapid sparkling D-major pentatonic cascade (D5 -> F#5 -> A5 -> D6)
    notes = [(0.005, 74, 0.42), (0.036, 78, 0.48), (0.067, 81, 0.54), (0.098, 86, 0.68)]
    for start, m, amp in notes:
        bell = fm_tone(midi_to_hz(m), 0.21, mod_ratio=3.0, mod_index_start=2.2, mod_index_end=0.15,
                       index_tau_s=0.022, amp_tau_s=0.080)
        place(buf, bell, start, amp)

    return finalize_audio(add_room_verb(buf, 0.14), target_peak_db=-2.8)


def gen_card_hover() -> np.ndarray:
    """UPGRADED: Crisp, playful Balatro-style cardstock edge flick tick (clean & juicy!)."""
    rng = np.random.default_rng(206)
    buf = np.zeros(int(0.055 * SR), dtype=np.float64)

    # Crisp short paper-edge brush (no muddy noise)
    sw = sweep_bandpass_noise(0.026, 2600.0, 5600.0, q=3.2, rng=rng)
    sw *= env_ad(len(sw), 0.002, 2.8)
    place(buf, sw, 0.0, 0.55)

    # Tactile glossy wood/card pop (C6 Karplus pluck)
    pip = karplus_pluck(midi_to_hz(84), 0.044, brightness=0.62, decay=0.935, rng=rng)
    place(buf, pip, 0.003, 0.78)

    return finalize_audio(buf, target_peak_db=-7.8)


def gen_card_pickup() -> np.ndarray:
    """UPGRADED: Snappy card peel-up off desk + springy upward lift pop."""
    rng = np.random.default_rng(207)
    buf = np.zeros(int(0.115 * SR), dtype=np.float64)

    place(buf, glossy_card_snap(rng, freq_scale=1.12, pip_midi=76), 0.0, 0.85)
    t_p = make_time(0.055)
    pop = osc_sine_sweep(t_p, 360.0, 740.0, 0.65) * env_exp(t_p, 0.002, 0.018)
    place(buf, pop, 0.006, 0.42)

    return finalize_audio(add_room_verb(buf, 0.07), target_peak_db=-4.5)


def gen_card_flip_single() -> np.ndarray:
    """UPGRADED: Sharp cardstock whip-snap + snappy dual-tone badge flip!"""
    rng = np.random.default_rng(208)
    buf = np.zeros(int(0.16 * SR), dtype=np.float64)

    place(buf, glossy_card_snap(rng, freq_scale=1.05, pip_midi=79), 0.0, 0.95)
    # Crisp tonal pitch flip (E5 -> B5 quick flick)
    p1 = fm_tone(midi_to_hz(76), 0.055, mod_ratio=2.0, mod_index_start=1.6, mod_index_end=0.1,
                 index_tau_s=0.012, amp_tau_s=0.020)
    p2 = fm_tone(midi_to_hz(83), 0.095, mod_ratio=2.0, mod_index_start=1.8, mod_index_end=0.1,
                 index_tau_s=0.016, amp_tau_s=0.036, pitch_bend_start=0.92, bend_tau_s=0.012)
    place(buf, p1, 0.005, 0.32)
    place(buf, p2, 0.038, 0.44)

    return finalize_audio(add_room_verb(buf, 0.09), target_peak_db=-3.5)


def gen_card_play() -> np.ndarray:
    """UPGRADED: Heavy Balatro/Hearthstone card whip -> wooden desk THWACK -> crisp bright hit!"""
    rng = np.random.default_rng(209)
    buf = np.zeros(int(0.28 * SR), dtype=np.float64)

    # 1. Fast card whip through air (0..32ms)
    whip = sweep_bandpass_noise(0.036, 1400.0, 4800.0, q=2.2, rng=rng)
    whip *= env_ad(len(whip), 0.003, 1.8)
    place(buf, whip, 0.0, 0.60)

    # 2. Punchy solid wooden desk SLAP (18ms)
    t_sl = make_time(0.095)
    sub = osc_sine_sweep(t_sl, 240.0, 62.0, 0.48) * env_exp(t_sl, 0.0008, 0.026)
    wood = karplus_pluck(210.0, 0.095, brightness=0.45, decay=0.92, rng=rng)
    crack = biquad_filter(rng.standard_normal(len(t_sl)), "bandpass", 2850.0, 1.5) * env_exp(t_sl, 0.0003, 0.008)
    place(buf, soft_clip(sub * 1.15 + wood * 0.55 + crack * 0.95, 1.65), 0.018, 1.0)

    # 3. Crisp bright arcade confirm sparkle (C5 -> G5 -> C6 tight punch)
    place(buf, fm_tone(midi_to_hz(72), 0.11, 2.0, 2.2, 0.2, 0.018, 0.040), 0.020, 0.36)
    place(buf, fm_tone(midi_to_hz(79), 0.15, 2.0, 2.4, 0.2, 0.022, 0.058), 0.048, 0.44)
    place(buf, fm_tone(midi_to_hz(84), 0.19, 3.0, 2.0, 0.1, 0.025, 0.072), 0.076, 0.40)

    return finalize_audio(add_room_verb(buf, 0.14), target_peak_db=-2.0)


def gen_global_flip() -> np.ndarray:
    """UPGRADED: Chunky mechanical SHIFT keycap THOCK + 4-card crisp casino wave + mode-shift shimmer!"""
    rng = np.random.default_rng(210)
    buf = np.zeros(int(0.34 * SR), dtype=np.float64)

    # 1. Unmistakable mechanical SHIFT keycap slam-click (0ms)
    place(buf, mech_keycap_thock(rng, pitch_scale=0.92), 0.0, 1.05)

    # 2. 4 staggered glossy card snaps matching 36ms TriggerWaveFlipRipple!
    wave_notes = [69, 73, 76, 81]  # Slick A-major/minor dramatic rising sparkle
    for i in range(4):
        st = 0.020 + i * 0.036
        snap = glossy_card_snap(rng, freq_scale=0.92 + i * 0.12, pip_midi=wave_notes[i])
        place(buf, snap, st, 0.72 + i * 0.06)

    # 3. Slick "two-faced mask switch" resonant synth glide underneath (20..260ms)
    t_g = make_time(0.24)
    f_g = np.geomspace(midi_to_hz(57), midi_to_hz(69), len(t_g))
    ph = phase_from_freq(f_g, len(t_g))
    raw = 0.55 * osc_saw_phase(ph) + 0.45 * osc_pulse_phase(ph, 0.30)
    fc_g = np.geomspace(700.0, 3800.0, len(t_g))
    glide = svf_time_varying(raw, fc_g, q=2.2, mode="bandpass") * env_ad(len(t_g), 0.015, 2.1)
    place(buf, glide, 0.022, 0.42)

    return finalize_audio(add_room_verb(buf, 0.14), target_peak_db=-2.2)


def gen_card_deal() -> np.ndarray:
    """UPGRADED: Razor-crisp single glossy card deal (Balatro snappy slide + soft wood pop)."""
    rng = np.random.default_rng(211)
    buf = np.zeros(int(0.15 * SR), dtype=np.float64)

    place(buf, glossy_card_snap(rng, freq_scale=1.0, pip_midi=77), 0.0, 0.95)
    # Soft card landing tap (68ms)
    t_l = make_time(0.035)
    land = biquad_filter(rng.standard_normal(len(t_l)), "bandpass", 2200.0, 2.0) * env_exp(t_l, 0.0005, 0.006)
    place(buf, land, 0.068, 0.45)

    return finalize_audio(add_room_verb(buf, 0.08), target_peak_db=-3.8)


def gen_hand_shuffle() -> np.ndarray:
    """UPGRADED: Super-satisfying casino bridge riffle ('brrrt!') + 4-card rising Balatro fan deal!"""
    rng = np.random.default_rng(212)
    buf = np.zeros(int(0.46 * SR), dtype=np.float64)

    # 1. Rapid crisp 8-card mechanical riffle (0..130ms, accelerating slightly)
    riffle_times = [0.000, 0.019, 0.036, 0.052, 0.067, 0.081, 0.095, 0.109]
    for i, st in enumerate(riffle_times):
        t_r = make_time(0.018)
        fc = 2400.0 + i * 260.0
        tk = biquad_filter(rng.standard_normal(len(t_r)), "bandpass", fc, 2.8) * env_exp(t_r, 0.0002, 0.0032)
        bd = osc_sine_sweep(t_r, 520.0 + i * 30.0, 220.0, 0.6) * env_exp(t_r, 0.0003, 0.004)
        place(buf, tk * 0.8 + bd * 0.4, st, 0.58 + i * 0.04)

    # 2. 4 crisp fanned deal snaps with rising pentatonic woodblock pops (155..320ms)
    fan_notes = [72, 74, 76, 79]
    for i in range(4):
        st = 0.155 + i * 0.052
        place(buf, glossy_card_snap(rng, freq_scale=0.95 + i * 0.09, pip_midi=fan_notes[i]), st, 0.82)

    return finalize_audio(add_room_verb(buf, 0.11), target_peak_db=-2.8)


def gen_keep_reply() -> np.ndarray:
    """UPGRADED: Satisfying rubber-stamp 'KA-THUMP' + IM whoosh + bright upbeat jazz-16bit approval!"""
    rng = np.random.default_rng(213)
    buf = np.zeros(int(0.38 * SR), dtype=np.float64)

    # 1. Tactile wooden rubber-stamp punch (0ms)
    t_st = make_time(0.07)
    st_sub = osc_sine_sweep(t_st, 210.0, 64.0, 0.52) * env_exp(t_st, 0.0008, 0.022)
    st_pap = biquad_filter(rng.standard_normal(len(t_st)), "bandpass", 2400.0, 1.7) * env_exp(t_st, 0.0004, 0.008)
    place(buf, soft_clip(st_sub * 1.0 + st_pap * 0.7, 1.5), 0.0, 0.72)

    # 2. Snappy send-message upward air-whoosh (15ms)
    whoosh = sweep_bandpass_noise(0.065, 900.0, 4200.0, q=2.0, rng=rng)
    whoosh *= env_ad(len(whoosh), 0.008, 2.0)
    place(buf, whoosh, 0.015, 0.32)

    # 3. Joyful bright Cmaj9 retro approval flourish (C5 -> E5 -> G5 -> B5/C6)
    notes = [(0.012, 72, 0.44), (0.052, 76, 0.48), (0.092, 79, 0.52), (0.132, 84, 0.65), (0.132, 83, 0.24)]
    for start, m, amp in notes:
        t_n = fm_tone(midi_to_hz(m), 0.24, mod_ratio=2.0, mod_index_start=2.4, mod_index_end=0.15,
                      index_tau_s=0.028, amp_tau_s=0.10)
        place(buf, t_n, start, amp)

    return finalize_audio(add_room_verb(buf, 0.16), target_peak_db=-2.2)


def gen_mismatch() -> np.ndarray:
    """UPGRADED: Iconic comedy game-show 'BU-BUUU!' buzzer + hollow cartoon woodblock bonk!"""
    rng = np.random.default_rng(214)
    buf = np.zeros(int(0.42 * SR), dtype=np.float64)

    # Double-syllable Japanese variety-show buzzer ("BU-BUUU!")
    syllables = [(0.000, 185.0, 0.110, 0.82), (0.125, 138.6, 0.260, 0.95)]
    for idx_s, (st, f_hz, dur, amp) in enumerate(syllables):
        t = make_time(dur)
        # Pitch droops slightly on the second syllable for extra comic disappointment
        f_curve = f_hz * (1.0 - (0.06 if idx_s == 1 else 0.0) * (np.linspace(0.0, 1.0, len(t)) ** 1.6))
        ph1 = phase_from_freq(f_curve, len(t))
        ph2 = phase_from_freq(f_curve * 1.059, len(t))  # Minor-2nd comic crunch!
        ph3 = phase_from_freq(f_curve * 2.005, len(t))
        raw = 0.48 * osc_saw_phase(ph1) + 0.38 * osc_pulse_phase(ph2, 0.34) + 0.20 * osc_saw_phase(ph3)
        fc_arr = np.geomspace(1900.0, 920.0, len(t))
        buzz = svf_time_varying(raw, fc_arr, q=1.5, mode="lowpass") * env_ad(len(t), 0.003, 1.35 if idx_s == 0 else 1.85)
        place(buf, soft_clip(buzz, 1.5), st, amp)

        # Comical hollow woodblock "bonk" accent on each syllable
        bonk = karplus_pluck(f_hz * 3.1, 0.055, brightness=0.42, decay=0.92, rng=rng)
        place(buf, bonk, st, 0.45)

    return finalize_audio(add_room_verb(buf, 0.12), target_peak_db=-2.0)


def gen_shift_objection() -> np.ndarray:
    """
    UPGRADED HERO SOUND — 'OBJECTION! / 当场变脸！'
    Thunderous desk slam -> manga SHING slash -> Capcom 16-bit Orchestra-Hit + Brass Explosion!
    """
    rng = np.random.default_rng(215)
    buf = np.zeros(int(0.82 * SR), dtype=np.float64)

    # 1. MASSIVE wooden office desk SLAM (0ms) + tiny coffee-mug desk rattle
    t_sl = make_time(0.28)
    sub_boom = osc_sine_sweep(t_sl, 195.0, 38.0, curve=0.40) * env_exp(t_sl, 0.0008, 0.080)
    wood_thump = osc_sine_sweep(t_sl, 440.0, 130.0, curve=0.55) * env_exp(t_sl, 0.0008, 0.036)
    palm_crack = biquad_filter(rng.standard_normal(len(t_sl)), "bandpass", 2150.0, 0.95) * env_exp(t_sl, 0.0003, 0.016)
    desk_rattle = biquad_filter(rng.standard_normal(len(t_sl)), "lowpass", 680.0, 1.3) * env_exp(t_sl, 0.002, 0.055)
    slam = soft_clip(sub_boom * 1.35 + wood_thump * 0.85 + palm_crack * 1.15 + desk_rattle * 0.60, 2.0)
    place(buf, slam, 0.0, 1.15)

    # 2. Razor-sharp anime speedline 'SHING!' slash (10..200ms)
    shing_n = sweep_bandpass_noise(0.19, 1700.0, 7400.0, q=5.2, rng=rng)
    shing_n *= env_ad(len(shing_n), 0.006, 2.0)
    place(buf, shing_n, 0.010, 0.62)

    shing_m = fm_tone(midi_to_hz(93), 0.24, mod_ratio=1.414, mod_index_start=5.5, mod_index_end=0.4,
                      index_tau_s=0.055, amp_tau_s=0.090, pitch_bend_start=0.72, bend_tau_s=0.022)
    place(buf, shing_m, 0.016, 0.34)

    # 3. Explosive 16-bit Orchestra Hit / Courtroom Brass Power Chord (26ms — micro-hitstop contrast!)
    # Timpani sub-punch backing the chord
    t_timp = make_time(0.32)
    timp = osc_sine_sweep(t_timp, 146.8 * 1.25, 73.4, 0.45) * env_exp(t_timp, 0.002, 0.12)
    place(buf, timp, 0.026, 0.72)

    # Stacked heroic D-major power brass chord (D3 + A3 + D4 + F#4 + A4 + D5)
    chord = [
        (50, 0.56, 0.55),  # D3 bass growl
        (57, 0.44, 0.52),  # A3
        (62, 0.54, 0.58),  # D4
        (66, 0.44, 0.54),  # F#4
        (69, 0.48, 0.56),  # A4
        (74, 0.50, 0.60),  # D5 heroic top
    ]
    for m, amp, dur in chord:
        br = punchy_brass(midi_to_hz(m), dur, attack_s=0.004, tau_s=0.25, scoop_ratio=0.88, scoop_tau=0.024)
        place(buf, br, 0.026, amp)

    # 4. Bright crash cymbal splash + upper star-flash chime (adds huge anime climax energy!)
    t_cym = make_time(0.45)
    cym = biquad_filter(rng.standard_normal(len(t_cym)), "highpass", 4600.0, 0.8) * env_exp(t_cym, 0.003, 0.14)
    place(buf, cym, 0.026, 0.42)

    place(buf, fm_tone(midi_to_hz(86), 0.34, 3.0, 2.8, 0.2, 0.03, 0.14), 0.028, 0.34)
    place(buf, fm_tone(midi_to_hz(90), 0.38, 3.0, 2.5, 0.2, 0.03, 0.16), 0.044, 0.26)

    return finalize_audio(add_room_verb(buf, 0.24, bright_hz=5600.0), target_peak_db=-0.9)


def gen_blame_hit() -> np.ndarray:
    """UPGRADED: Iconic cartoon cast-iron black wok/frying-pan 'WHACK-BWANG-oinggg!!' (背黑锅!)."""
    rng = np.random.default_rng(216)
    buf = np.zeros(int(0.64 * SR), dtype=np.float64)

    # 1. Cartoon fast throw zip-whistle (0..38ms)
    t_z = make_time(0.042)
    zip_w = osc_sine_sweep(t_z, 1500.0, 520.0, 0.75) * env_ad(len(t_z), 0.004, 1.8)
    air_w = sweep_bandpass_noise(0.042, 2400.0, 800.0, q=2.0, rng=rng) * env_ad(len(t_z), 0.004, 1.8)
    place(buf, zip_w * 0.28 + air_w * 0.38, 0.0, 0.75)

    # 2. HEAVY solid cast-iron bottom WHACK + rich comic wok ring (32ms)
    t = make_time(0.58)
    # Chunky low-mid iron impact punch (gives HEAVY wok weight, not tin can!)
    heavy_thud = osc_sine_sweep(t, 280.0, 82.0, 0.45) * env_exp(t, 0.0006, 0.036)
    iron_crack = biquad_filter(rng.standard_normal(len(t)), "bandpass", 2950.0, 1.4) * env_exp(t, 0.0002, 0.011)

    # Cast-iron wok inharmonic bell modes around 345 Hz (richer, deeper, meatier!)
    f0 = 345.0
    # Impact pitch-drop + hilarious cartoon springy wobble ("DANG-oing-oing!")
    strike_bend = 1.0 + 0.16 * np.exp(-t / 0.010)
    wobble = 1.0 + 0.022 * np.sin(2.0 * math.pi * 15.5 * t) * np.exp(-t / 0.26)
    modes = [
        (1.00, 1.00, 0.28),   # Strong warm iron body
        (1.52, 0.76, 0.22),   # Classic frying-pan clang fifth-ish mode
        (2.14, 0.62, 0.17),   # Bright metallic ring
        (2.79, 0.46, 0.13),
        (3.48, 0.35, 0.095),
        (4.31, 0.26, 0.068),
        (5.58, 0.18, 0.045),
        (6.92, 0.12, 0.028),
    ]
    pan = np.zeros_like(t)
    for ratio, amp, tau in modes:
        ph = phase_from_freq(f0 * ratio * strike_bend * wobble, len(t))
        pan += amp * np.sin(ph) * env_exp(t, 0.0005, tau)

    # Add gritty FM iron clang bite at the attack
    fm_bite = fm_tone(f0 * 1.52, 0.58, mod_ratio=1.414, mod_index_start=6.5, mod_index_end=0.6,
                      index_tau_s=0.032, amp_tau_s=0.075)

    hit = soft_clip(heavy_thud * 1.10 + iron_crack * 0.95 + pan * 0.72 + fm_bite * 0.55, 1.75)
    place(buf, hit, 0.032, 1.05)

    return finalize_audio(add_room_verb(buf, 0.20, bright_hz=5000.0), target_peak_db=-1.4)


def gen_colleague_boom() -> np.ndarray:
    """UPGRADED: Boiling kettle steam-whistle + urgent klaxon -> comic silence -> MASSIVE meltdown BOOM + flying pot clatter!"""
    rng = np.random.default_rng(217)
    buf = np.zeros(int(1.05 * SR), dtype=np.float64)

    # 1. Frantic boiling kettle whistle rising + 2 urgent klaxon beeps (0..265ms)
    t_k = make_time(0.26)
    f_kettle = np.geomspace(880.0, 2350.0, len(t_k))
    kettle = np.sin(phase_from_freq(f_kettle, len(t_k))) * 0.65
    kettle += sweep_bandpass_noise(0.26, 1400.0, 4200.0, q=6.0, rng=rng) * 0.50
    kettle *= env_ad(len(t_k), 0.015, 0.45)  # Builds UP in intensity!
    place(buf, kettle, 0.0, 0.55)

    for st in (0.000, 0.125):
        t_a = make_time(0.105)
        f_a = np.geomspace(680.0, 1220.0, len(t_a))
        ph = phase_from_freq(f_a, len(t_a))
        klax = biquad_filter(0.6 * osc_pulse_phase(ph, 0.34) + 0.4 * osc_saw_phase(ph), "lowpass", 3100.0, 1.2)
        place(buf, klax * env_ad(len(t_a), 0.004, 1.2), st, 0.50)

    # 2. 32ms comedic anticipation silence gap -> MASSIVE meltdown BOOM at 292ms!
    t_b = make_time(0.68)
    sub_exp = osc_sine_sweep(t_b, 175.0, 30.0, 0.42) * env_exp(t_b, 0.001, 0.21)
    mid_crunch = biquad_filter(rng.standard_normal(len(t_b)), "lowpass", 920.0, 1.15) * env_exp(t_b, 0.002, 0.22)
    steam_blast = sweep_bandpass_noise(0.68, 4800.0, 750.0, q=1.4, rng=rng) * env_exp(t_b, 0.005, 0.20)
    boom = soft_clip(sub_exp * 1.40 + mid_crunch * 1.05 + steam_blast * 0.68, 2.2)
    place(buf, boom, 0.292, 1.10)

    # 3. Flying metal lid & shattering coffee-mug comic debris clatter (330..820ms)
    debris = [(0.34, 590.0, 0.32), (0.43, 470.0, 0.28), (0.53, 660.0, 0.24), (0.64, 530.0, 0.18), (0.74, 720.0, 0.13)]
    for st, fc, amp in debris:
        cl = fm_tone(fc, 0.13, mod_ratio=1.53, mod_index_start=4.0, mod_index_end=0.3,
                     index_tau_s=0.020, amp_tau_s=0.042)
        place(buf, cl, st, amp)

    return finalize_audio(add_room_verb(buf, 0.22, bright_hz=4800.0), target_peak_db=-1.0)


def gen_im_notify() -> np.ndarray:
    """UPGRADED: Unmistakable workplace IM 'Po-DING!' (bubble pop + crisp sparkling DingTalk/Slack chime!)."""
    rng = np.random.default_rng(218)
    buf = np.zeros(int(0.35 * SR), dtype=np.float64)

    # 1. Bouncy message bubble "bloop" pop (0ms)
    t_p = make_time(0.045)
    pop = osc_sine_sweep(t_p, 420.0, 1080.0, 0.55) * env_exp(t_p, 0.001, 0.014)
    place(buf, pop, 0.0, 0.42)

    # 2. Sparkling modern-retro two-tone notification: A5 -> E6 (pure打工人条件反射!)
    n1 = fm_tone(midi_to_hz(81), 0.16, mod_ratio=2.0, mod_index_start=1.8, mod_index_end=0.1,
                 index_tau_s=0.022, amp_tau_s=0.062)
    n2 = fm_tone(midi_to_hz(88), 0.26, mod_ratio=3.0, mod_index_start=2.2, mod_index_end=0.1,
                 index_tau_s=0.026, amp_tau_s=0.105)
    # Crystalline upper harmonic sparkle on second note
    spark = np.sin(phase_from_freq(midi_to_hz(100), int(0.18 * SR))) * env_exp(make_time(0.18), 0.002, 0.060)
    place(buf, n1, 0.008, 0.65)
    place(buf, n2, 0.082, 0.82)
    place(buf, spark, 0.084, 0.22)

    return finalize_audio(add_room_verb(buf, 0.16, bright_hz=6400.0), target_peak_db=-3.2)


def gen_backfire() -> np.ndarray:
    """UPGRADED: Hilarious plunger-mute cartoon trombone 'Wah-Wah-Waaaaahhh~' (for backfires!)."""
    buf = np.zeros(int(0.76 * SR), dtype=np.float64)

    def wah_trombone_note(midi_start: float, midi_end: float, dur: float, vib: bool = False) -> np.ndarray:
        t = make_time(dur)
        n = len(t)
        u = np.linspace(0.0, 1.0, n)
        m_curve = midi_start + (midi_end - midi_start) * (u ** 1.35)
        if vib:
            m_curve += 0.28 * np.sin(2.0 * math.pi * 6.2 * t) * np.clip((u - 0.15) / 0.5, 0.0, 1.0)
        f_arr = 440.0 * (2.0 ** ((m_curve - 69.0) / 12.0))
        ph = phase_from_freq(f_arr, n)
        raw = 0.58 * osc_saw_phase(ph) + 0.42 * osc_pulse_phase(ph, 0.40)
        # Authentic plunger-mute 'WAH' bandpass/lowpass formant sweep (opens then closes!)
        wah_peak = np.sin(math.pi * (u ** 0.72))
        fc_arr = 420.0 + 1350.0 * wah_peak
        horn = svf_time_varying(raw, fc_arr, q=2.6, mode="lowpass")
        env = env_ad(n, 0.010, 1.35 if vib else 1.5)
        return soft_clip(horn * env, 1.35)

    # Classic 3-step comedy trombone: Eb4 -> D4 -> Db4 drooping down to Bb3!
    place(buf, wah_trombone_note(63.2, 62.6, 0.175, vib=False), 0.000, 0.80)
    place(buf, wah_trombone_note(62.2, 61.6, 0.175, vib=False), 0.170, 0.84)
    place(buf, wah_trombone_note(61.1, 58.2, 0.400, vib=True),  0.340, 0.96)

    return finalize_audio(add_room_verb(buf, 0.16), target_peak_db=-2.2)


def gen_day_victory() -> np.ndarray:
    """UPGRADED: Joyful 5:59 PM Clock-Out Jazz-16bit Fanfare (timecard punch + lively Cmaj9 brass/bell flourish!)."""
    rng = np.random.default_rng(220)
    buf = np.zeros(int(1.18 * SR), dtype=np.float64)

    # 1. Crisp upbeat kick-off snap (0ms)
    place(buf, mech_keycap_thock(rng, pitch_scale=1.22), 0.0, 0.55)

    # 2. Snappy syncopated retro victory riff: G4 -> C5 -> D5 -> E5 -> G5! -> C6!
    melody = [
        (0.010, 67, 0.11, 0.46),
        (0.095, 72, 0.11, 0.52),
        (0.180, 74, 0.10, 0.50),
        (0.255, 76, 0.13, 0.58),
        (0.355, 79, 0.14, 0.62),
    ]
    for st, m, dur, amp in melody:
        lead = punchy_brass(midi_to_hz(m), dur, attack_s=0.004, tau_s=dur * 0.65, scoop_ratio=0.95)
        bell = fm_tone(midi_to_hz(m + 12), dur + 0.06, 2.0, 1.8, 0.1, 0.02, 0.055)
        place(buf, lead, st, amp * 0.72)
        place(buf, bell, st, amp * 0.42)

    # 3. Grand triumphant Cmaj9 clock-out chord bloom (460ms)
    chord_st = 0.455
    chord_notes = [
        (48, 0.48),  # C3 warm bass
        (60, 0.42),  # C4
        (64, 0.36),  # E4
        (67, 0.40),  # G4
        (71, 0.30),  # B4 (jazzy major 7th sparkle!)
        (74, 0.28),  # D5 (9th warmth!)
        (84, 0.54),  # C6 bright bell top
    ]
    for m, amp in chord_notes:
        if m <= 71:
            br = punchy_brass(midi_to_hz(m), 0.68, attack_s=0.008, tau_s=0.34, scoop_ratio=0.97)
            place(buf, br, chord_st, amp * 0.62)
        bl = fm_tone(midi_to_hz(m), 0.68, 2.0, 2.2, 0.15, 0.04, 0.30)
        place(buf, bl, chord_st, amp * 0.58)

    # 4. Crisp celebratory shimmer arpeggio sparkle over the chord
    for i, m in enumerate([84, 88, 91, 96]):
        sp = fm_tone(midi_to_hz(m), 0.28, 3.0, 2.2, 0.1, 0.02, 0.11)
        place(buf, sp, chord_st + 0.02 + i * 0.045, 0.24)

    return finalize_audio(add_room_verb(buf, 0.22, bright_hz=5800.0), target_peak_db=-1.8)


def gen_game_over() -> np.ndarray:
    """UPGRADED: Tragicomic workplace 'Fired / ICU' stinger (dramatic minor brass -> drooping cadence -> heavy box drop!)."""
    rng = np.random.default_rng(221)
    buf = np.zeros(int(1.25 * SR), dtype=np.float64)

    # 1. Sharp dramatic C-minor shock stab (0ms)
    for m, amp in [(48, 0.55), (60, 0.45), (63, 0.45), (67, 0.45)]:
        place(buf, punchy_brass(midi_to_hz(m), 0.22, 0.005, 0.12, 0.96), 0.0, amp * 0.7)

    # 2. Mournful descending muted brass cadence: G4 -> Gb4 -> F4 -> Eb4 -> C4
    steps = [
        (0.18, 67.0, 66.8, 0.19, 0.65),
        (0.36, 66.0, 65.8, 0.19, 0.66),
        (0.54, 65.0, 64.7, 0.20, 0.68),
        (0.73, 63.0, 60.0, 0.48, 0.80),  # Final tragicomic slump!
    ]
    for st, ms, me, dur, amp in steps:
        t = make_time(dur)
        u = np.linspace(0.0, 1.0, len(t))
        m_c = ms + (me - ms) * (u ** 1.4)
        if dur > 0.35:
            m_c += 0.22 * np.sin(2.0 * math.pi * 5.2 * t) * u
        ph = phase_from_freq(440.0 * (2.0 ** ((m_c - 69.0) / 12.0)), len(t))
        raw = 0.55 * osc_saw_phase(ph) + 0.45 * osc_pulse_phase(ph, 0.38)
        fc = 650.0 + 950.0 * np.sin(math.pi * (u ** 0.8))
        horn = svf_time_varying(raw, fc, q=2.0, mode="lowpass") * env_ad(len(t), 0.010, 1.5)
        place(buf, horn, st, amp)

    # 3. Low somber C-minor pad + final heavy cardboard-box THUD (730ms)
    for m, amp in [(36, 0.55), (48, 0.45), (51, 0.35), (55, 0.35)]:
        place(buf, fm_tone(midi_to_hz(m), 0.48, 1.0, 1.4, 0.2, 0.08, 0.24), 0.73, amp)

    t_th = make_time(0.16)
    box_thud = osc_sine_sweep(t_th, 130.0, 40.0, 0.5) * env_exp(t_th, 0.002, 0.055)
    box_n = biquad_filter(rng.standard_normal(len(t_th)), "lowpass", 420.0, 1.0) * env_exp(t_th, 0.002, 0.035)
    place(buf, soft_clip(box_thud * 1.1 + box_n * 0.8, 1.5), 0.735, 0.70)

    return finalize_audio(add_room_verb(buf, 0.20, bright_hz=4200.0), target_peak_db=-2.0)


def gen_shift_charge() -> np.ndarray:
    """NEW V5: Rising desk-slam tension charge hum (tightening synth swell + subtle mechanical spring)."""
    rng = np.random.default_rng(222)
    dur = 0.52
    t = make_time(dur)
    n = len(t)
    u = np.linspace(0.0, 1.0, n)

    # 1. Rising sub-bass pressure glide (92 Hz -> 240 Hz)
    f_sub = 92.0 * (2.6 ** (u ** 1.35))
    ph_sub = phase_from_freq(f_sub, n)
    sub = 0.65 * np.sin(ph_sub) + 0.35 * osc_triangle_phase(ph_sub * 2.0)

    # 2. Tense resonant filter sweep sawtooth (courtroom build-up)
    f_lead = 184.0 * (2.15 ** (u ** 1.45))
    ph_lead = phase_from_freq(f_lead, n)
    raw = 0.55 * osc_saw_phase(ph_lead) + 0.45 * osc_pulse_phase(ph_lead, 0.32)
    fc = 320.0 + 2600.0 * (u ** 1.8)
    swell = svf_time_varying(raw, fc, q=2.8, mode="lowpass")

    # 3. Crisp rhythmic micro-ticks accelerating as charge nears peak
    ticks = np.zeros(n, dtype=np.float64)
    for st in [0.06, 0.16, 0.25, 0.33, 0.40, 0.46]:
        t_k = make_time(0.014)
        k = biquad_filter(rng.standard_normal(len(t_k)), "bandpass", 3600.0 + st * 2800.0, 3.0) * env_exp(t_k, 0.0003, 0.0025)
        place(ticks, k, st, 0.25 + st * 0.45)

    env = (u ** 0.75) * (1.0 - 0.15 * np.exp(-(1.0 - u) * 18.0))
    fade_out = min(n, int(0.025 * SR))
    env[-fade_out:] *= np.linspace(1.0, 0.0, fade_out)

    buf = (sub * 0.62 + swell * 0.52) * env + ticks * 0.55
    return finalize_audio(add_room_verb(buf, 0.12), target_peak_db=-4.0)


def gen_combo_bonus() -> np.ndarray:
    """NEW V5: Crisp Balatro-inspired 3-streak golden chime reward arpeggio (sparkling, uplifting!)."""
    rng = np.random.default_rng(223)
    buf = np.zeros(int(0.42 * SR), dtype=np.float64)

    # Sparkling E-major9 rising bell triad + octave shimmer (E5 -> G#5 -> B5 -> E6 -> G#6)
    notes = [
        (0.000, 76, 0.48),
        (0.042, 80, 0.54),
        (0.084, 83, 0.60),
        (0.126, 88, 0.72),
        (0.168, 92, 0.56),
    ]
    for st, m, amp in notes:
        bell = fm_tone(midi_to_hz(m), 0.24, mod_ratio=3.0, mod_index_start=2.4, mod_index_end=0.12,
                       index_tau_s=0.024, amp_tau_s=0.095, pitch_bend_start=0.97, bend_tau_s=0.010)
        pluck = karplus_pluck(midi_to_hz(m), 0.14, brightness=0.68, decay=0.96, rng=rng)
        place(buf, bell, st, amp * 0.78)
        place(buf, pluck, st, amp * 0.28)

    return finalize_audio(add_room_verb(buf, 0.16, bright_hz=6200.0), target_peak_db=-2.4)


RECIPES = [
    ("SW_SFX_CardPlay",       gen_card_play,        "切题出牌（甩牌破风+木桌拍击+清脆三连闪）"),
    ("SW_SFX_GlobalFlip",     gen_global_flip,      "全局 SHIFT 翻面（机械大键+4张错峰翻牌+两面派滑音）"),
    ("SW_SFX_CardFlipSingle", gen_card_flip_single, "单张右键/双击翻牌（亮面卡弹甩+双音切换）"),
    ("SW_SFX_KeepReply",      gen_keep_reply,       "二段顺着说成功（木质盖章+发送破风+明快爵士和弦）"),
    ("SW_SFX_Mismatch",       gen_mismatch,         "答非所问/拦截（综艺双蜂鸣+木鱼敲头喜剧感）"),
    ("SW_SFX_ShiftObjection", gen_shift_objection,  "二段 SHIFT 逆转拍桌（重拍桌+集中线剑鸣+16位管弦齐奏爆发）"),
    ("SW_SFX_BlameHit",       gen_blame_hit,        "同事甩锅命中（抛物嗖声+重铸铁锅铛嗡震颤）"),
    ("SW_SFX_ColleagueBoom",  gen_colleague_boom,   "同事爆煲（水壶尖啸警报+微顿挫+大爆炸+锅盖翻滚）"),
    ("SW_SFX_CardDeal",       gen_card_deal,        "单张补抽新牌（清脆牌面弹滑+落位轻响）"),
    ("SW_SFX_HandShuffle",    gen_hand_shuffle,     "整手重洗（赌场快速搓牌+4张上扬扇形发牌）"),
    ("SW_SFX_CardHover",      gen_card_hover,       "悬停卡牌微反馈（Balatro 式清脆卡边轻触）"),
    ("SW_SFX_CardPickup",     gen_card_pickup,      "拖拽拿起手牌（抽牌上扬弹跳感）"),
    ("SW_SFX_IMNotify",       gen_im_notify,        "桌面职聊 IM 新消息（气泡啵声+经典职场叮咚）"),
    ("SW_SFX_Backfire",       gen_backfire,         "踩坑/变脸反噬（三拍弱音器长号喜剧哇哇泄气）"),
    ("SW_SFX_UIConfirm",      gen_ui_confirm,       "重要确认/拾取锦囊（机械键+竖琴铃铛闪耀琶音）"),
    ("SW_SFX_DayVictory",     gen_day_victory,      "单日结算/周五通关（5:59打卡下班爵士复古胜利号角）"),
    ("SW_SFX_GameOver",       gen_game_over,        "被开除/过劳结局（戏剧小调+泄气长号+抱纸箱砸桌）"),
    ("SW_SFX_UIHover",        gen_ui_hover,         "[新增] 全界面按钮悬停微触感（木质/键帽轻哒）"),
    ("SW_SFX_UIClick",        gen_ui_click,         "[新增] 全界面通用按钮/设置切换（润轴机械键帽咔哒）"),
    ("SW_SFX_UICancel",       gen_ui_cancel,        "[新增] 返回/关闭/跳过/收起（下行机械软退音）"),
    ("SW_SFX_ClockPunch",     gen_clock_punch,      "[新增] 打卡上班/摸鱼打卡结束阶段（机械打卡机咔嚓+铜铃叮）"),
    ("SW_SFX_ShiftCharge",    gen_shift_charge,     "[V5新增] 二段 SHIFT 长按蓄力压迫低频嗡鸣"),
    ("SW_SFX_ComboBonus",     gen_combo_bonus,      "[V5新增] 职场顺风 3 连准轻奖励闪耀琶音"),
]


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    print(f"[SHIFT Audio V2] Synthesizing {len(RECIPES)} signature SFX wavs -> {OUT_DIR}")
    for name, fn, desc in RECIPES:
        samples = fn()
        out_path = OUT_DIR / f"{name}.wav"
        write_wav(out_path, samples)
        dur_ms = int(round(len(samples) / SR * 1000.0))
        peak_db = 20.0 * math.log10(max(1e-9, float(np.max(np.abs(samples)))))
        print(f"  OK  {name:24s} | {dur_ms:4d} ms | peak {peak_db:+5.1f} dBFS | {desc}")
    print("[SHIFT Audio V2] All 21 WAV assets synthesized.")


if __name__ == "__main__":
    main()
