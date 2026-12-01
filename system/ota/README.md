# TypeFlow OTA

从 NomadCast 的检查、安装、自动更新接口迁入，适配 ESP32-P4 和 ESP-IDF 5.5。
原文件摘要见 `nomadcast-source.json`，许可证见 `LICENSE.NomadCast`。没有继承原服务地址。

- `ota_init()` 返回 `esp_err_t`，只记录固件信息，不联网、不自动取消回滚。
- `ota_confirm_running()` 在应用初始化成功后调用，仅确认待验证固件；主工程已接入。
- `ota_is_supported()` 检查运行分区、备用分区和 otadata。factory-only 调试工程可初始化，但安装返回 false。
- `ota_check(url, cb, ctx)` 同步下载最多 4095 字节清单，验证 HTTP 状态、溢出和字段类型。
  回调只完成一次，字符串在回调期间有效，上下文在 HTTP 清理后统一释放。
- `ota_perform(url, cb, ctx)` 阻塞安装到备用分区，不自动重启。IDF 检查镜像目标与完整性，
  TypeFlow 检查项目名，进度直接来自下载句柄，并阻止并发安装。
- `ota_auto_update_check(url)` 是显式启用的工作任务：仅安装更新版本，成功后重启。主工程没有自动调用。

组件 `Kconfig` 提供 `TypeFlow OTA` 配置。`TYPEFLOW_OTA_MANIFEST_URL` 默认空；
NULL/空参数使用该默认值，未配置时返回 `OTA_CHECK_ERROR_NO_URL`。默认仅 HTTPS，使用 IDF CA bundle。
局域网调试可显式启用 `TYPEFLOW_OTA_ALLOW_HTTP`。

```json
{"version":"0.2.0","url":"https://example.com/TypeFlow.bin","changelog":"Changes","date":"2026-12-01"}
```

必需字段为非空字符串 `version` / `url`。清单请求不自动跟随跳转，使用直接地址。
版本来自根目录 `version.txt`，由 CMake 注入 app descriptor；支持数字版本和预发布排序。
服务须提供同项目名、同芯片目标的镜像。主工程项目名为 `TypeFlow`。

调用前由应用准备 TCP/IP 和网络。P4 没有内置 WiFi/BLE，此组件不选择网络硬件。
回调运行在调用者任务，自动更新使用自己的工作任务。耗时调用放在工作任务，
UI 更新通过 `uilv_call_async()` 送往 LVGL 所有者。

保留现有双 3 MiB OTA 分区及词库偏移。本次通过 P4 构建和 `tools/system-test` 错误回归，未做真机 OTA。
