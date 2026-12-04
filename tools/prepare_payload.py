"""Bind the version-specific executable patch to the DLL built on this machine."""
import argparse
import gzip
import hashlib
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("template", type=Path)
parser.add_argument("dll", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
data = bytearray(gzip.decompress(args.template.read_bytes()))
if data[:8] != b"TDYMAIN1" or len(data) < 124:
    raise SystemExit("Unrecognized executable patch payload")
data[88:120] = hashlib.sha256(args.dll.read_bytes()).digest()
args.output.write_bytes(gzip.compress(data, mtime=0))
print("Prepared payload for DLL SHA-256:", data[88:120].hex())
