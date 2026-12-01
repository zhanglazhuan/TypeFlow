# P4 系统服务冒烟

独立引用 logs / monitor / ota / events，不依赖显示、键盘或无线硬件。
默认不开 PSRAM，验证内部堆回退；产品主工程仍使用 HEX PSRAM。

```powershell
cd debug/t_system
. C:/Espressif/frameworks/esp-idf-v5.5.3/export.ps1 | Out-Null
$env:IDF_TARGET = 'esp32p4'
$env:PYTHONUTF8 = '1'
idf.py build
```

运行时断言覆盖初始化幂等、RAM NDJSON、事件负载、版本排序和 factory-only 分区的安装保护。
开启任务栈统计以编译验证该分支。不访问网络、不写 OTA、不重启。
已通过 P4 构建，尚未刷入设备。可执行主机回归见 `tools/system-test`。
