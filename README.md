# nxnative-a12-p5r

面向 **iPhone XS Max（Apple A12 Bionic / Apple5 GPU / 4 GB RAM）+ iOS 18.5 Rootless 越狱** 适配的 `nxnative` 分支，目标运行 **《女神异闻录 5 皇家版》（Persona 5 Royal，港版中文 `01004B10157F2000` / 美欧版 `01005CA01580E000` v1.0.2）**，并提供纯手机即可触发的 **GitHub Actions macOS 云编译工作流**。

> [!IMPORTANT]
> 本仓库**不包含**任何任天堂/Atlus 受版权保护的游戏文件（NSP / RomFS）或 `prod.keys`。所有游戏资产均需由用户自行合法备份并通过私有链接或 GitHub Secrets 提供。

---

## 本分支相比上游做了哪些适配？

基于 [`4ppp44/nxnative-ios17`](https://github.com/4ppp44/nxnative-ios17)（传统 Metal 2/3 后端，无需 iOS 26 / Metal 4），额外移植并新增了以下关键特性：

1. **Apple A12 (Apple5 GPU) 硬件兼容**：
   - CPU 目标架构从 `-mcpu=apple-a16` 改为 **`-mcpu=apple-a12`**（避免 ARMv8.4+ 指令在 A12 上直接 `SIGILL` 闪退）。
   - 完整实现 **Metal Argument Buffers Tier 1（`MTLArgumentEncoder`）编码路径**（Apple5 仅支持 Tier 1，原版直接写 8 字节 `gpuResourceID` 会触发 `MDIE` 或 GPU 崩溃），同时保留新机型的 Tier 2 快速路径。
   - 保护诊断着色器 `magscan` 中的 Apple7+ `simd_sum`/`simd_min`/`simd_max` 调用。
2. **4 GB 内存省显存优化（BC1–3 → ASTC 4×4）**：
   - 集成来自 `nxnative-nobc` 的 GPU 实时 **BC1/2/3 → ASTC 4×4 转码器**（[`nvn_bc2astc.c`](dm/gfx/tex/nvn_bc2astc.c)、[`bc2astc_msl.h`](dm/gfx/tex/bc2astc_msl.h)），在无硬件 BC 的 A12 上将贴图显存占用压到解压 RGBA8 的 **1/4**。
   - 默认以 **掌机模式 720p（`DM_OPMODE=0`）+ 30 fps（`boot_config.xml`）** 运行。
3. **《女神异闻录 5 皇家版》1.0.2 专属引擎适配**：
   - 新增港版中文（[`01004B10157F2000`](dm/games/01004B10157F2000/game.tsv)）和美欧版（[`01005CA01580E000`](dm/games/01005CA01580E000/game.tsv)）档案。
   - 移植上游 CRI **CPK（[`cpk.py`](dm/gfx/tools/cpk.py)）** 与 Atlus **Needle (`HNSHV002`)** 着色器拆包器（[`shader_split.py`](dm/gfx/tools/shader_split.py)）。
   - 修复 `nvn_tex.c` / `hle_nvn.c` 中的 `LINEAR_RENDER_TARGET (0x40)` 线性布局与存储类判定。
   - 支持 `depth_mode zero`（`nvnDeviceSetDepthMode` + 双入口 `main0_z` 顶点着色器）。
   - 在传统 Metal 2/3 上实现全屏三角形清屏（`clear_tex_tri` / `clear_color_tri`），支持 P5R 赌场场景的 Alpha-only (`mask 0x8`) 清除。
   - 支持 `mem_used` / `sys_resource` 内存查询与 `SetHeapSize` 池校验。
4. **Rootless 越狱大内存权限**：
   - 构建时默认启用 `NX_TROLLSTORE=1`，使用 `codesign --generate-entitlement-der` 嵌入 `com.apple.developer.kernel.increased-memory-limit` 与 `com.apple.developer.kernel.extended-virtual-addressing`（越狱环境下用 TrollStore / AppSync / 巨魔或越狱签名工具安装均可保留大内存权限）。

---

## 纯手机云编译教程（无需电脑）

### 第 1 步：在仓库中配置 Secrets（推荐，保护你的链接和密钥）

> [!WARNING]
> 由于本仓库为 **公开仓库**，千万不要把 NSP 下载链接或 `prod.keys` 写进代码！并且 GitHub Actions 生成的构建产物（Artifact）在公开仓库中他人也可下载，**下载完自己的 IPA 后请立刻去 Actions 页面删除本次运行记录**。

在手机浏览器打开本仓库 → **Settings** → **Secrets and variables** → **Actions** → **New repository secret**，添加 3 个 Secret：

1. `P5R_BASE_URL`：你的 P5R **基础版** 或 **1.0.2 整合版**（**支持 `.nsp` / `.xci` / `.nsz` / `.xcz`**；直接支持 Google Drive 分享链接或任意 `curl -L` 直链）。
2. `P5R_UPDATE_URL`：你的 P5R **1.0.2 更新补丁**（`v65536`）链接；**如果你提供的是单文件整合版 XCI/NSP（已包含 1.0.2 补丁），这一项直接留空即可！**
3. `PROD_KEYS_URL`：你的 `prod.keys` 的 Google Drive 分享链接或直链（或者改用 `PROD_KEYS_B64` 填 Base64 文本）。

> **使用 Google Drive 时**：在网盘里把这 3 个文件的共享权限**临时**改为「知道链接的任何人 → 查看者」，直接复制分享链接填进 Secrets；等 Actions 的「Download」步骤跑完进入编译阶段后，就可以立刻把共享权限改回「受限（私有）」。

### 第 2 步：在手机上触发 GitHub Actions 编译 IPA

1. 打开本仓库的 **Actions** 标签页。
2. 左侧选择 **`Build P5R IPA (iPhone XS Max / A12 / iOS 18.5 Rootless)`**。
3. 点击 **Run workflow**：
   - `edition`：港版中文选 `01004B10157F2000`，美欧版选 `01005CA01580E000`。
   - `fps`：XS Max 选 `30`（更稳、更省电、不容易因过热或内存闪退）。
   - 如果已在 Secrets 配好链接，下面 3 个 URL 框留空即可。
4. 等待 macOS 云主机编译完成（P5R 共 30,646 个着色器，首次编译预计需要 **40–90 分钟**）。
5. 编译完成后，直接打开仓库的 **Releases** 页面下载 `P5R-A12-iOS18-rootless.ipa` 和 `boot_config.xml`（不含 14 GB RomFS，手机 Safari 可直接点下）。**注意：公开仓库的 Release 别人也能看到，下载完后请在 Release 页面点删除（顺手把对应 Tag 也删掉）。**

---

## iPhone XS Max（iOS 18.5 Rootless 越狱）安装与放置游戏文件

1. **安装 IPA**：
   - Rootless 越狱环境下，使用支持保留 entitlements 的安装方式安装（如 **TrollStore**（若设备支持）、或越狱环境配合 `ldid`/`AppSync Unified` + Filza 安装，注意**不要**用免费个人证书重签覆盖掉 `increased-memory-limit` / `extended-virtual-addressing` 权限，否则 4 GB 机型会被 iOS Jetsam 直接杀掉）。
2. **放置外部游戏资源（`Documents/romfs`）**：
   - 先打开一次安装好的 App（会自动创建沙盒 `Documents` 目录），随后关闭。
   - 用 **Filza**（路径 `/var/mobile/Containers/Data/Application/<App UUID>/Documents/`）或系统自带 **「文件」App → 我的 iPhone → Persona 5 Royal**：
     - 放入你从 Switch 解包好的 `romfs` 文件夹，确保里面存在：
       - 港版中文：`Documents/romfs/CPK/ALL_ASIA.CPK`
       - 美欧版：`Documents/romfs/CPK/ALL_USEU.CPK`
     - （推荐）把刚才 Artifact 里附带的 `boot_config.xml` 放到 `Documents/romfs/app_config/boot_config.xml` 锁 30 帧。
3. **调优与排错日志**：
   - 每次运行都会把完整日志写入 `Documents/log.txt`（上一次的日志为 `Documents/log.prev.txt`）。
   - 如需调整运行参数，可在 `Documents/env.txt` 中写入 `KEY=VALUE`（例如 `DM_NO_BC_ASTC=0` 测试关闭 ASTC 转码，或 `DM_OPMODE=1` 尝试主机模式 1080p）。
   - 如果真机启动后出现黑屏、贴图异常或闪退，直接把 `Documents/log.txt` 末尾几十行发出来即可继续针对 XS Max 精调！
