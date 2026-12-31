#!/usr/bin/env python3
"""Serves the hub's web pages on this computer with made-up data, to check the
layout without a hub. The pages come straight from hub/pages.h.

    python3 tools/hub_preview/serve.py      then open http://localhost:8080

Settings are kept in memory; Telegram buttons answer with canned replies.
"""
import json
import math
import random
import re
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

PAGES = Path(__file__).resolve().parents[2] / "hub" / "pages.h"
NOW = int(time.time())
random.seed(4)


def page(name):
    src = PAGES.read_text()
    m = re.search(name + r'\[\] = R"HTML\((.*?)\)HTML";', src, re.S)
    return m.group(1).encode()


def session(node, start, mins, start_c, ready_c, rate, cool_after=None, end_reason="off"):
    """Readings for one session: warms towards a plateau above ready_c."""
    rows, temp, mv = [], start_c, random.randint(3950, 4150)
    plateau = ready_c + (4 if node == 2 else 0.6)
    for i in range(mins):
        t = start + i * 60 + random.randint(0, 3)
        if cool_after is not None and i > cool_after:
            temp -= 0.15
        else:
            temp += (plateau - temp) * rate
        mv -= random.choice([0, 0, 0, 1])
        flags = 1 if i == mins - 1 and end_reason == "off" else 0
        if random.random() < 0.02:
            continue  # a missed frame
        rows.append([t, node, round((temp + random.uniform(-0.15, 0.15)) * 100), mv, flags])
    return rows


def build():
    rows, sessions = [], []
    for days_ago in range(28, 0, -3):  # past sessions
        start = NOW - days_ago * 86400 + random.randint(-7200, 7200)
        for node, ready, start_c, rate, mins in ((2, 80, 12, 0.035, 150), (1, 40, 36.5, 0.012, 300)):
            if random.random() < 0.3:
                continue
            r = session(node, start, mins, start_c + random.uniform(-3, 3), ready, rate)
            rows += r
            temps = [x[2] for x in r]
            ready_at = next((x[0] for x in r if x[2] >= ready * 100), 0)
            sessions.append({"node": node, "start": r[0][0], "end": r[-1][0], "readyAt": ready_at,
                             "reason": "off", "startC": temps[0] / 100, "peak": max(temps) / 100,
                             "startV": r[0][3] / 1000, "endV": r[-1][3] / 1000, "frames": len(r),
                             "missed": mins - len(r)})
    sauna = session(2, NOW - 52 * 60, 52, 14.2, 80, 0.04, end_reason="on")
    hottub = session(1, NOW - 200 * 60, 200, 37.1, 40, 0.012, end_reason="on")
    rows += sauna + hottub
    for t in range(NOW - 90 * 60, NOW, 300):  # display, on for the last 90 min
        rows.append([t, 3, None, 3920 - (NOW - t) // 600, 0])
    rows.sort()
    sessions.sort(key=lambda s: -s["start"])
    return rows, sessions, sauna, hottub


ROWS, SESSIONS, SAUNA, HOTTUB = build()
SETTINGS = {"ssid": "Home", "wifiPassSet": True, "adminPassSet": True, "botTokenSet": True,
            "tokenHint": "…x9Qk", "chatId": "123456789", "hottubC": 40, "saunaC": 80, "rearmC": 2,
            "aStart": True, "aReady": True, "aEnd": True, "aBatt": True, "setup": False}


def node(id, name, ready, rows, on=True, low=False):
    if not rows:
        return {"id": id, "name": name, "readyC": ready, "heard": False, "ago": 0, "on": False,
                "temp": None, "batt": 0, "flags": 0, "fault": 0, "hoursLeft": 0, "rssi": 0, "snr": 0,
                "since": 0, "readyAt": 0, "startC": None, "peak": None, "frames": 0, "missed": 0}
    last = rows[-1]
    temps = [r[2] for r in rows if r[2] is not None]
    ready_at = next((r[0] for r in rows if r[2] is not None and r[2] >= ready * 100), 0)
    return {"id": id, "name": name, "readyC": ready, "heard": True, "ago": NOW - last[0] + 20,
            "on": on, "temp": None if last[2] is None else last[2] / 100, "batt": last[3] / 1000,
            "flags": 8 if low else 0, "fault": 0,
            "hoursLeft": 12 - (NOW - rows[0][0]) // 3600, "rssi": random.choice([-84, -91, -77]),
            "snr": 6.5, "since": rows[0][0], "readyAt": ready_at,
            "startC": temps[0] / 100 if temps else None,
            "peak": max(temps) / 100 if temps else None, "frames": len(rows), "missed": 2,
            "predict": "ok", "eta": 1260 if id == 2 else 4000}


def status():
    disp = [r for r in ROWS if r[1] == 3]
    return {"time": NOW, "uptime": 3 * 86400 + 5000, "build": "Dec 31 2026 15:00:00",
            "wifi": {"ssid": SETTINGS["ssid"], "ip": "192.168.1.47", "rssi": -58, "setup": SETTINGS["setup"]},
            "telegram": {"set": True, "status": "Sent " + time.strftime("%H:%M", time.localtime(NOW - 300))},
            "storage": {"used": 180000, "total": 1572864}, "updateSeconds": 0,
            "nodes": [node(1, "Hot tub", SETTINGS["hottubC"], HOTTUB),
                      node(2, "Sauna", SETTINGS["saunaC"], SAUNA),
                      {**node(3, "Display", 0, disp), "readyC": 0}]}


def history(hours):
    frm = NOW - hours * 3600
    step = max(60, hours * 3600 // 1440)
    out, last = [], {}
    for r in ROWS:
        if r[0] < frm or (r[0] - last.get(r[1], 0) < step - step // 10 and not r[4] & 1):
            continue
        last[r[1]] = r[0]
        out.append(r)
    return {"now": NOW, "from": frm, "step": step, "rows": out}


class Handler(BaseHTTPRequestHandler):
    def send(self, body, kind="application/json", code=200):
        if not isinstance(body, bytes):
            body = json.dumps(body).encode()
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        url = urlparse(self.path)
        q = parse_qs(url.query)
        routes = {
            "/": lambda: self.send(page("STATUS_HTML"), "text/html"),
            "/settings": lambda: self.send(page("SETTINGS_HTML"), "text/html"),
            "/api/status": lambda: self.send(status()),
            "/api/history": lambda: self.send(history(int(q.get("hours", ["24"])[0]))),
            "/api/sessions": lambda: self.send(SESSIONS),
            "/api/settings": lambda: self.send(SETTINGS),
            "/api/scan": lambda: self.send(["Home", "Home-5G", "BT-HUB-77", "Neighbour"]),
        }
        routes.get(url.path, lambda: self.send(b"Not found", "text/plain", 404))()

    def do_POST(self):
        body = parse_qs(self.rfile.read(int(self.headers.get("Content-Length", 0))).decode())
        arg = lambda k: body.get(k, [""])[0]
        if self.path == "/api/settings":
            for k in ("ssid", "chatId"):
                SETTINGS[k] = arg(k)
            for k in ("hottubC", "saunaC", "rearmC"):
                SETTINGS[k] = float(arg(k))
            for k in ("aStart", "aReady", "aEnd", "aBatt"):
                SETTINGS[k] = arg(k) == "1"
            self.send({"ok": True, "msg": "Saved."})
        elif self.path == "/api/test":
            self.send({"ok": True, "msg": "Sent. Check Telegram."})
        elif self.path == "/api/allow-update":
            self.send({"ok": True, "msg": "Updates allowed for 10 minutes, without the password."})
        elif self.path == "/api/update":
            self.send({"ok": False, "msg": "That is not hub firmware."}, code=400)
        elif self.path == "/api/chats":
            self.send({"chats": [{"id": "123456789", "name": "Alex"}], "error": ""})
        else:
            self.send(b"Not found", "text/plain", 404)

    def log_message(self, *args):
        pass


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    print(f"Hub preview on http://localhost:{port}  (Ctrl-C to stop)")
    ThreadingHTTPServer(("", port), Handler).serve_forever()
