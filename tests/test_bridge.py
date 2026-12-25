"""Starts the bridge on this computer, sends it reports and reads what the display would get."""
import json
import re
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "gateway"))
import bridge

SECRET = "only for this test"
text = bridge.LINK_FILE.read_text()
kinds = bridge.read_kinds(text)
assert len(kinds) == len(re.findall(r"^    \{\d+, .*(?:true|false)\},$", text, re.M)) == 86, len(kinds)
assert bridge.find_kind(kinds, "temperature_2_c")["code"] == 4
assert bridge.find_kind(kinds, "freezer_temperature_c")["code"] == 34
assert bridge.find_kind(kinds, "pm2_5")["code"] == 20
assert bridge.find_kind(kinds, "gas_leak")["alarm"]
assert bridge.find_kind(kinds, "battery_mv") is None

with tempfile.TemporaryDirectory() as folder:
    file = Path(folder) / "reports.json"
    reports = bridge.Reports(kinds, 180, file)
    server = bridge.make_server("127.0.0.1", 0, reports, SECRET)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_address[1]}"

    def post(body, secret=SECRET):
        request = urllib.request.Request(base + "/uplink", data=body, headers={"X-Bridge-Secret": secret})
        try:
            with urllib.request.urlopen(request, timeout=5) as r:
                return r.status, r.read().decode()
        except urllib.error.HTTPError as e:
            return e.code, e.read().decode()

    things = {"end_device_ids": {"device_id": "roof-tank", "dev_eui": "02AA"},
              "uplink_message": {"decoded_payload": {"level_percent": 72.4, "volume_litres": 724, "battery_mv": 3900, "flow_lpm": float("nan"), "battery_low": False}}}
    chirp = {"deviceInfo": {"devEui": "02bb", "deviceName": "Sink"}, "object": {"leak": True, "battery_low": True}}
    assert post(json.dumps(things).encode(), "wrong")[0] == 403
    assert post(b"nonsense")[0] == 400
    assert post(b"{}") == (200, "No readings in it")
    assert post(json.dumps(things).encode()) == (200, "Taken")
    assert post(json.dumps(chirp).encode()) == (200, "Taken")
    with urllib.request.urlopen(base + "/api/sensors", timeout=5) as r:
        tank, sink = json.load(r)["sensors"]
    assert tank["name"] == "roof-tank" and tank["mainCode"] == 2 and tank["values"][0]["value"] == 72.4 and len(tank["values"]) == 2
    assert not tank["stale"] and tank["alarm"] is None and not tank["batteryLow"]
    assert sink["alarm"] == "Leak" and sink["batteryLow"]
    # Kept through a restart, and silent after three hours
    late = bridge.Reports(kinds, 180, file).answer(time.time() + 4 * 3600)["sensors"]
    assert len(late) == 2 and late[0]["stale"]
    server.shutdown()
print("The bridge's tests passed.")
