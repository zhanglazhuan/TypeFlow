# TypeFlow runtime monitor

迁入 NomadCast 的内部堆 / PSRAM 指标和持续超限告警。原文件摘要与 MIT 许可证位于本目录。

`monitor_init()` 返回 `esp_err_t`，可重复调用；保留定时器句柄，启动失败时释放资源并上报错误。
`monitor_report()` 可手动采样。无 PSRAM 时容量和使用率为零，不要求特定内存容量。

默认每 60 秒报告总量、使用率、最低空闲量和最大连续块。使用率达到 80% 或内部堆
空闲量不超过 32 KiB 时计时，持续 30 秒后告警一次，恢复后重新计时。仅在采样时判断，
实际发现时间受采样周期限制。

组件 `Kconfig` 可调整周期、阈值、持续时间。`TYPEFLOW_MONITOR_TASK_STACKS` 打开时，
按任务数分配数组并报告栈水位，ESP-IDF 单位为**字节**。不用固定 1024 字节的 vTaskList 缓冲。
主工程已初始化；P4 `debug/t_system` 同时编译验证了任务栈统计分支。
