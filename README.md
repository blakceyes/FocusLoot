<div align="center">

# FocusLoot · GTA VI 专注拾取

**GTA VI 单机故事模式专注拾取增强插件：隔墙标记与原生轮廓增强。**

[![Release](https://img.shields.io/github/v/release/blakceyes/FocusLoot?style=flat-square&color=2ea44f)](https://github.com/blakceyes/FocusLoot/releases/latest)
[![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078d4?style=flat-square)](#环境要求)
[![Target](https://img.shields.io/badge/target-VODKA%20%C2%B7%20Xbox%201.0.2.1-555555?style=flat-square)](#环境要求)
[![Kerosene](https://img.shields.io/badge/Kerosene-Addon%20ABI%201.1-7952b3?style=flat-square)](#游戏内操作与使用说明)

**简体中文** · [English](README.en.md)

[下载 v3.1.3-test](https://github.com/blakceyes/FocusLoot/releases/download/v3.1.3-test/FocusLoot-v3.1.3-test-win64.zip) · [版本说明与 SHA-256 校验](https://github.com/blakceyes/FocusLoot/releases/tag/v3.1.3-test)

</div>

---

FocusLoot 是一款基于 ViceHook 的原生 C++ 插件（`.asi`），适用于 **GTA VI 单机故事模式**。开启原版专注模式后，插件会增强被遮挡的原生轮廓，并为游戏已识别的现金、保险箱、药物和重要物品添加彩色隔墙屏幕标记；退出专注后，标记自动消失。

## 主要特性

- **短距隔墙补查 + 原生高亮挂钩** — 专注模式下主动补查玩家 20 米内已加载物体，即使目标被墙体完全遮挡、游戏未提交原生高亮也能显示标记；并与原生高亮自动去重（可在 `FocusLoot.ini` 中将 `WallQuery=0` 关闭）。
- **隔墙屏幕标记** — 支持四角框或菱形标记，可调显示范围（`5–1000 米`；20 米以上仅使用原生高亮）、不透明度、显示上限（`1–16`）与整数米数距离。
- **选择性原生轮廓增强** — 仅增强被完全遮挡的原版轮廓（`0–100%`）；设为 `0` 可仅看屏幕标记。
- **中英双语菜单** — 默认自动跟随 Kerosene 语言（简体中文显示中文，其余语言默认显示英文），也可通过 **Language / 语言** 随时手动切换。
- **安全版本校验** — 启动时自动核对游戏版本与 27 处原生专注函数指纹（含 3 处可选隔墙查询校验），不匹配时自动保留原版渲染或自动退回纯原生高亮模式。
- **独立运行或集成菜单** — 仅安装 ViceHook 即可通过 `FocusLoot.ini` 独立运行；配合 Kerosene 可在游戏内实时调整标记和轮廓。

### 3.1.3-test 更新

- **修复完全遮挡时无法隔墙显示标记的问题**：新增 `WallQuery`（默认 `1`），开启专注模式时每 `150 ms` 查询玩家周围 `20 m` 内最多 `512` 个已加载物体，补查无原生高亮提交的战利品（现金、药物、已确认保险箱/锁箱、珠宝、收藏品）。
- **自动去重与拾取清除**：补查结果与原生高亮自动去重；每次快照刷新自动清除已拾取或已卸载的物品。
- **安全降级**：启动时新增 3 处短距查询函数指纹校验（共 27 处）；若可选查询校验未通过，自动回退为纯原生高亮模式。
- **新增 7 组离线测试**：增加 `wall_test` 覆盖首次无高亮隔墙显示、去重、视角切换与拾取清除。

## 环境要求

| 组件 | 版本要求 | 是否必需 |
| --- | --- | --- |
| 游戏版本 | VODKA Windows x64 移植版（Xbox Series `1.0.2.1`） | 必需 |
| [ViceHook](https://github.com/0x000NULL/vicehook/releases) | `0.14.2` 或更新版本（已离线检查 `0.14.2`、`0.20.0` 和 `0.29.2`） | 必需 |
| [Kerosene](https://github.com/ACDevkit/Kerosene/releases) | `0.13.5-alpha` 或更新版本（已验证至 `0.14.0-alpha`） | 可选（游戏内菜单） |

> 其他游戏版本未经验证。若兼容性检查失败，插件会在日志中记录提示并保持原版专注显示。

## 安装教程

### 第一步：安装前置插件（ViceHook 与可选的 Kerosene）

> 安装前请先**至少启动并关闭一次游戏**，确保兼容层已生成 `mods` 目录。请仅从下方官方仓库或链接下载前置组件，并核对压缩包旁提供的 `.sha256` 校验值。

#### 方式 A：通过 ViceHook 一键安装（推荐）

1. 前往 [ViceHook 最新发布页](https://github.com/0x000NULL/vicehook/releases/latest)，下载 **`ViceHook-<版本>-windows-x64.zip`** 并解压到任意文件夹。
2. 双击运行解压目录中的 **`install.bat`**：
   - 脚本会自动检测你电脑上各兼容层（VODKA / larp / darner 等）的 `mods` 目录，并复制 `ViceHook.dll`。
   - 随后会询问要安装的菜单：
     - **Kerosene**（直接按回车）：自动从 [Kerosene 官方发布页](https://github.com/ACDevkit/Kerosene/releases/latest) 下载并校验最新版本，安装后可在游戏内按 **F4** 实时调节 FocusLoot。
     - **ViceMenu**：ViceHook 自带基础菜单（不包含 FocusLoot 扩展设置页）。
     - **none**：仅安装 ViceHook，不装菜单（可通过 `FocusLoot.ini` 配置）。
3. 启动一次游戏确认正常进入，关闭游戏后继续安装 FocusLoot。

#### 方式 B：单独安装或更新 Kerosene（自带 ViceHook）

如果你希望直接安装 Kerosene 游戏内菜单，可前往 [kerosene.gg/download](https://kerosene.gg/download/) 或 [Kerosene Releases](https://github.com/ACDevkit/Kerosene/releases/latest) 选择与兼容层对应的压缩包：

| 兼容层 | 对应压缩包 |
| --- | --- |
| **VODKA**、**larp**（及分支）、**vodka-rdna**、**SHADDER** | `Kerosene-<版本>-larp.zip` |
| **VIctory**、**foxhound**、**Ocean Drive**、**darner** | `Kerosene-<版本>-victory-darner.zip` |

解压后运行 **`install.bat`** 即可自动将对应版本的 `ViceHook.dll`、`Kerosene.asi` 与 `Kerosene\` 目录安装到你的 `mods` 目录（例如 `Kerosene v0.14.5-alpha` 已内置 `ViceHook 0.29.2`）。

> **杀软误报说明：** ViceHook 需要挂钩游戏进程并加载 `.asi` 插件，可能触发安全软件误报。`0.29.2` 及以上版本的 ViceHook 已进行代码签名，建议先核对发布页提供的 SHA-256 校验值后再决定放行。

---

### 第二步：安装 FocusLoot 模组

1. 前往 [FocusLoot 最新发布页](https://github.com/blakceyes/FocusLoot/releases/latest) 下载 [`FocusLoot-v3.1.3-test-win64.zip`](https://github.com/blakceyes/FocusLoot/releases/download/v3.1.3-test/FocusLoot-v3.1.3-test-win64.zip)。
2. 解压后将 **`FocusLoot.asi`** 放入游戏兼容层的 `mods` 目录，与 `ViceHook.dll` 放在同一级。
   - **升级安装：** 直接覆盖旧的 `FocusLoot.asi`，保留已有的 `FocusLoot.ini` 与 Kerosene 配置，v3.1.x 保存的菜单选项会自动继承。
   - **无 Kerosene 自定义默认项（可选）：** 将压缩包内的 `FocusLoot.example.ini` 复制到 `mods` 目录并重命名为 `FocusLoot.ini`。
3. 确认最终目录结构类似如下：

```text
<VODKA游戏目录>\
├── vodka.exe
└── mods\
    ├── ViceHook.dll          ← 前置（必需）
    ├── Kerosene.asi          ← 前置（可选，游戏内 F4 菜单）
    ├── Kerosene\             ← Kerosene 数据目录（可选）
    ├── FocusLoot.asi         ← FocusLoot 主插件（必需）
    └── FocusLoot.ini         ← 独立配置文件（可选）
```

4. 启动游戏并进入专注模式即可生效。
   - 若游戏已在运行，可先退出专注、等待高亮完全消失后按 **Insert** 重载全部 ViceHook 插件。

### 卸载

关闭游戏，删除 `mods` 目录下的 `FocusLoot.asi` 即可（如需连带清理配置，可一并删除 `FocusLoot.ini` 和 `mods/Kerosene/addons/local.focusloot/`）。

## 游戏内操作与使用说明

| 操作 | 说明 |
| --- | --- |
| **进入游戏原版专注模式** | 自动增强被遮挡的原生轮廓，并在目标上显示彩色隔墙屏幕标记 |
| **F4 → 扩展 → FocusLoot · 专注拾取** | 打开 Kerosene 插件设置页，实时调节开关、范围、透明度、形状与颜色过滤 |
| **End** | 临时切回原版视角，再按一次恢复增强（临时状态不保存） |
| **Insert** | 重载全部 ViceHook 插件（修改 `FocusLoot.ini` 或更新插件后使用；建议先退出专注） |

- **找不到插件页面？** 请在 Kerosene 中打开 **设置 → 高级 → 扩展设置**，确认扩展总开关和 FocusLoot 开关均已开启。
- **单看标记或单看轮廓：** 将 **原生轮廓强度** 设为 `0%` 可只看隔墙标记；关闭 **屏幕标记** 可只看原生增强轮廓。开启 Kerosene 的 **纯净模式** 时也会自动隐藏屏幕标记。

### 标记颜色说明

| 标记颜色 | 对应物品 | 配置键名 |
| --- | --- | --- |
| 浅绿 | 现金、密码 | `Cash` |
| 紫色 | 药物 | `Drugs` |
| 金色 | 保险箱、锁箱 | `Safes` |
| 天蓝 | 线索、收藏品、宝藏、珠宝及其他重要物品 | `Important` |

## 配置项（`FocusLoot.ini`）

未安装 Kerosene 时，插件会读取 `mods/FocusLoot.ini`（参考模板 [`FocusLoot.example.ini`](FocusLoot.example.ini)）。开关项统一使用 `1`（开启）或 `0`（关闭）。

| 设置项 | 默认值 | 说明 |
| --- | --- | --- |
| `Language` | `0` | `0` 自动跟随 Kerosene（非简体中文显示英文），`1` 英文，`2` 简体中文 |
| `Enabled` | `1` | 启用 FocusLoot 增强 |
| `NativeStrength` | `50` | 原生轮廓强度（`0–100`%） |
| `HudMarkers` | `1` | 显示隔墙屏幕标记 |
| `WallQuery` | `1` | 开启专注时主动补查 `20 m` 内已加载战利品（`1` 开启，`0` 仅使用原生高亮提交）；修改后需重载插件 |
| `HudLayers` | `0` | 实验性图层缓存，需要 ViceHook 0.21.0 或以上版本。在 INI 中修改后重载插件，接口不可用时自动逐线绘制。 |
| `RadiusMeters` | `60` | 屏幕标记显示范围（`5–1000` 米） |
| `HudLimit` | `12` | 同时显示的标记上限（`1–16`，附近优先） |
| `HudOpacity` | `90` | 标记不透明度（`10–100`%） |
| `HudDiamond` | `0` | 标记形状：`0` 四角框，`1` 菱形 |
| `HudDistance` | `0` | 在标记下方显示整数米数 |
| `Cash` | `1` | 显示现金与密码 |
| `Drugs` | `1` | 显示药物 |
| `Safes` | `1` | 显示保险箱与锁箱 |
| `Important` | `1` | 显示线索、收藏品、宝藏与珠宝 |

在 Kerosene 中开启 **保存扩展值** 后，菜单修改会写入 `mods/Kerosene/addons/local.focusloot/values.ini`，加载时优先于 `FocusLoot.ini`。

## 识别范围与排障

- **原版专注决定哪些物品可以显示。** `RadiusMeters` 按物品与玩家的距离筛选屏幕标记。即使设为 `1000 米`，物品仍需获得原版高亮，且坐标有效、位于镜头内。
- **物品分类边界。** 药物按原版高亮类型和模型哈希判定，无法确认每件物品能否出售；部分保险箱沿用游戏的现金高亮组，会显示为浅绿。
- **标记过期与绘制预算。** 收到原版清除信号后标记立即移除，游戏停止更新高亮后约 240 毫秒自动过期；若游戏继续高亮已搜空的保险箱，标记仍可能保留。每帧最多投影 24 个目标、绘制 16 个标记，密集区域的距离文字可能存在重叠。
- **常见问题排查：**
  1. **插件未生效 / 没反应**：查看 `mods/ViceHookLoader.log` 确认 `ViceHook.dll` 已加载；再在 `mods/ViceHook.log` 中搜索 `FocusLoot.asi` 与 `[FocusLoot]`，看到 `3.1.3-test hybrid ready` 即表示已通过兼容性检查并完成初始化。
  2. **按 F4 没看到菜单**：确认已安装 Kerosene 且未按 **End** 切回原版，并在 **设置 → 高级 → 扩展设置** 中开启 FocusLoot。
  3. **修改 INI 后没变化**：确认已保存文件并在退出专注后按 **Insert** 重载插件；若同时安装了 Kerosene 并开启了 **保存扩展值**，则以 `values.ini` 中的菜单设置为准。

## 从源码构建

需要 **PowerShell 7.2+**、64 位 **MinGW-w64**（已验证 GCC 8.1.0 POSIX / SEH，需在 `PATH` 中）以及 **ViceHook SDK**（已验证 0.14.2 和 0.29.2，可放在仓库根目录 `SDK/`，或通过 `-ViceHookSdk` / `VICEHOOK_SDK` 指定）。构建过程无需游戏文件。

```powershell
pwsh -NoProfile -File ./build.ps1
```

脚本会先编译并运行全部七组离线测试（`test`、`routing_test`、`hud_test`、`menu_test`、`layers_test`、`hotkey_test`、`wall_test`），全部通过后生成 `build/FocusLoot.asi`。

可选的 Python 3 静态检查工具用于核对二进制依赖、ViceHook 导出、原生函数 ID 与 Kerosene 扩展清单（如需验证本地游戏镜像，可追加一个或多个 `--image` 参数）：

```powershell
python tools/check.py --sdk ./SDK --loader "path/to/mods/ViceHook.dll"
```

## 第三方组件与许可

- **[ViceHook](https://github.com/0x000NULL/vicehook)** — 提供脚本运行与 HUD 绘制接口（[MIT 许可](licenses/ViceHook.txt)、[第三方声明](licenses/ViceHook-NOTICE.md)）。
- **[Kerosene 扩展接口](https://github.com/ACDevkit/Kerosene/blob/v0.13.5-alpha/docs/ADDONS.md)** — 提供游戏内菜单与选项持久化；源码包含 `0.13.5-alpha` 头文件 [`kerosene_addon.h`](src/kerosene/kerosene_addon.h)（[MIT 许可](licenses/Kerosene.txt)）。

发布压缩包仅包含 FocusLoot 插件、配置模板、说明文档和第三方声明，请另行安装游戏、ViceHook 及可选的 Kerosene。
