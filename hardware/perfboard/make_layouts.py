#!/usr/bin/env python3
"""Generate perfboard carrier diagrams as SVG (docs/img/perfboard-*.svg).

Run:  python3 hardware/perfboard/make_layouts.py

Coordinates are the board's own silkscreen, component side up: column letter
A.. left to right, row number 01.. bottom to top. Holes are (col, row) with
col 1 = A. The Heltec sits with its USB-C at the right-hand edge, so J2 (power)
is the top socket row and J3 (signals) the bottom one, and pin 1 of both is in
the rightmost socket column (V3.2 datasheet pin map). The rows are 9 holes apart.
Dashed lines are insulated wires on the solder side. Hole-level routing is
indicative: insulated wires may cross.
"""
import os

P = 28            # pixels per hole
MT = 112          # top margin (title, J2 labels)
MR = 130          # right margin (row numbers, rail labels)

C = {
    "gnd": "#3b3b3b", "5v": "#d62728", "vext": "#e07b00",
    "dq": "#1f77b4", "btn": "#9467bd", "sck": "#0f9d8a", "miso": "#8c564b",
    "mosi": "#c2185b", "cs": "#6a8f00", "rtd": "#7f7f7f",
}

J2_ALL = {1: "GND", 2: "5V", 3: "Ve", 4: "Ve"}


def name(col, row):
    return f"{chr(64 + col)}{row:02d}"


class Svg:
    def __init__(self, cols, rows, j2_row, j3_row, pin1_col, title, subtitle, ml=56):
        self.cols, self.rows = cols, rows
        self.j2_row, self.j3_row, self.pin1_col = j2_row, j3_row, pin1_col
        self.ml = ml
        self.w = ml + (cols - 1) * P + MR
        self.h = MT + (rows - 1) * P + 150
        self.o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {self.w} {self.h}" '
                  f'width="{self.w}" height="{self.h}" font-family="Helvetica,Arial,sans-serif">',
                  f'<rect width="{self.w}" height="{self.h}" fill="#ffffff"/>']
        self.text(self.w / 2, 24, title, 16, "middle", "#111", bold=True)
        self.text(self.w / 2, 43, subtitle, 11, "middle", "#555")
        # board
        x0, y0 = self.xy(1, rows)
        x1, y1 = self.xy(cols, 1)
        self.o.append(f'<rect x="{x0 - P * 0.7}" y="{y0 - P * 0.7}" width="{x1 - x0 + P * 1.4}" '
                      f'height="{y1 - y0 + P * 1.4}" rx="4" fill="#f3ead2" stroke="#b9a66a" stroke-width="1.5"/>')
        for c in range(1, cols + 1):
            for r in range(1, rows + 1):
                x, y = self.xy(c, r)
                self.o.append(f'<circle cx="{x}" cy="{y}" r="1.8" fill="#c9b985"/>')
        for c in range(1, cols + 1):
            x, _ = self.xy(c, 1)
            self.text(x, y1 + P * 0.7 + 13, chr(64 + c), 10, "middle", "#8a7a4a", bold=True)
        for r in range(1, rows + 1):
            _, y = self.xy(cols, r)
            self.text(x1 + P * 0.7 + 6, y + 4, f"{r:02d}", 10, "start", "#8a7a4a", bold=True)
        self.bottom = y1 + P * 0.7 + 13
        self.legend_y = self.h - 40

    def xy(self, col, row):
        return self.ml + (col - 1) * P, MT + (self.rows - row) * P

    def pc(self, n):
        """Column of socket pin n."""
        return self.pin1_col - (n - 1)

    def text(self, x, y, s, size=10, anchor="middle", fill="#222", bold=False):
        b = ' font-weight="bold"' if bold else ""
        for i, line in enumerate(str(s).split("|")):
            yy = y + i * (size + 2)
            self.o.append(f'<text x="{x}" y="{yy}" font-size="{size}" text-anchor="{anchor}" fill="{fill}"{b} '
                          f'stroke="#ffffff" stroke-width="3" paint-order="stroke" stroke-linejoin="round">{line}</text>')

    def heltec(self, j2_used, j3_used, label_at):
        xa, ya = self.xy(self.pc(18) - 1.4, self.j2_row + 0.5)
        xb, yb = self.xy(self.pc(1) + 1.4, self.j3_row - 0.5)
        self.o.append(f'<rect x="{xa}" y="{ya}" width="{xb - xa}" height="{yb - ya}" rx="5" fill="#dfe9f3" '
                      f'fill-opacity="0.45" stroke="#4a6fa5" stroke-width="1.5" stroke-dasharray="6 4"/>')
        cx, cy = self.xy(*label_at)
        self.text(cx, cy - 4, "Heltec WiFi LoRa 32 V3 (OLED up)", 12, "middle", "#2d4a73", bold=True)
        self.text(cx, cy + 11, "USB-C this way &#8594;", 10, "middle", "#2d4a73")
        for row, sock, used in ((self.j2_row, "J2", j2_used), (self.j3_row, "J3", j3_used)):
            x, y = self.xy(self.pc(18) - 1.4, row)
            self.text(x - 4, y + 4, sock, 11, "end", "#2d4a73", bold=True)
            for n in range(1, 19):
                x, y = self.xy(self.pc(n), row)
                hit = n in used
                col = "#2d4a73" if hit else "#9aa7b8"
                self.o.append(f'<rect x="{x - 6}" y="{y - 6}" width="12" height="12" fill="{"#ffffff" if hit else "#e9eef4"}" '
                              f'stroke="{col}" stroke-width="{1.8 if hit else 1}"/>')
        # used-pin labels outside the board: J2 above, J3 below the column letters
        for n, lab in j2_used.items():
            x, _ = self.xy(self.pc(n), self.rows)
            self.text(x, MT - P * 0.7 - 20, f"{n}|{lab}", 9, "middle", "#111", bold=True)
        self.text(self.xy(self.pc(4), 1)[0] - P * 0.6, MT - P * 0.7 - 20, "J2 pin", 9, "end", "#2d4a73", bold=True)
        for n, lab in j3_used.items():
            x, _ = self.xy(self.pc(n), 1)
            self.text(x, self.bottom + 16, f"{n}|{lab}", 9, "middle", "#111", bold=True)
        self.text(self.xy(self.pc(18), 1)[0] - P * 0.6, self.bottom + 16, "J3 pin", 9, "end", "#2d4a73", bold=True)

    def wire(self, pts, color, dash=True, w=2.6):
        d = " ".join("{},{}".format(*self.xy(c, r)) for c, r in pts)
        da = ' stroke-dasharray="7 4"' if dash else ""
        self.o.append(f'<polyline points="{d}" fill="none" stroke="{color}" stroke-width="{w}" '
                      f'stroke-linejoin="round"{da} opacity="0.95"/>')

    def rail(self, c0, c1, row, color, label):
        x0, y = self.xy(c0, row)
        x1, _ = self.xy(c1, row)
        self.o.append(f'<line x1="{x0}" y1="{y}" x2="{x1}" y2="{y}" stroke="{color}" stroke-width="6" '
                      f'stroke-linecap="round" opacity="0.9"/>')
        xe, _ = self.xy(self.cols, row)
        self.text(xe + P * 0.7 + 30, y + 4, label, 10, "start", color, bold=True)

    def pad(self, col, row, label, color, where="below"):
        x, y = self.xy(col, row)
        self.o.append(f'<circle cx="{x}" cy="{y}" r="7" fill="#fff" stroke="{color}" stroke-width="2.8"/>')
        if where == "below":
            self.text(x, y + 21, label, 9, "middle", "#111")
        elif where == "above":
            self.text(x, y - 12 - 11 * label.count("|"), label, 9, "middle", "#111")
        else:
            self.text(x + 11, y + 4, label, 9, "start", "#111")

    def dot(self, col, row, color):
        x, y = self.xy(col, row)
        self.o.append(f'<circle cx="{x}" cy="{y}" r="3.6" fill="{color}"/>')

    def resistor_h(self, c0, c1, row, label):
        x0, y = self.xy(c0, row)
        x1, _ = self.xy(c1, row)
        xm = (x0 + x1) / 2
        self.o.append(f'<line x1="{x0}" y1="{y}" x2="{x1}" y2="{y}" stroke="#555" stroke-width="1.8"/>')
        self.o.append(f'<rect x="{xm - 22}" y="{y - 7}" width="44" height="14" rx="3" fill="#d8b98a" '
                      f'stroke="#6b4e1f" stroke-width="1.4"/>')
        self.text(xm, y - 11, label, 9, "middle", "#111", bold=True)

    def jst(self, c_sig, c_gnd, row):
        xa, ya = self.xy(min(c_sig, c_gnd) - 0.9, row + 0.6)
        xb, yb = self.xy(max(c_sig, c_gnd) + 0.9, row - 0.9)
        self.o.append(f'<rect x="{xa}" y="{ya}" width="{xb - xa}" height="{yb - ya}" rx="3" fill="#f6f6f6" '
                      f'fill-opacity="0.8" stroke="#444" stroke-width="1.6"/>')
        self.dot(c_sig, row, C["btn"])
        self.dot(c_gnd, row, C["gnd"])

    def legend(self, items):
        x = self.ml - P * 0.7
        y = self.legend_y
        for label, color, dashed in items:
            da = ' stroke-dasharray="7 4"' if dashed else ""
            self.o.append(f'<line x1="{x}" y1="{y}" x2="{x + 26}" y2="{y}" stroke="{color}" stroke-width="3"{da}/>')
            self.text(x + 32, y + 4, label, 10, "start", "#333")
            x += 32 + 6.5 * len(label) + 18
        self.text(self.ml - P * 0.7, y + 20,
                  "Dashed = insulated wire, solder side. Solid thick = bare rail, solder side. "
                  "Ring = off-board wire soldered here.", 9, "start", "#666")

    def save(self, fname):
        self.o.append("</svg>")
        path = os.path.join(os.path.dirname(__file__), "..", "..", "docs", "img", fname)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write("\n".join(self.o))
        print("wrote", os.path.normpath(path))


LEGEND = [("GND", C["gnd"], False), ("5V", C["5v"], False), ("Vext (3.3 V)", C["vext"], False),
          ("signal", C["dq"], True)]


def board_40x60(title, subtitle):
    """40 x 60 mm: 20 x 14 holes (A-T, 01-14). Sockets C-T on rows 14 and 05; strip below is rows 01-04."""
    return Svg(20, 14, 14, 5, 20, title, subtitle)


def common_40x60(s, j2_used, j3_used):
    """Power, button and GND rail shared by the hot tub logger and the display."""
    s.heltec(j2_used, j3_used, (11.5, 9.5))
    s.rail(2, 20, 1, C["gnd"], "GND rail")
    s.wire([(20, 5), (20, 1)], C["gnd"])                                  # J3 pin 1
    # Panel USB-C: red up the right edge to J2 pin 2, black to the rail
    s.wire([(19, 2), (19.5, 2.5), (19.5, 13.5), (19, 14)], C["5v"])
    s.pad(19, 2, "USB-C|red", C["5v"], "above")
    s.wire([(17, 2), (17, 1)], C["gnd"])
    s.pad(17, 2, "USB-C|black", C["gnd"], "above")
    # Button on a 2-pin JST-XH socket (2.5 mm pitch, fits the 2.54 mm grid) so it can be mounted in the case
    s.wire([(3, 5), (3, 3)], C["btn"])                                    # J3 pin 18 (GP7)
    s.wire([(2, 3), (2, 1)], C["gnd"])
    s.jst(3, 2, 3)
    x, y = s.xy(2.5, 2.4)
    s.text(x, y, "JST-XH", 8, "middle", "#111")


def hottub():
    s = board_40x60("Hot tub logger carrier (40 x 60 mm)",
                    "Component side. 20 x 14 holes. Heltec on sockets C-T; parts in the 4-row strip below it.")
    common_40x60(s, J2_ALL, {1: "GND", 16: "GP5|DQ", 18: "GP7|btn"})
    s.rail(11, 14, 3, C["vext"], "Vext rail")
    s.wire([(18, 14), (18.5, 13.5), (18.5, 4.5), (18, 4), (14, 4), (14, 3)], C["vext"])  # J2 pin 3 (Ve)
    s.wire([(5, 5), (5, 2), (7, 2)], C["dq"])                             # J3 pin 16 (GP5)
    s.pad(5, 3, "M8 pin 4|(DQ)", C["dq"], "side")
    s.resistor_h(7, 11, 2, "R1 4.7k")
    s.dot(7, 2, C["dq"])
    s.wire([(11, 2), (11, 3)], C["vext"])
    s.dot(11, 2, C["vext"])
    s.wire([(13, 2), (13, 3)], C["vext"])
    s.pad(13, 2, "M8 pin 1|(VDD)", C["vext"], "side")
    s.wire([(15, 2), (15, 1)], C["gnd"])
    s.pad(15, 2, "M8 pin 3|(GND)", C["gnd"], "above")
    s.legend(LEGEND)
    s.save("perfboard-hottub.svg")


def display():
    s = board_40x60("Portable display carrier (40 x 60 mm)",
                    "Same carrier, no sensor parts. Only the USB-C charge socket and the button.")
    common_40x60(s, {1: "GND", 2: "5V"}, {1: "GND", 18: "GP7|btn"})
    s.legend([LEGEND[0], LEGEND[1], LEGEND[3]])
    s.save("perfboard-display.svg")


def sauna():
    # 30 x 70 mm: 24 x 10 holes (A-X, 01-10). Sockets G-X on rows 10 and 01; breakout header in column A,
    # which leaves columns B-E clear for the button's JST-XH socket.
    s = Svg(24, 10, 10, 1, 24, "Sauna logger carrier (30 x 70 mm)",
            "Component side. 24 x 10 holes. Heltec on sockets G-X; MAX31865 header in column A, breakout overhangs the A edge.",
            ml=56 + 11 * P)
    # Breakout (as photographed): 8-pin header on its right edge, RTD terminals on the left, off the board
    xa, ya = s.xy(-9.6, 10.6)
    xb, yb = s.xy(1.6, 0.4)
    s.o.append(f'<rect x="{xa}" y="{ya}" width="{xb - xa}" height="{yb - ya}" rx="5" fill="#e6dcef" '
               f'fill-opacity="0.55" stroke="#6b4a8a" stroke-width="1.5" stroke-dasharray="6 4"/>')
    s.text((xa + xb) / 2 - P, ya + 18, "MAX31865 breakout (component side up)", 11, "middle", "#4a2f66", bold=True)
    s.text((xa + xb) / 2 - P, ya + 32, "jumpers set for 3-wire, 430 ohm Rref", 9, "middle", "#4a2f66")
    s.heltec(J2_ALL, {1: "GND", 13: "GP2|SDO", 15: "GP4|CS", 16: "GP5|SDI", 17: "GP6|SCK", 18: "GP7|btn"}, (17, 6.5))
    pins = [("RDY", 9, None), ("CS", 8, "cs"), ("SDI", 7, "mosi"), ("SDO", 6, "miso"), ("CLK", 5, "sck"),
            ("3V3", 4, None), ("GND", 3, "gnd"), ("VIN", 2, "vext")]
    for lab, r, k in pins:
        x, y = s.xy(1, r)
        if k:
            s.dot(1, r, C[k])
        else:
            s.o.append(f'<circle cx="{x}" cy="{y}" r="3.6" fill="#fff" stroke="#999" stroke-width="1.4"/>')
        s.text(x - 8, y + 4, lab, 9, "end", "#4a2f66", bold=True)
    # RTD terminals on the overhang
    for r, lab in ((8, "M8 pin 1 (red)"), (6, "M8 pin 4 (red)"), (4, "M8 pin 3 (blue)")):
        s.pad(-8.5, r, lab, C["rtd"], "side")
    x, y = s.xy(-8.5, 3)
    s.text(x - 8, y, "RTD screw terminals", 9, "start", "#555", bold=True)
    # Vext: J2 pin 3 along row 09, down column B, into VIN
    s.wire([(22, 10), (22, 9), (2, 9), (2, 2), (1, 2)], C["vext"])
    # SPI
    s.wire([(8, 1), (8, 5), (1, 5)], C["sck"])
    s.wire([(9, 1), (9, 7), (1, 7)], C["mosi"])
    s.wire([(10, 1), (10, 8), (1, 8)], C["cs"])
    s.wire([(12, 1), (12, 6), (1, 6)], C["miso"])
    # GND: J3 pin 1 along row 02, through the button socket, to the breakout GND
    s.wire([(24, 1), (24, 2), (5, 2), (5, 3), (1, 3)], C["gnd"])
    # Button on a vertical 2-pin JST-XH socket in column D: clear of the breakout and the Heltec overhang
    s.wire([(7, 1), (4, 1), (4, 2)], C["btn"])                            # J3 pin 18 (GP7)
    xa, ya = s.xy(2.9, 3.95)
    xb, yb = s.xy(5.1, 1.05)
    s.o.append(f'<rect x="{xa}" y="{ya}" width="{xb - xa}" height="{yb - ya}" rx="3" fill="#f6f6f6" '
               f'fill-opacity="0.8" stroke="#444" stroke-width="1.6"/>')
    s.dot(4, 2, C["btn"])
    s.dot(4, 3, C["gnd"])
    s.text(s.xy(4, 3.6)[0], s.xy(4, 3.6)[1], "JST-XH", 8, "middle", "#111")
    # Panel USB-C at the power end
    s.wire([(23, 9), (23, 10)], C["5v"])
    s.pad(23, 9, "", C["5v"])
    s.wire([(24, 8), (24, 10)], C["gnd"])
    s.pad(24, 8, "", C["gnd"])
    x, y = s.xy(23.5, 7.4)
    s.text(x, y, "USB-C|red / black", 9, "middle", "#111")
    s.legend(LEGEND + [("RTD (probe)", C["rtd"], False)])
    s.save("perfboard-sauna.svg")


if __name__ == "__main__":
    hottub()
    sauna()
    display()
