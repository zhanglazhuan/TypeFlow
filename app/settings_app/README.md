# 设置应用

参考 NomadCast apps/settings 的自注册、Model/View/Controller 与 HAL 分层，适配 1424×280 横屏。
放在 `app/settings_app`，避免与已有 NVS 服务 `system/settings` 的 IDF 组件名冲突。
源码为产品所需功能的适配实现，没有完整复制播放器设置及其外部依赖。

- 显示：亮度 1–100%，拖动即预览，松开或结束拖动时才提交 NVS，避免每次移动都写 flash。
  失败会提示，控制器拒绝调整时滑块复位到实际值。main 开机读取 NVS 并恢复背光。
- 存储：显示 flash、dict、userdict 实际分配容量；不伪造已用空间，不格式化词库。
- 更新：展示当前版本、实际 OTA 分区与服务配置状态；本轮没有添加网络或安装按钮。
- 关于：显示版本、P4 和当前可用内存。

左上角 Home 返回首页；Esc 在非显示页先返回显示页，再退出应用。
manager 拥有 screen/group；应用关闭只解除控制器状态，由 manager 异步销毁页面。
NVS 亮度服务位于 `system/settings`，ESP 硬件查询和亮度接口集中在 hal_esp.c，主机测试替换 HAL。
许可证、参考源指纹见本目录。未接入原项目的 WiFi、SD、账号或固件服务地址。
