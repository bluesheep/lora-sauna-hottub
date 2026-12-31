# Bench tests and previews

Small programs that test one thing at a time, so that when something is wrong you know which part it is. None are part of the finished units.

## Tests that run on a board

Upload and watch any of these from the `firmware` folder, putting its name after `-e`:

```bash
pio run -e rtd_test -t upload
```

```bash
pio device monitor
```

| Name | Use it to | Needs | Good result |
| --- | --- | --- | --- |
| `oled_hello` | Check a new board's screen | A board | A greeting, the battery voltage and the time since start |
| `battery_sense_test` | Find out whether your board needs `HELTEC_V32` | A board with a LiPo | One of the two readings is 3.0 to 4.3 V |
| `lora_tx` | Pretend to be the hot tub logger, sending every 5 s | A board with its antenna | The screen says "sent" |
| `lora_rx` | Show every message received, with its signal strength | A board with its antenna | A new message every 5 s when `lora_tx` is running |
| `rtd_test` | Check the sauna's PT100 and MAX31865 | The sauna wiring | About 108 Ω at 20 °C, and fault 0 |
| `hottub_wiring_test` | Check the hot tub carrier for shorts, wrong pins and the pull-up. It never transmits | The hot tub carrier; a probe is optional | `RESULT PASS`, then `PASS button` when you press it |

`lora_tx` and `lora_rx` together make a range test: leave one sending, and walk away with the other. Hold PRG for about 1.5 s to put either to sleep; press it again to wake it.

Put the real firmware back on the board when you finish.

## Previews that run on your computer

These let you change a screen or a web page without uploading it each time. Run them from the `firmware` folder.

**Hub web pages**, with made-up data. Needs only Python 3. Then open http://localhost:8080.

```bash
python3 tools/hub_preview/serve.py
```

**Portable display screen**, drawn by the firmware's own code into `docs/img/display-screen.png`. Needs a C++ compiler and Pillow (`pip install pillow`). Build the display once first, to download the screen library:

```bash
pio run -e display
```

```bash
python3 tools/screen_preview/make_previews.py
```

## Checks that run on your computer

These test the hub's calculations. Each needs only a C++ compiler and ends with "all passed". Run them from the `firmware` folder.

**Ready prediction:**

```bash
c++ -std=c++17 -o /tmp/predict_test tools/predict_test/test.cpp hub/predict.cpp && /tmp/predict_test
```

**Carrying a session across a hub restart:**

```bash
c++ -std=c++17 -o /tmp/resume_test tools/resume_test/test.cpp hub/resume.cpp && /tmp/resume_test
```
