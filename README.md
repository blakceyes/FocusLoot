# FocusLoot · GTA VI 专注拾取

在 GTA6 单机故事模式中开启专注模式，FocusLoot 会为原版已识别的现金、保险箱、药物和重要物品加上彩色标记。即使厚墙挡住了物品轮廓，屏幕标记也能指示它的位置。退出专注后，标记随之消失。

FocusLoot is a **GTA VI story mode mod** for ViceHook. It adds through-wall HUD markers for cash, safes, drugs and valuables detected by the game's Focus Mode. The optional Kerosene menu lets you adjust range and filters in game.

[下载插件 · Download for Windows x64](https://github.com/blakceyes/FocusLoot/releases/download/v3.1.1/FocusLoot-v3.1.1-win64.zip) · [版本说明与 SHA-256 校验文件](https://github.com/blakceyes/FocusLoot/releases/tag/v3.1.1) · [English quick start](#english-quick-start)

## English quick start

1. Use the VODKA Windows x64 port of the Xbox 1.0.2.1 story build with [ViceHook 0.14.2](https://github.com/0x000NULL/vicehook/releases/tag/v0.14.2). Install [Kerosene 0.13.5-alpha](https://github.com/ACDevkit/Kerosene/releases/tag/v0.13.5-alpha) or newer if you want the in-game settings page.
2. Extract `FocusLoot.asi` into the `mods` folder next to `ViceHook.dll`. Keep your existing `FocusLoot.ini` when upgrading. To change defaults without Kerosene, copy `FocusLoot.example.ini` there as `FocusLoot.ini`.
3. Start the game and activate Focus Mode. Press **End** to switch between the original and enhanced views. With Kerosene, open **F4 → Addons → FocusLoot**. The menu automatically follows Kerosene's language (`zh-CN` shows Chinese; all other languages default to English), and you can also switch manually via **Language / 语言** inside the addon page without losing saved v3.1.0 settings.

The 5–120 m range setting (60 m by default) limits displayed markers. The game still determines which objects it detects. Empty safes may stay marked if the game keeps highlighting them, and the drug filter cannot verify resale value.

## 安装

适用于 Windows x64 上通过 VODKA 运行的 Xbox 1.0.2.1 移植版。其他游戏版本未经验证。插件会检查游戏版本和相关函数，检查失败时保留原版显示。

1. 确认已安装 [ViceHook 0.14.2](https://github.com/0x000NULL/vicehook/releases/tag/v0.14.2)。需要在游戏里调整显示范围、选择物品类别时，再安装 [Kerosene 0.13.5-alpha](https://github.com/ACDevkit/Kerosene/releases/tag/v0.13.5-alpha) 或更新版本。
2. 从上方下载 `FocusLoot-v3.1.1-win64.zip`，解压后将 **`FocusLoot.asi`** 放到 VODKA 的 `mods` 文件夹，与 `ViceHook.dll` 放在一起。升级时替换旧的 ASI，保留已有的 `FocusLoot.ini`。
3. 启动游戏并进入原版专注。若游戏已经运行，退出专注、等高亮消失后按 **Insert** 即可重载。该操作会重载全部 ViceHook 插件。

使用默认设置只需复制一个 ASI。卸载时，退出游戏并移走 `FocusLoot.asi` 即可。

## 游戏内操作

- **F4 → 扩展 → FocusLoot · 专注拾取** 打开 Kerosene 菜单。菜单默认自动跟随 Kerosene 语言（简体中文显示中文，其他语言显示英文），也可通过 **Language / 语言** 单独切换中英文，且保留 v3.1.0 已保存的设置。若找不到此页，在「设置 → 高级 → 扩展设置」中检查扩展总开关和 FocusLoot 开关。
- **End** 临时切回原版，再按一次恢复增强。临时状态不会保存。
- 只想看隔墙标记时，将「原生轮廓强度」设为 0。只想看增强轮廓时，关闭「屏幕标记」。Kerosene 的纯净模式也会隐藏标记。

| 标记颜色 | 物品 | 分类开关 |
| --- | --- | --- |
| 浅绿 | 现金、密码 | `Cash` |
| 紫色 | 药物 | `Drugs` |
| 金色 | 保险箱、锁箱 | `Safes` |
| 天蓝 | 线索、收藏品、宝藏、珠宝等 | `Important` |

## 配置

没有 Kerosene 时，插件会独立运行。如需自定义初始值，将压缩包里的 `FocusLoot.example.ini` 复制到 `ViceHook.dll` 所在目录，并重命名为 `FocusLoot.ini`，编辑 `[FocusLoot]` 下的值后重载插件。四个分类默认全开，开关均使用 `1` 或 `0`。

| 设置 | 默认值 | 用途 |
| --- | --- | --- |
| `Language` | 0 | 0 自动跟随 Kerosene（非简体中文显示英文），1 英文，2 简体中文 |
| `Enabled` | 1 | 启用增强 |
| `NativeStrength` | 50 | 原生轮廓强度，0–100% |
| `HudMarkers` | 1 | 显示屏幕标记 |
| `RadiusMeters` | 60 | 显示范围，5–120 米 |
| `HudLimit` | 12 | 同时显示 1–16 个标记，附近优先 |
| `HudOpacity` | 90 | 不透明度，10–100% |
| `HudDiamond` | 0 | 0 为四角框，1 为菱形 |
| `HudDistance` | 0 | 在标记下方显示整数米数 |

Kerosene 开启「保存扩展值」后，会把菜单选择写入 `mods/Kerosene/addons/local.focusloot/values.ini`。加载时已保存的选项优先于 `FocusLoot.ini`。

## 识别范围与限制

**显示范围只限制已经识别的物品。** 调到 120 米也无法扩大原版专注的识别范围。未被游戏高亮、坐标无效或位于镜头外的物品不会显示。

- 药物按原版高亮和模型分类，插件无法判断每件物品能否出售。部分保险箱会沿用游戏的现金分类，显示为浅绿。
- 插件在收到清除信号后移除标记。游戏停止更新物品高亮后，标记会在约 240 毫秒后过期。如果游戏仍在高亮已搜空的保险箱，标记可能保留。
- 插件直接使用原版专注事件，不扫描场景物体池。每帧最多尝试投影 24 个目标，最多绘制 16 个标记。位置过滤会减少轻微抖动，密集处的距离文字仍可能重叠。

若看不到效果，可在 `mods/ViceHook.log` 搜索 `[FocusLoot]`。出现 `3.1.1 hybrid ready` 表示已通过兼容性检查并完成初始化。

## 从源码构建

构建环境为 PowerShell 7.2+、64 位 MinGW-w64（已验证 GCC 8.1.0，POSIX / SEH）及 ViceHook 0.14.2 SDK。确保 `g++.exe` 在 PATH 中，将 ViceHook 发布包里的 `SDK` 文件夹放在仓库根目录，然后运行

```powershell
pwsh -NoProfile -File ./build.ps1
```

也可使用 `-ViceHookSdk` 指定 SDK 目录，或设置环境变量 `VICEHOOK_SDK`。脚本先编译并运行四组离线测试，通过后生成 `build/FocusLoot.asi`。构建无需游戏文件。

可选的 Python 3 检查工具可核对插件依赖、ViceHook 接口和 Kerosene 扩展清单。将下方路径替换为实际位置。需要验证本地游戏文件时，可追加一个或多个 `--image` 参数。

```powershell
python tools/check.py --sdk ./SDK --loader "path/to/mods/ViceHook.dll"
```

## 第三方组件

- [ViceHook](https://github.com/0x000NULL/vicehook) 提供脚本与绘制接口。见 [MIT 许可](licenses/ViceHook.txt) 和 [第三方声明](licenses/ViceHook-NOTICE.md)。
- [Kerosene 扩展接口](https://github.com/ACDevkit/Kerosene/blob/v0.13.5-alpha/docs/ADDONS.md) 提供游戏内菜单和选项保存。源码包含 [0.13.5-alpha 版头文件](https://github.com/blakceyes/FocusLoot/blob/v3.1.1/src/kerosene/kerosene_addon.h)，见 [MIT 许可](licenses/Kerosene.txt)。

下载包仅包含 FocusLoot 插件、配置模板、说明和第三方声明。请另行安装游戏和 ViceHook。是否安装 Kerosene 可自行选择。
