# 7z-PS4

A native PlayStation 4 ZIP extraction utility built with OpenOrbis and SDL2.

## Package

The GitHub Actions build produces the package with this exact filename:

`7z v0.1.pkg`

The SFO application version is `00.01` (displayed as 0.1).

## Planned archive workflow

Put ZIP archives directly in `data/7z/`. On launch, the app will list the archives and let you select one with the DualShock 4.

Selected archives will be extracted into their own directory under `data/7z/extracted/`:

```text
data/7z/
├── example.zip
├── games.zip
└── extracted/
    ├── example/
    └── games/
```

The original ZIP stays in the root folder. Missing directories will be created automatically. Existing files must never be silently overwritten.

## Build system

This project now uses the proven OpenOrbis + SDL2 build and PKG packaging setup from [PS4-Calculator](https://github.com/bubbleyt702/PS4-Calculator), including its toolchain setup, compatibility modules, EBOOT creation, GP4 generation and package validation.

The official 7-Zip application icon is sourced from the upstream [ip7z/7zip repository](https://github.com/ip7z/7zip), at `CPP/7zip/UI/FileManager/7zipLogo.ico`.

Push to `main` or manually run **Actions → Build 7z PS4**. The resulting `7z v0.1.pkg` is uploaded as a workflow artifact.

## Development status

**Initial native app scaffold.** The build foundation and icon are configured. ZIP listing, extraction-engine integration, progress reporting and safe extraction are not implemented yet. A successful CI package build does not prove on-console functionality.

## Credits

- [7-Zip](https://www.7-zip.org/) — archive engine and original application identity.
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
- [SDL2 PS4 port](https://github.com/OpenOrbis/SDL-PS4)
