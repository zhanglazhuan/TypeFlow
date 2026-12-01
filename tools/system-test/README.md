# 系统组件主机回归

编译真实 OTA、logs 核心与 IDF cJSON。平台、HTTP、OTA 安装及上传任务使用替身。
不访问网络、不烧写芯片。

```powershell
cmake -S tools/system-test -B build/system-tests -G Ninja `
  -DESP_IDF_DIR=C:/Espressif/frameworks/esp-idf-v5.5.3
cmake --build build/system-tests
ctest --test-dir build/system-tests --output-on-failure
```

需要原生主机编译器；Windows 可用 MinGW，通过 `-DCMAKE_C_COMPILER=.../gcc.exe` 指定。

- OTA：版本/预发布排序；分块清单、网络/HTTP/JSON/超长错误；回调只完成一次；
  分区/项目保护；安装/完整性/finish 失败清理；进度与并发保护；创建任务失败后重试。
- 日志：JSON 转义、无效/过长记录；环形覆盖、完整行 dump；事件过滤；关闭后诊断与重复初始化。

不模拟真实 FreeRTOS 调度、flash/TLS、VFS 保存或上传协议。P4 冒烟工程见 `debug/t_system`。
