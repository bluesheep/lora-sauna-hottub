# Perfboard carriers

A carrier is the board a logger's Heltec plugs into. The button, sensor cable and charging socket are wired to the carrier, so you can unplug the Heltec without desoldering anything.

| Logger | Board size | Diagram |
| --- | --- | --- |
| Sauna | 30 × 70 mm | [perfboard-sauna.svg](../../docs/img/perfboard-sauna.svg) |
| Hot tub | 40 × 60 mm | [perfboard-hottub.svg](../../docs/img/perfboard-hottub.svg) |

The [portable display's diagram](../../docs/img/perfboard-display.svg) is kept for reference. The finished display has no carrier.

## Build one

1. Print [`perfboard-layouts.pdf`](perfboard-layouts.pdf) to have beside you.
2. Follow [11 Perfboard layouts](../../docs/11-perfboard-layouts.md): do its checks first, then use its wire list and build order.
3. Before plugging in the Heltec, check with a multimeter for shorts between Ve and GND, and between 5V and GND.
4. Run the bench test for that logger: `hottub_wiring_test` or `rtd_test` ([bench tests](../../firmware/tools/README.md)).

**Reading the diagrams:** you are looking at the component side, with the Heltec's USB-C at the right. Holes are named by the letters and numbers printed on the board, so E05 is column E, row 05. Dashed lines are insulated wires on the solder side. The wire colours in the diagram show what each wire does; yours can be any colour.

## Change one

Edit the coordinates in [`make_layouts.py`](make_layouts.py), then run this from the repository's top folder:

```bash
python3 hardware/perfboard/make_layouts.py
```

It rewrites the SVG diagrams in `docs/img/`. It does not update the PDF.
