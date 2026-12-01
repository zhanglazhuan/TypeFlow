# 应用生命周期

参考 NomadCast app_manager，按 TypeFlow 的单 UI 所有者任务改写，许可证及参考摘要位于本目录。
所有注册/打开/关闭调用都在 uilv 所有者任务执行，工作任务须通过 `uilv_call_async()` 投递。

应用以静态 `application_t` 注册，`name` 是唯一 ID，`display_name`、description、icon 用于首页。
最多 25 个应用，hidden 项不显示；重复 ID 与无效描述符返回错误。init 可重复调用，不清空注册表。

`show()` 查找应用后，用 LVGL 单次 timer 延后启动，防止点击事件内直接销毁事件源。
manager 拥有应用 screen 和默认新建的 group，start 在 root 内构建内容；应用不删除它们。
正常返回先询问 back_func：true 表示应用消费，false 则关闭。强制 Home 跳过 back_func。
关闭取消尚未执行的 timer，stop 只对已启动的应用执行一次；先恢复首页和输入组，再异步删除旧 screen。
不同时启动多个前台应用，失败查找不改动当前页面。关闭后调用注册的 close callback。

主机回归覆盖重复注册、缺失应用、重复打开、启动前取消、关闭前取消、20 次往返及内存水位。
