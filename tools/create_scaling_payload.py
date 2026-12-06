"""Make the Interface Scaling loader delta from the verified release template."""
import argparse
import gzip
import hashlib
import struct
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("template", type=Path)
parser.add_argument("original_exe", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()

delta = bytearray(gzip.decompress(args.template.read_bytes()))
if delta[:8] != b"TDYMAIN1":
    raise SystemExit("Invalid loader payload")
old_size, new_size = struct.unpack_from("<QQ", delta, 8)
exe = bytearray(args.original_exe.read_bytes())
if len(exe) != old_size or hashlib.sha256(exe).digest() != delta[24:56]:
    raise SystemExit("An exact original Traktor 4.5.1 build 21 executable is required")

cursor = 124
wide = lambda text: text.encode("utf-16le")
replacements = {
    wide("TraktorNativeTokens.dll"): wide("TraktorWinUiScaling.dll"),
    wide("Dynamic tokens failed to load."): wide("Window scaling failed to load."),
    wide("Traktor test"): wide("Traktor".ljust(12, "\0")),
    b"TDYNPROBE1": b"TWSCALE001",
}
seen = dict.fromkeys(replacements, 0)
for before, after in replacements.items():
    if len(before) != len(after):
        raise SystemExit("Loader text replacement would move code")
count, = struct.unpack_from("<I", delta, 120)
for _ in range(count):
    offset, before_size, after_size = struct.unpack_from("<QII", delta, cursor)
    cursor += 16
    before = delta[cursor:cursor + before_size]
    cursor += before_size
    after = delta[cursor:cursor + after_size]
    for source, replacement in replacements.items():
        seen[source] += after.count(source)
        after = after.replace(source, replacement)
    delta[cursor:cursor + after_size] = after
    cursor += after_size
    if before_size and exe[offset:offset + before_size] != before:
        raise SystemExit("Unexpected original byte range")
    exe[offset:offset + after_size] = after
if any(count != 1 for count in seen.values()) or cursor != len(delta) or len(exe) != new_size:
    raise SystemExit("Unexpected loader layout")
delta[56:88] = hashlib.sha256(exe).digest()
delta[88:120] = bytes(32)
args.output.write_bytes(gzip.compress(delta, mtime=0))
print("Scaling-patched executable SHA-256:", delta[56:88].hex())
