#!/usr/bin/env python3
"""Convert TTF/OTF to LVGL 9 font C files using an installed lv_font_conv."""
import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def convert_font(font_path, size, output_dir, ranges="0x20-0x7F", *, bpp=4,
                 symbols="", tool="lv_font_conv"):
    font_path, output_dir = Path(font_path), Path(output_dir)
    if not font_path.is_file():
        raise FileNotFoundError(font_path)
    executable = shutil.which(str(tool))
    if not executable:
        raise FileNotFoundError(f"{tool} not found; install lv_font_conv with npm first")
    # cmd.exe does not interpret mixed forward-slash relative .cmd paths.
    executable = str(Path(executable).resolve())
    output_dir.mkdir(parents=True, exist_ok=True)
    stem = re.sub(r"[^A-Za-z0-9_]", "_", font_path.stem)
    name = f"lv_font_{stem}_{size}"
    output_file = output_dir / f"{name}.c"
    cmd = [executable, "--font", str(font_path), "-r", ranges,
           "--size", str(size), "-o", str(output_file), "--format", "lvgl",
           "--bpp", str(bpp), "--lv-font-name", name, "--lv-include", "lvgl.h"]
    if symbols:
        cmd.extend(["--symbols", symbols])
    subprocess.run(cmd, check=True)
    print(output_file)
    return output_file

def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("font", type=Path)
    parser.add_argument("--sizes", nargs="+", type=int, default=[16])
    parser.add_argument("-o", "--output", type=Path, default=ROOT / "system/uilv/fonts")
    parser.add_argument("--ranges", default="0x20-0x7F")
    parser.add_argument("--symbols", default="")
    parser.add_argument("--symbols-file", type=Path)
    parser.add_argument("--bpp", type=int, choices=[1, 2, 3, 4, 8], default=4)
    parser.add_argument("--tool", default="lv_font_conv")
    args = parser.parse_args(argv)
    if any(size <= 0 or size > 512 for size in args.sizes):
        parser.error("font sizes must be 1..512")
    try:
        symbols = args.symbols
        if args.symbols_file:
            symbols += args.symbols_file.read_text(encoding="utf-8")
        symbols = "".join(dict.fromkeys(symbols.replace("\n", "").replace("\r", "")))
        for size in args.sizes:
            convert_font(args.font, size, args.output, args.ranges,
                         bpp=args.bpp, symbols=symbols, tool=args.tool)
        return 0
    except (OSError, subprocess.CalledProcessError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    raise SystemExit(main())
