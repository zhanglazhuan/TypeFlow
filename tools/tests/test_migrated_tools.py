"""Offline regressions for migrated host tools; never download or flash."""
import importlib.util
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1]

def load(name):
    spec = importlib.util.spec_from_file_location(name, TOOLS / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

class FirmwareTests(unittest.TestCase):
    def test_actual_partition_sizes(self):
        tool = load("check_firmware_size")
        self.assertEqual(tool.app_sizes(TOOLS.parent / "partitions.csv"), 3 * 1024**2)
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            csv = root / "partitions.csv"
            csv.write_text("factory,app,factory,0x10000,4M\nota0,app,ota_0,,2M\nota1,app,ota_1,,1M\n")
            self.assertEqual(tool.app_sizes(csv), 1024**2)
            binary = root / "firmware.bin"
            binary.write_bytes(b"\0" * (1024**2))
            self.assertEqual(tool.main([str(binary), "--partitions", str(csv)]), 1)
            self.assertEqual(tool.main([str(binary), "--partitions", str(csv), "--headroom", "0"]), 0)
            csv.write_text("nvs,data,nvs,0x9000,24K\n")
            self.assertEqual(tool.main([str(binary), "--partitions", str(csv)]), 2)

    def test_binary_partition_table(self):
        tool = load("check_firmware_size")
        with tempfile.TemporaryDirectory() as tmp:
            table = Path(tmp) / "table.bin"
            table.write_bytes(b"".join(struct.pack("<HBBII16sI", 0x50AA, 0, sub, 0x10000, size, b"app", 0)
                                      for sub, size in [(0, 0x300000), (0x10, 0x100000), (0x11, 0x180000)])
                              + b"\xff" * 32)
            self.assertEqual(tool.app_sizes(table), 0x100000)

class AssetTests(unittest.TestCase):
    def test_recursive_resize_and_c_identifier(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "images"
            source.mkdir()
            Image.new("RGBA", (3, 5), (20, 30, 40, 128)).save(source / "1 test.png")
            out = root / "output"
            subprocess.run([sys.executable, str(TOOLS / "LVGLImage.py"), str(source),
                            "--resize", "7x9", "--cf", "ARGB8888", "-o", str(out)], check=True)
            data = (out / "1 test.c").read_text()
            self.assertIn("lv_image_dsc_t img_1_test", data)
            self.assertIn(".w = 7", data)
            self.assertIn(".h = 9", data)
            self.assertEqual(sorted(p.name for p in source.iterdir()), ["1 test.png"])

    def test_font_command_arguments_and_failure(self):
        tool = load("c_font")
        with tempfile.TemporaryDirectory() as tmp:
            font = Path(tmp) / "font with-space.ttf"
            font.write_bytes(b"mock")
            with patch.object(tool.shutil, "which", return_value="font converter.cmd"), \
                 patch.object(tool.subprocess, "run") as run:
                result = tool.convert_font(font, 16, Path(tmp) / "out", symbols="中文")
                args = run.call_args.args[0]
                self.assertEqual(Path(args[0]).name, "font converter.cmd")
                self.assertTrue(Path(args[0]).is_absolute())
                self.assertIn(str(font), args)
                self.assertIn("中文", args)
                self.assertEqual(result.name, "lv_font_font_with_space_16.c")
                run.side_effect = subprocess.CalledProcessError(1, args)
                with self.assertRaises(subprocess.CalledProcessError):
                    tool.convert_font(font, 16, result.parent)

    def test_icon_alpha_is_not_squared(self):
        from PIL import Image, ImageDraw
        from io import BytesIO
        tool = load("download_icons")
        # Mock only the font renderer, preserving real resampling/compositing.
        with tempfile.TemporaryDirectory() as tmp, \
             patch.object(tool.ImageFont, "truetype", return_value=object()), \
             patch.object(tool.ImageDraw.ImageDraw, "text",
                          lambda obj, xy, text, **kwargs: obj.rectangle((8, 8, 120, 120), fill=(0, 0, 0, 128))):
            output = Path(tmp) / "icon.png"
            tool._render_icon_to_png(b"font", 0xE000, 24, output)
            with Image.open(output) as img:
                self.assertEqual(img.getpixel((12, 12))[3], 128)

if __name__ == "__main__":
    unittest.main()
