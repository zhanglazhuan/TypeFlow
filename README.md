# TypeFlow

带长条屏候选词显示的智能键盘，产品主控统一为 **ESP32-P4**。
显示采用经转接板连接的 HD69001C40 / JD9365 DSI 屏，控制脚为 36/38/40。

- **v1**：为墨水屏设备提供中文/日文输入
- **v2**：AI 补全与下一个词预测

需求见 [PROGRAM.md](PROGRAM.md)，开发约定与构建命令见 [CLAUDE.md](CLAUDE.md)。

## 快速开始

```powershell
. C:/Espressif/frameworks/esp-idf-v5.5.3/export.ps1 | Out-Null
$env:IDF_TARGET = 'esp32p4'
$env:PYTHONUTF8 = '1'
idf.py build
```

主工程已通过 P4 构建，当前固件约 1.53 MiB。沿用 16 MiB Flash 的双 3 MiB OTA 分区布局，
`dict` / `userdict` 偏移保持不变。PSRAM、屏幕与 USB 调试配置复用已验证的 `debug/t_display`。
从旧 S3 配置切换时先执行 `idf.py set-target esp32p4`。

`system/ota`、`system/monitor`、`system/logs` 和四个主机工具已从 NomadCast 迁入并适配。
接口与配置见各目录 README。日志默认仅保留 RAM，OTA 检查地址和日志上传地址默认留空。
P4 的网络接入需要实际网络硬件提供。键盘采集、HID 后端与候选条正式 UI 仍待完成。

开机进入 **1424×280 横屏 Launcher**，当前显示“设置”应用。设置支持亮度预览与 NVS 保存，
并显示存储、更新状态和系统信息。应用生命周期见 `system/app_manager`，首页见 `system/launcher`，
设置 UI 见 `app/settings_app`。旋转直接使用 LVGL API，在 uilv flush 中完成像素变换。
