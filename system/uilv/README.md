# TypeFlow uilv

完整迁入自 `D:/Codes/NomadCast/system/uilv`：74 个原始文件全部保留，
包括页面导航、标准页面、状态栏、Toast、底部面板、数字输入、Home/旋钮指示器、
主题和工具、43 个图标、Harmony/Deng 两套完整中文字库、简体优先拼音词典。
`nomadcast-source.json` 记录迁入时所有源文件的 SHA-256；原项目未修改。
原项目 MIT 许可保存在 `LICENSE.NomadCast`。

## 组件与适配

- 统一由本目录 `CMakeLists.txt` 注册 ESP-IDF 组件，所有 `.c` 均参与编译。
  原项目子目录里的旧 CMake 文件作为源文件保留，不执行其中 `target_sources(app ...)`。
  新增源文件后执行 `idf.py reconfigure`。
- `idf_component.yml` 固定 LVGL **9.5.0**，与原项目使用版本一致。
  `Kconfig` 的配置位于 `Component config → TypeFlow UI (NomadCast uilv)`。
  字库大索引、拼音 IME、控件所需 LVGL 功能自动启用。
- 导航使用 ESP 日志，并接入迁入后的 TypeFlow `logs` 组件 `log_page_nav()`。
- 状态栏通过 TypeFlow 的 `app_event` 接收时钟、WiFi、电池状态。
  事件回调先复制数据，再排队交给 UI 任务，不在 esp_event 线程操作 LVGL。
  下载、定时器图标和下载速度仍可通过原控件接口手动设置；不引入播放器或下载业务。
- 新增 `uilv.c` 显示适配：P4 使用已验证的 RGB888 同步 CPU flush；
  历史 S3 SPI 后端保留源码，产品构建与验证只维护 P4。
  分辨率与传输模式来自 `display_control_get_info()`。
- `uilv_assets.h` 统一声明所有图片和两套字体，便于上层引用。

原项目 `ls_theme_init()` 和 `ui_utils_set_font_size()` 本身是占位实现，此次保留原样。
本次迁移保留 UI 库，没有复制 NomadCast 的播放器、Launcher 或触摸硬件服务。

## 运行约定

调用 `uilv_init()` 的任务是唯一 UI 所有者；组件不额外创建 LVGL 线程。
在该任务创建控件、执行导航，并持续处理事件循环：

```c
ESP_ERROR_CHECK(display_control_init());
ESP_ERROR_CHECK(uilv_init());
// 在这里创建页面或控件。
while (1) {
    uint32_t delay_ms = uilv_process();
    if (delay_ms > 20) delay_ms = 20;
    if (delay_ms < 5) delay_ms = 5;
    vTaskDelay(pdMS_TO_TICKS(delay_ms));
}
```

根工程由 `app_main` 驱动 UI 循环；`debug/t_display` 由现有 8 KB 栈的显示任务驱动。
主工程的 `sdkconfig.defaults` 增加 8 KB main 栈；已有配置若仍较小，应在 menuconfig 调整。
UI 任务之外的调用者使用 `uilv_call_async(callback, data)`，成功入队后数据须一直有效到回调执行，
回调负责释放数据；入队失败由调用者处理。队列容量 16，满时立即返回 `ESP_ERR_TIMEOUT`。

状态栏使用以下新增事件，不改变已有键盘、输入法事件编号：

| 事件 | 负载 |
|---|---|
| `APP_EVT_CLOCK_TICK` | `app_event_clock_tick_t { hour, minute, synced }` |
| `APP_EVT_WIFI_CHANGED` | `app_event_wifi_t { connected }` |
| `APP_EVT_BATTERY_CHANGED` | `app_event_battery_t { percent, charging }` |

生产者使用 `app_event_post(id, &value, sizeof(value))`；事件总线复制负载。
这些是 UI 状态接口，不会自行产生网络连接、电量采样或时间同步数据。

## 字体与资源

完整源文件均编译，链接器仅将被引用的字体/图片放入固件。
默认字体为 Montserrat 14，以保持现有小分区测试工程可用。
可在 menuconfig 选择完整 Harmony（15px、4bpp）或 Deng（16px、1bpp）作为默认中文字体，
也可包含 `uilv_assets.h` 后在 UI 任务调用 `uilv_set_cjk_font(&font_harmony)`。
启用完整中文字库前，应按实际 Flash 容量配置足够大的应用分区；当前测试分区没有扩大。
`g_cjk_font` 保留为原控件兼容接口，并为所选字体附加 Montserrat 的符号回退。

物理屏幕的 280 像素可见区与 600 像素传输宽度仍沿用显示组件约定，未擅自改变裁切或旋转。

## 验证

已通过 P4 `debug/t_display` 构建（全部 57 个 UI C 源文件参与编译），
产品主工程已切换 P4 并通过构建；后续不再验证 S3。
`tools/uilv-test` 主机回归已通过，覆盖字体/图标/词典、导航、控件和事件负载复制。
74 个原文件完整性检查通过，图标、字库和词典与迁入时记录的 SHA-256 一致。
主机检查不模拟 FreeRTOS 或电气时序，最终显示效果仍需实屏复核。
产品构建已移除对删除的 AW9523 / kbmatrix 的依赖；P4 键盘采集后端待接入。

## 1424×280 横屏产品

UI 使用原生可见 280×1424 的 LVGL display，设置 LV_DISPLAY_ROTATION_270 后逻辑尺寸为
1424×280。仅 set_rotation 不会替不能硬件旋转的 DPI 后端转换部分缓冲；flush 直接调用
LVGL 的 lv_display_rotate_area 和 lv_draw_sw_rotate，使用独立 scratch 缓冲，再写入面板。
没有额外 uilv_rotation 模块或自定义像素旋转算法。输出地址附加 controller 的 visible_x_offset。
DSI 保留已验证的 600×1424 时序；可见窗口默认为前 280 列，可通过 DISPLAY_HD69001_X_OFFSET 校准。
UILV_ROTATION 可选择 90/270；产品 Launcher 要求最终尺寸 1424×280。
产品 root 默认 Deng 中文字体；独立屏幕工程仍可使用较小的 Montserrat 字体。
