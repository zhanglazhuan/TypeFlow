# t_display：ESP32-P4 + HD69001C40 / LVGL Hello World

独立 ESP-IDF **v5.5.3** 工程，不参与根目录 ESP32-S3 主工程的构建。
使用 IDF 自带的 MIPI DSI DBI/DPI API，默认运行 **LVGL 9.5.0 Hello World**。
LVGL 版本由公共 `system/uilv/idf_component.yml` 固定，首次构建会由组件管理器下载；无触摸依赖。

## 共用显示代码

已将实屏验证通过的显示代码提取到公共组件，测试工程不再复制面板驱动：

| 位置 | 职责 |
|---|---|
| `drivers/jd9365/` | HD69001C40 供应商寄存器表、RGB888、Sleep Out / Display On 命令及延时 |
| `boards/esp32p4/typeflow_hd69001.h` | RESET/STBYB/BLPWM 引脚、DSI 时序及 PWM 参数 |
| `system/controller/display_control.c` | P4 的 GPIO、DPHY 电源、DSI/DBI/DPI、复位、背光 PWM 和资源持有 |
| `system/controller/display_control_common.c` | 绘图参数检查、帧缓冲访问 |
| `system/controller/display_control_st7789.c` | 原 S3/ST7789 实现，由 controller 的 CMake 按目标选择 |
| `debug/t_display/main/` | LVGL Hello World、彩色测试模式及测试参数 |
| `system/uilv/` | 完整迁入的 NomadCast UI 库、LVGL 显示初始化和 UI 任务分发 |

`t_display` 的 `EXTRA_COMPONENT_DIRS` 注册 `drivers/jd9365` 与 `system/controller`，
上层只依赖 `controller`，通过 `display_control_init()`、`display_control_get_info()`、
`display_control_draw_bitmap()` 和背光接口使用显示屏。绘图尺寸与同步方式均来自公共接口。
GPIO36/38/40、600×1424 RGB888、双通道、初始化命令和延时沿用原来已验证的配置。
LVGL 演示仍留在测试工程，初始化、刷新和事件循环统一调用公共 `uilv`。

## 接线

对应 `design/SCH_Schematic3_2026-11-22.pdf`，控制脚从转接板 H1 接入：

| ESP32-P4 | 转接板 H1 | 转接板网络 | 功能 |
|---|---|---|---|
| GPIO36 | 1 | RESET_GPIO | 屏复位，低有效 |
| GPIO38 | 2 | STBYB_GPIO | 待机控制，测试按低电平待机、高电平运行 |
| GPIO40 | 3 | BL_EN | SY7200A EN/PWM，高有效，20 kHz PWM |
| GND | 4 | GND | 共地 |

P4 的专用 **MIPI DSI** 接口接转接板 U3，数据线不可用普通 GPIO 替代，也不要接到 CSI 摄像头接口。
U3：1/2 为 3.3 V；3/6/9/12/15 为 GND；4 为 STBYB_GPIO，5 为 RESET_GPIO；
7/8 为 D0 P/N，10/11 为 CLK P/N，13/14 为 D1 P/N。
U3 的 RESET/STBYB 与 H1 对应脚是同一网络，主板 FPC 上若已有控制信号，需避免与外接 GPIO 同时驱动。

转接板用 3.3 V 供电，XC6206 产生屏幕所需 2.8 V，RS0102 转换 RESET/STBYB 的电平，
SY7200 升压驱动背光；GPIO40 只接 EN/PWM，不接 LEDA/LEDK。

**40Pin 接口方向需要核对。** 原理图 FPC1 的编号与屏幕规格书呈 `屏端 pin = 41 - FPC1 pin` 的关系：

| 信号 | 原理图 FPC1 pin | 屏规格书 pin |
|---|---|---|
| LEDA（所接其中一脚） | 37 | 4 |
| LEDK（所接其中一脚） | 34 | 7 |
| RESET | 20 | 21 |
| VDD 2.8 V | 19 | 22 |
| STBYB | 18 | 23 |
| D0 P/N | 15/14 | 26/27 |
| D1 P/N | 12/11 | 29/30 |
| CLK P/N | 9/8 | 32/33 |

用 FPC 的实际接触面、连接器脚号和通断测量确认这个反序关系，不能只按排线外观判断。
原理图没有接屏的 D2/D3，因此主机和屏端都使用 **2 data lanes**。

## 主控板假设

- 本机 IDF 5.5.3 默认构建面向 **P4 rev 3.1～3.99**。rev 0/1 和 rev 3 的固件不能通用。
  若是 rev 0/1，在 menuconfig → Component config → Hardware Settings → Chip revision
  中启用 `ESP32P4_SELECTS_REV_LESS_V3`，再选择对应的最低 revision 后重新构建。
  主板型号/芯片 revision 尚未提供，当前保留 IDF 默认值；烧写前应与实际芯片核对。
- 需要可正常初始化的 P4 HEX PSRAM；默认 200 MHz。600×1424 RGB888 单帧占 **2,563,200 字节**。
- 默认主板将 **LDO_VO3 → VDD_MIPI_DPHY**，工程申请 LDO3 输出 **2.5 V**。
  转接板资料不包含主板此电源连接。若主板由外部 2.5 V 给 DPHY 供电，
  在 `HD69001C40 display control` 中关闭 `DISPLAY_HD69001_PHY_INTERNAL_LDO`；其他连接按主板修改通道。
  DPHY 2.5 V 与转接板的屏供电 2.8 V 是不同电源。
- 控制台使用 **USB Serial/JTAG**，因为 P4 默认 UART0 RX 占用 GPIO38，与 STBYB 冲突。
  日志和烧写使用主板连接到 P4 USB Serial/JTAG 的接口。
  如果板载 USB-UART 的 TX 硬接 GPIO38，仍须按主板设计断开该驱动或跳线，改软件控制台无法解除硬件冲突。
- BL_EN 有 R2 上拉，复位/下载期间可能先亮背光；程序运行后先关闭背光，初始化完成再开启。

## 构建与烧写

```powershell
cd D:\Codes\TypeFlow\debug\t_display
. C:\Espressif\frameworks\esp-idf-v5.5.3\export.ps1
$env:IDF_TARGET = "esp32p4"
idf.py build
# COM12 仅为示例，替换成 P4 USB Serial/JTAG 的实际端口
idf.py -p COM12 flash monitor
```

`CMakeLists.txt` 已指定目标为 `esp32p4`。默认使用 IDF 的 2 MB Flash 配置，测试固件无需较大分区。
`sdkconfig.defaults` 不继承主工程的 S3、Octal PSRAM 配置。

如果终端从主工程继承了 `IDF_TARGET=esp32s3`，`idf.py` 会在执行 CMake 前检查环境变量，
并报告与当前 P4 的 sdkconfig 冲突。上面的 `$env:IDF_TARGET = "esp32p4"` 用于修正当前终端，
然后即可执行 `idf.py build flash monitor`，不需要删除配置或重新 set-target。
返回 S3 主工程时，将当前终端的 `IDF_TARGET` 改回 `esp32s3`。

## 上电后观察

1. RESET 依次高 5 ms、低 10 ms、高 130 ms，然后发送供应商寄存器表。
2. RGB888 配置后发 Sleep Out，等 120 ms，再 Display On、等 5 ms。
3. 启动 DSI 连续刷新，先黑屏，再启用默认 50% 背光并保持恒定。
4. 深色背景上显示白色 `Hello World`（Montserrat 20），青色 `Hello` / `World`
   两行大字（Montserrat 28），以及 `LVGL 9.5.0`、`ESP32-P4` 小字。

文字位于竖屏中部。由于可见区横向位置尚未校准，每隔 140 像素重复一组文字，
让任意连续 280 像素的可见窗口都能容纳完整的一组；并非错误地绘制了多屏。
当前没有横屏旋转，先用于确认字体清晰度与绘制链路。

LVGL 使用一个 64 行 RGB888 PSRAM 绘图缓冲，默认占 115,200 字节，
与驱动的完整帧缓冲分开。partial flush 通过 CPU 同步复制并刷新缓存，复制完成才通知 LVGL 可复用缓冲。
LVGL 的所有 API 由一个 8 KB 栈的任务调用，毫秒时钟取自 `esp_timer_get_time()`。
静态界面完成首帧后不再主动全屏重绘，也不再循环闪黑或改变背光。

原彩色测试可在 `idf.py menuconfig` → `HD69001C40 display test` → `Display demo`
切换为 `Color patterns and backlight PWM test`：循环纯色、八色条、灰阶、网格和背光渐变。
网格为 20 像素格，每 100 像素有红色竖线/绿色横线，传输画面外框为白色。
单帧缓冲在切换图案的瞬间可能撕裂。主机发送/绘制成功日志不能证明实屏显示正常，仍以肉眼观察为准。

## 280 可见像素与 600 传输像素

本地资料存在差异：`HD69001C40规格书.pdf` 第 4 页写可见 **280×1424**，
随附 `QV069HDU-N80-2QP1-JD9365DA-H3.TXT` 明确指定 **600×1424** 传输时序。
首次测试保留初始化文件的 **600** 像素有效传输宽度和面板内部扫描参数，不假设可见区域居中，
不擅自把 page 1 的 0x40/0x41 改成 280 像素扫描参数。
LVGL 字体演示通过横向重复排布规避未知裁切；彩色测试中的纯色和彩条也覆盖整个传输宽度。
网格用于后续判断可见区域和边界；本工程还没有校准最终 GUI 坐标或横屏旋转。

默认 HS/HBP/HFP = **24/36/20**，VS/VBP/VFP = **2/9/32**，
PCLK **60 MHz**，总时序 **680×1467**，名义刷新率约 **60.15 Hz**。
双通道速率为 **1000 Mbps/lane**，为 RGB888 数据留出传输余量。
供应商文件里的 `MIPI CLK:180Mhz` 未说明其时钟/位率及通道假设，不能直接作为双通道的 Mbps 参数。

可在 `idf.py menuconfig` → `HD69001C40 display control` 修改传输宽度、像素时钟、通道位率、
DPHY 供电方式和亮度；`HD69001C40 display test` 只包含演示模式、每项停留时间。
旧 `CONFIG_T_DISPLAY_*` 硬件配置通过 controller 的 `sdkconfig.rename.esp32p4`
自动迁移为 `CONFIG_DISPLAY_HD69001_*`，已有调试参数无需重置。
切换为 280 宽只改变主机时序，
不代表屏端扫描配置已匹配；应配合供应商说明或实测，不应据此判断屏幕损坏。
IDF 用整数分频产生像素时钟，非默认值可能被取整。
修改 `sdkconfig.defaults` 不会覆盖已有 `sdkconfig`，已有配置应通过 menuconfig 调整。

初始化表完整保留供应商 Sleep Out 前的 214 次单寄存器写入，其中唯一替换是 page 0 的
`0x80: 0x03 → 0x01`，双通道编码依据
[Espressif JD9365 驱动](https://github.com/espressif/esp-iot-solution/blob/master/components/display/lcd/esp_lcd_jd9365/esp_lcd_jd9365.c)。
随后显式配置 page 0 `0x3A=0x77`，与主机 RGB888 对齐。
DBI/DPI 接口用法参考 [ESP-IDF MIPI DSI 文档](https://docs.espressif.com/projects/esp-idf/en/v5.5.3/esp32p4/api-reference/peripherals/lcd/dsi_lcd.html)。

## 验证记录

LVGL 默认模式已通过本机 ESP-IDF 5.5.3 的 `idf.py reconfigure build`，
包含编译、链接及分区大小检查。
提取公共组件后，已分别构建 P4 LVGL 模式、P4 彩色测试模式和 S3/ST7789 独立显示组件。
214 条供应商初始化写入已重新比对，除原有双通道覆盖值外一致。
S3 检查只覆盖显示组件；工作区已有其他驱动删除，本次未恢复或验证完整主工程。
用户已确认彩色测试和 LVGL 字体显示效果良好；提取公共组件后的固件仍需烧写确认。
主控板连接与时序沿用彩色测试配置，可见区域偏移和颜色顺序仍需校准。
LVGL partial buffer 与 flush 生命周期参考 [LVGL 9.2 显示接口文档](https://lvgl.io/docs/open/9.2/porting/display.html)。

## 横屏验证

LVGL demo 现在使用 1424×280 横屏，中央 Hello World，左右 L/R 边界标记。
UILV 使用 LVGL API 完成旋转，UI 不再占用完整 600 列。DSI 时序沿用已验证参数，
可见窗口起始列通过 DISPLAY_HD69001_X_OFFSET 调整（默认 0）；需实屏确认整行与上下边界。
