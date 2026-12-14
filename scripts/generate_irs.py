#!/usr/bin/env python3
"""
Synthesizes realistic guitar speaker cabinet Impulse Responses (48 kHz, 16-bit PCM WAV)
using cascaded biquad EQ shaping and damped modal cabinet resonances.
By Manuel Camargo - MC ToneLab (GPLv3)
"""

import math
import os
import struct
import wave

SAMPLE_RATE = 48000
NUM_SAMPLES = 2048  # ~42.67 ms


class Biquad:
    def __init__(self, b0, b1, b2, a0, a1, a2):
        self.b0 = b0 / a0
        self.b1 = b1 / a0
        self.b2 = b2 / a0
        self.a1 = a1 / a0
        self.a2 = a2 / a0
        self.x1 = self.x2 = 0.0
        self.y1 = self.y2 = 0.0

    def process(self, x):
        y = (
            self.b0 * x
            + self.b1 * self.x1
            + self.b2 * self.x2
            - self.a1 * self.y1
            - self.a2 * self.y2
        )
        self.x2, self.x1 = self.x1, x
        self.y2, self.y1 = self.y1, y
        return y


def highpass(fc, q=0.707):
    w0 = 2.0 * math.pi * fc / SAMPLE_RATE
    alpha = math.sin(w0) / (2.0 * q)
    cos_w0 = math.cos(w0)
    b0 = (1.0 + cos_w0) / 2.0
    b1 = -(1.0 + cos_w0)
    b2 = (1.0 + cos_w0) / 2.0
    a0 = 1.0 + alpha
    a1 = -2.0 * cos_w0
    a2 = 1.0 - alpha
    return Biquad(b0, b1, b2, a0, a1, a2)


def lowpass(fc, q=0.707):
    w0 = 2.0 * math.pi * fc / SAMPLE_RATE
    alpha = math.sin(w0) / (2.0 * q)
    cos_w0 = math.cos(w0)
    b0 = (1.0 - cos_w0) / 2.0
    b1 = 1.0 - cos_w0
    b2 = (1.0 - cos_w0) / 2.0
    a0 = 1.0 + alpha
    a1 = -2.0 * cos_w0
    a2 = 1.0 - alpha
    return Biquad(b0, b1, b2, a0, a1, a2)


def peaking(fc, q, gain_db):
    a = 10.0 ** (gain_db / 40.0)
    w0 = 2.0 * math.pi * fc / SAMPLE_RATE
    alpha = math.sin(w0) / (2.0 * q)
    cos_w0 = math.cos(w0)
    b0 = 1.0 + alpha * a
    b1 = -2.0 * cos_w0
    b2 = 1.0 - alpha * a
    a0 = 1.0 + alpha / a
    a1 = -2.0 * cos_w0
    a2 = 1.0 - alpha / a
    return Biquad(b0, b1, b2, a0, a1, a2)


def generate_ir(filters, early_reflections):
    ir = []
    for n in range(NUM_SAMPLES):
        # Unit impulse at n == 0 plus subtle early cabinet box reflections
        x = 1.0 if n == 0 else 0.0
        for delay_samples, amp in early_reflections:
            if n == delay_samples:
                x += amp
        y = x
        for f in filters:
            y = f.process(y)
        # Smooth Hann fade-out on the last 128 samples to prevent truncation clicks
        if n > NUM_SAMPLES - 128:
            t = (NUM_SAMPLES - n) / 128.0
            y *= 0.5 * (1.0 - math.cos(math.pi * t))
        ir.append(y)

    # Normalize peak to -1.5 dBFS (0.84) for clean headroom
    peak = max(abs(s) for s in ir) or 1.0
    scale = 0.84 / peak
    return [s * scale for s in ir]


def write_wav(path, samples):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for s in samples:
            clamped = max(-1.0, min(1.0, s))
            frames.extend(struct.pack("<h", int(clamped * 32767.0)))
        wf.writeframes(bytes(frames))


def main():
    out_dir = os.path.join(os.path.dirname(__file__), "..", "assets", "ir")

    cabs = {
        # 1. British 4x12 V30 (Marshall 1960BV)
        "cab_british_4x12_v30.wav": (
            [
                highpass(82.0, 0.85),
                peaking(105.0, 2.2, 4.5),     # Closed-back cabinet thump
                peaking(380.0, 1.4, -3.5),    # Boxiness cut
                peaking(1150.0, 1.6, 2.0),    # Midrange growl
                peaking(2450.0, 2.1, 6.0),    # V30 signature upper-mid bite
                peaking(3900.0, 2.4, 3.5),    # Presence edge
                lowpass(5300.0, 0.75),
                lowpass(6200.0, 0.707),
            ],
            [(18, -0.14), (41, 0.08), (73, -0.05), (112, 0.03)],
        ),
        # 2. American 2x12 Twin (Fender Twin Reverb Jensen C12K)
        "cab_american_2x12_twin.wav": (
            [
                highpass(68.0, 0.707),
                peaking(92.0, 1.6, 3.5),      # Warm open-back low end
                peaking(620.0, 1.2, -5.0),    # Classic American mid scoop
                peaking(1800.0, 1.5, 1.5),
                peaking(3300.0, 2.0, 4.5),    # Glassy sparkle
                peaking(4900.0, 2.2, 3.0),
                lowpass(6400.0, 0.707),
                lowpass(7400.0, 0.707),
            ],
            [(24, 0.16), (58, -0.10), (96, 0.06), (148, -0.04)],
        ),
        # 3. British 2x12 Blue (Vox AC30 Alnico Blue)
        "cab_british_2x12_blue.wav": (
            [
                highpass(88.0, 0.78),
                peaking(120.0, 1.8, 3.0),     # Punchy 2x12 body
                peaking(450.0, 1.4, -2.0),
                peaking(1350.0, 1.8, 3.5),    # Alnico midrange chime
                peaking(2900.0, 2.2, 5.0),    # Sweet bell-like top-mids
                peaking(4300.0, 2.0, 2.0),
                lowpass(5500.0, 0.75),
                lowpass(6500.0, 0.707),
            ],
            [(21, 0.15), (49, -0.09), (87, 0.05), (132, -0.03)],
        ),
        # 4. Modern 4x12 G12T-75
        "cab_modern_4x12_g12t.wav": (
            [
                highpass(72.0, 0.90),
                peaking(88.0, 2.0, 5.5),      # Deep sub punch
                peaking(540.0, 1.3, -5.5),    # Scooped mids for heavy riffing
                peaking(2100.0, 1.8, 2.5),
                peaking(3600.0, 2.3, 5.5),    # Crisp G12T-75 sizzle
                peaking(5100.0, 2.5, 3.0),
                lowpass(6100.0, 0.80),
                lowpass(7000.0, 0.707),
            ],
            [(16, -0.15), (37, 0.09), (68, -0.05), (104, 0.03)],
        ),
    }

    for filename, (filters, reflections) in cabs.items():
        samples = generate_ir(filters, reflections)
        out_path = os.path.join(out_dir, filename)
        write_wav(out_path, samples)
        print(f"Generated {out_path} ({len(samples)} samples)")


if __name__ == "__main__":
    main()
