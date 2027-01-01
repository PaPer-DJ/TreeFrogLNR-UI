#!/usr/bin/env python3
import json
import re
from pathlib import Path

required = {
    "remap.press", "remap.saved", "remap.save_failed", "remap.skip",
    "button.up", "button.down", "button.left", "button.right",
}

for path in sorted((Path(__file__).parents[1] / "lang/builtin").glob("*.json")):
    data = json.loads(path.read_text())
    missing = required - data.keys()
    assert not missing, f"{path.name}: missing {sorted(missing)}"
    assert data["remap.press"].count("%s") == 1, path.name
    assert data["remap.press"].count("%d") == 2, path.name

def unique(pairs):
    table = dict(pairs)
    assert len(table) == len(pairs), "Duplicate translation"
    return table

def pack(name):
    path = Path(__file__).parents[1] / "lang/builtin" / (name + ".json")
    raw = path.read_bytes()
    data = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=unique)
    # Keep both files within the real handheld parser's fixed memory limits.
    assert 0 < len(raw) < 32767 and 0 < len(data) <= 320
    for k, v in data.items():
        assert 0 < len(k.encode()) < 80 and isinstance(v, str) and v.strip(), k
    return data

english = pack("en_US")
spanish = pack("es_ES")
assert english.keys() <= spanish.keys(), sorted(english.keys() - spanish.keys())
assert "legend.select" in spanish   # compatibility with earlier LNR menus
assert spanish["_default.font_name"] == "TreeFrogUnicode.ttf"  # fallback only
fmt = re.compile(r"%(?:%|[-+ #0]*[0-9]*(?:\.[0-9]+)?[hljztL]*[diuoxXfFeEgGaAcspn])")
for key, value in english.items():
    assert fmt.findall(value) == fmt.findall(spanish[key]), key
    if key.startswith("pico."):
        if key not in {"pico.control.start", "pico.control.select"}:
            assert spanish[key] != english[key], key
print(f"es_ES: all {len(english)} source keys covered, {len(spanish)} entries")
