# 构建、打包与发布

> 本文档由 [README](../README.md) 迁出。基础的克隆、构建、预览与测试命令见 [README「构建与测试」](../README.md#构建与测试)。

## 商店仓库产物

产物在 `out/package`。若把 [SPAppstore-SampleRepo](https://github.com/aaayd/SPAppstore-SampleRepo) 放在与本目录同级的 `SPAppstore-SampleRepo` 目录，`build.py` 会顺带生成商店仓库到 `out/repo`（也可用 `repo-tool.py` 手动 `init` / `add` / `check`）。


## 打包 U 盘 VBF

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

## Gitee Release 同步

GitHub Release 发布后会自动把同一个 Release 同步到 Gitee 镜像仓库（`.github/workflows/gitee-release.yml`）。需要配置 `GITEE_TOKEN` secret，并可用 `workflow_dispatch` 按 tag 回填历史版本；详见 [gitee-release-sync.md](gitee-release-sync.md)。
