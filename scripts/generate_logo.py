#!/usr/bin/env python3
"""
Generates a clean flat 2D Don - Key Audio logo PNG (assets/don-key-audio-logo.png)
following the visual identity guidelines:
- Equalizer bars in Signal Orange (#F97316) & Electric Blue (#38BDF8)
- Studio Charcoal (#12141A) / Pure White (#FFFFFF)
- Minimalist flat 2D aesthetic with generous negative space
"""
import os
import struct
import zlib


def write_png(path, width, height, pixels):
    def chunk(tag, data):
        return struct.pack("!I", len(data)) + tag + data + struct.pack("!I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    raw = bytearray()
    for y in range(height):
        raw.append(0)  # filter type 0
        row_start = y * width * 4
        raw.extend(pixels[row_start : row_start + width * 4])

    ihdr = struct.pack("!IIBBBBB", width, height, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(raw), 9)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", idat))
        f.write(chunk(b"IEND", b""))


def fill_rect(pixels, w, h, x0, y0, x1, y1, rgba):
    r, g, b, a = rgba
    for y in range(max(0, y0), min(h, y1)):
        for x in range(max(0, x0), min(w, x1)):
            idx = (y * w + x) * 4
            pixels[idx] = r
            pixels[idx + 1] = g
            pixels[idx + 2] = b
            pixels[idx + 3] = a


def main():
    w, h = 480, 120
    # Transparent background so it sits cleanly on #12141A with generous negative space
    pixels = bytearray([0] * (w * h * 4))

    orange = (0xF9, 0x73, 0x16, 0xFF)
    blue = (0x38, 0xBD, 0xF8, 0xFF)
    white = (0xFF, 0xFF, 0xFF, 0xFF)

    # Flat 2D Equalizer Bars (left mark)
    bars = [
        (36, 48, 12, 42, blue),
        (56, 26, 12, 64, orange),
        (76, 38, 12, 52, blue),
        (96, 18, 12, 72, orange),
        (116, 42, 12, 48, blue),
    ]
    for bx, by, bw, bh, col in bars:
        fill_rect(pixels, w, h, bx, by, bx + bw, by + bh, col)

    # Geometric 5x7 pixel-vector glyphs for "DON-KEY" (white) and "A U D I O" (blue/white)
    FONT = {
        "D": ["1110", "1001", "1001", "1001", "1110"],
        "O": ["0110", "1001", "1001", "1001", "0110"],
        "N": ["1001", "1101", "1011", "1001", "1001"],
        "-": ["0000", "0000", "1110", "0000", "0000"],
        "K": ["1001", "1010", "1100", "1010", "1001"],
        "E": ["1111", "1000", "1110", "1000", "1111"],
        "Y": ["1001", "1001", "0110", "0010", "0010"],
        "A": ["0110", "1001", "1111", "1001", "1001"],
        "U": ["1001", "1001", "1001", "1001", "0110"],
        "I": ["111", "010", "010", "010", "111"],
        " ": ["00", "00", "00", "00", "00"],
    }

    def draw_text(text, start_x, start_y, scale, spacing, col):
        cx = start_x
        for ch in text:
            glyph = FONT.get(ch, FONT[" "])
            gw = len(glyph[0])
            for ry, row in enumerate(glyph):
                for rx, bit in enumerate(row):
                    if bit == "1":
                        fill_rect(
                            pixels, w, h,
                            cx + rx * scale, start_y + ry * scale,
                            cx + (rx + 1) * scale, start_y + (ry + 1) * scale,
                            col,
                        )
            cx += gw * scale + spacing

    draw_text("DON-KEY", 156, 26, 6, 8, white)
    draw_text("A U D I O", 158, 72, 3, 7, blue)

    out_path = os.path.join(os.path.dirname(__file__), "..", "assets", "don-key-audio-logo.png")
    write_png(out_path, w, h, pixels)
    print(f"Generated {out_path}")


if __name__ == "__main__":
    main()
