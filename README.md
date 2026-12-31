# WinStudio (`v1.5.0`)

Unified **Obsidian Mono** desktop studio and **One-Click Windhawk Mod Pack** for Windows 11, built around our enhanced fork of [MacOS Style Dock](https://windhawk.net/mods/macos-style-dock) (`local@macos-style-dock` `v1.3.2-studio`).

- **WinStudio (`studio/`)** — lightweight native **C++20 Win32 + system WebView2** companion app (`dock-settings.exe`) styled in strictly monochrome **Obsidian Mono** (`0%` saturation). Uses **0 MB background RAM** (exits cleanly on close), syncs live with `explorer.exe` over Named Pipe (`\\.\pipe\MacOSDockIPC`), and includes full **RU / EN** localization.
- **Per-Mod Sidebar Tabs & Live Settings Editor (`v1.5.0`)** — scrollable grouped left sidebar (`MacOS Style Dock`, `Mod Pack`, and all 16 curated `Mods`) with live status dots (bright = active, dim = off, outline = missing). Clicking any mod opens its dedicated human-friendly Obsidian Mono settings editor with localized RU/EN labels, toggles, sliders with units (`ms` / `px` / `%`), dropdowns, color pickers, an expandable **Advanced** section for extra keys, and atomic live apply via `windhawk-cli.exe mod settings set`.
- **One-Click Windhawk Mod Pack (Module Hub)** — embedded `studio/pack-manifest.json` (`17` curated mods across Core, Window Manager, Context Menu & Explorer, and Quick Actions) with live status polling (`windhawk-cli.exe mod list --json`), conflict tags, per-mod Enable/Disable/Install buttons, and a single-UAC **"Установить всё" / "Install All"** action.
- **Core Module: MacOS Style Dock (`local@macos-style-dock`)** — integrated Windows 11 system tray, **6 clock styles** (Stacked, Inline, Time Only, Mono Pill, Vertical Stack, Stock Windows) with seconds & typography, automatic native **WinRT SMTC Media Player (Now Playing)**, Liquid Glass refraction, and **256×256 custom app icon baker**.

## Preview

### WinStudio — Geometry & Live Dock Preview
![WinStudio — Geometry & Live Preview](docs/screenshots/studio-geometry.png)

### WinStudio — Custom 256×256 App Icons
![WinStudio — Custom App Icons](docs/screenshots/studio-icons.png)

## One-Click Windhawk Mod Pack (`studio/pack-manifest.json`)

The Module Hub groups 17 separate Windhawk mods with live status badges (`Active` / `Off` / `Missing`) and conflict indicators:

| Category | Mods |
|---|---|
| **Core** | `local@macos-style-dock` (local) |
| **Window Manager** | `win11-accent-border`, `invisible-borders` *(optional / disabled, conflicts with `win11-accent-border`)*, `macos-minimize-animation`, `windows-animations` *(close animation disabled)*, `mobile-open-animation` |
| **Context Menu & Explorer** | `dark-menus`, `explorer-context-menu-classic`, `explorer-details-better-file-sizes`, `winui-context-menu-animation`, `file-operation-styler` |
| **Quick Actions** | `spotlight-launcher`, `startpad`, `inline-language-switcher`, `pointer-afterimage-motion-blur`, `notepad-dark-mode`, `windhawk-ui-translator` |

### Default Active Preset (Conflict-Free)

- **Window borders**: `win11-accent-border` enabled (`Wh_Log` pointer format fixed to `%p`), `invisible-borders` disabled to avoid DWM border color conflicts.
- **Window animations**: `macos-minimize-animation` handles minimize/restore/open/close; `windows-animations` keeps `window_switch=1` with `close.close_animation=0` to prevent double-hooking window close.
- **Performance**: `LoggingEnabled=0` on `local@macos-style-dock`; stale/unreferenced DLLs and unused legacy registry keys cleaned up.

## Installation

### 1. Windhawk Mod (`local@macos-style-dock` `v1.3.2-studio`)
1. Install [Windhawk](https://windhawk.net/).
2. Create a local mod (or edit your existing `MacOS Style Dock` mod).
3. Replace the source code with `macos-style-dock-integrated-tray.wh.cpp` and click **Compile Mod**.

### 2. WinStudio (`dock-settings.exe` `v1.4.1`)
Requires Windows 11 (WebView2 runtime pre-installed), Visual Studio 2022 Build Tools (C++), and CMake.

```powershell
git clone https://github.com/Gl1ch5/MacOS-Style-Dock-Integrated-Tray.git
cd MacOS-Style-Dock-Integrated-Tray
.\studio\build.ps1
```

Builds a standalone `dock-settings.exe` with embedded `ui/index.html`, `pack-manifest.json`, and app icon, and installs it to:
`%LOCALAPPDATA%\MacOSDock\dock-settings.exe`

Open **WinStudio** from the monochrome gear icon in the integrated dock tray or by right-clicking (**ПКМ**) the dock divider/background.

## License & Credits

- Core dock mod forked from [MacOS Style Dock](https://github.com/zachvdev/MacOS-Style-Dock) by Zach Vaughn.
- Mod Pack entries install separate community mods directly from the official [Windhawk repository](https://windhawk.net/mods).
- Licensed under **GNU General Public License v3.0** (`LICENSE`).
