# CarPlay+

> 应用显示名：**CarPlay+**（仓库 `SensusCarPlay-CN`；包 ID `0x000000EA`，与上游 `klusekP/SensusCarPlay` 的 `0x000000E9` 区分，方便两个 App 同时安装；可执行文件名、导出目录名沿用 `SensusCarPlay`）。

沃尔沃 Sensus 车机（IHU 3.2，Windows CE 7）上的自研 CarPlay 接收器：中控整屏 CarPlay，同时把手机地图和导航指示投到仪表盘。

它不是放大或复制原车 CarPlay，而是一个与车机自带 CarPlay 并行运行的第二个接收器：自己与 iPhone 配对，并向手机请求两块屏幕。

* **中控画面：** 748 × 856 像素（原来 748 × 480），支持触摸。回到桌面时磁贴显示一张状态卡片（不再是压扁的画面），点整张卡片打开全屏。
* **仪表地图：** 独立的 640 × 480 地图，无闪烁；中控显示别的应用时仪表仍保留。由手机决定画什么，Apple 地图与 Google 地图都会带导航指示。本版给 Apple 地图请求加上 `maneuverLayout=topAligned`，让导航指示尽量靠上，减少遮挡（效果待实车确认）。
* **车况卡片：** 主界面读取原车数据（`QtVictoriaIF.dll` 与 `AppSettingLib.dll`）：续航里程、平均油耗、瞬时油耗，以及车门/尾门/车窗/天窗和胎压是否与记录的“正常状态”不一致。工程模式可记录一次车辆正常状态。原车不提供当前车速；平均车速字段在部分车机上跳动，只记录到日志，不显示。
* **声音：** 音乐、导航播报、电话与 Siri 走车机扬声器和麦克风；导航播报时音乐按手机 `duckAudio` 与车机 Notice 自动压低，不暂停。
* **不留痕迹：** 不修改车机文件和设置；内存中的改动在结束时复原，重启后消失。
* **运行报告：** 可保存到 U 盘，不含姓名、地址或密钥。

本仓库是 [klusekP/SensusCarPlay-Source](https://github.com/klusekP/SensusCarPlay-Source) 的社区分支，由 [LuSuAllen](https://github.com/LuSuAllen) 维护。当前版本是 `1.0.28-beta-cn`，基于上游 `1.0.18-beta`（提交 `6eae048`，合入实时磁贴 Live CarPlay tile 的全部 5 个上游代码提交），并保留本分支的中文简洁主界面、磁贴状态卡片、车况卡片、AOA 探测、CarLife 探测、Homebrew 自动登记与无 Homebrew 冷启动封装等改动；1.0.14 合入上游 **CarPlay 车机图标修复**（手机 CarPlay 应用列表里的车机图标显示为 CarPlay+ 自己的图标和名称，点击可返回车机桌面）；1.0.15 优化 AOA 探测日志的保存与 U 盘提示；1.0.16 修正车况卡片的平均油耗/平均车速单位显示；1.0.17 修复 AOA 探测日志写入 0 字节的问题，并在未检测到 U 盘时禁用保存按钮、导出时跳过空文件；1.0.18 合入上游 1.0.16-beta 的触点与无线测试整理；1.0.19 测试原车导航声道（工程模式开关，默认开启，失败自动回退）；1.0.20 修复音乐播放时导航声音中断，导航与音乐并行输出；1.0.21 导航播报时压低音乐音量（ducking，不暂停音乐），并把导航流音质提高到 44.1 kHz（移植上游 PR #29 的音质修正）；1.0.22 修复车况卡片油耗读取（改用 AppSettingLib）并把跳动的平均车速换成瞬时油耗（平均车速只写入日志）；1.0.23 移除自研原车导航声道开关，完整移植上游 PR #29 的导航播报/ducking 实现，修复 1.0.22 实车导航后整体音量过小、媒体音量不可调的问题；1.0.25-beta-cn-fix 修复中文界面字体方框并加入现代简约界面与设置页；1.0.26-beta-cn 新增 Android 手机 CarLife 有线协议探测（实验性，未实车）；1.0.27-beta-cn 移植上游实时磁贴（测试包，未发布 Release）；1.0.28-beta-cn 修复有线 CarLife 探测的 AOA 配件身份与握手写入（详见下文）。工作原理见 [docs/how-it-works.md](docs/how-it-works.md)。

> [!CAUTION]
> **安装非官方软件可能永久损坏车机。** 本软件按原样提供，不附带任何担保，使用风险自负，作者不对任何损坏负责。
>
> 目前主要在**一台车**上验证：2022 款沃尔沃 S60（IHU 3.2、12.3 英寸仪表盘）。这是 alpha 版本，代码大部分由 AI 生成。请在停车状态测试。

> [!IMPORTANT]
> **与沃尔沃、Apple、Google 无关。** 仓库中不包含任何车机固件、CarPlay 实现、密钥或证书。iPhone 由车机内置的认证芯片应答，所以只能在车里工作。让原车 CarPlay 安静的部分只对它所适配的 `DiPO.exe` 生效，其余情况保持原样并在报告中说明。

## 目前情况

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
| 仪表地图导航指示遮挡 | **待实车验证**：本版对 Apple 地图 URL 加 `maneuverLayout=topAligned`；高德/Google 等自绘地图不受影响 |
| AOA 探测（有线 CarLife+ / CarWith 路线验证） | **实验性，待实车验证**：1.0.28 起 CarLife 探测按 fython/wheelplay 实测路径设置 `Baidu` / `CarLife` 配件身份、外层头与内层消息分两次写入、独立读线程、4.1 被明确拒绝时自动降级 3.0；工程模式「AOA 探测」按钮通过车机自带 Android Auto 驱动（`aoap.dll` 的 `AOA1:` 与 `UsbDummyClient.dll` 的 `DUM0:` 系列设备）尝试把安卓手机切换为 USB 配件模式，并把手机随后发来的原始数据记录到 `aoaprobe.txt`；目前只读不写，不发送 CarLife 握手。**探测不需要 U 盘**：日志先存在车机内（每次探测前的上一份保留为 `aoaprobe_prev.txt`），探测结束后若检测到 U 盘会自动导出，否则插上 U 盘后再点底部「保存日志到 U 盘」导出；未检测到 U 盘时该按钮禁用并显示“未检测到 U 盘”。手机在配件模式下不能当 U 盘存日志。1.0.17 修复了日志写入 0 字节的问题 |
| 无 Homebrew 冷启动封装安装（31494215 外壳 VBF） | **1.0.16 起不再提供新的冷启动封装**：外壳版本字母两位已用尽（`ZZ` 为上限，最后发布的是 1.0.15 的封装）；请用方式一/二安装，或使用 1.0.15 的冷启动封装 |
| 其它车型 / IHU 版本 | 未验证 |

1.0.28-beta-cn 的改动：

* **修复有线 CarLife 探测的 AOA 配件身份与握手写入**：实车 1.0.26/1.0.27 日志显示手机已成功切到 AOA accessory（`REGISTER` 成功、重枚举为 `18d1:4e11`），但手机未注册 CarLife 配件入口，随后 `VERSION_REQ` 在 3 秒内 `WriteFile` 超时（错误 1460）。fython/wheelplay 实测成功的路径要求 AOA 配件身份为 `Baidu` / `CarLife` / `1.0.0`，且 8 字节外层头和内层消息必须分两次 Bulk OUT。本版把 `g_phone.maker` / `name` 设为 `Baidu` / `CarLife`，`clSend` 分两段写入并继续在握手阶段重试最多 20 秒。
* **CarLife 读线程与 3.0 自动降级**：新增独立读线程持续 `ReadFile`（不再先写后读导致握手期间读不到 ACK）；手机明确拒绝 4.1（`VERSION_ACK` result=0）时自动改用 3.0 明文握手重连；新增 `DEVICE_INFO` 附属信息 hexdump 日志便于下一次反馈。
* 包含 1.0.27-beta-cn 全部改动（实时磁贴、原车导航音频修复、CarLife 4.1/3.0 探测等）。
* 应用版本 `71` / `1.0.28-beta-cn`；`31667039` 软件版本字母 `DH`；本版无新的冷启动封装（外壳字母 `ZZ` 已用尽）。在线 Homebrew 目录（`spappstore.json` 与 `packages/`）已更新到本版本，可在 Homebrew 中检测到更新。

1.0.27-beta-cn 的改动（历史测试包，未发布 Release）：

* **移植上游「实时磁贴」（Live CarPlay tile，上游 1.0.18-beta，提交 `7c4ef1e` / `721e25a` / `9bcdd52` / `4e5a14d` / `2b4604f`）**：车机打开应用磁贴时，CarPlay 画面在磁贴内实时显示；进入全屏时保持全屏；磁贴顶部标题条由本应用绘制图标与名称（`CarPlay+`）。
* 磁贴内画面放大到 912×856（`Canvas=912`、`TileHeight=484`、`MainWidth=748`），触摸坐标随磁贴/全屏自动映射；磁贴尺寸调整时主解码器保持运行，不再断开重连。
* 包含 1.0.26-beta-cn 全部改动（CarLife 有线协议探测，实验性、未实车；工程模式实时日志、AOA 探测、日志导出）。
* 修复首次实车 CarLife 握手失败：手机切到 accessory 后首个 `VERSION_REQ` 写入 3 秒超时被直接判失败；现在整帧连续写入，握手阶段写失败重试最多 20 秒（匹配后 4 秒），并在 `aoaprobe.txt` 记录错误码、写入字节数与耗时。
* 保留 1.0.25 现代简约界面改版（首页/设置分栏）、设置页（仪表导航卡片块、到达剩余时间、CarPlay 声音输出、外观浅色/深色/自适应随车灯）。
* 应用版本 `70` / `1.0.27-beta-cn`；`31667039` 软件版本字母 `DG`；本版无新的冷启动封装（外壳字母 `ZZ` 已用尽）。本包为测试包，未发布 GitHub Release。
* 合并 `fix/nav-audio-channel`（基于 `1.0.26-beta-cn`）的修复：

* **修复设置「原车导航音频」声音变闷、媒体声道又无法单独调导航音量的问题**：根因是 `src/voice.h` 的 `playLent()` 只在 `RouteMedia` 时把音乐送到 `Compress Audio Output`，选「原车导航音频」（`RouteNav`）时连音乐也送到 `RG Output`（原车导航/短音输出，音质差且受导航音量影响）；而「媒体声道」把导航播报混入同一个媒体输出，只剩下一个媒体音量。
* 现在 `RouteNav` 下音乐始终留在 `Compress Audio Output`（保留媒体音量控制），导航播报由 `navWorker` 申请 Notice `0x13` 并输出到 `RG Output2`（受车机导航音量控制），`fill()` 在该模式下不把导航流混入媒体输出、只对音乐做 ducking；Notice 被拒或输出失败时自动回退到把导航混入媒体流，绝不把音乐送回 `RG Output`。`RouteMedia` 与 `RouteVoice` 行为不变，通话/语音助手/麦克风路径不变。主机测试新增 `voice-nav`。

1.0.26-beta-cn 的改动：

* **新增 Android 手机 CarLife 有线协议探测（实验性，未实车验证）**：在工程模式「AOA 探测」旁新增「CarLife 探测」按钮；通过车机自带 `aoap.dll`（`AOA1:`）把手机切换为 USB 配件模式，并实现 CarLife USB 协议：外层帧、CarLife 4.1（RSA-2048 seed + AES-128/256-ECB）与 3.0 明文握手、触摸/按键/心跳包构造、媒体流解密，日志写入 `data/aoaprobe.txt` 与运行报告。
* 协议实现位于 `src/carlife.h`（使用 BearSSL），并有主机侧单元测试 `tests/carlife.cpp`；PC 端阶段 0 参考脚本仍为 `tools/carlife_probe/probe_carlife_usb.py`。CarPlay 行为与 1.0.25-beta-cn-fix 相同。
* 包含 1.0.25-beta-cn-fix 的全部改动（中文界面字体方框修复、现代简约界面/首页与设置分栏、浅色/深色/自适应主题、设置页）。
* 应用版本 `69` / `1.0.26-beta-cn`；`31667039` 软件版本字母 `DF`；本版无新的冷启动封装（外壳字母 `ZZ` 已用尽）。在线 Homebrew 目录（`spappstore.json` 与 `packages/`）已更新到本版本，可在 Homebrew 中检测到更新。

1.0.25-beta-cn-fix 的改动（历史）：

* **修复 1.0.25 中文界面显示为方框（□）的问题**：1.0.25 的界面改版给 QML 文字统一加了 `font.family: "Microsoft YaHei"`，车机 Windows CE 上没有这个字体，而系统默认字体才有中文字形，导致所有中文变成方框。现已移除全部 `font.family` 设置，恢复为 1.0.24 可用的默认字体方式；贡献者文档也新增了"QML 禁止设置字体族"的硬性规则。
* **包含 1.0.25 全部改动**：现代简约界面改版（首页/设置分栏）；新增设置页（未连接 iPhone 前或从 CarPlay 内 CarPlay+ 图标返回主界面后均可进入）：仪表导航卡片块开关、到达剩余时间开关、CarPlay 声音输出（原车导航音频/媒体音频/语音助手音频）、外观（浅色/深色/自适应，自适应随车灯切换）；保留工程模式实时日志、AOA 探测与日志导出。
* 应用版本 `68` / `1.0.25-beta-cn-fix`；`31667039` 软件版本字母 `DE`；本版无新的冷启动封装（外壳字母 `ZZ` 已用尽）。当前在线 Homebrew 目录（`spappstore.json` 与 `packages/`）仍保持 1.0.23-beta-cn，待确认后发布。

1.0.25-beta-cn 的改动（历史测试包，中文显示为方框，请使用 1.0.25-beta-cn-fix）：

* **界面现代化改版**：整体改为现代简约、接近 Apple 风格；顶部「首页 / 设置」分栏切换，深浅主题自适应。
* **新增设置页**：可在未连接 iPhone 前从首页进入「设置」，也可在 CarPlay 中点亮 CarPlay+ 图标返回应用主界面后进入设置。
* **可调选项**：仪表显示—导航卡片块开关、到达剩余时间开关；CarPlay 声音输出—原车导航音频 / 媒体音频 / 语音助手音频（默认值保持当前设定）；外观—浅色 / 深色 / 自适应（自适应跟随车灯，开灯深色、关灯浅色）。
* **持续保留**：1.0.24 的工程模式实时日志、AOA 探测、日志直写 MTP 手机与 U 盘、MTP 延迟补写；1.0.23 的中控全屏 CarPlay、仪表地图与车况卡片、导航播报 ducking、方向盘长按 Siri。
* 应用版本 `67` / `1.0.25-beta-cn`；`31667039` 软件版本字母 `DD`；本版无新的冷启动封装（外壳字母 `ZZ` 已用尽）。当前在线 Homebrew 目录（`spappstore.json` 与 `packages/`）仍保持 1.0.23-beta-cn，待确认后发布。

1.0.24-beta-cn-logtest 的改动（历史测试包）：

* **工程模式新增「实时日志 ›」页**：通过 SDK 的 `ihu_log_also` 回调维护 4KB 内存环形缓冲，`view.log` 里的每一行（`[aoa]`、`[host]`、`[car]` 等）实时上屏，自动滚到最新行并支持手指滑动翻看；页面内直接给出存储状态与保存结果，底部主按钮照常可用，不用 U 盘也能当场看日志。
* **日志直写手机 MTP（也可同时写 U 盘）**：日志导出改为写入**所有**可写的 `\UH数字` 存储位置各自的 `SensusCarPlay\` 文件夹。手机 USB 用途设为「文件传输(MTP)」时，若被车机挂载为 `\UH数字` 目录，日志 `.txt` 会直接落进手机存储，无需 U 盘。
* **AOA 结束后延迟补写**：探测结束时若手机仍在 AOA 配件模式（MTP 尚未挂载），10 秒后会自动再试写一次，等手机退回 MTP 即可收到日志。未检测到任何存储时点击保存也会给出明确提示，不再静默无反应。
* **安全边界不变**：`stick::run()` 与 `stick::folder` 原契约不动，复制屏幕程序库不会误写进手机；AOA 探测本身仍是切换配件+被动监听，不会启动 CarLife 或让 CarWith 投屏。
* 顺带修复工程模式底部版权文字与按钮行重叠的问题；`aoaprobe.txt` 开头的版本号打印修正为当前版本。
* 应用版本 `66` / `1.0.24-beta-cn-logtest`；`31667039` 软件版本字母 `DC`。

1.0.23-beta-cn 的改动（历史）：

* **移除 1.0.19–1.0.22 的自研「原车导航声道」开关**：1.0.22 实车反馈导航播报后整体音量非常小、媒体音量旋钮调节无效；该实现通过 `IPILib` 强行接管原车导航音源（信息源 21）并在播报结束后归还，导致音量状态异常。本版删除 `src/guide.h`、工程模式开关以及 `data\guide-off` / `data\guide.try` 逻辑，不再占用原车导航音源。
* **按上游 PR #29 完整移植导航播报与 ducking**：iPhone 的 `duckAudio` / `unduckAudio` 消息（含 `durationMs` 与 `volume`）被解析并写入共享状态；车机播放我们自己的音乐时，按手机要求压低/恢复我们的输出音量。车机在播自己的音源（收音机等）时，导航播报改为向车机申请一条 Notice（`GetSoundOutStatus` kind `0x13`，附带毫秒数与分贝数）并在 `RG Output2` 输出；由车机原有逻辑压低/恢复其他音源并保持媒体音量控制正常。若车机两次拒绝 Notice，则回退到第二路输出方式。
* **保留**：1.0.21 的方向流 44.1 kHz；通话、语音助手与麦克风路径不变；`view.log` 中的 `[guide]` 行随之移除，改为 `[voice]` / `[lent]` 行描述导航播报与 ducking。
* **方向盘语音助手长按唤醒 Siri**：车机把方向盘助手键（button 5）报告为按下/长按/松开；按住约 800 ms 后通过 CarPlay 的 `requestSiri`（`siriAction=2`）唤醒 iPhone 上的 Siri，松开时发送 `siriAction=3`；短按不发送，仍由车机自己的蓝牙语音助手处理。（本测试版首次加入，待实车验证；日志为 `[wheel] assistant ...` 与 `[events] requestSiri ...`。）
* 应用版本 `65` / `1.0.23-beta-cn`；`31667039` 软件版本字母 `DB`；本版无新的冷启动封装；网络上传日志尚未包含。

1.0.22-beta-cn 的改动（历史）：

* **车况卡片油耗修复**：平均油耗与瞬时油耗改为通过 `AppSettingLib.dll` 的 `APS_UserDataSetting` 读取（0.1 L/100km，按车机显示单位换算），解决 1.0.21 实车平均油耗一直显示“—”的问题；读不到时仍回退 `QtVictoriaIF.dll` 的油耗字段。
* **车况卡片第三格改为瞬时油耗**：1.0.21 实车反馈“平均车速”在 4 与 200+ km/h 之间跳动、完全不可用；车机不提供当前车速，本版不再显示车速，改为显示瞬时油耗（无读数时显示“—”）。平均车速原始值仍保留在日志中。
* **车况诊断日志**：`view.log` 新增 `[car]` 行，在原始 `value/unit` 或显示值变化时记录一次，便于继续排查车况字段。日志仍通过“保存日志到 U 盘”导出；网络上传尚未包含。
* 应用版本 `63` / `1.0.22-beta-cn`；`31667039` 软件版本字母 `CZ`；本版无新的冷启动封装；包含 1.0.21 的 ducking 与 44.1 kHz 改动。

1.0.21-beta-cn 的改动（历史）：

* **导航播报时压低音乐（ducking），不暂停音乐**：导航 directions 流在 `RG Output` 上播放且真的有声音时，主输出音乐按原音量斜坡压低到 90（约 -9 dB）并继续播放；播报结束（150 ms 防抖）后按 +4/缓冲区恢复原音量。静音或只打开但没有数据的导航流不会压低音乐。通话、语音助手旧路径不变。
* **导航流音质提升**：`stream 101`（directions）的 `audioFormats` 改为只提供 44.1 kHz（原来提供 8 kHz–44.1 kHz，iPhone 会选最低的 8 kHz，像电话音质）；这是上游 PR #29（issue #16）的清晰度修正。播放端仍重采样为 16 kHz 单声道送到 `RG Output`。
* 应用版本 `62` / `1.0.21-beta-cn`；`31667039` 软件版本字母 `CY`；本版无新的冷启动封装。网络上传日志尚未包含。

1.0.20-beta-cn 的改动（历史）：

* **修复音乐播放时打开导航声音中断**：1.0.19 中导航流与音乐共用一个声音线程，且打开导航后会一直收到静音的导航流、持续占用原车导航通道，导致音乐停止。现在 directions 流由独立线程输出到 `RG Output`（16 kHz 单声道，原车导航音量），音乐继续在主输出播放；只有导航流真的有声音时才接管原车导航通道，静音 1.5 秒或无数据 0.6 秒后自动归还。
* 工程模式「原车导航音：开/关」开关（默认开启）与 `view.log` 的 `[guide]` 行保持不变；失败自动回退旧通道。
* 应用版本 `61` / `1.0.20-beta-cn`；`31667039` 软件版本字母 `CX`；本版无新的冷启动封装。

1.0.19-beta-cn 的改动（历史）：

* **原车导航声道**：导航播报与语音识别（非通话、非麦克风占用时）改走原车 CarPlay 的导航源（信息源 21）到 `RG Output`（16 kHz 单声道），使用车机导航音量，不再占用语音助手通道；通话、麦克风和其余声音保持原路径。实现移植自上游 `sound.c`/`guide.c`（`src/guide.h`），读取 `IPILib.dll` 的 `IPI_ExternalInterface`/`IPI_HMIManager`（IHU 3.2 偏移校验），不匹配或车机拒绝时自动回退旧方式。
* **工程模式开关「原车导航音：开/关」**：默认开启（本测试版），关闭时写 `data\guide-off` 持久化；启动过程写 `data\guide.try` 标记，启动中异常退出后下次启动自动暂停尝试，直到把开关关掉再打开。界面会显示「启动中／已就绪／启动失败已回退／上次启动中断」。所有尝试、车机回答与回退都写入 `view.log` 的 `[guide]` 行。
* **已知取舍**：播报期间主画面音乐暂时停住，播报结束恢复；启动失败不影响原有播报方式。网络上传日志留待后续版本。
* 应用版本 `60` / `1.0.19-beta-cn`；`31667039` 软件版本字母 `CW`；本版无新的冷启动封装。

1.0.18-beta-cn 的改动（历史）：

* **合入上游 1.0.16-beta（`fb1a374`）**：无线测试不再把车机联网源切到收音机侧（1.0.14/1.0.15 的 0x30f 源切换已移除，`src/source.h` 只保留“上次测试被中断后把源恢复回 SIM”的修复）；修复双指卡住——手机断开时清空按住的手指触点，避免带到下一次连接；`src/call.h` 相同错误只记一次、轮次日志每分钟最多一条，减少日志刷屏；移除 Qt 触点计数（`src/fingers.h` 及其测试）与 `src/hotspot.h` 的 `again` 重问逻辑。保留本分支定制：无线测试结束时恢复本分支打开的车机热点、giver 主机 ping 记录、报告 `*_prev` 备份与导出、日志轮转等。
* 上游 1.0.16 的其余改动为文档与版本字符串；上游 1.0.13 ～ 1.0.15 的内容已在此前合并。
* 应用版本 `59` / `1.0.18-beta-cn`；`31667039` 软件版本字母 `CV`；本版无新的冷启动封装。

1.0.17-beta-cn 的改动（历史）：

* **修复 AOA 探测日志为 0 字节**：`aoaprobe::record()` 过去用 `0x00000004`（`FILE_APPEND_DATA`）打开日志，WinCE 的 `CreateFileW` 不接受该访问权限，导致 `aoaprobe.txt` 只有 `start()` 建出的空文件、一直写入失败。现改为 `GENERIC_WRITE` 打开、`SetFilePointer(..., FILE_END)` 追加写并 `FlushFileBuffers`；打开/写入失败会记到 `view.log`（`[aoa] cannot ...`）。
* **未检测到 U 盘时禁止保存**：主界面底部「保存日志到 U 盘」与工程模式底部保存按钮在 `stickReady=0` 时禁用并显示“未检测到 U 盘”，插上 U 盘后自动恢复为可点（保存日志到 U 盘 / 已保存 / 保存失败·重试）；「复制屏幕程序到 U 盘」按钮同样在无 U 盘时禁用。工程模式按钮与 AOA 提示文字统一使用「保存日志到 U 盘」这个按钮名。
* **导出更可靠**：`stick::run()` 跳过 0 字节或不存在的源文件（不再在 U 盘留下空文件），写入字节数不一致时删除不完整目标文件并记日志（`[stick] saved/not saved ...`、`[stick] report: x of y files saved`）；无 U 盘时不再产生“无 U 盘·重试”状态（按钮直接禁用），探测结束仅在检测到 U 盘时自动导出。
* 应用版本 `58` / `1.0.17-beta-cn`；`31667039` 软件版本字母 `CU`；本版无新的冷启动封装。

1.0.16-beta-cn 的改动（历史）：

* **车况卡片单位修正**：平均油耗与平均车速改为按车机的实际单位显示——平均油耗按数值判断是否为 0.1 单位（`L/100km`、`km/L` 大于 30，或 `mpg` 大于 100 时保留一位小数，否则为整数），平均车速与续航为整数（与 Lysview 的 `qml/Car.qml`、`view/gauge.c` 解析方式一致）。此前一律除以 10，导致平均车速小了 10 倍、车机给整数平均油耗时也小了 10 倍。门窗/胎压与“正常状态”的比较逻辑不变。
* 应用版本 `57` / `1.0.16-beta-cn`；`31667039` 软件版本字母 `CT`；本版无新的冷启动封装。

1.0.15-beta-cn 的改动（历史）：

* **AOA 探测与 U 盘解耦**：AOA 探测不再依赖 U 盘；探测前把上一份 `aoaprobe.txt` 备份为 `aoaprobe_prev.txt`；探测完成后若检测到 U 盘会自动导出（无需再点保存），未检测到 U 盘时日志保留在车机内，插上 U 盘后随时点 **保存到 U 盘** 即可导出，并可重试。
* **界面提示**：工程模式新增 U 盘状态行（已检测到 / 未检测到及原因）；「AOA 探测」按钮在 CarPlay 连接中或无线测试中会变灰并提示先断开（不再静默忽略点击）；探测中、完成、失败均有对应说明；U 盘保存按钮在无 U 盘 / 失败时显示“无 U 盘·重试 / 保存失败·重试”，首页保存提示同步更新。
* 应用版本 `56` / `1.0.15-beta-cn`；`31667039` 软件版本字母 `CS`；冷启动封装仍用外壳字母 `ZZ`（载荷为 1.0.15）。

1.0.14-beta-cn 的改动（历史）：

* **合入上游 1.0.12-beta（`70811b8`）**：解决 CarPlay 里车机图标显示为空白占位的问题——向 iPhone 的 CarPlay 信息上报 `oemIconVisible`、`oemIconLabel` 与 `oemIcons`（120×120 PNG，`src/icon.h`，由 `icon.py` 生成），图标旁显示名称 `CarPlay+`；点击图标时手机发送 `requestUI`，应用通过 `IPILib.dll` 的 `NotifyRmtCtlEvent` 按原车 Home 键（`cancel`，编号读取自 `\windows\initDB.dat` 的按键表），车机回桌面而 CarPlay 继续运行。按上游说明该功能**尚未实车验证**，键表格式不认识时不会按键。
* **保留本分支全部定制**：中文简洁主界面、隐藏工程模式、车况卡片、磁贴标题修复、AOA 探测、Homebrew 自动登记、冷启动封装、`tools/vbf-version.conf` 字母台账与 `tools/verify_vbf.py`。
* **应用显示名改为 `CarPlay+`**（同一版本 `1.0.14-beta-cn` 重新发布，构建号 `55`）：车机磁贴/界面标题、工程模式标题、iPhone CarPlay 里的 `oemIconLabel`、iPhone 上看到的 AirPlay/iAP2 名称、Homebrew 已安装列表和仓库应用名统一显示为 `CarPlay+`；包 ID、可执行文件名、导出目录名与仓库名保持不变。
* 无 Homebrew 冷启动封装外壳版本字母为 `ZZ`；应用版本 `55` / `1.0.14-beta-cn`；`31667039` 软件版本字母 `CR`（首次发布为 `CQ`）。

1.0.13-beta-cn 的改动（历史）：

* **AOA 探测**：工程模式新增「AOA 探测」按钮（约 90 秒）。点击后：打开车机自带驱动 `AOA1:`；列出车机上全部 USB 设备（`FindFirstDevice`）；在 `DUM0:` ～ `DUM9:` 中寻找安卓手机；通过 `REGISTER` 把手机加入 `aoap.dll` 列表并 `RESET_PORT` 复位端口，等待驱动把手机切换为配件模式（`CONNECTED=1`、驱动应答 `answer=0`）；成功后被动读取手机发来的数据 30 秒并把前 2 KB 以 hexdump 记录。整个过程写入 `data\aoaprobe.txt`，通过主界面「保存日志到 U 盘」导出；结果会显示在工程模式说明行里。
* **只读验证**：本版不发送 Android Auto / CarLife 握手，也不会修改车机文件；若 `AOA1:` 打不开或手机未进入配件模式，日志会写明失败在哪一步。
* 无 Homebrew 冷启动封装外壳版本字母升为 `ZY`；应用版本 `53` / `1.0.13-beta-cn`；`31667039` 软件版本字母 `CP`。

1.0.12-beta-cn 的改动（历史）：

* **车况卡片**：主界面新增原车数据卡片，显示续航里程、平均油耗、平均车速（单位与数值来自车辆；数值无效时显示 `—`），并显示门窗/尾门/天窗、胎压是否与已记录的“正常状态”不一致。数据来自 `QtVictoriaIF.dll`（`QVICIFCarSignal`），每秒刷新一次，仅在主界面显示；未收到车辆数据时提示“未收到车辆数据”。工程模式新增 **记录车况正常状态** 按钮（车辆通电、门窗全关且胎压正常时点一次），基准保存在应用数据目录的 `car-normal` 文件。原车接口没有总里程表、油量百分比和机油数据。
* **仪表地图**：Apple 地图的仪表 URL（`MapUrl` / `MapUrlWhole`）都加了 `maneuverLayout=topAligned`，使导航指示卡尽量靠上；是否生效取决于 iPhone 的 Apple 地图，待实车验证。
* **磁贴标题修复**（沿用 1.0.11 的实现）：桌面磁贴重新向车机提供应用图标与名称。
* 无 Homebrew 冷启动封装外壳版本字母升为 `ZX`；应用版本 `52` / `1.0.12-beta-cn`；`31667039` 软件版本字母 `CO`。

1.0.11-beta-cn 的改动（历史）：

* **合入上游 1.0.2 ～ 1.0.11 的全部改动**：音源列表在手机接入/断开时重建（1.0.2）、仪表盘地图视图列表与选择修复（1.0.3 / 1.0.10 / 1.0.11，含“选择后磁贴不再显示 Loading”）、随车启动重做（1.0.4 ～ 1.0.6，已实车可用）、音乐输出改为媒体输出并可切回旧方式（1.0.7，工程模式新增「音乐：媒体 / 旧方式」按钮）、新的磁贴与设置界面（1.0.8）、DiPO 适配文件收集与四号磁贴/全屏按钮（1.0.5+）。
* **磁贴标题修复**：桌面磁贴（TILE）重新向车机提供应用图标与名称，修复 1.0.1 中车机横幅/磁贴标题时而只剩状态文字、图标和名称不显示的问题；原生标题不可用时由 QML 自绘图标与名称。
* **保留本分支改动**：中文简洁主界面、隐藏工程模式（右下角版本号连点 5 次）、中文运行日志与轮转（`odbiornik`/`bluetooth`/`view.log` 及 `*_prev`）、Homebrew 自动登记（仓库地址改为 `LuSuAllen/SensusCarPlay-CN`）、无 Homebrew 冷启动封装、断开后不再被自动拉回全屏等。
* **界面保持中文**：未合入上游 1.0.8+ 的英文界面；上游新增的「音乐：媒体 / 旧方式」设置并入工程模式按钮。
* 上游的「设置/测试」分页界面没有保留：设置项并入工程模式，测试页内容本来就已在工程模式的九行状态里。

1.0.1-beta-cn 的改动（历史）：

* **按 Home 或打开其他应用后，不再被自动拉回全屏 CarPlay**：1.0.0 中手机连上、或车机屏幕上出现/选中 CarPlay 时，应用会反复把自己切回前台并继续请求全屏（切到 CarPlay Plus 等其他应用一段时间后也会被抢回）。1.0.1 去掉了这些自动抢占：只有点磁贴卡片上的按钮重新打开应用时才允许请求全屏。
* **手机断开后接收器自动停止**：以前接收器会一直运行并持续广播 CarPlay 服务，手机反复回连；1.0.1 在手机断开约 3 秒后停止接收器，不再自动重新等待连接。
* **启动自动连接只在“随车启动”开启时生效**：关闭“随车启动”后，打开应用或车机自动拉起窗口都不会擅自发起连接，需要手动点“连接 CarPlay”；开启“随车启动”时由车机在点火后拉起接收器并自动连接。

1.0.0-beta-cn 的改动（历史）：

* **合入上游 1.0.0-beta 核心**：加入上游 0.14.1 ～ 1.0.0-beta 期间的全部修复与功能（全屏请求更稳、切换音源后窗口重开、方向盘按键、电话、收音机与 CarPlay 互切、CarPlay 磁贴打开本应用、仪表地图更高、DiPO 适配文件复制、随车启动等）。
* **保留本分支的改动**：中文简洁主界面（大状态 + 大按钮 + 一句提示）、桌面文字状态卡片、隐藏式工程模式（主界面右下角版本号连点 5 次进入）、启动后自动发起一次有线连接、首次启动自动登记到 Homebrew 已安装列表（后续可在 Homebrew 内更新）、冷启动封装 VBF、日志轮转与 `*_prev` 备份。
* **工程模式新增**：**随车启动** 开关（对应上游“Start with the car”，开启后接收器会随车机一起启动并等待 iPhone，本项尚未实车验证）；**复制屏幕程序到 U 盘** 按钮（对应上游 DiPO 适配文件的收集，点一次把需要的文件写到 U 盘）。
* **撤销“透明无文字图标”修复**：0.14.5 尝试从 Apple CarPlay 清单中去掉 `enhancedRequestCarUI`，实车反馈无效，1.0.0-beta-cn 已按上游原样保留该项（问题仍未解决）。
* 上游的英文“设置/测试”分页界面没有保留：设置项并入工程模式，测试页内容本来就已在工程模式的九行状态里。

0.14.6 的改动（历史）：

* **全新简洁主界面**：打开应用只看到一个大按钮、一个大状态和一句提示；CarPlay 连接正常时画面全屏显示，看不到应用页面。
* **桌面磁贴**同步改为简洁卡片：标题、状态、说明和一个整行按钮。
* **原工程界面完整保留**：在主界面右下角版本号上连点 5 次进入工程模式，右上角“退出工程模式”返回。

0.14.5 的改动（历史）：

* 界面中文化（全屏页面、状态说明、按钮、磁贴卡片）。
* 桌面磁贴改为文字状态卡片，点击打开全屏；离开全屏后不再被自动拉回全屏。
* 启动时自动发起一次有线连接，插上 iPhone 即用。
* 首次启动时自动把自己的版本登记到 Homebrew 的已安装列表。
* 修正无线测试时误把“车机已连接网络”当成热点关闭状态去开热点的问题。

## 安装与更新

### 先装 Homebrew（车上还没有的话）

CarPlay+ 推荐的安装和更新方式都依赖 Homebrew 应用商店。如果车机应用列表里还没有 **Homebrew**，先装它：

1. 准备一个 **FAT32** 格式的 U 盘，把 Release 里的 `Homebrew_v1.6.0.vbf` 复制到 U 盘**根目录**（不要放进文件夹），并移除 U 盘上其它 `.vbf` 文件。
2. 把 U 盘插到车上，车机会提示 **Gracenote** 软件更新——那就是 Homebrew，确认安装。
3. 安装完成后**保持 U 盘插着**，下车锁车，等 4–5 分钟让车机彻底断电。
4. 重新上车解锁，确认应用列表里出现 **Homebrew** 后，就可以拔出 U 盘。

> `Homebrew_v1.6.0.vbf`（给没有 Homebrew 的车机安装）和 `Homebrew_v1.6.0_update.vbf`（给已有 Homebrew 的车机从 U 盘更新）已放在本仓库的 Release 资产里，原版来自 [aaayd/SPAppstore 1.6.0](https://github.com/aaayd/SPAppstore/releases/tag/1.6.0)，版权归 aaayd，按 PolyForm Noncommercial 1.0.0 许可发布。已有 Homebrew 的车机也可以直接在 Homebrew 内更新。

### 方式一：Homebrew 应用商店（推荐）

在车机打开 **Homebrew（SPAppstore） → Repositories（仓库） → Add repository（添加仓库）**，输入：

```
LuSuAllen/SensusCarPlay-CN
```

或完整地址：

```
https://raw.githubusercontent.com/LuSuAllen/SensusCarPlay-CN/main/spappstore.json
```

添加后刷新，进入 **Apps（应用）** 页即可看到 **CarPlay+**，点 **Install / Update** 安装或更新。仓库清单是根目录的 [spappstore.json](spappstore.json)，安装包在 [packages/](packages/)。

### 方式二：U 盘手动安装（VBF）

1. 从 [Releases](https://github.com/LuSuAllen/SensusCarPlay-CN/releases) 下载 `SensusCarPlay_v1.0.23-beta-cn.vbf`，放到 U 盘任意文件夹（例如 `03_SensusCarPlay\`）。
2. 把 U 盘插到车上，等几秒。
3. 打开 **Homebrew → Repositories（仓库） → Install from USB（从 U 盘安装）**，进入对应文件夹，点该 VBF → **Install**。
4. 安装由车机应用管理器接手，通常当场生效；若提示重启，则重启车机后生效。桌面会多出 CarPlay+ 图标。

`Install from USB` 不检查 part number 和版本字母，不需要联网；Homebrew 会读取 VBF 里的应用本体并自动装好启动图标。

### 方式三：无 Homebrew 的冷启动封装安装（U 盘原生软件更新）⚠️ 待实车验证

> **状态：待验证。** 该 VBF 已构建并通过格式/校验脚本检查，但尚未在车机上实装；欢迎上车测试后反馈结果（或失败提示）。

没有安装 Homebrew 的车机也可以安装：把封装成“软件件更新”格式的 VBF 放到 U 盘根目录，车机会弹出更新提示，确认安装后**下车断电锁车**几分钟，冷启动后应用即被安装。

> **1.0.16 起不再提供新的冷启动封装**（外壳版本字母 `ZZ` 已用尽）；最新可用的冷启动封装是 `SensusCarPlay_v1.0.15-beta-cn_coldstart.vbf`（载荷为 1.0.15，应用版本 56）。

1. 从 [Releases](https://github.com/LuSuAllen/SensusCarPlay-CN/releases) 下载 `SensusCarPlay_v1.0.15-beta-cn_coldstart.vbf`，放到 FAT32 U 盘的**根目录**（不要放进子文件夹，也不要和别的 VBF 同时放根目录）。
2. 把 U 盘插到车机 USB 口，等车机弹出软件更新提示（与官方软件更新相同）→ 确认安装 → 等待完成。
3. 拔掉 U 盘，**下车、熄火锁车**，等 5 分钟以上让车机彻底断电。
4. 重新上车启动，在应用列表/桌面查找 CarPlay+ 并打开。

说明与限制：

* 这个 VBF 沿用社区 App Store 使用的 `31494215` 软件件外壳（VBF 2.5、EXE），载荷为本仓库 1.0.15-beta-cn 的应用包（`0x000000E9.zip`）；软件件版本字母为 `ZZ`（高于 0.14.5 封装的 `HZ`、0.14.6 的 `IA`、1.0.0 的 `IB`、1.0.1 的 `IC`、1.0.11 的 `ZW`、1.0.12 的 `ZX`、1.0.13 的 `ZY` 与 App Store v18 的 `GI`），以避开“已有更新版本”的拒绝。
* 如果车机上 `31494215` 记录的版本已经高于 `ZZ`（或之后装过更高版本），原生更新会拒绝以“已有更新版本”为由的安装，此时只能改用方式一或方式二。
* **此路径尚未在实车上验证**，封装格式参考社区 App Store（OpenSensus）的 VBF；上车测试后请反馈结果。
* 封装与校验脚本在 [tools/coldstart/](tools/coldstart/)：`build_coldstart.py`（由任意可用的 31494215 外壳 + 本仓库应用 zip 重建）与 `verify_coldstart.py`（独立校验 CRC/描述符/应用包）。

### 手动装过之后如何更新

0.14.5 及之后的版本首次启动时会把自身版本（PackageID `0x000000E9`、`versionCode`、构建号）写入 Homebrew 的 `\HDD3\Qt\0x000000C1\data\installed.json`，并带上本仓库地址。只要在 Homebrew 里按方式一添加了 `LuSuAllen/SensusCarPlay-CN` 仓库，就能看到更新并一键升级。

* 如果当前手动安装的是 0.14.4 或更早版本（没有自动登记逻辑），请先用 VBF 安装一次 0.14.6 或更新版本；之后即可在 Homebrew 内更新。
* 在 Homebrew 的 **Installed（已安装）** 里也可以回退旧版本或卸载。

### 版本号

* 应用版本：`app.conf` 的 `Version` / `VersionName`（当前版本 `71` / `1.0.28-beta-cn`）；`31667039` 这一 part 上，本版使用 `DH`（1.0.27 为 `DG`、1.0.26 为 `DF`、1.0.25-beta-cn-fix 为 `DE`、1.0.25 为 `DD`、1.0.24 为 `DC`、1.0.23 为 `DB`、1.0.22 为 `CZ`、1.0.21 为 `CY`、1.0.20 为 `CX`、1.0.19 为 `CW`、1.0.18 为 `CV`、1.0.17 为 `CU`、1.0.16 为 `CT`、1.0.15 为 `CS`、1.0.14 为 `CR`/首次发布 `CQ`、1.0.13 为 `CP`、1.0.12 为 `CO`、1.0.11 为 `CN`、1.0.1 为 `CM`、1.0.0 为 `CL`、0.14.6 为 `CK`、0.14.5 为 `CJ`、0.14.4 为 `CI`，手动改包自用时需要保持递增）。从 Homebrew 仓库安装不检查该字母。当前字母记录在 `tools/vbf-version.conf`（CI 的 Build workflow 也从这里读取）。
* 冷启动封装外壳版本字母：本版**无新的冷启动封装**；最后一个为 1.0.15 的 `ZZ`（1.0.14 也是 `ZZ`、1.0.13 `ZY`、1.0.12 `ZX`、1.0.11 `ZW`、1.0.1 `IC`、1.0.0 `IB`、0.14.5 `HZ`、0.14.6 `IA`、App Store v18 `GI`）。同样记录在 `tools/vbf-version.conf`；`ZZ` 已是两位大写字母的上限，之后冷启动封装需要换新模板或新方案（自动发布任务遇到字母耗尽会停下报告）。
* **请勿随意修改 `PackageID`**（本分支已改为 `0x000000EA`，上游为 `0x000000E9`），它是应用在车机上的身份和目录；修改后会使用新的数据目录（`\HDD3\Qt\0x000000EA\data\`）。

## 使用

1. 插上数据线，打开 CarPlay+（或启动后自动连接）。首次连接按提示在 iPhone 上解锁并允许 CarPlay。
2. 应用启动后会自动开始有线连接；如果没连上，点 **连接 CarPlay**，然后解锁 iPhone 并插线。
3. 回到桌面时磁贴显示状态卡片；点卡片上的按钮回到全屏。
4. 点击底部 **保存日志到 U 盘** 会把运行报告（`odbiornik.txt`、`view.log` 等）写到 U 盘；**清除数据** 会删除应用保存的全部数据，包括已配对手机的密钥。
5. 停止：点 **断开连接 / 停止**，iPhone 重新插拔一次，车机自带 CarPlay 即恢复；如果不行，重启车机。

主界面：**连接 CarPlay / 断开连接 / 重新连接**，上方有车况卡片（续航 / 平均油耗 / 瞬时油耗 + 门·窗与胎压状态），底部 **保存日志到 U 盘** 与版本号。测试无线期间主按钮会变为 **改用有线**（先停测试，结束后自动转有线连接）。

工程模式（主界面右下角版本号连点 5 次进入，右上角“退出工程模式”返回）：九行连接状态；**随车启动** 开关（开/关后接收器下次随车机启动/不再随车启动）；**复制屏幕程序到 U 盘**（无 U 盘时禁用）；**音乐：媒体 / 旧方式**（1.0.7 起的媒体输出，或改回旧方式）；**记录车况正常状态**（车辆通电、门窗全关且胎压正常时点一次）；**AOA 探测**（插上安卓手机后点一次，约 90 秒，不需要 U 盘；结果写到车机内的 `aoaprobe.txt`，探测结束若检测到 U 盘会自动导出，否则插上 U 盘后点底部「保存日志到 U 盘」导出；上一份保留为 `aoaprobe_prev.txt`）；U 盘状态行；**连接 / 重新连接 / 停止**、**保存日志到 U 盘**（无 U 盘时禁用并显示“未检测到 U 盘”，失败时显示“保存失败·重试”）、**清除数据**、**无线测试 / 停止测试**。

### iPhone 连不上时

如果应用一直停在“等待 iPhone”，或者车机报 CarPlay 连接错误，可能是原车 CarPlay 先把 iPhone 抢走了。以下步骤帮助过一位 V60（2020 款，IHU 3.2）车主：

1. 在车机设置里关闭“Apple CarPlay 自动启动”。
2. 插上 iPhone，手动打开一次车机自带的 CarPlay。
3. 拔掉 iPhone。
4. 打开 CarPlay+，点击 **连接 CarPlay**。
5. 此时再插上 iPhone。

这只是绕行办法，不一定每台车都有效。如果无效，请带上车型与年份、IHU 版本、iOS 版本，以及 **工程模式 → 保存日志到 U 盘** 的日志报告到 [本仓库 Issues](https://github.com/LuSuAllen/SensusCarPlay-CN/issues) 反馈。

## 构建

需要 Python 3.9 或更新版本。

```sh
git clone https://github.com/LuSuAllen/SensusCarPlay-CN
cd SensusCarPlay-CN
pip install -r requirements.txt
python build.py
```

产物在 `out/package`。若把 [SPAppstore-SampleRepo](https://github.com/aaayd/SPAppstore-SampleRepo) 放在与本目录同级的 `SPAppstore-SampleRepo` 目录，`build.py` 会顺带生成商店仓库到 `out/repo`（也可用 `repo-tool.py` 手动 `init` / `add` / `check`）。

`python preview.py` 可在电脑上预览界面；`python preview.py --test` 自测按钮与布局（含中文界面、工程模式、车况卡片、AOA 探测按钮与随车启动开关）。

打包 U 盘 VBF（用 SPAppstore 的 `tools/deploy-vbf.py`）：

```sh
python deploy-vbf.py pack out/package out/vbf --part 31667039 --sw-version DE --app-version 1.0.25-beta-cn-fix
python tools/verify_vbf.py out/vbf/SensusCarPlay_v1.0.25-beta-cn-fix.vbf --app-version 68
```

打包无 Homebrew 冷启动封装 VBF（模板可用任意 31494215 外壳，如 `AppStore_v18.vbf` 或之前构建的封装；1.0.16 起外壳字母 `ZZ` 已用尽，下面以 1.0.15 为例）：

```sh
python tools/coldstart/build_coldstart.py \
  --template AppStore_v18.vbf \
  --zip packages/0x000000E9-1.0.15-beta-cn.zip \
  --version ZZ \
  --out SensusCarPlay_v1.0.15-beta-cn_coldstart.vbf
python tools/coldstart/verify_coldstart.py SensusCarPlay_v1.0.15-beta-cn_coldstart.vbf --app-version 56
```

GitHub Release 发布后会自动把同一个 Release 同步到 Gitee 镜像仓库（`.github/workflows/gitee-release.yml`）。需要配置 `GITEE_TOKEN` secret，并可用 `workflow_dispatch` 按 tag 回填历史版本；详见 [docs/gitee-release-sync.md](docs/gitee-release-sync.md)。

## 测试

为 macOS 与 clang 编写，需要 FFmpeg 和 OpenSSL：

```sh
bash tests/run.sh
```

## 目录

| 目录 | 内容 |
|---|---|
| `src/receiver.cpp` | 接收器：会话、地图、仪表、防火墙（不带 Qt） |
| `src/main.cpp`, `qml/` | 应用界面：窗口、中控画面、触摸、声音与麦克风 |
| `src/bluetooth.cpp`, `bluetooth.h` | 无线 CarPlay 路径，独立进程 |
| `src/boot.h` | 随车启动：切换 `ManifestFile.ini` 里的 `ServiceProcessName1` 行 |
| `src/car.h` | 车况：读取 `QtVictoriaIF.dll` 的车辆数据与 `AppSettingLib.dll` 的平均/瞬时油耗，维护“正常状态”基准 |
| `src/home.h`, `src/icon.h`, `icon.py` | 1.0.12 上游：CarPlay 车机图标（120×120 PNG）与点击回桌面（Home 键） |
| `src/aoaprobe.h` | AOA 探测（1.0.13 起，1.0.15 优化日志保存）：验证车机自带 `aoap.dll` 能否把安卓手机切换为 USB 配件模式，只读记录手机数据 |
| `src/full.h` | 全屏请求与磁贴回到全屏的状态机 |
| `src/wheel.h`, `tiles.h`, `route.h`, `present.h`, `reopen.h`, `libraries.h` | 上游 0.16 ～ 1.0.11 加入的按键、磁贴、音源、窗口、仪表选择与 DiPO 文件等功能 |
| `src/hotspot.h`, `places.h` | 车机热点与我们的地址 |
| `src/call.h`, `dns.h` | 在热点中寻找手机并请求连接 |
| `src/shared.h` | 两个进程共享的内存 |
| `tests/` | 模拟手机与车机 |
| `host/`, `ihu/`, `tools/` | 车机编译所需 |
| `tools/coldstart/` | 无 Homebrew 冷启动封装 VBF 的构建与校验 |

## 已知问题与后续

* **iPhone 无线 CarPlay：** 仍未打通，详见上方状态表；欢迎反馈日志（请先自行检查后再发）。
* **无线 CarPlay 透明图标**：车机应用列表里原车 CarPlay 旁边仍可能出现一个透明无文字图标；0.14.5 的 `enhancedRequestCarUI` 改动无效，已撤销，问题待查。
* **CarPlay 车机图标（上游 1.0.12）**：仍待实车验证；若车机的按键表格式不被识别，点击车机图标不会有反应（日志中会有 `[home]` 提示）。
* **随车启动**：使用上游 1.0.11 的实现（上游 1.0.6 已实车验证）；如遇异常可在工程模式关闭，或在 U 盘根目录放名为 `SensusCarPlay-off*` 的文件后重启车机。
* **电话与语音**：上游 0.21.0 起支持电话；车机同时用蓝牙占用同一通话时麦克风是否无声待验证；ChatGPT 等语音应用未完全验证。
* **车况卡片**：续航、门窗、胎压依赖车机 `QtVictoriaIF.dll`，平均/瞬时油耗优先依赖 `AppSettingLib.dll`（`APS_UserDataSetting`，0.1 L/100km，按车辆单位换算），不同车型/配置下部分字段可能为 0 或无效（会显示 `—`）。平均油耗读不到时退回 `QtVictoriaIF.dll` 的字段。车机不提供当前车速；`QtVictoriaIF.dll` 的平均车速在 1.0.21 实车上于 4 与 200+ km/h 之间跳动，现已不显示，只写入 `view.log`。门窗/胎压需先在工程模式记录“正常状态”，否则只显示“未记录正常状态”。
* **车况日志**：`view.log` 里 `[car] units f/s/d raw af/as/fn/range … settings af/fn … shown af/fn unit flags` 一行在原始值或显示值变化时写一次。`as` 是 `QVICIFCarSignal` 的平均车速原始值，`units` 居中为车速单位；需要排查时提供包含这些行的日志。
* **AOA 探测 / 有线 CarLife+**：目前只是技术验证，不发送 CarLife 协议、不会显示手机画面；请将 `aoaprobe.txt` 反馈以决定下一步。手机在 AOA 配件模式下不能当 U 盘使用，日志只能先在车机内，插 U 盘后点击「保存到 U 盘」导出。参考项目 `SensusAndroidAutoPlus`（aaayd，GPL-3.0）仅供思路与接口核对，未直接复制其代码。
* **其它车型：** 请告知 IHU 版本与日志中“the radio's CarPlay is another one”的校验值；请勿上传车机文件。

## 参与改进（欢迎车友/朋友一起动手）

这个项目不少改动都借助了 AI。如果你或身边懂一点编程的朋友愿意帮忙修 Bug、补功能、验证新车型、整理文档，不需要车在身边，也不一定要自己写代码：把提示词整篇复制给 Codex / ChatGPT / Claude Code 等 AI 编程 Agent，它会按仓库规范在**同一个仓库里优先开一个新分支**（用你的名字或要修的 bug/功能命名），复现问题、改代码、跑本地验证，然后帮你提交 Pull Request（PR）。

**完整提示词：** [docs/ai-contributor-prompt.md](docs/ai-contributor-prompt.md)（打开后整篇复制，最后一节填上要修的问题或要做的功能）

也可以直接对 AI 说：

```text
请读取本仓库的 docs/ai-contributor-prompt.md，按其中的要求完成下面的任务：<在这里写要修的问题或要加的功能>
```

**流程：**

1. AI 按提示词在仓库里复现、修改并本地验证，给出验证证据；
2. **不需要 Fork，直接在同一个仓库工作**：AI 会从最新的 `main` 开一个新分支，分支名用**你的名字**或**要修的 bug/功能**命名（例如 `alice/fix-xxx`、`bob/feature-xxx`），把改动推送到这个分支；不要直接推 `main`（如果还没有推送权限，可以先在 Issue 里说一声，由 LuSuAllen 把你加为仓库协作者）；
3. 在 GitHub 上从你的分支向 `LuSuAllen/SensusCarPlay-CN` 的 `main` 提交 PR，写清问题、改法、测试输出和是否上过真车；
4. **我同意后才会合入 `main`**：由 LuSuAllen 审核 PR；审核通过后，维护者会在发布新版本号时把这些修改并入 `main`。合并只看代码、验证证据和风险，不看关系；有价值的修改都会保留贡献者署名和感谢，合并后你的分支可以删除。

**审核时重点看：**

* 改 QML 必须通过 `python tests/qml51.py`（车机是 Qt 5.1.1），不能破坏现有构建和测试；
* 保留本分支既有特性（中文界面、磁贴与车况卡片等），不要在对齐上游时覆盖掉；
* 不修改 `app.conf` 版本号、`spappstore.json`、安装包等发布资产（除非任务本身就是发布）；
* 不提交车机私有文件、固件、VBF、日志、DLL 或任何账号密钥；
* 涉及真车刷写的改动要写清验证情况和风险，未经车主同意不得操作真实车辆。

遇到问题请在 GitHub Issue 里贴日志和复现步骤（先自行检查并删除个人隐私/车辆信息）。不熟悉 Git 的朋友也可以直接把 diff 或改好的文件交给维护者整理 PR。

## 许可

[GNU General Public License v3.0 or later](LICENSE)，按相同许可和附带源码的方式使用、修改和分发，不附带担保。

部分组件有各自许可，均兼容，见 [NOTICE.txt](NOTICE.txt)。

| 部分 | 来源 | 许可 |
|---|---|---|
| 协议 | [LIVI](https://github.com/f-io/LIVI), Lasse Heitgres | GPL-3.0-or-later |
| 声音、麦克风、仪表、防火墙布局、蓝牙、`ihu/` 构建工具 | [SensusAndroidAutoPlus](https://github.com/aaayd/SensusAndroidAutoPlus), aaayd | GPL-3.0 |
| `ihu/openihu/` | [OpenIHU](https://github.com/x119/OpenIHU), X119 | MIT ([LICENSE-sdk.txt](LICENSE-sdk.txt)) |
| `host/`, `src/main.cpp`, `tools/` | sensus-apps, AYastrebov | MIT ([LICENSE-host.txt](LICENSE-host.txt)) |
| `third_party/bearssl/` | [BearSSL](https://bearssl.org), Thomas Pornin | MIT |

## 致谢

**基于 Lasse Heitgres 的 LIVI（https://github.com/f-io/LIVI）。** 没有它就没有接收器。

感谢 **aaayd** 的仪表与声音以及 Homebrew（[SPAppstore](https://github.com/aaayd/SPAppstore)，PolyForm Noncommercial 1.0.0）、**X119** 的 OpenIHU、**AYastrebov** 的应用宿主、**sls13n** 对 Qt 接口的研究，以及 **nis057489**（[Sensus-CarPlay-Core](https://github.com/nis057489/Sensus-CarPlay-Core)）提供的 `DiPO.exe` 校验值。本项目独立开发，不隶属于上述任何项目，也未获其背书。

## 请作者喝杯咖啡

这个项目按 GPL-3.0 完全开源，源码和安装包都可以免费使用，Issues 反馈和交流也永远免费，赞助完全自愿。

如果你用我的分支省事了，或者想支持我继续投入时间和 AI 算力去调 iPhone 无线 CarPlay、优化安卓无线体验，可以扫码请我喝杯咖啡。金额随意，不附带任何优先级承诺，每一份支持都是继续折腾的动力。

| 微信赞赏码 | 支付宝（个人） | 支付宝（经营，支持信用卡 / 花呗） |
|---|---|---|
| <img src="sponsor.jpg" alt="微信赞赏码" width="230" /> | <img src="sponsor-alipay.jpg" alt="支付宝个人收款码" width="230" /> | <img src="sponsor-alipay-business.jpg" alt="支付宝经营收款码" width="230" /> |

微信、支付宝任选其一即可；没有微信支付习惯的话用支付宝扫码也行。
