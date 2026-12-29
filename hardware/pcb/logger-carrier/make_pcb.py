#!/usr/bin/env python3
"""Logger carrier: one 60 x 40 board for the sauna logger, hot tub logger and portable display.
Writes the KiCad project from one table of parts and nets. Which parts are fitted sets the job:

  sauna    U1, R1-R5, C1-C3 (JLCPCB fits these), J1
  hot tub  R6, J6
  all      J2, J3, J4, J5, D1

Run with KiCad's own Python, because the board half needs the pcbnew module:

  /Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3 -B \\
      hardware/pcb/logger-carrier/make_pcb.py

Edit PARTS, the placement or the routing here and re-run. Do not edit the .kicad_* files and then
re-run: they are overwritten. make_fab.py runs the checks and writes the order files.

Circuit source: MAX31865 datasheet rev 3, 3-wire typical application circuit, page 24.
Pins on the Heltec's sockets: docs/02-wiring.md and docs/11-perfboard-layouts.md.
Outline, corner holes and socket positions: the 40 x 60 carrier in hardware/enclosures/parts.scad.
"""
import json
import os
import re
import subprocess
import sys
import tempfile
import uuid

SHARED = '/Applications/KiCad/KiCad.app/Contents/SharedSupport'
KICAD_CLI = '/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli'
HERE = os.path.dirname(os.path.abspath(__file__))
NAME = 'logger-carrier'
NS = uuid.UUID('6f1d9d2e-7a55-4f0e-9c1b-5a3c2b1e0d11')  # fixed, so re-runs give the same IDs


def uid(key):
    return str(uuid.uuid5(NS, key))


ROOT = uid('root')

QFN = 'Package_DFN_QFN:TQFN-20-1EP_5x5mm_P0.65mm_EP3.25x3.25mm'
R0603 = 'Resistor_SMD:R_0603_1608Metric'
R0805 = 'Resistor_SMD:R_0805_2012Metric'
C0603 = 'Capacitor_SMD:C_0603_1608Metric'
SOCK = 'Connector_PinSocket_2.54mm:PinSocket_1x18_P2.54mm_Vertical'
TB2 = 'TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-2-3.5-H_1x02_P3.50mm_Horizontal'
TB3 = 'TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-3-3.5-H_1x03_P3.50mm_Horizontal'
XH2 = 'Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical'
XH3 = 'Connector_JST:JST_XH_B3B-XH-A_1x03_P2.50mm_Vertical'
AXIAL = 'Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal'
SMA = 'Diode_SMD:D_SMA'
HOLE = 'MountingHole:MountingHole_2.2mm_M2'

# ref: library symbol, value, footprint, LCSC number, description, {pin: net}
# Written without KiCad's leading "/". The board takes its nets from the netlist, checked against this.
PARTS = {
    'U1': ('Sensor_Temperature:MAX31865xTP', 'MAX31865ATP+T', QFN, 'C118474', 'RTD to digital converter', {
        '1': 'BIAS', '2': 'BIAS', '3': 'REF_N', '4': 'REF_N', '5': 'FORCE', '6': 'FORCE', '7': 'RTD_P',
        '8': 'RTD_N', '9': 'RTD_N', '10': 'GND', '11': 'MAX_SDI', '12': 'MAX_SCK', '13': 'MAX_CS',
        '14': 'SPI_SDO', '15': 'GND', '16': 'GND', '19': 'VEXT', '20': 'VEXT', '21': 'GND'}),
    'R1': ('Device:R', '430R 0.1% 25ppm', R0805, 'C865488', 'Reference resistor, sets the PT100 scale', {'1': 'BIAS', '2': 'REF_N'}),
    'R2': ('Device:R', '1k', R0603, 'C21190', 'Series, SDI. Limits current if Vext is off', {'1': 'MAX_SDI', '2': 'GPIO5'}),
    'R3': ('Device:R', '1k', R0603, 'C21190', 'Series, SCLK. Limits current if Vext is off', {'1': 'MAX_SCK', '2': 'SPI_SCK'}),
    'R4': ('Device:R', '1k', R0603, 'C21190', 'Series, CS. Limits current if Vext is off', {'1': 'MAX_CS', '2': 'SPI_CS'}),
    'R5': ('Device:R', '10M', R0603, 'C7250', 'Broken RTD+ lead reads full scale (datasheet p.21)', {'1': 'BIAS', '2': 'RTD_P'}),
    'C1': ('Device:C', '100n', C0603, 'C14663', 'VDD bypass', {'1': 'VEXT', '2': 'GND'}),
    'C2': ('Device:C', '100n', C0603, 'C14663', 'DVDD bypass', {'1': 'VEXT', '2': 'GND'}),
    'C3': ('Device:C', '100n', C0603, 'C14663', 'RTD input filter (100 nF for a 100 ohm RTD)', {'1': 'RTD_P', '2': 'RTD_N'}),
    'D1': ('Device:D_Schottky', 'SS34', SMA, 'C8678', 'Blocks reversed or back-fed panel USB-C', {'1': '+5V', '2': '5V_IN'}),
    'J1': ('Connector_Generic:Conn_01x03', 'PT100', TB3, '', '3-way 3.5 mm screw terminal', {'1': 'FORCE', '2': 'RTD_P', '3': 'RTD_N'}),
    'J2': ('Connector_Generic:Conn_01x18', 'Heltec J2', SOCK, '', '1x18 female socket, 2.54 mm', {'1': 'GND', '2': '+5V', '3': 'VEXT', '4': 'VEXT'}),
    'J3': ('Connector_Generic:Conn_01x18', 'Heltec J3', SOCK, '', '1x18 female socket, 2.54 mm', {
        '1': 'GND', '13': 'SPI_SDO', '15': 'SPI_CS', '16': 'GPIO5', '17': 'SPI_SCK', '18': 'BUTTON'}),
    'J4': ('Connector_Generic:Conn_01x02', 'Button', XH2, '', 'JST-XH 2-way, top entry', {'1': 'GND', '2': 'BUTTON'}),
    'J5': ('Connector_Generic:Conn_01x02', 'Panel USB-C', TB2, '', '2-way 3.5 mm screw terminal', {'1': '5V_IN', '2': 'GND'}),
    'H1': ('Mechanical:MountingHole', 'M2', HOLE, '', 'Case post', {}),
    'H2': ('Mechanical:MountingHole', 'M2', HOLE, '', 'Case post', {}),
    'H3': ('Mechanical:MountingHole', 'M2', HOLE, '', 'Case post', {}),
    'H4': ('Mechanical:MountingHole', 'M2', HOLE, '', 'Case post', {}),
    'R6': ('Device:R', '4k7', AXIAL, '', 'DS18B20 pull-up to Vext. Hot tub only', {'1': 'GPIO5', '2': 'VEXT'}),
    'J6': ('Connector_Generic:Conn_01x03', 'DS18B20', XH3, '', 'JST-XH 3-way, top entry. Hot tub only', {'1': 'GPIO5', '2': 'GND', '3': 'VEXT'}),
}

# ---------------------------------------------------------------- schematic


def extract_symbol(text, name):
    """Return the top-level (symbol "name" ...) block of a .kicad_sym, as text."""
    m = re.search(r'\(symbol "%s"\s' % re.escape(name), text)
    if not m:
        raise KeyError(name)
    i, depth, in_str = m.start(), 0, False
    j = i
    while True:
        c = text[j]
        if in_str:
            if c == '\\':
                j += 1
            elif c == '"':
                in_str = False
        elif c == '"':
            in_str = True
        elif c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0:
                return text[i:j + 1]
        j += 1


def lib_text(lib):
    with open('%s/symbols/%s.kicad_sym' % (SHARED, lib)) as f:
        return f.read()


def symbol_pins(block):
    """{number: (x, y)} of each pin's connection point, in library coordinates (y up)."""
    pins = {}
    for m in re.finditer(r'\(pin \w+ \w+\s+\(at (-?[\d.]+) (-?[\d.]+) \d+\).*?\(number "([^"]+)"', block, re.S):
        pins[m.group(3)] = (float(m.group(1)), float(m.group(2)))
    return pins


class Sheet:
    def __init__(self):
        self.libs = {}
        self.syms = {}
        self.wires = []
        self.labels = []
        self.nocon = []
        self.notes = []
        self.power_n = 0
        self.flag_n = 0

    def use(self, lib_id):
        if lib_id not in self.libs:
            lib, name = lib_id.split(':')
            self.libs[lib_id] = extract_symbol(lib_text(lib), name)
        return self.libs[lib_id]

    def place(self, ref, lib_id, value, fp, lcsc, desc, x, y, rot=0, mirror=False, ref_at=None, val_at=None, hide_ref=False, just=''):
        block = self.use(lib_id)
        self.syms[ref] = dict(lib_id=lib_id, value=value, fp=fp, lcsc=lcsc, desc=desc, x=x, y=y, rot=rot, mirror=mirror,
                              pins=symbol_pins(block), ref_at=ref_at, val_at=val_at, hide_ref=hide_ref, just=just)

    def pin(self, ref, num):
        s = self.syms[ref]
        px, py = s['pins'][num]
        if s['mirror']:
            px = -px
        r = s['rot'] % 360
        if r == 90:
            px, py = -py, px
        elif r == 180:
            px, py = -px, -py
        elif r == 270:
            px, py = py, -px
        return (round(s['x'] + px, 2), round(s['y'] - py, 2))

    def wire(self, *pts):
        for a, b in zip(pts, pts[1:]):
            if a != b:
                self.wires.append((a, b))

    def label(self, name, p, rot=0, just='left bottom'):
        self.labels.append((name, p, rot, just))

    def gnd(self, p, rot=0):
        self.power_n += 1
        ref = '#PWR%03d' % self.power_n
        self.place(ref, 'power:GND', 'GND', '', '', '', p[0], p[1], rot=rot, ref_at=(p[0], p[1] + 6.35), val_at=(p[0], p[1] + 3.81), hide_ref=True)

    def flag(self, p):
        self.flag_n += 1
        ref = '#FLG%03d' % self.flag_n
        self.place(ref, 'power:PWR_FLAG', 'PWR_FLAG', '', '', '', p[0], p[1], ref_at=(p[0], p[1] - 6.35), val_at=(p[0], p[1] - 3.81), hide_ref=True)

    def note(self, text, x, y, size=1.27, bold=False):
        self.notes.append((text, x, y, size, bold))

    # -- output
    def _connection_points(self):
        pts = {}
        for ref, s in self.syms.items():
            for n in s['pins']:
                p = self.pin(ref, n)
                pts.setdefault(p, set()).add('pin:%s.%s' % (ref, n))
        return pts

    @staticmethod
    def _on(p, a, b):
        if a[0] == b[0] == p[0]:
            return min(a[1], b[1]) < p[1] < max(a[1], b[1])
        if a[1] == b[1] == p[1]:
            return min(a[0], b[0]) < p[0] < max(a[0], b[0])
        return False

    def split_wires(self):
        """Break each wire at every pin, wire end or label that lands part way along it.
        Wires that only cross, with nothing ending at the crossing, stay whole and unconnected."""
        points = set(self._connection_points())
        for a, b in self.wires:
            points.add(a)
            points.add(b)
        for _, p, _, _ in self.labels:
            points.add(p)
        out = []
        for a, b in self.wires:
            cuts = sorted([p for p in points if self._on(p, a, b)], key=lambda p: (p[0] - a[0]) ** 2 + (p[1] - a[1]) ** 2)
            prev = a
            for c in cuts + [b]:
                out.append((prev, c))
                prev = c
        self.wires = out

    def junctions(self):
        count = {}
        for a, b in self.wires:
            count[a] = count.get(a, 0) + 1
            count[b] = count.get(b, 0) + 1
        for p, names in self._connection_points().items():
            if p in count:
                count[p] += len(names) if len(names) == 1 else 1
        return sorted(p for p, n in count.items() if n >= 3)

    def write(self, path):
        self.split_wires()
        o = []
        o.append('(kicad_sch\n\t(version 20250114)\n\t(generator "eeschema")\n\t(generator_version "9.0")')
        o.append('\t(uuid "%s")\n\t(paper "A4")' % ROOT)
        o.append('\t(title_block\n\t\t(title "Logger carrier")\n\t\t(date "2026-11-09")\n\t\t(rev "A")'
                 '\n\t\t(comment 1 "Heltec WiFi LoRa 32 V3.2 carrier: sauna, hot tub and display")'
                 '\n\t\t(comment 2 "Generated by make_pcb.py: edit that, not this file")\n\t)')
        o.append('\t(lib_symbols')
        for lib_id, block in sorted(self.libs.items()):
            name = lib_id.split(':')[1]
            o.append(block.replace('(symbol "%s"' % name, '(symbol "%s"' % lib_id, 1))
        o.append('\t)')
        for p in self.junctions():
            o.append('\t(junction (at %g %g) (diameter 0) (color 0 0 0 0) (uuid "%s"))' % (p[0], p[1], uid('j%s' % (p,))))
        for p in self.nocon:
            o.append('\t(no_connect (at %g %g) (uuid "%s"))' % (p[0], p[1], uid('nc%s' % (p,))))
        for a, b in self.wires:
            o.append('\t(wire (pts (xy %g %g) (xy %g %g)) (stroke (width 0) (type default)) (uuid "%s"))' % (a[0], a[1], b[0], b[1], uid('w%s%s' % (a, b))))
        for name, p, rot, just in self.labels:
            o.append('\t(label "%s" (at %g %g %g) (effects (font (size 1.27 1.27)) (justify %s)) (uuid "%s"))' % (name, p[0], p[1], rot, just, uid('l%s%s' % (name, p))))
        for text, x, y, size, bold in self.notes:
            o.append('\t(text "%s" (exclude_from_sim no) (at %g %g 0) (effects (font (size %g %g)%s) (justify left bottom)) (uuid "%s"))' % (text.replace('"', '\\"'), x, y, size, size, ' (bold yes)' if bold else '', uid('t%s%s' % (text, x))))
        for ref, s in self.syms.items():
            ident = uid('sym:' + ref)
            mirror = ' (mirror y)' if s['mirror'] else ''
            ra = s['ref_at'] or (s['x'], s['y'] - 3)
            va = s['val_at'] or (s['x'], s['y'] + 3)
            hide = '(hide yes) ' if s['hide_ref'] else ''
            angle = 90 if s['rot'] % 180 == 90 else 0  # field angles are relative to the symbol: keeps text upright
            j = ' (justify %s)' % s['just'] if s['just'] else ''
            o.append('\t(symbol (lib_id "%s") (at %g %g %g)%s (unit 1) (exclude_from_sim no) (in_bom %s) (on_board yes) (dnp no) (uuid "%s")' % (s['lib_id'], s['x'], s['y'], s['rot'], mirror, 'no' if ref[0] in '#H' else 'yes', ident))
            o.append('\t\t(property "Reference" "%s" (at %g %g %d) %s(effects (font (size 1.27 1.27))%s))' % (ref, ra[0], ra[1], angle, hide, j))
            o.append('\t\t(property "Value" "%s" (at %g %g %d) %s(effects (font (size 1.27 1.27))%s))' % (s['value'], va[0], va[1], angle, hide, j))
            o.append('\t\t(property "Footprint" "%s" (at %g %g 0) (hide yes) (effects (font (size 1.27 1.27))))' % (s['fp'], s['x'], s['y']))
            o.append('\t\t(property "Datasheet" "" (at %g %g 0) (hide yes) (effects (font (size 1.27 1.27))))' % (s['x'], s['y']))
            o.append('\t\t(property "Description" "%s" (at %g %g 0) (hide yes) (effects (font (size 1.27 1.27))))' % (s['desc'], s['x'], s['y']))
            if s['lcsc']:
                o.append('\t\t(property "LCSC" "%s" (at %g %g 0) (hide yes) (effects (font (size 1.27 1.27))))' % (s['lcsc'], s['x'], s['y']))
            for n in s['pins']:
                o.append('\t\t(pin "%s" (uuid "%s"))' % (n, uid('pin:%s.%s' % (ref, n))))
            o.append('\t\t(instances (project "%s" (path "/%s" (reference "%s") (unit 1))))\n\t)' % (NAME, ROOT, ref))
        o.append('\t(sheet_instances (path "/" (page "1")))\n\t(embedded_fonts no)\n)')
        with open(path, 'w') as f:
            f.write('\n'.join(o) + '\n')


def build_schematic():
    s = Sheet()

    def add(ref, x, y, **kw):
        lib_id, value, fp, lcsc, desc, _ = PARTS[ref]
        s.place(ref, lib_id, value, fp, lcsc, desc, x, y, **kw)

    def vert(ref, x, y):  # text to the right of an upright R or C
        add(ref, x, y, ref_at=(x + 2.54, y - 1.27), val_at=(x + 2.54, y + 1.27), just='left')

    # Heltec sockets: pins face left, with a label or no-connect on each
    for ref, x in (('J2', 43.18), ('J3', 83.82)):
        add(ref, x, 76.2, ref_at=(x, 52.07), val_at=(x, 102.87))
        for n in range(1, 19):
            p = s.pin(ref, str(n))
            net = PARTS[ref][5].get(str(n))
            if net is None:
                s.nocon.append(p)
            elif net == 'GND':
                g = (round(p[0] - 10.16, 2), p[1])  # further out, clear of pin 2's label
                s.wire(p, g)
                s.gnd(g, rot=270)
            else:
                e = (round(p[0] - 5.08, 2), p[1])
                s.wire(p, e)
                s.label(net, e, 180, 'right bottom')

    # U1 and its analogue side (datasheet p.24, 3-wire)
    add('U1', 152.4, 78.74, ref_at=(141.0, 84.0), val_at=(141.0, 86.54), just='left')
    P = lambda n: s.pin('U1', str(n))
    nx = 172.72
    for a, b, node_y in ((1, 2, 64.77), (3, 4, 72.39), (5, 6, 80.01)):
        s.wire(P(a), (nx, P(a)[1]), (nx, P(b)[1]), P(b))
    s.wire(P(8), (nx, P(8)[1]), (nx, P(9)[1]))
    s.wire(P(9), (nx, P(9)[1]))

    vert('R1', 186.69, 68.58)
    s.wire((nx, 64.77), s.pin('R1', '1'))
    s.wire((nx, 72.39), s.pin('R1', '2'))

    vert('R5', 212.09, 73.66)
    s.wire(s.pin('R1', '1'), (212.09, 64.77), s.pin('R5', '1'))
    s.wire(s.pin('R5', '2'), (212.09, 83.82))

    vert('C3', 195.58, 87.63)
    tail = 224.79
    add('J1', 234.95, 83.82, ref_at=(234.95, 76.2), val_at=(234.95, 91.44))
    s.wire(P(7), s.pin('J1', '2'))
    s.wire((nx, 80.01), (tail, 80.01), (tail, 81.28), s.pin('J1', '1'))
    s.wire((nx, P(9)[1]), (tail, P(9)[1]), (tail, 86.36), s.pin('J1', '3'))
    s.label('BIAS', (193.04, 64.77))
    s.label('REF_N', (175.26, 72.39))
    s.label('FORCE', (176.53, 80.01))
    s.label('RTD_P', (175.26, 83.82))
    s.label('RTD_N', (176.53, 91.44))
    s.note('PT100, 3-wire', 241.3, 78.74, 1.27, True)
    s.note('1  F+    red', 241.3, 82.55)
    s.note('2  RTD+  yellow', 241.3, 85.09)
    s.note('3  RTD-  black', 241.3, 87.63)

    # Supply and bypass
    rail = 50.8
    s.wire((134.62, rail), (165.1, rail))
    s.wire(P(19), (P(19)[0], rail))
    s.wire(P(20), (P(20)[0], rail))
    for ref, x in (('C2', 139.7), ('C1', 165.1)):
        vert(ref, x, 54.61)
        s.wire((x, rail), s.pin(ref, '1'))
        s.gnd(s.pin(ref, '2'))
    s.label('VEXT', (134.62, rail), 180, 'right bottom')
    s.flag((144.78, rail))
    s.gnd(P(15))
    s.gnd(P(10))
    s.nocon.append(P(18))

    # SPI, with series resistors on the three inputs
    for ref, y in (('R2', 60.96), ('R3', 68.58), ('R4', 76.2)):
        add(ref, 121.92, y, rot=270, ref_at=(121.92, y - 2.54), val_at=(121.92, y + 2.54))
    s.wire(s.pin('R2', '1'), (132.08, 60.96), (132.08, P(11)[1]), P(11))
    s.wire(s.pin('R3', '1'), P(12))
    s.wire(s.pin('R4', '1'), (132.08, 76.2), (132.08, P(13)[1]), P(13))
    s.wire(P(14), (134.62, P(14)[1]), (134.62, 81.28), (118.11, 81.28))
    for name, y in (('MAX_SDI', 60.96), ('MAX_SCK', 68.58), ('MAX_CS', 76.2)):
        s.label(name, (125.73 + 0.0, y))
    for name, ref in (('GPIO5', 'R2'), ('SPI_SCK', 'R3'), ('SPI_CS', 'R4')):
        e = s.pin(ref, '2')
        end = (round(e[0] - 2.54, 2), e[1])
        s.wire(e, end)
        s.label(name, end, 180, 'right bottom')
    s.wire((118.11, 81.28), (115.57, 81.28))
    s.label('SPI_SDO', (115.57, 81.28), 180, 'right bottom')

    # Charging input
    add('J5', 152.4, 127.0, mirror=True, ref_at=(152.4, 123.19), val_at=(152.4, 133.35))
    add('D1', 170.18, 127.0, rot=180, ref_at=(170.18, 123.19), val_at=(170.18, 130.81))
    s.wire(s.pin('J5', '1'), s.pin('D1', '2'))
    s.label('5V_IN', (160.02, 127.0))
    s.wire(s.pin('D1', '1'), (184.15, 127.0))
    s.label('+5V', (184.15, 127.0))
    g = (162.56, 129.54)
    s.wire(s.pin('J5', '2'), g)
    s.gnd(g)
    s.flag(g)
    s.flag((180.34, 127.0))
    s.note('Panel USB-C: red to 1, black to 2', 144.78, 118.11)

    # Button
    add('J4', 152.4, 142.24, mirror=True, ref_at=(152.4, 138.43), val_at=(152.4, 148.59))
    g = (162.56, 142.24)
    s.wire(s.pin('J4', '1'), g)
    s.gnd(g)
    s.wire(s.pin('J4', '2'), (167.64, s.pin('J4', '2')[1]))
    s.label('BUTTON', (167.64, s.pin('J4', '2')[1]))

    # DS18B20 (hot tub): shares GPIO 5 with the MAX31865's SDI; only one set of parts is fitted
    add('J6', 203.2, 127.0, mirror=True, ref_at=(203.2, 120.65), val_at=(203.2, 133.35))
    e = (213.36, s.pin('J6', '1')[1])
    s.wire(s.pin('J6', '1'), e)
    s.label('GPIO5', e)
    g = (213.36, 127.0)
    s.wire(s.pin('J6', '2'), g)
    s.gnd(g, rot=90)
    e = (213.36, s.pin('J6', '3')[1])
    s.wire(s.pin('J6', '3'), e)
    s.label('VEXT', e)
    add('R6', 190.5, 142.24, ref_at=(193.04, 140.97), val_at=(193.04, 143.51), just='left')
    s.label('GPIO5', s.pin('R6', '1'))
    s.label('VEXT', s.pin('R6', '2'))
    s.note('Hot tub only: fit J6 and R6. DQ yellow, GND black, VDD red', 182.88, 116.84)

    # Mounting holes
    for i, ref in enumerate(('H1', 'H2', 'H3', 'H4')):
        x = 231.14 + i * 10.16
        add(ref, x, 127.0, ref_at=(x, 121.92), val_at=(x, 132.08))

    # Notes
    s.note('Heltec WiFi LoRa 32 V3.2 sockets', 33.02, 46.99, 1.27, True)
    s.note('J2: power. J3: signals. Pin 1 of both at the USB-C end.', 33.02, 49.53)
    y = 121.92
    for line in ('Design notes',
                 'Fixed 3-wire: no jumpers to set or cut.',
                 'R1 is Kelvin-connected: BIAS and REFIN+ only meet at its pad; so do REFIN- and ISENSOR.',
                 'R5 makes a broken RTD+ lead read full scale instead of a plausible wrong temperature.',
                 'R2-R4 limit current into U1 while Vext is off and the GPIOs are still driven.',
                 'No bulk capacitor on Vext: it would pull the 3.3 V rail down when Vext switches on.',
                 'Sauna: fit U1, R1-R5, C1-C3, J1. Hot tub: fit R6, J6. All: J2-J5, D1. Never fit both R2 and R6.'):
        s.note(line, 33.02, y, 1.27, line == 'Design notes')
        y += 3.81
    s.write(os.path.join(HERE, NAME + '.kicad_sch'))
    return s


# ---------------------------------------------------------------- board

L, W = 60.0, 40.0        # the 40 x 60 perfboard's outline
OX, OY = 100.0, 100.0    # where the board's top-left corner sits on the KiCad page
PIN1_X = 54.13           # parts.scad hx(20): both sockets' pin 1, at the USB-C end
J2_Y, J3_Y = 3.49, 26.35  # parts.scad rows 14 and 05, measured down from the top edge

# ref: x, y, rotation (degrees, counter-clockwise on screen)
PLACE = {
    'J2': (PIN1_X, J2_Y, 270), 'J3': (PIN1_X, J3_Y, 270),
    'H1': (1.9, 1.8, 0), 'H2': (58.1, 1.8, 0), 'H3': (1.9, 38.2, 0), 'H4': (58.1, 38.2, 0),
    'J1': (6.6, 34.5, 0), 'J4': (19.1, 34.5, 0), 'J6': (30.0, 34.5, 0), 'J5': (47.5, 34.5, 0),
    'R6': (27.46, 30.0, 0), 'D1': (41.5, 34.5, 0),
    'U1': (17.0, 16.5, 270),
    'R1': (17.33, 11.7, 180), 'R5': (11.0, 15.2, 270),
    'C1': (21.6, 13.6, 90), 'C2': (21.6, 17.2, 270), 'C3': (12.6, 16.925, 270),
    'R2': (15.7, 21.0, 0), 'R3': (13.3, 23.0, 270), 'R4': (18.57, 22.5, 270),
}

SIG, LEAD, F_LEAD, VEXT_W, P5_W = 0.2, 0.3, 0.25, 0.4, 0.6


def jx(n):
    """Socket pin n's x position."""
    return PIN1_X - (n - 1) * 2.54


def routes(P):
    """Top-layer tracks as (net, width, [points]). P(ref, pin) is a pad centre."""
    u = lambda n: P('U1', str(n))
    return [
        # Reference: BIAS and REFIN+ reach R1's pad on separate tracks, as do REFIN- and ISENSOR
        ('BIAS', SIG, [u(1), (18.3, 12.6), P('R1', '1')]),
        ('BIAS', SIG, [u(2), (17.65, 13.1), (18.0, 12.4), P('R1', '1')]),
        ('REF_N', SIG, [u(3), (17.0, 13.1), (16.7, 12.4), P('R1', '2')]),
        ('REF_N', SIG, [u(4), (16.35, 12.6), P('R1', '2')]),
        ('BIAS', SIG, [P('R5', '1'), (11.0, 10.5), (P('R1', '1')[0], 10.5), P('R1', '1')]),
        # F+ passes between R5's pads. F+ and RTD- are the same width and about the same length
        ('FORCE', LEAD, [u(5), (15.7, 13.2), (14.0, 13.2), (14.0, 15.2)]),
        ('FORCE', LEAD, [u(6), (14.0, 15.2), (7.4, 15.2), (7.4, 33.0), (6.6, 33.8), P('J1', '1')]),
        ('RTD_P', SIG, [u(7), (13.4, 15.85), P('C3', '1'), (11.0, 16.1), (8.2, 16.1), (8.2, 32.5), (10.1, 34.4), P('J1', '2')]),
        ('RTD_P', SIG, [P('R5', '2'), (11.0, 16.1)]),
        ('RTD_N', SIG, [u(8), (13.7, 16.5)]),
        ('RTD_N', SIG, [u(9), (13.7, 17.15)]),
        ('RTD_N', LEAD, [(13.7, 16.5), (13.7, 17.75), P('C3', '2'), (9.0, 17.75), (9.0, 32.0), (13.6, 32.0), P('J1', '3')]),
        # Ground from U1's pins into the exposed pad
        ('GND', F_LEAD, [u(10), (15.5, 17.8)]),
        ('GND', F_LEAD, [u(15), (18.3, 18.0)]),
        ('GND', F_LEAD, [u(16), (18.5, 17.8)]),
        ('GND', SIG, [u(16), (20.7, 18.0), P('C2', '2')]),
        ('GND', 0.3, [P('C2', '2'), (22.9, P('C2', '2')[1])]),
        ('GND', 0.3, [P('C1', '2'), (22.9, P('C1', '2')[1])]),
        # Vext, from J2 pins 3 and 4, down through a gap in J3 to the DS18B20 parts
        ('VEXT', VEXT_W, [P('J2', '3'), (jx(3), 6.2), (jx(4), 6.2)]),
        ('VEXT', VEXT_W, [P('J2', '4'), (jx(4), 6.2), (35.08, 6.2), (35.08, 15.5)]),
        ('VEXT', 0.3, [(35.08, 15.5), P('R6', '2'), P('J6', '3')]),
        ('VEXT', 0.3, [(35.08, 15.5), (21.6, 15.5)]),
        ('VEXT', 0.3, [P('C1', '1'), (21.6, 15.2), (21.6, 15.5), (21.6, 15.85), P('C2', '1')]),
        ('VEXT', SIG, [u(20), (21.6, 15.2)]),
        ('VEXT', SIG, [u(19), (21.6, 15.85)]),
        # SPI. SCLK passes between R2's pads, so the four lines reach J3 without crossing
        ('MAX_SDI', SIG, [u(11), (15.7, 19.6), (14.875, 20.4), P('R2', '1')]),
        ('GPIO5', SIG, [P('R2', '2'), (16.525, 24.0), (jx(16), 24.5), P('J3', '16')]),
        ('MAX_SCK', SIG, [u(12), (16.35, 19.7), (15.7, 20.35), (15.7, 21.9), (13.8, 21.9), P('R3', '1')]),
        ('SPI_SCK', SIG, [P('R3', '2'), (13.3, 24.4), (jx(17), 24.7), P('J3', '17')]),
        ('MAX_CS', SIG, [u(13), (17.0, 20.0), (18.57, 21.57), P('R4', '1')]),
        ('SPI_CS', SIG, [P('R4', '2'), P('J3', '15')]),
        ('SPI_SDO', SIG, [u(14), (17.65, 19.75), (20.0, 19.75), (jx(13), 23.4), P('J3', '13')]),
        # Button
        ('BUTTON', F_LEAD, [P('J4', '2'), (21.6, 31.0), (jx(18), 31.0), P('J3', '18')]),
        # DS18B20 data, from GPIO 5's socket pin
        ('GPIO5', SIG, [P('R6', '1'), (jx(16), 30.0), P('J3', '16')]),
        ('GPIO5', SIG, [P('R6', '1'), (27.46, 33.0), (29.0, 34.5), P('J6', '1')]),
        # Panel USB-C charge path
        ('5V_IN', 0.8, [P('J5', '1'), P('D1', '2')]),
        ('+5V', P5_W, [P('D1', '1'), (39.5, 30.5), (55.0, 30.5), (55.8, 29.7), (55.8, 6.2), (jx(2), 6.2), P('J2', '2')]),
    ]


STITCH = [(22.9, 12.775), (22.9, 18.025),
          (28.0, 10.0), (28.0, 20.0), (41.0, 10.0), (50.0, 10.0), (41.0, 15.0), (50.0, 15.0),
          (41.0, 20.0), (50.0, 20.0), (41.0, 24.0), (50.0, 24.0),
          (5.0, 10.0), (5.0, 20.0), (4.5, 28.0), (11.0, 8.0), (11.5, 20.0),
          (25.0, 33.0), (24.8, 38.5), (38.3, 38.5), (44.5, 38.5), (44.6, 32.0), (15.6, 33.0), (54.5, 33.0)]

TOP_TEXT = [  # text, x, y, size
    ('F+', 6.6, 30.2, 0.8), ('RTD+', 10.1, 30.2, 0.8), ('RTD-', 13.6, 30.2, 0.8),
    ('BTN', 20.35, 38.7, 1.0), ('DQ', 30.0, 38.7, 0.8), ('GND', 32.5, 38.7, 0.8), ('VDD', 35.0, 38.7, 0.8),
    ('+5V', 47.5, 29.3, 1.0), ('GND', 51.0, 29.3, 1.0),
    ('J2', 8.6, 3.49, 1.0), ('J3', 57.3, 26.35, 1.0), ('4k7', 31.27, 30.0, 0.9),
    ('USB-C >', 46.0, 12.5, 1.2),
]
BOTTOM_TEXT = [  # text, x, y, size; mirrored so it reads from underneath
    ('LOGGER CARRIER  REV A', 30.0, 8.5, 1.4),
    ('SAUNA: FIT J1. F+ RED, RTD+ YELLOW, RTD- BLACK', 30.0, 12.0, 0.9),
    ('HOT TUB: FIT J6, R6. DQ YELLOW, GND BLACK, VDD RED', 30.0, 14.5, 0.9),
    ('ALL: J2-J5, D1. PANEL USB-C: +5V RED, GND BLACK', 30.0, 17.0, 0.9),
    ('CHARGE FROM ONE USB-C AT A TIME', 30.0, 19.5, 0.9),
    ('JLCJLCJLCJLC', 30.0, 22.5, 1.0),
]


def schematic_nets():
    """{(ref, pin): net name}, from KiCad's own netlist of the schematic just written."""
    out = os.path.join(tempfile.mkdtemp(), 'net.net')
    subprocess.run([KICAD_CLI, 'sch', 'export', 'netlist', '--format', 'kicadsexpr', '-o', out,
                    os.path.join(HERE, NAME + '.kicad_sch')], check=True, capture_output=True)
    with open(out) as f:
        text = f.read()
    text = text[text.index('(nets'):]
    pins = {}
    for block in re.split(r'\(net\s+\(code', text)[1:]:
        name = re.search(r'\(name "([^"]*)"\)', block).group(1)
        for ref, pin in re.findall(r'\(node\s+\(ref "([^"]+)"\)\s+\(pin "([^"]+)"\)', block):
            pins[(ref, pin)] = name
    return pins


def check_against_table(pins):
    """Every pin in PARTS must be on the net the table says, in the schematic as drawn."""
    for ref, part in PARTS.items():
        for pin, net in part[5].items():
            got = pins.get((ref, pin))
            want = net if net == 'GND' else '/' + net
            if got != want:
                sys.exit('schematic mismatch at %s.%s: drawn on %s, table says %s' % (ref, pin, got, want))


def write_project(path):
    data = {
        'board': {'design_settings': {
            'defaults': {'silk_line_width': 0.15, 'silk_text_size_h': 1.0, 'silk_text_size_v': 1.0, 'silk_text_thickness': 0.15},
            'rules': {  # JLCPCB 2-layer limits, with a little margin
                'min_clearance': 0.15, 'min_track_width': 0.15, 'min_via_annular_width': 0.13, 'min_via_diameter': 0.5,
                'min_through_hole_diameter': 0.3, 'min_hole_to_hole': 0.25, 'min_hole_clearance': 0.25,
                'min_copper_edge_clearance': 0.3, 'min_silk_clearance': 0.0, 'min_text_height': 0.8, 'min_text_thickness': 0.12,
                'min_connection': 0.15, 'min_microvia_diameter': 0.2, 'min_microvia_drill': 0.1, 'solder_mask_to_copper_clearance': 0.0,
                'use_height_for_length_calcs': True},
            'rule_severities': {'lib_footprint_mismatch': 'ignore'},  # H1-H4 have their courtyards trimmed on purpose
            'track_widths': [0.0, 0.2, 0.25, 0.4, 0.6, 0.8], 'via_dimensions': [{'diameter': 0.0, 'drill': 0.0}, {'diameter': 0.6, 'drill': 0.3}],
            'diff_pair_dimensions': [], 'teardrop_options': [], 'teardrop_parameters': [], 'tuning_pattern_settings': {}, 'zones_allow_external_fillets': False,
        }},
        'net_settings': {'classes': [{'name': 'Default', 'clearance': 0.2, 'track_width': 0.25, 'via_diameter': 0.6, 'via_drill': 0.3,
                                      'microvia_diameter': 0.3, 'microvia_drill': 0.1, 'diff_pair_gap': 0.25, 'diff_pair_via_gap': 0.25,
                                      'diff_pair_width': 0.2, 'line_style': 0, 'pcb_color': 'rgba(0, 0, 0, 0.000)', 'schematic_color': 'rgba(0, 0, 0, 0.000)',
                                      'wire_width': 6, 'bus_width': 12, 'priority': 2147483647}],
                         'meta': {'version': 4}, 'net_colors': None, 'netclass_assignments': None, 'netclass_patterns': []},
        'meta': {'filename': NAME + '.kicad_pro', 'version': 3},
        'sheets': [[ROOT, 'Root']],
        'text_variables': {},
    }
    with open(path, 'w') as f:
        json.dump(data, f, indent=2)


def build_board():
    import pcbnew as pn

    mm = pn.FromMM
    v = lambda x, y: pn.VECTOR2I(mm(OX + x), mm(OY + y))
    board = pn.BOARD()
    board.SetCopperLayerCount(2)

    sch = schematic_nets()
    check_against_table(sch)
    nets = {}
    for name in sorted(set(sch.values())):
        short = name[1:] if name.startswith('/') else name
        ni = pn.NETINFO_ITEM(board, name)
        board.Add(ni)
        nets[short] = ni

    fps = {}
    for ref, (lib_id, value, fp_id, lcsc, desc, pins) in PARTS.items():
        lib, item = fp_id.split(':')
        fp = pn.FootprintLoad('%s/footprints/%s.pretty' % (SHARED, lib), item)
        if fp is None:
            sys.exit('footprint not found: ' + fp_id)
        fp.SetFPID(pn.LIB_ID(lib, item))
        fp.SetReference(ref)
        fp.SetValue(value)
        x, y, rot = PLACE[ref]
        fp.SetPosition(v(x, y))
        fp.SetOrientationDegrees(rot)
        fp.SetPath(pn.KIID_PATH('/' + uid('sym:' + ref)))
        fp.SetSheetname('Root')
        fp.SetSheetfile(NAME + '.kicad_sch')
        fp.SetField('Description', desc)
        if lcsc:
            fp.SetField('LCSC', lcsc)
        for field in fp.GetFields():
            field.SetVisible(False)  # labels are drawn in TOP_TEXT; small parts have no room for references
        if ref[0] == 'H':
            # The library courtyard is sized for a larger head. An M2 pan head is 3.8 across
            for item in fp.GraphicalItems():
                if item.GetLayer() == pn.F_CrtYd and item.GetShape() == pn.SHAPE_T_CIRCLE:
                    c = item.GetCenter()
                    item.SetEnd(pn.VECTOR2I(c.x + mm(2.0), c.y))
        board.Add(fp)
        for pad in fp.Pads():
            name = sch.get((ref, pad.GetNumber()))
            if name:
                pad.SetNet(nets[name[1:] if name.startswith('/') else name])
        fps[ref] = fp

    def P(ref, num):
        for pad in fps[ref].Pads():
            if pad.GetNumber() == num:
                p = pad.GetPosition()
                return (round(pn.ToMM(p.x) - OX, 4), round(pn.ToMM(p.y) - OY, 4))
        raise KeyError((ref, num))

    # Sockets must land exactly where the Heltec's pins are: 2.54 pitch, rows 22.86 apart
    for n in (1, 18):
        assert abs(P('J2', str(n))[0] - jx(n)) < 1e-3 and abs(P('J2', str(n))[1] - J2_Y) < 1e-3
        assert abs(P('J3', str(n))[0] - jx(n)) < 1e-3 and abs(P('J3', str(n))[1] - J3_Y) < 1e-3
    assert abs((J3_Y - J2_Y) - 22.86) < 1e-6

    for net, width, pts in routes(P):
        for a, b in zip(pts, pts[1:]):
            if a == b:
                continue
            t = pn.PCB_TRACK(board)
            t.SetStart(v(*a))
            t.SetEnd(v(*b))
            t.SetWidth(mm(width))
            t.SetLayer(pn.F_Cu)
            t.SetNet(nets[net])
            board.Add(t)

    for x, y in STITCH:
        via = pn.PCB_VIA(board)
        via.SetPosition(v(x, y))
        via.SetDrill(mm(0.3))
        via.SetWidth(mm(0.6))
        via.SetViaType(pn.VIATYPE_THROUGH)
        via.SetLayerPair(pn.F_Cu, pn.B_Cu)
        via.SetNet(nets['GND'])
        board.Add(via)

    # Outline, 1 mm corner radius
    r = 1.0
    k = r * (1 - 0.70710678)

    def edge(a, b):
        s = pn.PCB_SHAPE(board)
        s.SetShape(pn.SHAPE_T_SEGMENT)
        s.SetStart(v(*a))
        s.SetEnd(v(*b))
        s.SetLayer(pn.Edge_Cuts)
        s.SetWidth(mm(0.1))
        board.Add(s)

    def arc(a, m, b):
        s = pn.PCB_SHAPE(board)
        s.SetShape(pn.SHAPE_T_ARC)
        s.SetArcGeometry(v(*a), v(*m), v(*b))
        s.SetLayer(pn.Edge_Cuts)
        s.SetWidth(mm(0.1))
        board.Add(s)

    edge((r, 0), (L - r, 0))
    arc((L - r, 0), (L - k, k), (L, r))
    edge((L, r), (L, W - r))
    arc((L, W - r), (L - k, W - k), (L - r, W))
    edge((L - r, W), (r, W))
    arc((r, W), (k, W - k), (0, W - r))
    edge((0, W - r), (0, r))
    arc((0, r), (k, k), (r, 0))

    # Ground pour on both faces
    for layer in (pn.F_Cu, pn.B_Cu):
        z = pn.ZONE(board)
        z.SetLayer(layer)
        z.SetNet(nets['GND'])
        o = z.Outline()
        o.NewOutline()
        for x, y in ((0, 0), (L, 0), (L, W), (0, W)):
            o.Append(mm(OX + x), mm(OY + y))
        z.SetLocalClearance(mm(0.25))
        z.SetMinThickness(mm(0.25))
        z.SetThermalReliefGap(mm(0.3))
        z.SetThermalReliefSpokeWidth(mm(0.4))
        z.SetPadConnection(pn.ZONE_CONNECTION_THERMAL)
        z.SetIslandRemovalMode(pn.ISLAND_REMOVAL_MODE_ALWAYS)
        board.Add(z)

    def text(s, x, y, size, layer, mirrored=False):
        t = pn.PCB_TEXT(board)
        t.SetText(s)
        t.SetPosition(v(x, y))
        t.SetLayer(layer)
        t.SetTextSize(pn.VECTOR2I(mm(size), mm(size)))
        t.SetTextThickness(mm(0.15))
        t.SetMirrored(mirrored)
        board.Add(t)

    for s, x, y, size in TOP_TEXT:
        text(s, x, y, size, pn.F_SilkS)
    for s, x, y, size in BOTTOM_TEXT:
        text(s, x, y, size, pn.B_SilkS, True)

    # Heltec outline on the fabrication layer, for reference only
    hx0, hx1 = (jx(18) + jx(1)) / 2 - 25.1, (jx(18) + jx(1)) / 2 + 25.1
    hy0, hy1 = (J2_Y + J3_Y) / 2 - 12.75, (J2_Y + J3_Y) / 2 + 12.75
    for a, b in (((hx0, hy0), (hx1, hy0)), ((hx1, hy0), (hx1, hy1)), ((hx1, hy1), (hx0, hy1)), ((hx0, hy1), (hx0, hy0))):
        s = pn.PCB_SHAPE(board)
        s.SetShape(pn.SHAPE_T_SEGMENT)
        s.SetStart(v(*a))
        s.SetEnd(v(*b))
        s.SetLayer(pn.F_Fab)
        s.SetWidth(mm(0.1))
        board.Add(s)

    path = os.path.join(HERE, NAME + '.kicad_pcb')
    write_project(os.path.join(HERE, NAME + '.kicad_pro'))
    pn.SaveBoard(path, board, True)
    # pcbnew's ZONE_FILLER crashes without a running GUI, so kicad-cli fills the pours and saves
    subprocess.run([KICAD_CLI, 'pcb', 'drc', '--refill-zones', '--save-board', '-o', os.devnull, path],
                   check=True, capture_output=True)
    # KiCad ships no 3D model for U1's pad size; the 3.1 mm one is the same package. Picture only
    with open(path) as f:
        text = f.read()
    with open(path, 'w') as f:
        f.write(text.replace('EP3.25x3.25mm.step', 'EP3.1x3.1mm.step'))
    return path


if __name__ == '__main__':
    build_schematic()
    print('schematic written')
    if '--sch-only' not in sys.argv:
        print('board written:', build_board())
