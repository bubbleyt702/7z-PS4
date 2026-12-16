# 7z-PS4

Native PS4 ZIP extraction utility using OpenOrbis and SDL2.

## Planned folder layout

Put ZIP archives directly in `data/7z/`. The app will list them at launch and extract a selected archive into its own directory under `data/7z/extracted/`.

```text
data/7z/
├── example.zip
├── games.zip
└── extracted/
    ├── example/
    └── games/
```

The original ZIP remains in the root folder. The app will create missing directories and handle existing output safely.

## Build

This repository uses [PS4-Homebrew-Template](https://github.com/bubbleyt702/PS4-Homebrew-Template) as its OpenOrbis/SDL2 build foundation. Push to `main` or run **Actions → Build PS4 Homebrew** to build and validate a PKG.

## Status

**Scaffold stage.** The build system and package configuration are being set up. The ZIP extraction engine and runtime extraction workflow are not implemented or verified yet.

A successful CI build only confirms that a PKG was produced and structurally validated. It does not prove the app works on a PS4.

## Upstream

- [PS4 Homebrew Template](https://github.com/bubbleyt702/PS4-Homebrew-Template)
- [7-Zip source](https://github.com/ip7z/7zip)
