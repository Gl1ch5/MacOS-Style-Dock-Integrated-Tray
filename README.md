# MacOS Style Dock — Integrated Tray Edition (`v1.2.7-tray`)

Modified fork of the [Windhawk MacOS Style Dock](https://windhawk.net/mods/macos-style-dock) mod by [Zach Vaughn (`zachvdev/MacOS-Style-Dock`)](https://github.com/zachvdev/MacOS-Style-Dock), enhanced with a native **Windows 11 System Tray integrated directly into the dock**, a **macOS-style stacked/inline clock**, **selective system tray icon hiding**, **Smart Circle Fill** for Steam/Telegram icons, tightened dock symmetry, and **full Russian UI localization** of all Windhawk mod settings.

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

## What's New in `v1.2.7-tray`

- **Integrated Windows 11 System Tray**: Embeds the native `SystemTrayFrame` into the right side of the macOS dock, separated from pinned/running apps and Trash by a clean vertical divider.
- **macOS Clock Formatting**: Supports both **Stacked** (2-line time + date, e.g. `11:56 / Вт, 29 дек`) and **Inline** clock layouts.
- **Selective System Tray Icon Hiding**: Independently hide or keep individual Windows 11 tray elements without breaking flyouts:
  - `hideLanguage` — Language indicator (`SystemTray.Stack#NonActivatableStack`)
  - `hideMicrophone` — Microphone / privacy / location indicator (`SystemTray.Stack#MainStack`)
  - `hideNetwork` — Network icon in Control Center button
  - `hideVolume` — Volume icon in Control Center button
  - `hiddenReveal` — Show/hide or hover-reveal behavior for the `^` overflow chevron
- **Smart Circle Fill (`TryBuildCircleBadge`)**: Fixes circular icons (such as Steam and Telegram) to fill macOS squircles cleanly with smooth full-bleed gradients and 256px spike bridging, while preserving multi-color icons (Chrome, Godot, etc.) on clean tiles.
- **Tightened Dock Geometry**: Symmetric horizontal/vertical padding (`paddingHorizontal=8`, `paddingVertical=9`) and snug right-edge tray spacing (`kIntegratedTrayPadRight=-12.0f`, `kIntegratedTrayDividerGap=4.0f`).
- **Full Russian Localization**: All 11 Windhawk settings groups and descriptions translated into natural Russian while keeping YAML setting keys compatible.

---

## Installation (Windhawk)

1. Install [Windhawk](https://windhawk.net/) on Windows 11.
2. Open Windhawk and click **Create a new mod** (or edit your existing local `macos-style-dock` mod).
3. Copy the entire contents of [`macos-style-dock-integrated-tray.wh.cpp`](macos-style-dock-integrated-tray.wh.cpp) and paste it into the mod editor.
4. Click **Compile Mod** (Ctrl+B) and exit editing mode.
5. Configure the integrated tray, clock layout, and icon hiding options in the mod's **Settings** tab.

### Краткая установка (RU)
1. Установите [Windhawk](https://windhawk.net/) на Windows 11.
2. В Windhawk нажмите **Create a new mod** (Создать мод) и вставьте содержимое файла [`macos-style-dock-integrated-tray.wh.cpp`](macos-style-dock-integrated-tray.wh.cpp).
3. Нажмите **Compile Mod** — все настройки мода в Windhawk уже переведены на русский язык.

---

## Credits & License

- **Original Mod & Author**: [MacOS Style Dock](https://windhawk.net/mods/macos-style-dock) (`v1.2.7`) by **Zach Vaughn** ([`zachvdev/MacOS-Style-Dock`](https://github.com/zachvdev/MacOS-Style-Dock)).
- **Modifications**: Integrated System Tray, selective tray icon hiding, Smart Circle Fill, geometry refinements, and Russian localization by **GL1CH (`Gl1ch5`)**.
- **License**: Distributed under the **GNU General Public License v3.0** (`GPL-3.0`), matching the original mod. See [`LICENSE`](LICENSE) for details.
