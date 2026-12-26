#!/usr/bin/env python3
"""Lets the wall display show sensors that use a LoRaWAN gateway.

Such sensors do not talk to the home receiver, so the display cannot ask it for them. This small
server runs on a computer at home. The network server (The Things Stack or ChirpStack 4) sends it
every report as a webhook, and the display asks it for GET /api/sensors, as it would ask the receiver.

    BRIDGE_SECRET=long-random-text python3 bridge.py --port 8080

Needs Python 3.8 or later and nothing else. It keeps the last reports in memory and in one file.
"""
import argparse
import hmac
import json
import math
import os
import re
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

LINK_FILE = Path(__file__).resolve().parent.parent / "firmware" / "wall_display" / "sensor_link.h"
MOST_SENSORS = 64
LARGEST_REPORT = 100_000


def read_kinds(text):
    """The names, labels and units, from the table that all sensors share."""
    row = re.compile(r'\{(\d+), "(\w*)", "(\w*)", "([^"]*)", "([^"]*)", (\d+), (true|false), (true|false)\}')
    kinds = {}
    for code, name, suffix, label, unit, _, _, alarm in row.findall(text):
        kinds[(name, suffix)] = {"code": int(code), "label": label, "unit": unit, "alarm": alarm == "true"}
    return kinds


def find_kind(kinds, name):
    """temperature_c, and also temperature_2_c for the second one"""
    for (base, suffix), kind in kinds.items():
        if name.startswith(base) and re.fullmatch(re.escape(base) + r"(_\d+)?" + re.escape(suffix), name):
            return kind
    return None


def understand(body):
    """Returns (device, name, readings) from a webhook of The Things Stack or ChirpStack, or None."""
    if "uplink_message" in body:  # The Things Stack
        ids = body.get("end_device_ids") or {}
        return ids.get("dev_eui") or ids.get("device_id"), ids.get("device_id"), body["uplink_message"].get("decoded_payload")
    if "deviceInfo" in body and "object" in body:  # ChirpStack 4, event "up"
        info = body["deviceInfo"]
        return info.get("devEui"), info.get("deviceName"), body["object"]
    return None


class Reports:
    def __init__(self, kinds, silent_minutes, file=None):
        self.kinds, self.silent_s, self.file = kinds, silent_minutes * 60, file
        self.lock = threading.Lock()
        self.devices = {}
        if file and file.exists():
            self.devices = json.loads(file.read_text())

    def take(self, body, now):
        found = understand(body)
        if not found or not found[0] or not isinstance(found[2], dict):
            return False
        device, name, readings = found
        with self.lock:
            if device not in self.devices and len(self.devices) >= MOST_SENSORS:
                return False
            self.devices[device] = {"name": str(name or device), "at": now, "readings": readings}
            if self.file:
                fresh = self.file.with_suffix(".new")
                fresh.write_text(json.dumps(self.devices))
                fresh.replace(self.file)
        return True

    def answer(self, now):
        """The same shape as the receiver's /api/sensors, with what the display reads from it."""
        sensors = []
        with self.lock:
            for number, device in enumerate(self.devices.values(), 1):
                values, alarm = [], None
                for name, value in device["readings"].items():
                    kind = find_kind(self.kinds, name)
                    if not kind or not isinstance(value, (bool, int, float)) or not math.isfinite(value):
                        continue
                    values.append({"code": kind["code"], "name": name, "label": kind["label"], "unit": kind["unit"], "value": value})
                    if kind["alarm"] and value and not alarm:
                        alarm = kind["label"]
                age = max(0, int(now - device["at"]))
                sensors.append({
                    "id": number, "product": 0, "mainCode": values[0]["code"] if values else 0, "heard": True,
                    "stale": age > self.silent_s, "low": False, "high": False, "ageS": age,
                    "batteryLow": bool(device["readings"].get("battery_low")), "name": device["name"],
                    "warnBelow": None, "warnAbove": None, "alarm": alarm, "values": values,
                })
        return {"sensors": sensors}


def make_server(address, port, reports, secret):
    class Handler(BaseHTTPRequestHandler):
        timeout = 20

        def reply(self, code, body, kind="text/plain"):
            data = body.encode()
            self.send_response(code)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def do_GET(self):
            if self.path != "/api/sensors":
                return self.reply(404, "Only /api/sensors")
            self.reply(200, json.dumps(reports.answer(time.time())), "application/json")

        def do_POST(self):
            if not self.path.startswith("/uplink"):
                return self.reply(404, "Only /uplink")
            if not hmac.compare_digest(self.headers.get("X-Bridge-Secret", "").encode(), secret.encode()):
                return self.reply(403, "Wrong secret")
            try:
                size = int(self.headers.get("Content-Length", ""))
                if not 0 < size <= LARGEST_REPORT:
                    raise ValueError
                body = json.loads(self.rfile.read(size))
            except ValueError:
                return self.reply(400, "Not a report")
            # Other events, such as joins, are fine too: they only have no readings.
            taken = isinstance(body, dict) and reports.take(body, time.time())
            self.reply(200, "Taken" if taken else "No readings in it")

        def log_message(self, *args):
            pass

    return ThreadingHTTPServer((address, port), Handler)


def main():
    options = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    options.add_argument("--port", type=int, default=8080)
    options.add_argument("--silent-minutes", type=int, default=180, help="a sensor counts as silent after this time")
    options.add_argument("--file", type=Path, default=Path("bridge_reports.json"), help="where the last reports are kept")
    chosen = options.parse_args()
    secret = os.environ.get("BRIDGE_SECRET", "")
    if len(secret) < 16:
        sys.exit("Set BRIDGE_SECRET to a random text of at least 16 letters.")
    reports = Reports(read_kinds(LINK_FILE.read_text()), chosen.silent_minutes, chosen.file)
    print(f"Listening on port {chosen.port}")
    make_server("0.0.0.0", chosen.port, reports, secret).serve_forever()


if __name__ == "__main__":
    main()
