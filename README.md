# MacOS Style Dock — Integrated Tray & Studio Edition (`v1.2.8-studio`)

Modified fork of the [Windhawk MacOS Style Dock](https://windhawk.net/mods/macos-style-dock) mod by [Zach Vaughn (`zachvdev/MacOS-Style-Dock`)](https://github.com/zachvdev/MacOS-Style-Dock), enhanced with:
- **MacOS Dock Studio (`studio/`)** — an ultra-lightweight native **C++20 Win32 + system WebView2** settings application styled in **Obsidian Mono**, with **0 MB background RAM** (exits completely on close), **live 2-way Named Pipe sync** (`\\.\pipe\MacOSDockIPC`), an interactive dock preview, right-click (**ПКМ**) dock menu entry, and a toggleable monochrome system tray icon.
- **Integrated Windows 11 System Tray** embedded directly into the macOS dock with a clean vertical divider.
- **macOS Stacked / Inline Clock**, **selective system tray icon hiding**, **Smart Circle Fill** for circular icons (Steam, Telegram), tightened dock symmetry, and **full Russian UI localization**.

---

## Preview

### Integrated System Tray & Stacked macOS Clock
![Integrated Tray & Stacked Clock](screenshots/01_dock_canonical_stacked.webp)

### Dock Magnification & Popup Preview
![Dock Magnification & Popup](screenshots/02_dock_magnify_and_popup.webp)

### Stacked vs Inline Clock Styles
![Clock Variants Comparison](screenshots/03_clock_variants_compare.webp)

### Smart Circle Fill (Before / After)
![Smart Circle Fill Comparison](screenshots/04_icon_fill_fix_compare.webp)

---

## What's New in `v1.2.8-studio`

- **MacOS Dock Studio (`studio/`)**:
  - Standalone C++20 Win32 + system **WebView2** app (`dock-settings.exe`) with single-file embedded HTML (`RCDATA`) and **Obsidian Mono** monochrome dark graphite UI.
  - **Zero background memory**: only runs while the settings window is open; closes completely on exit.
  - **Live 2-way IPC sync**: communicates with the Windhawk mod in `explorer.exe` over `\\.\pipe\MacOSDockIPC` (`PING`, `GET`, `PATCH`, `RESET`, `RELOAD`) and persists overrides to `%LOCALAPPDATA%\MacOSDock\config.json`.
  - **Two entry points**:
    1. Right-click (**ПКМ**) context menu (`MenuFlyout`) on the dock divider or dock plate.
    2. Optional monochrome **system tray icon** (`Shell_NotifyIconW`, toggleable via `showSettingsTrayIcon`).
  - **Modular architecture**: includes a dedicated **Модули** section ready for upcoming dock widgets and extensions.

## Included from `v1.2.7-tray`

- **Integrated Windows 11 System Tray**: Embeds the native `SystemTrayFrame` into the right side of the macOS dock, separated from pinned/running apps and Trash by a clean vertical divider.
- **macOS Clock Formatting**: Supports both **Stacked** (2-line time + date, e.g. `11:56 / Вт, 29 дек`) and **Inline** clock layouts.
- **Selective System Tray Icon Hiding**: Independently hide or keep individual Windows 11 tray elements without breaking flyouts (`hideLanguage`, `hideMicrophone`, `hideNetwork`, `hideVolume`, `hiddenReveal`).
- **Smart Circle Fill (`TryBuildCircleBadge`)**: Fixes circular icons (Steam, Telegram) to fill macOS squircles cleanly with smooth full-bleed gradients and 256px spike bridging, while preserving multi-color icons on clean tiles.
- **Tightened Dock Geometry**: Symmetric padding (`paddingHorizontal=8`, `paddingVertical=9`) and snug right-edge tray spacing (`kIntegratedTrayPadRight=-12.0f`, `kIntegratedTrayDividerGap=4.0f`).
- **Full Russian Localization**: All Windhawk settings groups and descriptions translated into natural Russian while keeping YAML setting keys compatible.

---

## Installation

### 1. Windhawk Mod (`v1.2.8-studio`)
1. Install [Windhawk](https://windhawk.net/).
2. Create a new local mod (or open your existing `MacOS Style Dock` mod in **Edit** mode).
3. Replace the source code with `macos-style-dock-integrated-tray.wh.cpp` and click **Compile Mod**.

### 2. MacOS Dock Studio (`dock-settings.exe`)
Requires Windows 11 (system WebView2 runtime is pre-installed), Visual Studio 2022 / Build Tools (C++), and CMake.

```powershell
git clone https://github.com/Gl1ch5/MacOS-Style-Dock-Integrated-Tray.git
cd MacOS-Style-Dock-Integrated-Tray
.\studio\build.ps1
```

The script automatically downloads the `Microsoft.Web.WebView2` NuGet SDK, compiles a static `dock-settings.exe`, and installs it to:
`%LOCALAPPDATA%\MacOSDock\dock-settings.exe`

Right-click the dock divider/background or click the monochrome tray icon to open **MacOS Dock Studio**.

---

## License & Credits

- Based on [MacOS Style Dock](https://github.com/zachvdev/MacOS-Style-Dock) by Zach Vaughn.
- Licensed under **GNU General Public License v3.0** (`LICENSE`).

## MacOS Dock Studio

![MacOS Dock Studio — Geometry](docs/screenshots/studio-geometry.png)

![MacOS Dock Studio — Custom Icons](docs/screenshots/studio-icons.png)
