# 项目概述
基于 ESP32-P4 构建一个带长条屏显示候选词的智能键盘，产品只维护 P4。
- v1 主打给墨水屏中文/日文输入
- v2 增加 AI 功能, 比如自动补全、下一个词预测等

# 代码目录
- 参考设置以下目录: boards, drivers, system, app, debug, tools, vendor 等
- system 需包含公共组件：logs, ota, monitor, uilv 等

# 硬件
- ESP32-P4，采用已验证的 HEX PSRAM 配置。
- HD69001C40 / JD9365DA-H3，经转接板连接 MIPI DSI。
- 控制引脚：GPIO36 RESET、GPIO38 STBYB、GPIO40 BLPWM。
- 玻璃可见区 280×1424；目前使用已点亮的 600×1424 传输时序，裁切仍待标定。
- 键盘采集硬件与无线方案待接入，不沿用 S3/AW9523 的占位引脚。

# 启动界面
- UI 横屏使用 1424×280，由 LVGL 管理旋转与像素变换。
- main 启动后进入 Launcher 应用首页，不需要账号认证。
- 注册应用由首页展示，当前接入“设置”，支持打开和返回。
