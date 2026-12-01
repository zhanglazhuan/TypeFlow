# 主机工具

NomadCast 的四个工具已完整迁入并适配；原摘要与 MIT 许可见本目录。
保留原有 gen_ime_registry、IME 与 UILV 测试。

| 工具 | 用途 |
|---|---|
| `LVGLImage.py` | PNG/RAW → LVGL 9 C/BIN，支持缩放、色彩格式、步幅和压缩 |
| `download_icons.py` | Google Material Symbols → PNG 和 LVGL C；默认输出 `system/uilv/imgs/<size>x<size>` |
| `c_font.py` | 调用本机 lv_font_conv 转 TTF/OTF；尺寸、范围、字符集、bpp 和路径可配置 |
| `check_firmware_size.py` | 从实际 CSV/二进制分区表取最小 OTA 槽（无 OTA 则 app 槽），默认保留 10% 空间 |
| `gen_ime_registry.py` | 发现并生成 IME 注册表，原工具保留 |
| `ime-test/`、`uilv-test/`、`system-test/` | 引擎、UI、系统组件的主机回归 |
| `tests/test_migrated_tools.py` | 迁入工具离线回归 |

```powershell
python -m venv build/tools-env
build/tools-env/Scripts/python.exe -m pip install -r tools/requirements.txt
# 字体转换还需要 Node.js 与 lv_font_conv：
npm install -g lv_font_conv
```

```powershell
python tools/LVGLImage.py assets/logo.png --cf ARGB8888 --resize 80x80 --name app_logo -o system/uilv/imgs/80x80
python tools/download_icons.py wifi timer --size 24
python tools/c_font.py path/to/CJK.ttf --sizes 16 --symbols "你好世界" -o build/font-preview
python tools/check_firmware_size.py
python tools/check_firmware_size.py --build-dir debug/t_display/build
python tools/check_firmware_size.py build/TypeFlow.bin --partitions partitions.csv --headroom 0.1
python -m unittest discover -s tools/tests -p test_migrated_tools.py -v
```

示例中的 `python` 应使用已安装依赖的环境。LVGL 调色板 I1/I2/I4/I8 和 AUTO 转换另需 PATH 中的 pngquant；
ARGB8888 等真彩路径不需要它。字体工具通过 PATH 查找 lv_font_conv，也支持 `--tool` 指定完整路径。
默认裁剪 ASCII，可用 `--ranges`、`--symbols` 或 UTF-8 `--symbols-file` 附加中文，避免无用字占满 flash。
源字体授权由使用者按字体许可处理。图片缩放使用临时目录，不在输入图旁生成或覆盖 sidecar。

新字体/图片源文件加入后执行 `idf.py reconfigure`，并在应用声明/引用所需资源。
固件尺寸工具优先使用构建生成的 partition-table.bin，返回码 0=通过、1=超限、2=输入错误；
没有照搬 NomadCast 的固定 4.5 MiB 阈值。工具不自动刷写、不修改分区表。
本次已实际验证图标下载、字体生成，并将两种生成的 C 源编译到 LVGL 9.5.0。
分区边界、缩放、透明度、命令参数和失败返回均有离线回归覆盖。
