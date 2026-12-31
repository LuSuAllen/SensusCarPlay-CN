# 实车验证状态

> 本文档由 [README](../README.md) 迁出，逐项记录各功能在实车上的验证情况（截至 1.0.29-beta-cn）。
> 已知限制与后续计划见 [known-issues.md](known-issues.md)；版本改动见 [changelog.md](changelog.md)。

## 实车情况

| | 实车情况 |
|---|---|
| 有线 CarPlay：连接、配对、Apple 认证 | 可用 |
| 中控画面与触摸 | 可用 |
| 仪表地图与导航指示 | 可用（上游 0.21.0 起支持更高的仪表地图） |
| 音乐、Siri | 可用 |
| 导航播报（音乐或收音机自动压低） | 上游 1.0.17 起可用；本分支 1.0.23 完整移植 PR #29（`duckAudio`/`unduckAudio` 压低音乐、车机音源走 `GetSoundOutStatus` Notice `0x13`）；设置里的「原车导航音频」在音乐走媒体输出时让导航播报单独走 `RG Output2`（Notice `0x13`），保留导航与媒体各自音量（待实车验证） |
| 电话 | 上游 0.21.0 起可用；本分支未单独实车复测 |
| 原车 CarPlay 不再报“Apple CarPlay 连接错误” | 可用 |
| 收音机与 CarPlay 互相切换 | 上游 0.16.0 起可用；本分支未单独实车复测 |
| 方向盘播放/上一曲/下一曲按键 | 上游 0.17.0 起在 CarPlay 为音源时也可用；本分支未单独实车复测 |
| 车机“CarPlay”磁贴直接打开本应用 | 上游 0.21.1 起；本分支未单独实车复测 |
| CarPlay 里的车机图标（显示图标/名称、点击回桌面） | **待实车验证**：上游 1.0.12-beta 新增，`home.h` 读取 `\windows\initDB.dat` 的按键表识别 Home 键；识别不到时点图标无动作。这是 iPhone 屏幕 CarPlay 应用列表里的车机图标（原来是空的占位），不是车机应用列表里原车 CarPlay 旁边那个透明图标 |
| 随车启动（工程模式里的开关） | 上游 1.0.6 起在实车验证可用：开启后车机会在点火时自动拉起接收器并打开应用等待手机；关闭后打开应用不会自动连接，需手动点“连接”。开关改写应用自己的 `ManifestFile.ini` 中 `ServiceProcessName1` 行的注释符，并在应用数据目录写 `autostart` / `autostart-ok` / `autostart-try`；连续两次启动失败会自动关闭；U 盘根目录放名为 `SensusCarPlay-off*` 的文件也能在车机上关闭它 |
| 复制屏幕程序到 U 盘（适配 DiPO，让原车 CarPlay 不出声/不报错） | 上游 0.15.2 起；格式已可用，具体 DiPO 适配待反馈 |
| 无线 CarPlay（iPhone） | **实验性，目前不成功**：iPhone 会打开我们的蓝牙服务、完成 iAP2 与芯片认证并拿到热点与连接地址，但至今没有向接收器 52100 端口发起 TCP 连接（0.11.1 / 0.14.4 / 0.14.6 日志均已确认） |
| 无线 CarPlay（安卓 HyperCar / CarWith） | 可用：需在安卓 HyperCar 中允许蓝牙访问热点共享，几轮后车机会拿到手机共享的 172.20.10.x 地址并连上（测试机 小米 17 Pro / HyperOS 4，CarWith 模式） |
| 车况卡片（原车续航/油耗/门窗/胎压） | **待实车验证**：通过车机自带 `QtVictoriaIF.dll` 与 `AppSettingLib.dll` 读取；无总里程表、无油量百分比、无机油；车机不提供当前车速，平均车速字段在实车跳动，仅写入日志；门窗/胎压需先在工程模式记录一次“正常状态”才能比较 |
| 仪表显示设置（显示内容 / 导航提示位置 / 分辨率 / 地图缩放 / 到达时间） | **待实车验证**：移植上游 `driver-display-options`，详见 [how-it-works.md](how-it-works.md) 第 5 节；提示位置对 Apple 地图生效（`maneuverLayout=leftAligned/rightAligned/topAligned`），高德/Google 等自绘地图可能自行决定；地图缩放对 Apple/Google 地图生效，Waze 不支持 |
| AOA 探测（有线 CarLife+ / CarWith 路线验证） | **实验性，待实车验证**：1.0.28 起 CarLife 探测按 fython/wheelplay 实测路径设置 `Baidu` / `CarLife` 配件身份、外层头与内层消息分两次写入、独立读线程、4.1 被明确拒绝时自动降级 3.0；工程模式「AOA 探测」按钮通过车机自带 Android Auto 驱动（`aoap.dll` 的 `AOA1:` 与 `UsbDummyClient.dll` 的 `DUM0:` 系列设备）尝试把安卓手机切换为 USB 配件模式，并把手机随后发来的原始数据记录到 `aoaprobe.txt`；目前只读不写，不发送 CarLife 握手。**探测不需要 U 盘**：日志先存在车机内（每次探测前的上一份保留为 `aoaprobe_prev.txt`），探测结束后若检测到 U 盘会自动导出，否则插上 U 盘后再点底部「保存日志到 U 盘」导出；未检测到 U 盘时该按钮禁用并显示“未检测到 U 盘”。手机在配件模式下不能当 U 盘存日志。1.0.17 修复了日志写入 0 字节的问题 |
| 无 Homebrew 冷启动封装安装（31494215 外壳 VBF） | **1.0.16 起不再提供新的冷启动封装**：外壳版本字母两位已用尽（`ZZ` 为上限，最后发布的是 1.0.15 的封装）；请用方式一/二安装，或使用 1.0.15 的冷启动封装 |
| 其它车型 / IHU 版本 | 未验证 |
