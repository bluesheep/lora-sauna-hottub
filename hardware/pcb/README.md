# Printed circuit boards

Factory-made carrier boards that would replace the hand-wired perfboard in the loggers.

> **Not tested.** Neither board has been ordered or built. They pass KiCad's checks and an independent check of the wiring, but nobody has powered one up. For something known to work, build the [perfboard carriers](../perfboard/README.md).

| Folder | Board | Status |
| --- | --- | --- |
| [`logger-carrier/`](logger-carrier/) | 60 × 40 mm, for either logger. The parts you fit decide which | Current design. [Design record](../../docs/15-logger-carrier-pcb.md) |
| [`sauna-carrier/`](sauna-carrier/) | 70 × 30 mm, sauna only | Superseded; kept for its circuit notes. [Design record](../../docs/14-sauna-carrier-pcb.md) |

The current board does not fit the printed logger cases yet. They need redrawing for it.

## What is in each folder

| File | What it is |
| --- | --- |
| `make_pcb.py` | The real source. It writes the KiCad project |
| `make_fab.py` | Runs every check, then writes the `fab` folder |
| `.kicad_sch`, `.kicad_pcb`, `.kicad_pro` | The schematic, board and project, to open in KiCad |
| `fab/*-schematic.pdf` | The schematic, if you don't have KiCad |
| `fab/*-gerbers.zip`, `*-bom.csv`, `*-cpl.csv` | The files a board maker needs: the board, the parts list and the part positions |
| `fab/*-print-1to1.pdf` | Print at 100% to check that your parts fit |

## If you want to order one

Read these parts of [15 Logger carrier PCB](../../docs/15-logger-carrier-pcb.md) first: [What to fit](../../docs/15-logger-carrier-pcb.md#what-to-fit), [Ordering](../../docs/15-logger-carrier-pcb.md#ordering) and [First-board tests](../../docs/15-logger-carrier-pcb.md#first-board-tests). You would be the first to build it, so order the minimum number. If you do, please open an issue to say how it went.

## Change one

Edit `make_pcb.py`, then run both scripts with KiCad's own Python. On a Mac, from the repository's top folder:

```
K=/Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3
$K -B hardware/pcb/logger-carrier/make_pcb.py
$K -B hardware/pcb/logger-carrier/make_fab.py
```

On Windows or Linux, change the KiCad paths near the top of `make_pcb.py` first. Changes you save in KiCad itself are lost when the script next runs.
