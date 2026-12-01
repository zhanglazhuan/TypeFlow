# TypeFlow structured logs

迁入 NomadCast 的核心、事件采集和分块上传模块，适配无 SD 卡的 P4 产品。
原文件摘要见 `nomadcast-source.json`，MIT 许可证见 `LICENSE.NomadCast`。

`log_system_init()` 返回 `esp_err_t`，默认建立 RAM 环形缓冲：64 行，每行最多 384 字节，
优先用可用 PSRAM，失败则回退内部堆。不要求存储/网络，重复初始化不重复注册事件。
这是结构化 NDJSON 事件日志，不接管 `ESP_LOG` 控制台输出。

```c
ESP_ERROR_CHECK(log_system_init());
log_event("sys", "ready", "{\"ok\":true}");
char recent[4096];
int length = log_system_dump(recent, sizeof(recent));
```

`log_system_dump()` 不消耗缓冲，复制容得下的最新完整行，按时间顺序排列并补 NUL。
字符串正确转义，非法数据或过长记录转为有效 JSON 错误标记。包含墙钟与 uptime，
未同步时间也能比较启动后的事件顺序。

采集 WiFi、电池和链路事件，跳过输入文本、候选、原始按键和高频时钟。
UILV 导航已恢复 `log_page_nav()` 钩子。

文件保存可选：应用挂载 VFS 后调用 `log_system_enable_file_storage("/user/logs")`，
或设置 `TYPEFLOW_LOG_DIRECTORY`。父目录须已存在；组件不挂载、不格式化任何分区。
当前 storage 的 userdict 挂载仍待实现，默认保持 RAM；配置路径不可用时也保留 RAM。

文件每 5 秒刷新，每会话上限 100 KiB，超限后仍更新 RAM。建立新会话前清理最旧文件，
最多保留 20 个会话及上传游标。不按日期清理，避免时间未同步造成误删；上传跳过当前会话。

`TYPEFLOW_LOG_UPLOAD_URL` 默认空，不创建上传任务。显式配置 HTTPS 地址后保留原协议：
POST NDJSON，头为 `X-Log-Session` / `X-Log-Offset`，可选
`TYPEFLOW_LOG_UPLOAD_API_KEY` 作为 `X-Api-Key`。服务返回 JSON `next_offset` 确认整块末尾。
通过 IDF CA bundle 验证 TLS，`.idx` 保存断点。成功上传的已关闭文件才删除；
永久内容错误保留本地诊断。失败最多重试 3 次，连接事件触发扫描其他待上传会话。

网络模块须发布 `APP_EVT_WIFI_CHANGED`。上传低优先级运行并支持 pause。
生命周期调用由应用所有者串行执行。`log_system_shutdown()` 等上传任务退出再刷新/关文件，
可能等待在途 HTTP 请求；产品睡眠流程须主动调用，再卸载文件系统。
RAM 在 shutdown 后仍可 dump，下次 init 才清空。不依赖 NomadCast sleep_monitor。

P4 构建与主机 RAM/JSON/事件/重复初始化回归已通过。可选 VFS 保存及真实服务端上传待硬件联调。
