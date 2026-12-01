# 显示偏好持久化

`storage_init()` 初始化 NVS 后调用 `settings_init()`。独立命名空间 `tf_display`，
目前保存 1–100% 的 brightness；没有已保存值时使用板级默认亮度。重复 init 保留状态。
`settings_set_brightness()` 仅在值变化时写入，commit 成功才更新缓存，不操作背光硬件。
应用 HAL 负责调用 controller 预览，再在拖动结束时调用该接口保存。
主工程初始化 display 后恢复该亮度；NVS 使用现有分区，不移动词库偏移。
