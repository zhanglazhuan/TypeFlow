# uilv 主机回归

使用真实 LVGL 9.5.0 和迁入的所有 UI/字体/图标源码，无需 ESP32。
测试时模拟 ESP 日志、事件注册和 UI 分发队列，不模拟 ESP 显示驱动或 FreeRTOS。

先构建 `debug/t_display`，让组件管理器准备好 LVGL。然后使用主机 C/C++ 编译器：

```powershell
cmake -S tools/uilv-test -B build/uilv-test -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/uilv-test
ctest --test-dir build/uilv-test --output-on-failure
```

默认 LVGL 路径为 `debug/t_display/managed_components/lvgl__lvgl`，可用 `-DLVGL_ROOT=...` 覆盖。
在 Windows 上需使用 MinGW 或其他本机工具链，不使用 ESP 的交叉编译器。
覆盖中文字形索引、图标尺寸、词典、导航返回栈、事件负载复制与延迟分发、数字输入、底部面板和 Toast 生命周期。

## Launcher / Settings / 实际显示适配

新增 launcher_checks 编译真实 uilv.c、launcher、app_manager 和 Settings MVC，
只替换硬件、任务队列和设置 HAL。检查 1424×280 逻辑分辨率、四角 RGB 像素、非零窗口偏移，
以及打开/返回、初始化幂等、重复注册、取消 timer、20 次往返内存与亮度错误处理。
运行后在构建目录产生 launcher.bgr、settings-display.bgr、settings-storage.bgr，
它们从旋转后写入的模拟 600×1424 DSI framebuffer 还原，可转换为 PNG 检查 UI。
不模拟电气、真实 NVS 掉电或触摸硬件。
