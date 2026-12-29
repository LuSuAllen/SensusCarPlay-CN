# 无 Homebrew 冷启动封装 VBF

把 `SensusCarPlay` 的应用 zip 装进 `31494215`（SpeechDB）软件件外壳，做成车机原生“软件更新”能识别的 VBF：U 盘根目录放这个文件 → 车机弹出更新提示 → 安装 → 下车断电锁车 → 冷启动后 IHU 从 `HDD7\apl\0x000000E9.zip` 安装应用。

外壳格式与社区 App Store（OpenSensus）的 `AppStore_v18.vbf` 相同；本仓库只替换载荷 zip（`0x000000E9.zip`）、相应长度/CRC 与版本字母，其余文件与字段保持原样。

## 用法

```sh
python tools/coldstart/build_coldstart.py \
  --template AppStore_v18.vbf \
  --zip packages/0x000000E9-1.0.15-beta-cn.zip \
  --version ZZ \
  --out SensusCarPlay_v1.0.15-beta-cn_coldstart.vbf
python tools/coldstart/verify_coldstart.py SensusCarPlay_v1.0.15-beta-cn_coldstart.vbf
```

参数：

* `--template`：任意可用的 `31494215` 外壳 VBF（如 App Store v18），需含 4 个模块与 4 个文件条目。
* `--zip`：`packages/` 下本仓库的应用包（或 `out/repo` 的对应 zip）。
* `--version`：两个大写字母，必须高于车机已记录的 `31494215` 版本（原始 App Store 模板 `GI`；本仓库 0.14.5 为 `HZ`、0.14.6 为 `IA`、1.0.0 为 `IB`、1.0.1 为 `IC`；车机装过 App Store v18 后记录已到 `ZV`，1.0.11 用 `ZW`，1.0.12 用 `ZX`，1.0.13 用 `ZY`，1.0.14 起用 `ZZ`——两位大写字母已到上限，1.0.15 仍用 `ZZ` 并更新了载荷）。
* `--app-version`：校验时要求 zip 内 `ManifestFile.ini` 的 `ApplicationVersion`（`verify_coldstart.py` 默认 `56`，可用 `--app-version` 覆盖）。

## 安装步骤（写入 README 的方式三）

1. VBF 放 FAT32 U 盘根目录（不要放子目录）。
2. 插车机 USB，按屏幕提示确认软件更新并等待完成。
3. 拔 U 盘，下车熄火锁车 ≥ 5 分钟。
4. 重新上车启动，打开 SensusCarPlay。

**尚未实车验证**：外壳本身是常被社区 App Store 使用的软件件；若车机记录的 `31494215` 版本高于本版 `ZZ`，会以“已有更新版本”拒绝。
