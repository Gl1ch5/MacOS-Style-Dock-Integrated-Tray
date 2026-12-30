# MacOS Style Dock — Integrated Tray & Studio Edition (`v1.3.3-studio`)

Modified fork of the [Windhawk MacOS Style Dock](https://windhawk.net/mods/macos-style-dock) mod by [Zach Vaughn (`zachvdev/MacOS-Style-Dock`)](https://github.com/zachvdev/MacOS-Style-Dock), enhanced with:
- **MacOS Dock Studio (`studio/`)** — an ultra-lightweight native **C++20 Win32 + system WebView2** settings application styled in **Obsidian Mono**, with **0 MB background RAM** (exits completely on close), **live 2-way Named Pipe sync** (`\\.\pipe\MacOSDockIPC`), real live dock preview, interactive **Module Hub**, and **RU / EN** localization.
- **Automatic Native SMTC Media Player (Now Playing)** embedded directly into the dock left of the integrated system tray, automatically detecting any playing audio (Spotify, Yandex Music, Chrome/YouTube, Telegram, VLC, etc.) with cover art and monochrome playback controls.
- **Integrated Windows 11 System Tray & 6 Clock Styles** — Stacked, Inline, Time Only, Mono Pill, Vertical Stack, and Stock Windows, plus seconds, weekday toggle, font size, font weight, and selective tray icon hiding.
- **Custom 256×256 App Icons & Smart Circle Fill** — live icon extractor/baker with tile fill, scale control, and custom PNG replacement.

---

## Preview

### MacOS Dock Studio — Geometry & Live Dock Preview
![MacOS Dock Studio — Geometry & Live Preview](docs/screenshots/studio-geometry.png)

### MacOS Dock Studio — Custom 256×256 App Icons
![MacOS Dock Studio — Custom App Icons](docs/screenshots/studio-icons.png)

---

## What's New (`v1.3.0` – `v1.3.3-studio`)

- **6 Clock Styles & Typography**: Stacked, Inline, Time Only, Mono Pill (`Consolas`), Vertical Stack (`HH` over `MM`), and Stock Windows — plus live seconds tick, weekday toggle, font size (`10–18 px`), and weight (Regular / SemiBold / Bold).
- **Automatic Native SMTC Media Player (Now Playing)**: Built directly inside `explorer.exe` via Windows `GlobalSystemMediaTransportControlsSessionManager` (zero helper processes). Auto-hides when nothing is playing, supports **Full / Compact / Controls Only** modes, configurable pill width, **Hide when paused**, hard clip protection, and automatic width capping so it never overlaps the tray or overflows the screen.
- **Interactive Module Hub (`Modules`)**: One-click On/Off toggles and quick jump buttons to configure each module, plus reserved slots for upcoming combined mods.
- **Full `RU / EN` Localization**: Toggle directly from the sidebar footer.
- **Hi-Res 256×256 Custom Icon Baker**: Extracts native `PrivateExtractIconsW` / `SHIL_JUMBO` artwork with high-quality smoothing and saves custom tiles to `custom-icons.list`.
- **Auto-Scale Live Preview**: The interactive dock preview inside Studio scales smoothly to fit any window width.

## Installation

### 1. Windhawk Mod (`v1.3.2-studio`)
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

The script compiles a standalone `dock-settings.exe` and installs it to:
`%LOCALAPPDATA%\MacOSDock\dock-settings.exe`

Open **MacOS Dock Studio** by clicking the monochrome gear icon in the integrated dock tray or via right-click (**ПКМ**) on the dock divider/background.

---

## License & Credits

- Based on [MacOS Style Dock](https://github.com/zachvdev/MacOS-Style-Dock) by Zach Vaughn.
- Licensed under **GNU General Public License v3.0** (`LICENSE`).
