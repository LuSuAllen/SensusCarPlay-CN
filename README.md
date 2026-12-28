# SensusCarPlay

沃尔沃 Sensus 车机（IHU 3.2，Windows CE 7）上的自研 CarPlay 接收器：中控整屏 CarPlay，同时把手机地图和导航指示投到仪表盘。

它不是放大或复制原车 CarPlay，而是一个与车机自带 CarPlay 并行运行的第二个接收器：自己与 iPhone 配对，并向手机请求两块屏幕。

* **中控画面：** 748 × 856 像素（原来 748 × 480），支持触摸。回到桌面时磁贴显示一张状态卡片（不再是压扁的画面），点整张卡片打开全屏。
* **仪表地图：** 独立的 640 × 480 地图，无闪烁；中控显示别的应用时仪表仍保留。由手机决定画什么，Apple 地图与 Google 地图都会带导航指示。
* **声音：** 音乐与 Siri 走车机扬声器和麦克风。
* **不留痕迹：** 不修改车机文件和设置；内存中的改动在结束时复原，重启后消失。
* **运行报告：** 可保存到 U 盘，不含姓名、地址或密钥。

本仓库是 [klusekP/SensusCarPlay-Source](https://github.com/klusekP/SensusCarPlay-Source) 的社区分支，由 [LuSuAllen](https://github.com/LuSuAllen) 维护，在 0.14.4 基础上做了 0.14.5 / 0.14.6 版本的界面、中文与安装更新改进。工作原理见 [docs/how-it-works.md](docs/how-it-works.md)。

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
| 仪表地图与导航指示 | 可用 |
| 音乐、Siri | 可用 |
| 原车 CarPlay 不再报“Apple CarPlay 连接错误” | 可用 |
| 无线 CarPlay（iPhone） | **实验性，目前不成功**：iPhone 会打开我们的蓝牙服务、完成 iAP2 与芯片认证并拿到热点与连接地址，但至今没有向接收器 52100 端口发起 TCP 连接（0.11.1 / 0.14.4 日志均已确认） |
| 无线 CarPlay（安卓 HyperCar / CarWith） | 可用：需在安卓 HyperCar 中允许蓝牙访问热点共享，几轮后车机会拿到手机共享的 172.20.10.x 地址并连上（测试机 小米 17 Pro / HyperOS 4，CarWith 模式） |
| 无 Homebrew 冷启动封装安装（31494215 外壳 VBF） | **待实车验证**：已构建并校验，尚未在车机上安装测试；若车机记录的 31494215 版本高于 IA 会被“已有更新版本”拒绝 |
| 电话、ChatGPT 等语音应用 | 未完全验证 |
| 其它车型 / IHU 版本 | 未验证 |

0.14.6 的改动：

* **全新简洁主界面**：打开应用只看到一个大按钮、一个大状态和一句提示，不再直接展示调试信息；CarPlay 连接正常时画面全屏显示，看不到应用页面。
* **桌面磁贴**同步改为简洁卡片：标题、状态、说明和一个整行按钮，不再挤在角落。
* **原工程界面完整保留**：在主界面右下角「v0.14.6」上连点 5 次进入工程模式，右上角「退出工程模式」返回。调试行、连接/保存到 U 盘/清除数据/无线测试等按钮都在那里。
* 主界面底部直接提供「保存日志到 U 盘」入口，无需进入工程模式。

0.14.5 的改动：

* 修复原车 CarPlay 连接后出现的一个“透明无文字图标”（从 Apple CarPlay 声明中去掉了 `enhancedRequestCarUI`）。
* 桌面磁贴改为文字状态卡片，点击打开全屏；离开全屏后不再被自动拉回全屏。
* 界面中文化（全屏页面、状态说明、按钮、磁贴卡片）。
* 启动时自动发起一次有线连接，插上 iPhone 即用；已有会话运行时不会重复启动。
* 首次启动时自动把自己的版本登记到 Homebrew 的已安装列表，之后可在 Homebrew 中从本仓库接收更新。
* 修正了无线测试时误把“车机已连接网络”当成热点关闭状态去开热点的问题。

## 安装与更新

### 方式一：Homebrew 应用商店（推荐）

在车机打开 **Homebrew（SPAppstore） → Repositories（仓库） → Add repository（添加仓库）**，输入：

```
LuSuAllen/SensusCarPlay-Source
```

或完整地址：

```
https://raw.githubusercontent.com/LuSuAllen/SensusCarPlay-Source/main/spappstore.json
```

添加后刷新，进入 **Apps（应用）** 页即可看到 **SensusCarPlay**，点 **Install / Update** 安装或更新。仓库清单是根目录的 [spappstore.json](spappstore.json)，安装包在 [packages/](packages/)。

### 方式二：U 盘手动安装（VBF）

1. 从 [Releases](https://github.com/LuSuAllen/SensusCarPlay-Source/releases) 下载 `SensusCarPlay_v0.14.6-alpha.vbf`，放到 U 盘任意文件夹（例如 `03_SensusCarPlay\`）。
2. 把 U 盘插到车上，等几秒。
3. 打开 **Homebrew → Repositories（仓库） → Install from USB（从 U 盘安装）**，进入对应文件夹，点该 VBF → **Install**。
4. 安装由车机应用管理器接手，通常当场生效；若提示重启，则重启车机后生效。桌面会多出 SensusCarPlay 图标。

`Install from USB` 不检查 part number 和版本字母，不需要联网；Homebrew 会读取 VBF 里的应用本体并自动装好启动图标。

### 方式三：无 Homebrew 的冷启动封装安装（U 盘原生软件更新）⚠️ 待实车验证

> **状态：待验证。** 该 VBF 已构建并通过格式/校验脚本检查，但尚未在车机上实装；欢迎上车测试后反馈结果（或失败提示）。

没有安装 Homebrew 的车机也可以安装：把封装成“软件件更新”格式的 VBF 放到 U 盘根目录，车机会弹出更新提示，确认安装后**下车断电锁车**几分钟，冷启动后应用即被安装。

1. 从 [Releases](https://github.com/LuSuAllen/SensusCarPlay-Source/releases) 下载 `SensusCarPlay_v0.14.6-alpha_coldstart.vbf`，放到 FAT32 U 盘的**根目录**（不要放进子文件夹，也不要和别的 VBF 同时放根目录）。
2. 把 U 盘插到车机 USB 口，等车机弹出软件更新提示（与官方软件更新相同）→ 确认安装 → 等待完成。
3. 拔掉 U 盘，**下车、熄火锁车**，等 5 分钟以上让车机彻底断电。
4. 重新上车启动，在应用列表/桌面查找 SensusCarPlay 并打开；首次打开会自动发起有线连接。

说明与限制：

* 这个 VBF 沿用社区 App Store 使用的 `31494215` 软件件外壳（VBF 2.5、EXE），载荷为本仓库 0.14.6 的应用包（`0x000000E9.zip`）；软件件版本字母为 `IA`（高于此前 0.14.5 封装的 `HZ` 与 App Store v18 的 `GI`），以避开“已有更新版本”的拒绝。
* 如果车机上 `31494215` 记录的版本已经高于 `IA`（或之后装过更高版本），原生更新会拒绝以“已有更新版本”为由的安装，此时只能改用方式一或方式二。
* **此路径尚未在实车上验证**，封装格式参考社区 App Store（OpenSensus）的 VBF；上车测试后请反馈结果。
* 封装与校验脚本在 [tools/coldstart/](tools/coldstart/)：`build_coldstart.py`（由任意可用的 31494215 外壳 + 本仓库应用 zip 重建）与 `verify_coldstart.py`（独立校验 CRC/描述符/应用包）。

### 手动装过之后如何更新

0.14.5 及之后的版本首次启动时会把自身版本（PackageID `0x000000E9`、`versionCode`、构建号）写入 Homebrew 的 `\HDD3\Qt\0x000000C1\data\installed.json`，并带上本仓库地址。只要在 Homebrew 里按方式一添加了 `LuSuAllen/SensusCarPlay-Source` 仓库，就能看到更新并一键升级。

* 如果当前手动安装的是 0.14.4 或更早版本（没有自动登记逻辑），请先用 VBF 安装一次 0.14.6；之后即可在 Homebrew 内更新。
* 在 Homebrew 的 **Installed（已安装）** 里也可以回退旧版本或卸载。

### 版本号

* 应用版本：`app.conf` 的 `Version` / `VersionName`（当前 `30` / `0.14.6-alpha`）。
* VBF 软件版本字母：`31667039` 这一 part 上，本版使用 `CK`（0.14.5 为 `CJ`，0.14.4 为 `CI`，手动改包自用时需要保持递增）。从 Homebrew 仓库安装不检查该字母。
* **请勿修改 `PackageID`**（`0x000000E9`），它是应用在车机上的身份和目录。

## 使用

1. 插上数据线，打开 SensusCarPlay（或启动后自动连接）。首次连接按提示在 iPhone 上解锁并允许 CarPlay。
2. 应用启动后会自动开始有线连接；如果没连上，点 **连接**，然后解锁 iPhone 并插线。
3. 回到桌面时磁贴显示状态卡片；点卡片上的按钮回到全屏。
4. 点击底部 **保存日志到 U 盘** 会把运行报告（`odbiornik.txt`、`view.log` 等）写到 U 盘；**清除数据** 会删除应用保存的全部数据，包括已配对手机的密钥。
5. 停止：点 **停止**，iPhone 重新插拔一次，车机自带 CarPlay 即恢复；如果不行，重启车机。

主界面：**连接 CarPlay / 断开连接 / 重新连接**，底部 **保存日志到 U 盘** 与版本号。测试无线期间主按钮会变为 **改用有线**（先停测试，结束后自动转有线连接）。

工程模式（右下角版本号连点 5 次进入，右上角「退出工程模式」返回）：**连接 / 重新连接 / 停止**、**保存到 U 盘**、**清除数据**、**无线测试 / 停止测试**，以及九行连接状态。

## 构建

需要 Python 3.9 或更新版本。

```sh
git clone https://github.com/LuSuAllen/SensusCarPlay-Source
cd SensusCarPlay-Source
pip install -r requirements.txt
python build.py
```

产物在 `out/package`。若把 [SPAppstore-SampleRepo](https://github.com/aaayd/SPAppstore-SampleRepo) 放在与本目录同级的 `SPAppstore-SampleRepo` 目录，`build.py` 会顺带生成商店仓库到 `out/repo`（也可用 `repo-tool.py` 手动 `init` / `add` / `check`）。

`python preview.py` 可在电脑上预览界面；`python preview.py --test` 自测按钮与布局。

打包 U 盘 VBF（用 SPAppstore 的 `tools/deploy-vbf.py`）：

```sh
python deploy-vbf.py pack out/package out/vbf --part 31667039 --sw-version CK --app-version 0.14.6-alpha
```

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
| `src/hotspot.h`, `places.h` | 车机热点与我们的地址 |
| `src/call.h`, `dns.h` | 在热点中寻找手机并请求连接 |
| `src/shared.h` | 两个进程共享的内存 |
| `tests/` | 模拟手机与车机 |
| `host/`, `ihu/`, `tools/` | 车机编译所需 |
| `tools/coldstart/` | 无 Homebrew 冷启动封装 VBF 的构建与校验 |

## 已知问题与后续

* **iPhone 无线 CarPlay：** 仍未打通，详见上方状态表；欢迎反馈日志（请先自行检查后再发）。
* **电话：** 车机同时用蓝牙占用同一通话时麦克风基本无声，尚未解决。
* **语音应用**（ChatGPT 等）：未完全验证。
* **上车自动打开：** 0.14.5 已做到应用启动后自动发起有线连接；应用本身的开机自启需要车机侧触发（如 Homebrew 的“随车启动”功能）。
* **方向盘按键、倒车影像、夜间模式：** 待验证（播放/上一曲/下一曲按钮已支持）。
* **其它车型：** 请告知 IHU 版本与日志中“the radio's CarPlay is another one”的校验值；请勿上传车机文件。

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

感谢 **aaayd** 的仪表与声音、**X119** 的 OpenIHU、**AYastrebov** 的应用宿主、**sls13n** 对 Qt 接口的研究，以及 **nis057489**（[Sensus-CarPlay-Core](https://github.com/nis057489/Sensus-CarPlay-Core)）提供的 `DiPO.exe` 校验值。本项目独立开发，不隶属于上述任何项目，也未获其背书。
