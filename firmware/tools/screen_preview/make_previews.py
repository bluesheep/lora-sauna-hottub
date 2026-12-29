"""Render the portable display screen on the host, pixel for pixel.

Compiles receiver/screen.cpp against U8g2's C library with the preview driver
in this folder, draws a few made-up situations and writes one PNG sheet to
docs/img/display-screen.png. Needs a C/C++ compiler and Pillow, and U8g2 as
PlatformIO fetched it: run `pio run -e display` once first.

    python3 tools/screen_preview/make_previews.py
"""
import pathlib
import subprocess
import sys

from PIL import Image, ImageDraw

FIRMWARE = pathlib.Path(__file__).resolve().parents[2]
U8G2 = FIRMWARE / ".pio/libdeps/display/U8g2/src"
BUILD = FIRMWARE / ".pio/screen_preview"
OUT = FIRMWARE.parent / "docs/img/display-screen.png"

SITUATIONS = [
    ("both-on", "Both on"),
    ("one-heard", "Hot tub not heard yet"),
    ("off-and-lost", "Sauna off, hot tub lost, display low"),
    ("fault-and-usb", "Sensor fault, hot tub on USB, display on USB"),
]
LAYOUTS = [("columns", "Columns"), ("rows", "Rows")]
SCALE = 3
PIXEL_ON = (225, 240, 255)
PIXEL_OFF = (18, 20, 26)


def build() -> pathlib.Path:
    if not U8G2.exists():
        sys.exit(f"U8g2 not found at {U8G2}: run `pio run -e display` first")
    (BUILD / "obj").mkdir(parents=True, exist_ok=True)
    clib = U8G2 / "clib"
    objects = []
    for src in clib.glob("*.c"):  # every driver: u8g2_d_setup.c refers to them all
        obj = BUILD / "obj" / (src.stem + ".o")
        if not obj.exists() or obj.stat().st_mtime < src.stat().st_mtime:
            subprocess.run(["cc", "-c", "-O1", "-w", "-I", str(clib), str(src), "-o", str(obj)], check=True)
        objects.append(str(obj))
    exe = BUILD / "preview"
    subprocess.run(["c++", "-std=c++17", "-O1", "-I", str(U8G2), "-I", str(clib),
                    str(FIRMWARE / "receiver/screen.cpp"),
                    str(pathlib.Path(__file__).parent / "preview.cpp"),
                    *objects, "-o", str(exe)], check=True)
    return exe


def read_pbm(path: pathlib.Path) -> Image.Image:
    rows = path.read_text().split("\n")[2:66]
    img = Image.new("RGB", (128, 64))
    for y, row in enumerate(rows):
        for x, bit in enumerate(row):
            img.putpixel((x, y), PIXEL_ON if bit == "1" else PIXEL_OFF)
    return img.resize((128 * SCALE, 64 * SCALE), Image.NEAREST)


def main() -> None:
    exe = build()
    frames = BUILD / "frames"
    frames.mkdir(exist_ok=True)
    subprocess.run([str(exe), str(frames)], check=True)

    pad, label_h = 16, 22
    w, h = 128 * SCALE, 64 * SCALE
    sheet = Image.new("RGB", (pad + len(LAYOUTS) * (w + pad), pad + len(SITUATIONS) * (h + label_h + pad)), "white")
    draw = ImageDraw.Draw(sheet)
    for col, (layout, layout_name) in enumerate(LAYOUTS):
        for row, (situation, caption) in enumerate(SITUATIONS):
            x = pad + col * (w + pad)
            y = pad + row * (h + label_h + pad)
            draw.text((x, y + 4), f"{layout_name}: {caption}", fill="black")
            sheet.paste(read_pbm(frames / f"{layout}-{situation}.pbm"), (x, y + label_h))
    OUT.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(OUT)
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
