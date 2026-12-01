#!/usr/bin/env python3
"""Check firmware against the actual smallest OTA slot (factory if no OTA)."""
import argparse
import csv
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def parse_size(value):
    value = value.strip()
    factor = {"K": 1024, "M": 1024 * 1024}.get(value[-1:].upper(), 1)
    return int(value[:-1] if factor != 1 else value, 0) * factor

def app_sizes(path):
    entries = []
    if path.suffix.lower() == ".bin":
        blob = path.read_bytes()
        for pos in range(0, len(blob) - 31, 32):
            magic, kind, subtype, offset, size = struct.unpack_from("<HBBII", blob, pos)
            if magic != 0x50AA:
                break  # MD5 marker or padding
            if kind == 0:
                entries.append((0x10 <= subtype <= 0x1F, size))
    else:
        for row in csv.reader(line for line in path.read_text(encoding="utf-8-sig").splitlines()
                              if line.strip() and not line.lstrip().startswith("#")):
            if len(row) < 5:
                raise ValueError("partition row requires name,type,subtype,offset,size")
            kind, subtype = row[1].strip(), row[2].strip()
            if kind not in ("app", "0", "0x00"):
                continue
            is_ota = subtype.startswith("ota_")
            if not is_ota and subtype not in ("factory", "test"):
                is_ota = 0x10 <= int(subtype, 0) <= 0x1F
            entries.append((is_ota, parse_size(row[4])))
    sizes = [size for ota, size in entries if ota] or [size for _, size in entries]
    if not sizes or min(sizes) <= 0:
        raise ValueError("partition table contains no valid application slot")
    return min(sizes)

def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", nargs="?", type=Path)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    parser.add_argument("--partitions", type=Path, help="CSV or generated partition-table.bin")
    parser.add_argument("--headroom", type=float, default=0.10, help="Reserved fraction, default 0.10")
    args = parser.parse_args(argv)
    if not 0 <= args.headroom < 1:
        parser.error("--headroom must be in [0,1)")
    try:
        build = args.binary.resolve().parent if args.binary else args.build_dir.resolve()
        binary = args.binary
        if binary is None:
            desc_file = build / "project_description.json"
            desc = json.loads(desc_file.read_text()) if desc_file.exists() else {}
            binary = build / desc.get("app_bin", "TypeFlow.bin")
        partitions = args.partitions or build / "partition_table" / "partition-table.bin"
        if not partitions.exists() and args.partitions is None and build == (ROOT / "build").resolve():
            partitions = ROOT / "partitions.csv"
        slot = app_sizes(partitions)
        limit = int(slot * (1 - args.headroom))
        size = binary.stat().st_size
        print(f"{binary}: {size} bytes; slot {slot}; limit {limit}; free {slot-size}")
        if size > limit:
            print("ERROR: firmware exceeds reserved partition headroom", file=sys.stderr)
            return 1
        return 0
    except (OSError, ValueError, KeyError, struct.error) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())
