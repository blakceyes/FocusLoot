<div align="center">

# FocusLoot

**Through-wall loot markers and outline enhancement for GTA VI Story Mode Focus Mode.**

[![Release](https://img.shields.io/github/v/release/blakceyes/FocusLoot?style=flat-square&color=2ea44f)](https://github.com/blakceyes/FocusLoot/releases/latest)
[![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078d4?style=flat-square)](#requirements)
[![Target](https://img.shields.io/badge/target-VODKA%20%C2%B7%20Xbox%201.0.2.1-555555?style=flat-square)](#requirements)
[![Kerosene](https://img.shields.io/badge/Kerosene-Addon%20ABI%201.1-7952b3?style=flat-square)](#in-game-controls)

[简体中文](README.md) · **English**

[Download v3.1.3-test](https://github.com/blakceyes/FocusLoot/releases/download/v3.1.3-test/FocusLoot-v3.1.3-test-win64.zip) · [Release Notes & SHA-256](https://github.com/blakceyes/FocusLoot/releases/tag/v3.1.3-test)

</div>

---

FocusLoot is a native C++ ViceHook plugin (`.asi`) for **GTA VI Story Mode**. When you activate Focus Mode, it enhances obscured native outlines and draws color-coded through-wall HUD markers for cash, safes, drugs, and valuables already detected by the game. Markers clear automatically as soon as you leave Focus Mode.

## Features

- **Short-range through-wall query + native highlight hook** — Queries loaded objects within `20 m` during Focus Mode so fully occluded loot appears even when the game omits a native highlight, deduplicated against native submissions (`WallQuery=0` in `FocusLoot.ini` disables it).
- **Through-wall HUD markers** — Corner brackets or diamond markers with configurable range (`5–1000 m`; beyond `20 m` uses native highlights only), opacity, draw limit (`1–16`), and optional distance labels.
- **Selective outline boost** — Enhances fully obscured native outlines (`0–100%`), or set to `0` for HUD markers only.
- **Bilingual Kerosene menu** — Automatically follows Kerosene's language (`zh-CN` shows Simplified Chinese; all other languages default to English), with instant manual switching via **Language / 语言**.
- **Safe version validation** — Checks game build ID and 27 native routine fingerprints on startup (including 3 optional wall-query checks); falls back cleanly if mismatched.
- **Standalone or hosted** — Works out of the box with ViceHook alone via `FocusLoot.ini`, or with Kerosene for live in-game controls.

### New in 3.1.3-test

- **Fixed fully occluded loot not showing through walls**: Added `WallQuery` (default `1`), polling up to `512` loaded objects within `20 m` every `150 ms` during Focus Mode to catch cash, drugs, confirmed safes/lockboxes, jewelry, and collectibles with no native highlight submission.
- **Deduplication & pickup clearing**: Wall-query markers deduplicate against native highlights, and each snapshot clears picked-up or unloaded objects.
- **Graceful fallback**: Added 3 optional native fingerprints (27 total); if unavailable, FocusLoot automatically falls back to native-highlight-only mode.
- **7 offline test suites**: Added `wall_test` covering first-seen occluded markers, deduplication, view switching, and pickup removal.

## Requirements

| Component | Version | Required |
| --- | --- | --- |
| Game Build | VODKA Windows x64 port (Xbox Series `1.0.2.1`) | Yes |
| [ViceHook](https://github.com/0x000NULL/vicehook/releases) | `0.14.2` or newer (offline checks with `0.14.2`, `0.20.0` and `0.29.2`) | Yes |
| [Kerosene](https://github.com/ACDevkit/Kerosene/releases) | `0.13.5-alpha` or newer (tested up to `0.14.0-alpha`) | Optional (in-game menu) |

> Other game builds are unverified. If compatibility checks fail, FocusLoot logs a warning and leaves vanilla Focus Mode untouched.

## Installation

### Step 1: Install Prerequisites (ViceHook & Optional Kerosene)

> Launch and close the game **at least once** before installing so your compatibility layer creates its `mods` directory. Download prerequisites only from official releases and verify their `.sha256` checksums.

#### Option A: ViceHook Installer (Recommended)

1. Download **`ViceHook-<version>-windows-x64.zip`** from the [latest ViceHook release](https://github.com/0x000NULL/vicehook/releases/latest) and extract it to a folder.
2. Run **`install.bat`**:
   - It detects each compatibility layer's `mods` folder and copies `ViceHook.dll`.
   - When prompted for a menu, choose **Kerosene** (press Enter to download and verify the latest release automatically), **ViceMenu**, or **none** (standalone `FocusLoot.ini`).
3. Start the game once to confirm it launches normally, then close it.

#### Option B: Kerosene Zip (Includes ViceHook)

Download the zip matching your emulator from [kerosene.gg/download](https://kerosene.gg/download/) or [Kerosene Releases](https://github.com/ACDevkit/Kerosene/releases/latest):

| Compatibility Layer | Archive |
| --- | --- |
| **VODKA**, **larp** (and forks), **vodka-rdna**, **SHADDER** | `Kerosene-<version>-larp.zip` |
| **VIctory**, **foxhound**, **Ocean Drive**, **darner** | `Kerosene-<version>-victory-darner.zip` |

Extract and run **`install.bat`** to install both `ViceHook.dll` and Kerosene into `mods` (e.g. `Kerosene v0.14.5-alpha` bundles `ViceHook 0.29.2`).

---

### Step 2: Install FocusLoot

1. Download [`FocusLoot-v3.1.3-test-win64.zip`](https://github.com/blakceyes/FocusLoot/releases/download/v3.1.3-test/FocusLoot-v3.1.3-test-win64.zip) from the [latest release](https://github.com/blakceyes/FocusLoot/releases/latest).
2. Extract **`FocusLoot.asi`** into VODKA's `mods` directory next to `ViceHook.dll`.
   - **Upgrading:** Replace `FocusLoot.asi` and keep your existing `FocusLoot.ini` and Kerosene settings. All v3.1.x saved menu values carry over automatically.
   - **Standalone defaults (optional):** Copy `FocusLoot.example.ini` into `mods` as `FocusLoot.ini` if you want to customize defaults without Kerosene.
3. Launch the game and enter Focus Mode.
   - If the game is already running, exit Focus Mode, wait for highlights to clear, and press **Insert** to reload ViceHook plugins.

To uninstall, close the game and remove `FocusLoot.asi` from `mods`.

## In-Game Controls

| Control | Action |
| --- | --- |
| **F4 → Addons → FocusLoot · 专注拾取** | Open the Kerosene settings page |
| **End** | Temporarily toggle between enhanced and original view (not saved) |
| **Insert** | Reload ViceHook plugins (exit Focus Mode first) |

- **Can't see the menu page?** Check **Settings → Advanced → Addon Settings** in Kerosene and make sure addons and FocusLoot are enabled.
- **Markers only / outlines only:** Set **Outline strength** to `0%` for markers only, or turn off **HUD markers** to keep only boosted outlines. Kerosene's **Clean mode** also hides HUD markers automatically.

### Marker Colors

| Color | Category | INI Key |
| --- | --- | --- |
| Mint green | Cash and codes | `Cash` |
| Violet | Drugs | `Drugs` |
| Gold | Safes and lockboxes | `Safes` |
| Sky blue | Clues, collectibles, treasure, jewelry, and other valuables | `Important` |

## Configuration

Without Kerosene, FocusLoot runs standalone using `mods/FocusLoot.ini` (see [`FocusLoot.example.ini`](FocusLoot.example.ini)). All boolean switches use `1` (on) or `0` (off).

| Key | Default | Description |
| --- | --- | --- |
| `Language` | `0` | `0` = Auto (follow Kerosene, English otherwise), `1` = English, `2` = Simplified Chinese |
| `Enabled` | `1` | Enable FocusLoot enhancements |
| `NativeStrength` | `50` | Obscured native outline boost (`0–100`%) |
| `HudMarkers` | `1` | Draw through-wall HUD markers |
| `WallQuery` | `1` | Query loaded loot within `20 m` during Focus Mode (`1` on, `0` native highlights only); reload after changing |
| `HudLayers` | `0` | Experimental cached shapes on ViceHook 0.21.0+. Set in the INI and reload. Falls back to direct drawing if unavailable. |
| `RadiusMeters` | `60` | Marker display distance (`5–1000` m) |
| `HudLimit` | `12` | Max simultaneous markers (`1–16`, closest prioritized) |
| `HudOpacity` | `90` | Marker opacity (`10–100`%) |
| `HudDiamond` | `0` | Marker shape: `0` = corner brackets, `1` = diamond |
| `HudDistance` | `0` | Show integer distance in meters below each marker |
| `Cash` | `1` | Highlight cash and codes |
| `Drugs` | `1` | Highlight drugs |
| `Safes` | `1` | Highlight safes and lockboxes |
| `Important` | `1` | Highlight clues, collectibles, treasure, and jewelry |

When Kerosene's **Save addon values** option is enabled, menu choices are persisted to `mods/Kerosene/addons/local.focusloot/values.ini` and take precedence over `FocusLoot.ini` on load.

## Scope & Limitations

- **Focus decides which items are available.** `RadiusMeters` filters markers by their distance from the player. Even at `1000 m`, markers require a native highlight and a valid position in the camera view.
- **Category edge cases.** Drugs are classified by native highlight type and model hash, so sellability cannot be verified per item. Some safes use the game's cash highlight group and appear in mint green.
- **Marker expiry & budget.** Markers clear on the game's clear signal or expire ~240 ms after updates stop. Empty safes may remain marked if the game continues highlighting them. Up to 24 targets are projected and up to 16 markers are drawn per frame; distance labels may overlap in dense clusters.
- **Troubleshooting.** Search `mods/ViceHook.log` for `[FocusLoot]`. Seeing `3.1.3-test hybrid ready` confirms compatibility checks passed and the plugin initialized cleanly.

## Building from Source

Requires **PowerShell 7.2+**, 64-bit **MinGW-w64** (verified with GCC 8.1.0 POSIX / SEH) on `PATH`, and the **ViceHook SDK** (verified with 0.14.2 and 0.29.2) (`SDK/` in the repository root, or passed via `-ViceHookSdk` / `VICEHOOK_SDK`). No game files are required to build.

```powershell
pwsh -NoProfile -File ./build.ps1
```

The build script compiles and runs all seven offline test suites (`test`, `routing_test`, `hud_test`, `menu_test`, `layers_test`, `hotkey_test`, `wall_test`) before producing `build/FocusLoot.asi`.

You can optionally verify binary imports, ViceHook exports, native IDs, and the Kerosene addon manifest with Python 3 (add one or more `--image` flags to also validate local game binaries):

```powershell
python tools/check.py --sdk ./SDK --loader "path/to/mods/ViceHook.dll"
```

## Third-Party Components

- **[ViceHook](https://github.com/0x000NULL/vicehook)** — Script runtime and HUD drawing API ([MIT License](licenses/ViceHook.txt), [Notice](licenses/ViceHook-NOTICE.md)).
- **[Kerosene Addon API](https://github.com/ACDevkit/Kerosene/blob/v0.13.5-alpha/docs/ADDONS.md)** — In-game settings menu and value persistence; bundles [`kerosene_addon.h`](src/kerosene/kerosene_addon.h) from `0.13.5-alpha` ([MIT License](licenses/Kerosene.txt)).

Release archives contain only FocusLoot, the example configuration, documentation, and third-party notices. Install the game, ViceHook, and (optionally) Kerosene separately.
