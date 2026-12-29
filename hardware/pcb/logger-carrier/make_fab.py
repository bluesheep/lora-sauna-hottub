#!/usr/bin/env python3
"""Checks the logger carrier, then writes the JLCPCB order files and the review images to fab/.

Run after make_pcb.py, with KiCad's Python:

  /Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3 \
      hardware/pcb/logger-carrier/make_fab.py

It stops at the first failed check, so nothing is exported from a board that fails.
"""
import csv
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
from make_pcb import KICAD_CLI, NAME, PARTS  # noqa: E402

REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
FAB = os.path.join(HERE, 'fab')
SCH = os.path.join(HERE, NAME + '.kicad_sch')
PCB = os.path.join(HERE, NAME + '.kicad_pcb')


def cli(*args):
    r = subprocess.run([KICAD_CLI] + list(args), capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit('kicad-cli %s failed:\n%s\n%s' % (' '.join(args[:3]), r.stdout, r.stderr))
    return r.stdout


def erc_drc():
    os.makedirs(os.path.join(FAB, 'checks'), exist_ok=True)
    erc = os.path.join(FAB, 'checks', 'erc.json')
    cli('sch', 'erc', '--severity-all', '--format', 'json', '-o', erc, SCH)
    with open(erc) as f:
        n = sum(len(s['violations']) for s in json.load(f)['sheets'])
    if n:
        sys.exit('ERC: %d violations, see %s' % (n, erc))
    print('PASS  ERC: 0 violations')

    drc = os.path.join(FAB, 'checks', 'drc.json')
    cli('pcb', 'drc', '--severity-all', '--schematic-parity', '--refill-zones', '--format', 'json', '-o', drc, PCB)
    with open(drc) as f:
        d = json.load(f)
    counts = (len(d['violations']), len(d['unconnected_items']), len(d['schematic_parity']))
    if any(counts):
        sys.exit('DRC: %d violations, %d unconnected, %d schematic mismatches, see %s' % (counts + (drc,)))
    print('PASS  DRC: 0 violations, 0 unconnected, 0 schematic mismatches')


# TQFN pin numbers from the MAX31865 datasheet pin description (rev 3, page 8)
MAX = {'BIAS': 1, 'REFIN+': 2, 'REFIN-': 3, 'ISENSOR': 4, 'FORCE+': 5, 'FORCE2': 6, 'RTDIN+': 7, 'RTDIN-': 8, 'FORCE-': 9,
       'GND2': 10, 'SDI': 11, 'SCLK': 12, 'CS': 13, 'SDO': 14, 'DGND': 15, 'GND1': 16, 'DVDD': 19, 'VDD': 20, 'EP': 21}


def board_nets():
    path = os.path.join(FAB, 'checks', NAME + '.d356')
    cli('pcb', 'export', 'ipcd356', '-o', path, PCB)
    nets = {}
    with open(path) as f:
        for line in f:
            if line[:3] in ('317', '327'):  # through-hole and surface-mount pads
                nets[(line[20:26].strip(), line[27:31].strip())] = line[3:17].strip()
    return nets


def read(rel):
    with open(os.path.join(REPO, rel)) as f:
        return f.read()


def independent_check():
    """Compares the finished board with the firmware, the wiring doc and the datasheet.
    None of this reads the net table in make_pcb.py, so a mistake there shows up here."""
    n = board_nets()
    u = lambda name: n[('U1', str(MAX[name]))]
    problems = []

    def same(what, a, b):
        if a != b or not a:
            problems.append('%s: %s and %s differ' % (what, a, b))

    # Datasheet p.24, 3-wire connection
    same('BIAS to REFIN+', u('BIAS'), u('REFIN+'))
    same('REFIN- to ISENSOR', u('REFIN-'), u('ISENSOR'))
    same('FORCE+ to FORCE2', u('FORCE+'), u('FORCE2'))
    same('RTDIN- to FORCE-', u('RTDIN-'), u('FORCE-'))
    same('RREF top', n[('R1', '1')], u('REFIN+'))
    same('RREF bottom', n[('R1', '2')], u('REFIN-'))
    same('filter cap +', n[('C3', '1')], u('RTDIN+'))
    same('filter cap -', n[('C3', '2')], u('RTDIN-'))
    same('open-lead resistor, BIAS end', n[('R5', '1')], u('BIAS'))
    same('open-lead resistor, RTD end', n[('R5', '2')], u('RTDIN+'))
    for g in ('GND1', 'GND2', 'DGND', 'EP'):
        same(g, u(g), 'GND')
    same('VDD and DVDD', u('VDD'), u('DVDD'))
    for c in ('C1', 'C2'):
        same(c + ' supply', n[(c, '1')], u('VDD'))
        same(c + ' ground', n[(c, '2')], 'GND')

    # PT100 terminal: F+ red, RTD+ yellow, RTD- black (docs/12 as-built)
    same('terminal F+', n[('J1', '1')], u('FORCE+'))
    same('terminal RTD+', n[('J1', '2')], u('RTDIN+'))
    same('terminal RTD-', n[('J1', '3')], u('RTDIN-'))

    # Firmware pins, through docs/02-wiring.md's GPIO to header table, to the chip
    fw = read('firmware/logger/sensor_max31865.cpp')
    gpio = {m[0]: int(m[1]) for m in re.findall(r'const int PIN_(\w+) = (\d+);', fw)}
    wiring = read('docs/02-wiring.md')
    header = {}
    for sig, g, pin in re.findall(r'\| MAX31865 (CS|SCK|SDI|SDO)[^|]*\| (\d+) \| J3-(\d+) \|', wiring):
        header[sig] = (int(g), pin)
    routes = (('CS', 'CS', 'R4'), ('SCK', 'SCLK', 'R3'), ('SDI', 'SDI', 'R2'), ('SDO', 'SDO', None))
    for sig, chip, res in routes:
        g, pin = header[sig]
        if gpio[sig] != g:
            problems.append('firmware PIN_%s is GPIO %d, wiring doc says %d' % (sig, gpio[sig], g))
        if res:
            same(sig + ' resistor to chip', n[(res, '1')], u(chip))
            same(sig + ' resistor to socket', n[(res, '2')], n[('J3', pin)])
        else:
            same(sig + ' to socket', u(chip), n[('J3', pin)])

    m = re.search(r'\| Button \(other side to GND\) \| (\d+) \| J3-(\d+) \|', wiring)
    main = read('firmware/logger/main.cpp')
    if int(re.search(r'PIN_BUTTON = GPIO_NUM_(\d+)', main).group(1)) != int(m.group(1)):
        problems.append('button GPIO differs between main.cpp and the wiring doc')
    same('button socket', n[('J4', '2')], n[('J3', m.group(2))])
    same('button return', n[('J4', '1')], 'GND')

    # DS18B20 (hot tub): GPIO from sensor_ds18b20.cpp and the wiring doc, pull-up to Vext
    ds = read('firmware/logger/sensor_ds18b20.cpp')
    dq = re.search(r'\| DS18B20 DQ \| (\d+) \| J3-(\d+) \|', wiring)
    if int(re.search(r'PIN_\w+ = (\d+);', ds).group(1)) != int(dq.group(1)):
        problems.append('DS18B20 GPIO differs between the driver and the wiring doc')
    same('DS18B20 data', n[('J6', '1')], n[('J3', dq.group(2))])
    same('DS18B20 ground', n[('J6', '2')], 'GND')
    same('DS18B20 supply', n[('J6', '3')], u('VDD'))
    same('pull-up, data end', n[('R6', '1')], n[('J6', '1')])
    same('pull-up, Vext end', n[('R6', '2')], u('VDD'))

    # Power: docs/11 "Pins used"
    same('J2-1', n[('J2', '1')], 'GND')
    same('J3-1', n[('J3', '1')], 'GND')
    same('Ve pin 3 to chip', n[('J2', '3')], u('VDD'))
    same('Ve pin 4 to chip', n[('J2', '4')], u('VDD'))
    same('diode cathode to 5V pin', n[('D1', '1')], n[('J2', '2')])
    same('diode anode to terminal', n[('D1', '2')], n[('J5', '1')])
    same('terminal ground', n[('J5', '2')], 'GND')

    # Nothing on the strapping pin, or on the always-on 3V3 pins
    for pin in ('2', '3', '14'):
        # KiCad names a pin with nothing on it unconnected-(J3-Pin_n-Padn). This file keeps the last
        # 14 characters and adds #1 where two shortened names collide
        if not re.search(r'_%s-PAD%s\)(#\d+)?$' % (pin, pin), n[('J3', pin)]):
            problems.append('J3-%s should be unused, is on %s' % (pin, n[('J3', pin)]))

    if float(re.search(r'RREF = ([\d.]+)', fw).group(1)) != float(PARTS['R1'][1].split('R')[0]):
        problems.append('R1 value differs from RREF in the firmware')

    if problems:
        sys.exit('Independent check failed:\n  ' + '\n  '.join(problems))
    print('PASS  Independent check: board matches the datasheet circuit, firmware pins and wiring doc')


def gerbers():
    tmp = tempfile.mkdtemp()
    cli('pcb', 'export', 'gerbers', '--layers', 'F.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts',
        '--no-x2', '--no-netlist', '--subtract-soldermask', '-o', tmp + '/', PCB)
    cli('pcb', 'export', 'drill', '--format', 'excellon', '--excellon-units', 'mm', '--excellon-zeros-format', 'decimal',
        '--excellon-oval-format', 'alternate', '--excellon-separate-th', '-o', tmp + '/', PCB)
    zpath = os.path.join(FAB, NAME + '-gerbers.zip')
    files = sorted(glob.glob(tmp + '/*'))
    with zipfile.ZipFile(zpath, 'w', zipfile.ZIP_DEFLATED) as z:
        for f in files:
            z.write(f, os.path.basename(f))
    print('      %s (%d files)' % (os.path.relpath(zpath, REPO), len(files)))
    shutil.rmtree(tmp)


# JLCPCB stores U1 a quarter turn from KiCad's zero: at rotation 0 its preview put pin 1 at the
# bottom left (2026-11-09). Degrees added to KiCad's rotation. Always confirm in the preview.
JLC_ROTATION = {'U1': -90}


def bom_and_cpl():
    smd = {ref: p for ref, p in PARTS.items() if p[3]}
    groups = {}
    for ref, p in smd.items():
        groups.setdefault((p[1], p[2].split(':')[1], p[3]), []).append(ref)
    bom = os.path.join(FAB, NAME + '-bom.csv')
    with open(bom, 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['Comment', 'Designator', 'Footprint', 'LCSC Part #'])
        for (value, fp, lcsc), refs in sorted(groups.items(), key=lambda kv: kv[1][0]):
            w.writerow([value, ','.join(sorted(refs)), fp, lcsc])

    raw = os.path.join(tempfile.mkdtemp(), 'pos.csv')
    cli('pcb', 'export', 'pos', '--format', 'csv', '--units', 'mm', '--side', 'front', '-o', raw, PCB)
    cpl = os.path.join(FAB, NAME + '-cpl.csv')
    placed = set()
    with open(raw) as f, open(cpl, 'w', newline='') as g:
        w = csv.writer(g)
        w.writerow(['Designator', 'Val', 'Package', 'Mid X', 'Mid Y', 'Rotation', 'Layer'])
        for row in csv.DictReader(f):
            if row['Ref'] in smd:
                rot = row['Rot']
                if row['Ref'] in JLC_ROTATION:
                    rot = '%.6f' % ((float(rot) + JLC_ROTATION[row['Ref']]) % 360)
                w.writerow([row['Ref'], row['Val'], row['Package'], row['PosX'], row['PosY'], rot, 'Top'])
                placed.add(row['Ref'])
    if placed != set(smd):
        sys.exit('placement file is missing: %s' % sorted(set(smd) - placed))
    print('      %s, %s (%d parts to place)' % (os.path.relpath(bom, REPO), os.path.relpath(cpl, REPO), len(placed)))


def review_files():
    cli('sch', 'export', 'pdf', '-o', os.path.join(FAB, NAME + '-schematic.pdf'), SCH)
    cli('pcb', 'export', 'pdf', '--layers', 'F.Cu,F.SilkS,Edge.Cuts', '--mode-single', '-o', os.path.join(FAB, NAME + '-print-1to1.pdf'), PCB)
    common = ('--quality', 'high', '--background', 'opaque', '-w', '2000', '-h', '1100')
    cli('pcb', 'render', '--side', 'top', '--zoom', '1.15', *common, '-o', os.path.join(FAB, NAME + '-top.png'), PCB)
    cli('pcb', 'render', '--side', 'bottom', '--zoom', '1.15', *common, '-o', os.path.join(FAB, NAME + '-bottom.png'), PCB)
    cli('pcb', 'render', '--rotate', '-35,0,-30', '--perspective', '--zoom', '0.95', *common, '-o', os.path.join(FAB, NAME + '-iso.png'), PCB)
    print('      schematic PDF, 1:1 print PDF, three renders')


if __name__ == '__main__':
    os.makedirs(FAB, exist_ok=True)
    erc_drc()
    independent_check()
    gerbers()
    bom_and_cpl()
    review_files()
    print('Done: ' + os.path.relpath(FAB, REPO))
