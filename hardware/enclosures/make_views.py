#!/usr/bin/env python3
"""Render the part models and the logger case to view sheets (docs/img/*-views.png), the
labelled internal layout (docs/img/case-layout.png) and the parts in print orientation
(docs/img/case-print.png). The hot tub case gets the same three, prefixed hottub-, and the portable
display case (display-case.scad) the same three, prefixed display-; the hub's (the same file, unit="hub")
are prefixed hub-.

Run:  python3 hardware/enclosures/make_views.py [parts] [sauna] [hottub] [display] [hub]
Names pick what to draw; with none, everything.

Needs OpenSCAD on the PATH and Pillow. Each view is rendered as an OpenSCAD preview, then the
views are tiled into one labelled sheet. Re-run after changing parts.scad or case.scad; do not
edit the PNGs by hand.
"""
import json
import os
import re
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(HERE, "..", "..", "docs", "img"))

# (file, label, camera, projection, extra -D definitions)
PARTS = [
    ("top", "TOP (looking down)", "0,0,0,0,0,0,300", "o", []),
    ("front", "FRONT (looking along +Y)", "0,0,0,90,0,0,300", "o", []),
    ("side", "SIDE (looking along -X)", "0,0,0,90,0,90,300", "o", []),
    ("iso", "ISO", "0,0,0,55,0,25,300", "o", []),
]
CASE = [
    ("front", "FRONT", "61,18,36,90,0,180,260", "o", ['show="shell"']),
    ("side", "SIDE: flush to the wall (on the left)", "61,18,36,90,0,90,260", "o", ['show="all"']),
    ("back", "BACK: pocket for the wall bracket", "61,18,36,90,0,0,260", "o", ['show="shell"']),
    ("iso", "ISO", "61,18,36,68,0,208,300", "p", ['show="shell"']),
    ("section", "SECTION (parts inside)", "61,18,36,70,0,235,300", "p", ['show="all"', "section=true"]),
    ("bottom", "UNDERSIDE: cable, USB-C, vent", "61,18,36,140,0,195,300", "p", ['show="shell"']),
]


def render(scad, views, size, tmp, autofit):
    procs = []
    for name, _, camera, proj, defs in views:
        png = os.path.join(tmp, f"{os.path.basename(scad)}-{name}.png")
        cmd = ["openscad", "-o", png, "--preview", f"--imgsize={size[0]},{size[1]}", f"--projection={proj}",
               "--colorscheme=Tomorrow", f"--camera={camera}"]
        if autofit:
            cmd += ["--autocenter", "--viewall"]
        for d in defs:
            cmd += ["-D", d]
        procs.append((png, subprocess.Popen(cmd + [scad], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)))
    pngs = []
    for png, p in procs:
        _, err = p.communicate()
        if p.returncode != 0 or not os.path.exists(png):
            raise SystemExit(f"openscad failed for {png}:\n{err.decode()}")
        pngs.append(png)
    return pngs


def sheet(pngs, labels, cols, fname):
    ims = [Image.open(p).convert("RGB") for p in pngs]
    w, h = ims[0].size
    rows = (len(ims) + cols - 1) // cols
    out = Image.new("RGB", (cols * w, rows * h), "white")
    draw = ImageDraw.Draw(out)
    try:
        font = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 26)
    except OSError:
        font = ImageFont.load_default()
    for i, (im, label) in enumerate(zip(ims, labels)):
        x, y = (i % cols) * w, (i // cols) * h
        out.paste(im, (x, y))
        draw.text((x + 14, y + 10), label, fill="black", font=font)
    path = os.path.join(OUT, fname)
    out.save(path)
    print("wrote", path)


PRINT = [
    ("print_body", "BODY: back face down, no supports (pocket roof bridges 25 mm)", "0,0,0,55,0,25,300", "p", ['show="print_body"']),
    ("print_lid", "LID: outer face down, no supports", "0,0,0,55,0,25,300", "p", ['show="print_lid"']),
    ("print_bracket", "BRACKET: wide face down, no supports", "0,0,0,55,0,25,300", "p", ['show="print_bracket"']),
    ("print_tpu", "TPU 95A: lid gasket and antenna washer, no supports", "0,0,0,55,0,25,300", "p", ['show="print_tpu"']),
]
FRONT = "61,18,36,90,0,180,230"   # fixed distance: about 7 px per mm at this image height
LAYOUT = [("inside", "Parts in place, lid off", "layout_parts"), ("mounts", "Mounting points (orange), parts out", "layout_mounts")]


def font(size):
    try:
        return ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", size)
    except OSError:
        return ImageFont.load_default()


def layout_data(scad, tmp, role):
    echo = os.path.join(tmp, "layout.echo")
    roles = ["-D", role_def(role)] if role else []
    subprocess.run(["openscad", "-o", echo, "-D", 'show="echo_layout"'] + roles + [scad], check=True, capture_output=True)
    data = {}
    for line in open(echo):
        m = re.match(r'ECHO: (\w+) = (.*)$', line.strip())
        if m:
            data[m.group(1)] = json.loads(m.group(2))
    return data


def labelled(png, title, labels, extent, pad=470):
    """Front view with leader lines. u runs right to left in the front view; w is up."""
    im = Image.open(png).convert("RGB")
    bg = im.getpixel((2, 2))
    px = im.load()
    xs, ys = [], []
    for y in range(im.height):
        for x in range(im.width):
            if sum(abs(a - b) for a, b in zip(px[x, y], bg)) > 30:
                xs.append(x)
                ys.append(y)
    m = 40
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    im = im.crop((x0 - m, y0 - m, x1 + m, y1 + m))
    sx, sy = (x1 - x0) / extent[0], (y1 - y0) / extent[1]
    x0, y0 = m, m
    out = Image.new("RGB", (im.width + 2 * pad, im.height + 60), "white")
    out.paste(im, (pad, 60))
    d = ImageDraw.Draw(out)
    d.text((20, 14), title, fill="black", font=font(30))
    f = font(21)

    def to_img(u, w):
        return pad + x0 + (extent[0] - u) * sx, 60 + y0 + (extent[1] - w) * sy

    sides = {"L": [], "R": []}
    for text, anchors in labels:
        pts = [to_img(u, w) for u, w in anchors]
        side = "L" if sum(u for u, _ in anchors) / len(anchors) > extent[0] / 2 else "R"
        sides[side].append((sum(p[1] for p in pts) / len(pts), text, pts))
    for side, items in sides.items():
        items.sort()
        y_prev = 40
        for y, text, pts in items:
            lines = []
            for word in text.split():
                if lines and len(lines[-1]) + len(word) < 30:
                    lines[-1] += " " + word
                else:
                    lines.append(word)
            h = 26 * len(lines)
            ly = max(y - h / 2, y_prev + 12)
            y_prev = ly + h
            if side == "L":
                tx, lx = pad - 30, pad - 20
                for i, line in enumerate(lines):
                    wdt = d.textlength(line, font=f)
                    d.text((tx - wdt, ly + 26 * i), line, fill="#222", font=f)
            else:
                tx, lx = pad + im.width + 30, pad + im.width + 20
                for i, line in enumerate(lines):
                    d.text((tx, ly + 26 * i), line, fill="#222", font=f)
            for p in pts:
                d.line([(lx, ly + 12), p], fill="#c0392b", width=2)
                d.ellipse([p[0] - 5, p[1] - 5, p[0] + 5, p[1] + 5], outline="#c0392b", width=3)
    return out


def role_def(role):
    """case.scad picks its logger with `role`; display-case.scad, which already includes parts.scad's `role`, uses `unit`."""
    return f'unit="{role}"' if role == "hub" else f'role="{role}"'


def with_role(views, role):
    if not role:
        return views
    return [(n, t, cam, proj, defs + [role_def(role)]) for n, t, cam, proj, defs in views]


def layout_sheet(scad, tmp, fname, role, front=FRONT, layout=LAYOUT):
    """layout: (show mode, title, echo key[, camera]); the camera defaults to `front`."""
    data = layout_data(scad, tmp, role)
    views = [(v[0], v[1], v[3] if len(v) > 3 else front, "o", [f'show="{v[0]}"']) for v in layout]
    pngs = render(scad, with_role(views, role), (1500, 960), tmp, autofit=False)
    panels = [labelled(p, v[1], data[v[2]], data.get("extent_" + v[0], data["extent"])) for p, v in zip(pngs, layout)]
    out = Image.new("RGB", (panels[0].width, sum(p.height for p in panels)), "white")
    y = 0
    for p in panels:
        out.paste(p, (0, y))
        y += p.height
    path = os.path.join(OUT, fname)
    out.save(path)
    print("wrote", path)


# Portable display: a desk wedge, front towards -y, so the cameras differ from the loggers'. No carrier: the
# Heltec clamps into the lid, so its layout sheet adds the lid seen from inside.
DISPLAY = "29,26,26"
DISPLAY_CASE = [
    ("front", "FRONT", f"{DISPLAY},90,0,0,260", "o", ['show="shell"']),
    ("side", "SIDE (from the right): Heltec USB-C slot", f"{DISPLAY},90,0,90,260", "o", ['show="all"']),
    ("back", "BACK", f"{DISPLAY},90,0,180,260", "o", ['show="shell"']),
    ("iso", "ISO", f"{DISPLAY},62,0,-30,330", "p", ['show="all"']),
    ("section", "SECTION (parts inside)", f"{DISPLAY},70,0,-60,300", "p", ['show="all"', "section=true"]),
    ("top", "TOP: whip (left) and button (right)", f"{DISPLAY},0,0,0,260", "o", ['show="shell"']),
]
DISPLAY_PRINT = [
    ("print_body", "BODY: back face down, no supports", "0,0,0,55,0,25,300", "p", ['show="print_body"']),
    ("print_lid", "LID: outer face down, no supports", "0,0,0,55,0,25,300", "p", ['show="print_lid"']),
    ("print_clamp", "CLAMP: flat face down, no supports", "0,0,0,55,0,205,300", "p", ['show="print_clamp"']),
    ("print_cap", "USB-C COVER, TPU 95A: outer face down, no supports", "0,0,0,55,0,25,300", "p", ['show="print_cap"']),
]
DISPLAY_LAYOUT = [
    ("inside", "Parts in place, lid off", "layout_parts"),
    ("mounts", "Mounting points in the body (orange), parts out", "layout_mounts"),
    ("lid_inside", "Lid from inside: the Heltec sits on the orange, the clamp (blue) bolts on", "layout_lid", "29,26,0,0,0,0,230"),
]
HUB_CASE = [v for v in DISPLAY_CASE if v[0] != "top"] + [
    ("top", "TOP: whip", f"{DISPLAY},0,0,0,260", "o", ['show="shell"']),
]
HUB_PRINT = [v for v in DISPLAY_PRINT if v[0] != "print_cap"] + [
    ("print_prg", "PRG PUSH-PIN: foot down, no supports", "0,0,0,55,0,25,300", "p", ['show="print_prg"']),
]
CLASHES = ["body_heltec", "lid_heltec", "body_lipo", "lipo_heltec", "body_button", "lid_button",
           "button_heltec", "sma_inside", "usb_plug", "body_lid", "clamp_parts", "closing", "rocking", "cap_parts", "cap_usb_plug"]
HUB_CLASHES = ["body_heltec", "lid_heltec", "sma_inside", "usb_plug", "body_lid", "clamp_parts", "closing", "rocking",
               "cap_parts", "cap_usb_plug", "prg_rest", "prg_pressed"]


def stl_volume(path):
    """Volume of an STL (ASCII or binary), in mm^3."""
    import struct
    data = open(path, "rb").read()
    if data[:5] == b"solid" and b"facet" in data[:300]:
        pts = [tuple(map(float, l.split()[1:])) for l in data.decode().splitlines() if l.strip().startswith("vertex")]
        tris = [pts[i:i + 3] for i in range(0, len(pts), 3)]
    else:
        n = struct.unpack("<I", data[80:84])[0]
        tris = []
        for i in range(n):
            v = struct.unpack("<12f", data[84 + 50 * i: 132 + 50 * i])
            tris.append([v[3:6], v[6:9], v[9:12]])
    vol = 0.0
    for a, b, c in tris:
        vol += (a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0])) / 6
    return abs(vol)


def clash_check(scad, tmp, clashes, role=None):
    """Each clash check must come out empty, or touching only: under 1 mm^3, which is faces in
    contact plus the sphere facets (the button nut on the inside of the top reads about 0.8)."""
    procs = []
    roles = ["-D", role_def(role)] if role else []
    for c in clashes:
        out = os.path.join(tmp, f"clash_{c}.stl")
        procs.append((c, out, subprocess.Popen(["openscad", "-o", out, "-D", f'show="clash_{c}"'] + roles + [scad],
                                               stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)))
    bad = []
    for c, out, p in procs:
        _, err = p.communicate()
        vol = 0.0 if b"empty" in err.lower() or not os.path.exists(out) else stl_volume(out)
        print(f"{role or 'display'} clash {c:16s} {vol:8.3f} mm3", "OK" if vol < 1 else "CLASH")
        if vol >= 1:
            bad.append(c)
    if bad:
        raise SystemExit(f"{role or 'display'} case clashes: " + ", ".join(bad))


if __name__ == "__main__":
    names = ["parts", "sauna", "hottub", "display", "hub"]
    picked = sys.argv[1:] or names
    if set(picked) - set(names):
        raise SystemExit("choose from: " + " ".join(names))
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        if "parts" in picked:
            pngs = render(os.path.join(HERE, "parts.scad"), PARTS, (1000, 700), tmp, autofit=True)
            sheet(pngs, [v[1] for v in PARTS], 2, "parts-views.png")
        for role, prefix in (("sauna", ""), ("hottub", "hottub-")):
            if role not in picked:
                continue
            pngs = render(os.path.join(HERE, "case.scad"), with_role(CASE, role), (900, 700), tmp, autofit=False)
            sheet(pngs, [v[1] for v in CASE], 3, prefix + "case-views.png")
            layout_sheet(os.path.join(HERE, "case.scad"), tmp, prefix + "case-layout.png", role)
            pngs = render(os.path.join(HERE, "case.scad"), with_role(PRINT, role), (900, 700), tmp, autofit=True)
            sheet(pngs, [v[1] for v in PRINT], 2, prefix + "case-print.png")
        scad = os.path.join(HERE, "display-case.scad")
        for name, role, case, prints, clashes in (("display", None, DISPLAY_CASE, DISPLAY_PRINT, CLASHES),
                                                  ("hub", "hub", HUB_CASE, HUB_PRINT, HUB_CLASHES)):
            if name not in picked:
                continue
            clash_check(scad, tmp, clashes, role)
            pngs = render(scad, with_role(case, role), (900, 700), tmp, autofit=False)
            sheet(pngs, [v[1] for v in case], 3, name + "-case-views.png")
            layout_sheet(scad, tmp, name + "-case-layout.png", role, front=f"{DISPLAY},90,0,0,230", layout=DISPLAY_LAYOUT)
            pngs = render(scad, with_role(prints, role), (900, 700), tmp, autofit=True)
            sheet(pngs, [v[1] for v in prints], 2, name + "-case-print.png")
