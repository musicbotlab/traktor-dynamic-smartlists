"""Extend the existing native form using its own serialized controls."""
from pathlib import Path
import re
import struct

src = Path(__file__).resolve().parents[1] / "src"
data = bytes(map(int, re.search(r"\{(.*)\}", (src / "advanced_native_form.h").read_text()).group(1).split(",")))
u = lambda n: struct.pack("<I", n)
def start(ident, name):
    return data.index(u(1) + u(ident) + u(len(name)) + name.encode())

def control(ident, name):
    positions = []
    for kind in ("Label", "TextEdit", "Switch", "ButtonMenu"):
        pattern = re.escape(u(1)) + b"...." + re.escape(u(len(kind)) + kind.encode())
        positions += [m.start() for m in re.finditer(pattern, data, re.S)]
    a = start(ident, name)
    b = min((p for p in positions if p > a), default=len(data))
    return data[a:b]

label = control(1, "Label")
entry = control(100, "TextEdit")
switch = control(202, "Switch")
buttons = {i: control(i, "Switch") for i in (12, 10, 11)}
menu_text = re.search(r"masterControl2\[\]=\{([^}]+)\}", (src / "smartlist_master_controls.h").read_text()).group(1)
menu = bytes(map(int, menu_text.split(",")))

def record(template, ident, rect, before=None, after=None):
    b = bytearray(template)
    struct.pack_into("<I", b, 4, ident)
    p = 8
    for _ in range(2):
        n = struct.unpack_from("<I", b, p)[0]
        p += 4 + n
    assert struct.unpack_from("<I", b, p)[0] == 7
    struct.pack_into("<4i", b, p + 4, *rect)
    if before is not None:
        old = u(len(before)) + before.encode()
        assert old in b
        b = b.replace(old, u(len(after)) + after.encode())
    return b

heading = "Match all entered fields. Blank fields are ignored."
rows = [record(label, 1, (20, 16, 600, 36))]
for i, name in enumerate(["Artist", "Title", "BPM", "Key", "Mix", "Genre", "Label"]):
    y = 48 + i * 40
    rows.append(record(label, 400+i, (20, y+6, 95, y+26), heading, name))
    rows.append(record(entry, 100+i, (100, y, 450, y+32)))
    if i in (0, 2, 3, 5, 6):
        rows.append(record(switch, 200+i, (466, y+6, 600, y+26)))
    if i in (2, 3):
        rows.append(record(menu, 500+i, (100, y+8, 450, y+24)))
rows.append(record(label, 300, (20, 336, 600, 360), heading, ""))
for ident in (12, 10, 11):
    rows.append(buttons[ident])
header = bytearray(data[:start(1, "Label")])
struct.pack_into("<I", header, len(header)-4, len(rows))
out = header + b"".join(rows)
(src / "advanced_native_form.h").write_text("static const unsigned char nativeFormData[]={" + ",".join(map(str, out)) + "};\n")
print(f"Generated {len(rows)} native controls, {len(out)} bytes")
