# TypeFlow Launcher

开机显示应用图标的首页，无账号认证。参考 NomadCast launcher 的应用注册/打开/返回机制，
重新布局为 **1424×280** 横屏。未移入播放器、语言服务、SD 或固定 240×320 手势阈值。

调用顺序：`uilv_init()` → `app_manager_init()` → 各 app 自注册 → `launcher_init()`。
主工程已接入，首页按注册表动态生成横向应用条；超过一屏可横向滚动，不显示 hidden 应用。
当前注册可操作的“设置”。后续新增应用只需注册静态 descriptor，不改 launcher 的应用列表。
首页保持一个 screen，返回时复用；`launcher_return_home()` 强制退出当前应用后回到首页。

`launcher_send_key()` 供 UI 任务送入 LV_KEY_*：左右/Tab 切焦点，Enter 打开/点击，Esc 返回，
聚焦亮度滑块时左右调整、Enter 保存。main 的 input 回调已通过 UI 队列桥接；P4 键盘采集驱动
及触摸 indev 仍需按实际硬件接入。现有按钮可以接收标准 LVGL 指针事件，不新增未定义的 GPIO。

参考架构经过 TypeFlow 适配，并非逐文件复制；许可证和参考源摘要见本目录。
主机渲染预览由 `tools/uilv-test` 的 launcher_checks 从真实旋转后的 flush 数据生成。
