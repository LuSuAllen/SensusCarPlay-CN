# CarLife 有线 AOA 阶段 0 PC 验证脚本

> 目标：在**改动车机 WinCE 代码之前**，先用 PC 当 USB Host（直接走标准 USB AOA Bulk，不经过车机 `aoap.dll`），验证你的**小米/红米手机 CarWith 里的「CarLife 连接」**能否在 USB AOA 配件模式下跑通 CarLife 协议、拿到 H.264 画面、PCM 声音和触控回传，并留下原始报文基线供后续车机移植对照。

## 已验证 / 未验证边界

- 脚本已在 PC 完成离线回环自测（`--self-test`）：外层 8 字节分两次 Bulk OUT 写入、内层 8/12 字节帧头、跨包/粘包重组与坏帧重同步、小米 4.1 握手（MD5 挑战应答 + RSA-2048 公钥交换 + AES-ECB 加解密）与 3.0 明文握手、触控/按键帧格式。
- **尚未在真实手机上实测**：需要按下面步骤插手机执行，把生成的输出目录或日志带回来分析。

## 1. 环境准备

本机当前 Python 环境已安装好依赖：`pyusb`、`libusb-package`（自带 `libusb-1.0.dll`，无需装 Visual Studio）、`cryptography`。电脑上已检测到 `ffmpeg` / `ffplay`，脚本会自动抽取首帧截图 `first_frame.png` 和拼图 `contact_sheet.png`。

如果换电脑或换 Python 环境，执行：

```bash
python -m pip install pyusb libusb-package cryptography
```

## 2. Windows 必须做：Zadig 绑定 WinUSB 驱动

PyUSB/libusb 在 Windows 上不能直接读写系统默认驱动（如 ADB 驱动、MTP 驱动）的设备。需要用 [Zadig](https://zadig.akeo.ie/) 给手机接口绑定 **WinUSB**。

**共两个时刻需要绑驱动**（都是只改电脑驱动，不改手机系统）：

1. **普通模式（切 AOA 之前）**：
   - 手机正常通过 USB 插到电脑（能充电/MTP 状态即可，**不需要开启 USB 调试**，CarLife 走纯 AOA Bulk，不走 ADB 端口转发）。
   - 打开 Zadig → 菜单 `Options` → 勾选 `List All Devices`。
   - 找到你的手机（**核对 USB ID，小米通常是 `VID 2717`**，产品名带 `Mi` / `REDMI` / `Xiaomi` 或 ADB/MTP；**千万不要选 Corsair 键盘鼠标、AURA 灯控或 REDMI 电脑音箱**）。如果是复合设备有多个 Interface，选带 `Interface 0` 或厂商私有接口的那一项。
   - 驱动框选 `WinUSB (v6.x)` → 点 `Replace Driver`。
2. **配件模式（手机重枚举成 `18d1:2d01` 之后）**：
   - 跑 `--aoa-only` 或首次跑主流程时，脚本会输出 `Accessory device: 18d1:2d01` 并提示打不开 bulk interface——这是预期的，因为新枚举出来的设备还没绑 WinUSB。
   - 立刻再打开 Zadig → `List All Devices` → 找到 `18d1:2d01`（或 `18d1:2d00`）的 **Interface 0**（**别动 Interface 1 的 ADB 接口**）→ 选 `WinUSB` → `Replace Driver`。
   - 绑好后重新运行脚本；如果手机仍停在配件模式，加 `--skip-switch` 跳过重复 AOA 切换直接打开配件口。

**测完恢复原样**：在设备管理器里找到对应设备 → 卸载设备（勾选“删除此设备的驱动程序软件”）→ 拔插数据线，Windows 会自动装回原来的手机驱动。注意：配件模式下手机本身不能当 U 盘用。

## 3. 小米手机端准备

1. 保持手机亮屏解锁，打开 **CarWith**（建议首次测试时把 CarWith 留在前台，避免 HyperOS 后台限制引擎状态）。
2. 进入 CarWith 内的 **「CarLife 连接」** 入口（不同 CarWith 版本叫法略有差异：一般在「连接车辆 / 融合桌面 / 连接方式」里选 CarLife 或百度 CarLife 连接；CarWith 也提供 `com.miui.carlink/.castfwk.usb.CarlifeAdbActivity` 页面入口，名字虽带 Adb 但实际起的是 CarLife 通道）。
3. 切配件模式时，手机屏幕上可能弹出 **“USB 配件”授权/打开方式提示**（问是否允许访问配件，或打开哪个应用处理），勾选允许并选择 **CarWith / CarLife**。若手机停在弹窗不动，脚本握手会卡在等待版本应答——看手机屏幕点确认即可。
4. 只插 **一台** 手机到电脑 USB 口（建议用数据线直连电脑后置 USB，不要用扩展坞）。

## 4. 推荐执行顺序

在仓库根目录 `E:\sensus_carplay` 下执行：

```bash
# 0) 离线自测（不插手机也可跑）
python tools/carlife_probe/probe_carlife_usb.py --self-test

# 1) 查看电脑识别到的 USB 设备 VID:PID
python tools/carlife_probe/probe_carlife_usb.py --list

# 2) 只验证 AOA 切换与端点描述符（不发 CarLife 协议，最安全的第一步）
#    若有多候选提示，加 --vid 0x2717
python tools/carlife_probe/probe_carlife_usb.py --aoa-only

# 3) 正式验证：默认 auto = 先试小米 4.1（MD5 + RSA/AES），若手机明确拒绝版本号则重进配件模式回退 3.0
#    出画面后持续跑 60 秒，3 秒后自动点击画面中心，并自动保存截图拼图
python tools/carlife_probe/probe_carlife_usb.py --duration 60 --tap 640,360 --live
```

- `--live` 会打开 `ffplay` 实时窗口播放收到的裸 H.264（首次播放可能需要等首个 IDR 关键帧）。
- 不加 `--duration` 时一直运行到按 `Ctrl+C` 或在终端输入 `q` 回车。
- 运行中可以在终端实时输入指令手动测触控/按键：
  - `t 640 360` 回车：在坐标 `(640,360)` 点一下（模拟手指按下 80ms 后抬起）；
  - `m 500 360` / `u 500 360`：移动 / 抬起；
  - `k 1`：发硬按键消息 `0x68008`（方控码值按 CarLife 定义测试）；
  - `q`：退出并生成截图与汇总。
- 想对比经典 3.0 明文协议：`python tools/carlife_probe/probe_carlife_usb.py --protocol 3.0 --duration 45`。

## 5. 产物与 Go / No-Go 验收标准

每次运行在 `out/carlife-probe/<时间戳>/` 生成（`out/` 已在 `.gitignore` 中忽略）：

| 文件 | 用途 |
|---|---|
| `probe.log` | 完整 AOA 切换、重枚举 VID/PID、Bulk 端点地址/包长、收发消息 ID（hex）、音频格式、心跳与计数器日志 |
| `video.h264` | 解密后的 H.264 Annex B 裸流 |
| `first_frame.png` / `contact_sheet.png` | ffmpeg 抽取的首帧与每 20 帧抽样的 4×4 拼图（验证画面真的在动，不是卡死首帧） |
| `media.pcm` / `tts.pcm` | 媒体音乐与导航播报 PCM 原始文件（配合日志里的采样率/声道用 ffplay 播放，例如 `ffplay -f s16le -ar 48000 -ch_layout stereo media.pcm`） |
| `usb_rx_raw.bin` / `usb_tx_raw.bin` | **未经解析的原始 USB Bulk 字节流**，后续用来对照车机 `aoap.dll` 的 `ReadFile`/`WriteFile` 行为 |

**阶段 0 通过（Go）判定：**
1. AOA `GET_PROTOCOL` 返回 ≥ 1，发 `Baidu`/`CarLife`/`1.0.0` 后手机重枚举为 `18d1:2d00/2d01` 并找到 Bulk IN/OUT；
2. 握手走到 `ENCODER_CONFIRMED`（4.1 需依次看到 `PHONE_ADMITTED`、`ENCRYPT_READY`），日志出现 `FIRST_VIDEO` 且持续增长；
3. `contact_sheet.png` 能看到 CarLife 画面且多格画面有变化，发 `t x y` 后车机画面有响应（`probe.log` 记了 `TOUCH tap sent`）；
4. `probe.log` 里 `usb_rx_raw.bin` 的前几十个字节符合 `00 00 00 01 ...`（8 字节外层头）结构、`resync` 计数为 0 或极少——证明原始 Bulk 流就是标准 CarLife 外层帧。

**常见卡点排查：**

| 现象 | 大概率原因与处理 |
|---|---|
| `GET_PROTOCOL failed` / `Access denied` | 第 2 步普通模式的 WinUSB 没绑对，或手机被别的程序（如手机助手/ADB 占用软件）独占；关掉手机助手重试 |
| `Multiple USB candidates` | 按提示加 `--vid 0x2717`（小米 VID）指定 |
| 一直 `VERSION_TIMEOUT` / 零响应 | 看手机屏幕是否有未点的「USB 配件」授权弹窗；或 CarWith 的「CarLife 连接」页面未激活/已退出，手机端手动进入连接页再试 |
| 4.1 收到 `VERSION_REJECTED_41` | 手机端只收 3.0，用 `--protocol 3.0`（脚本 auto 也会尝试回退；USB 若因上次会话残留无响应，拔插数据线让手机重新进配件模式后重跑即可，不要加 `--skip-switch`） |
| 收到帧但 `bad_frames` / `resync` 暴涨 | 保存 `usb_rx_raw.bin` 前 2KB 发回来分析（极个别固件有短读或前置字节） |

## 6. 通过后下一步（车机 `aoap.dll` 映射）

PC 阶段验证通过后，车机侧把 `PyUsbLink` 换成 `AOA1:` 的 `ReadFile`/`WriteFile`（即现有 `src/aoaprobe.h` 的驱动句柄），保持 `UsbBus` 的“外层头与内层体分两次写、累积缓冲拆外层帧”逻辑完全不变：
- 车机 `aoaprobe.h` 目前 `g_phone` 没填 `maker`/`name`，移植时必须按 `aoap.dll` 能接受的字段把配件身份设为 `Baidu` / `CarLife` / `1.0.0`；
- 对比 PC 的 `usb_rx_raw.bin` 与车机 `aoap.dll` 读到的原始字节，若 `aoap.dll` 自动剥掉了或额外加了 USB 帧头/包边界，按对照结果在 `UsbBus` 前加一层适配；
- 若 `aoap.dll` 根本不允许 `Baidu/CarLife` 配件身份（只认 AA），那阶段 1 再回退评估无线 Wi-Fi TCP 承载（会话状态机 `HandshakeCore` 可以直接复用，只换底层传输）。
