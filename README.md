<div align="center">

# 7-Zip for PlayStation 4

**A native PS4 homebrew project bringing archive extraction to the console.**

[![Platform](https://img.shields.io/badge/platform-PlayStation%204-003791?logo=playstation&logoColor=white)](https://www.playstation.com/)
[![Status](https://img.shields.io/badge/status-early%20development-orange)](#development-status)
[![Build](https://img.shields.io/badge/build-GitHub%20Actions-2088FF?logo=githubactions&logoColor=white)](.github/workflows/build.yml)
[![License](https://img.shields.io/badge/license-LGPL--2.1-blue)](LICENSE)

</div>

---

## ✨ Project

7z-PS4 is an experimental native PlayStation 4 application built with the **OpenOrbis PS4 Toolchain** and **SDL2**.

The app now opens a file manager at `/data/`. Browse folders, copy or move files and folders, and open ZIP archives for extraction.

> **Current focus:** a reliable ZIP extraction workflow. Additional archive formats are not promised.

## 📁 File manager

- Starts in `/data/` and lists folders before files.
- Cross / double-click opens a folder; Circle / right-click goes to its parent.
- Select an item, then use the on-screen **COPY**, **CUT**, and **PASTE** toolbar actions.
- Copy and move operations refuse to overwrite existing destinations. Symbolic links are skipped.
- Triangle or the **REFRESH** toolbar action rescans the current folder.
- ZIP files can be opened from any browsed directory and use the existing extraction screen.

## 📦 ZIP extraction layout

Place ZIP files directly inside `data/7z/`. The intended layout is:

```text
data/7z/
├── example.zip
├── games.zip
└── extracted/
    ├── example/
    └── games/
```

- ZIP archives remain in the root `data/7z/` folder.
- Each archive gets its own folder under `data/7z/extracted/`.
- Missing output folders are created automatically.
- Existing files should not be silently overwritten.
- Archive paths must be checked to prevent files escaping the extraction folder.

## 🎮 Controls and workflow

**Mouse / touchpad**

- Move the pointer with a USB mouse or the DualShock 4 touchpad. The left stick also moves the on-screen pointer.
- Hover over an item to select it; double left-click opens folders and ZIP files.
- Use the mouse wheel to move through the file list.
- Click COPY, CUT, PASTE, or REFRESH in the file manager toolbar.
- On the details screen, left-click the **Extract** action to start extraction.
- Right-click goes back from archive details. During extraction, right-click cancels.
- Click either mouse button on the result screen to return to the archive list.

**DualShock 4**

- D-pad Up/Down: move selection.
- Cross: open the selected archive / start extraction.
- Circle: go back / cancel extraction.
- Triangle: refresh the archive list.
- Options: exit the app.

USB mouse input uses the native PS4 mouse module where available, with SDL mouse events as a fallback. USB mouse and touchpad behaviour still require testing on the actual PS4.

## 🚧 Development status

<details>
<summary><strong>What works now</strong></summary>

- OpenOrbis-based PS4 build pipeline.
- Automated PKG packaging and structural validation.
- GitHub Actions release publishing.
- SDL2/native PS4 startup scaffold.
- Startup tested on a PS4 Slim running firmware 12.52.

</details>

<details>
<summary><strong>Still to implement</strong></summary>

- Rename and delete actions in the file manager.
- More extensive copy/move error recovery and progress feedback.

</details>

**Testing status:** the browser, details screen, and extraction workflow have been added to the source. They still require a successful GitHub Actions build and on-console testing; do not treat these features as verified until tested on the PS4.

## ⬇️ Downloads

Get the latest package from the **[GitHub Releases](https://github.com/bubbleyt702/7z-PS4/releases)** page.

Release packages use the format:

```text
7z vMAJOR.MINOR.pkg
```

The workflow automatically advances the version, for example:

```text
v0.1 → v0.2 → ... → v0.10 → v1.0 → v1.1 → v1.2 ...
```

## 🛠️ Build from source

Builds are handled by GitHub Actions.

- Push a commit to `main`, or open **Actions → Build 7z PS4** and run the workflow manually.
- The workflow prepares the OpenOrbis toolchain and SDL2 PS4 port.
- It compiles the application, creates the PKG, validates its structure, and publishes a GitHub Release.

See [docs/BUILDING.md](docs/BUILDING.md) for project build details.

## 🧱 Technology

| Component | Purpose |
|---|---|
| OpenOrbis PS4 Toolchain | Native PS4 compilation and packaging |
| SDL2 PS4 port | Application window and rendering |\n| miniz 2.2.0 | ZIP archive reading and streaming extraction |
| Native ScePad API | DualShock 4 input |
| GitHub Actions | Automated builds and releases |

## 🙏 Credits

- [7-Zip](https://www.7-zip.org/) — original project and application identity.
- [ip7z/7zip](https://github.com/ip7z/7zip) — upstream source and official icon asset.
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) — PS4 development toolchain.
- [OpenOrbis SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) — SDL2 port for PS4.
- [PS4-Calculator](https://github.com/bubbleyt702/PS4-Calculator) — reference for the working build and packaging pipeline.

## ⚠️ Disclaimer

This is an independent homebrew project and is not affiliated with, endorsed by, or supported by 7-Zip, its developers, Sony, or PlayStation. Use packages and source code at your own discretion.

---

<div align="center">

**Built for the PS4 homebrew scene.**

</div>
