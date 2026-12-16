# Troubleshooting

## Toolchain setup fails

Check the OpenOrbis download and extraction steps. The workflow expects to find link.x, clang++, ld.lld, create-fself, PkgTool.Core and PS4 compatibility resources in the toolchain.

## SDL2 headers or library are missing

Confirm that the SDL2 PS4 archive downloaded and extracted into OO_PS4_TOOLCHAIN. Check the source includes and confirm -lSDL2 remains in LIBS.

## Undefined references during linking

The app may use a PS4 system API or third-party library that is not in the default LIBS. Add the correct library and required include paths after verifying the API and SDK library name.

## Icon conversion fails

Check that assets/icon0.svg exists and is valid SVG. The workflow converts it to a 512×512 RGB PNG.

## PKG packaging fails

Check PARAM.SFO values, CONTENT_ID, generated EBOOT, icon and required system modules. Find the first failing command in the Actions log; the final Make error is often only a summary.

The Makefile uses the final output produced by create-fself as eboot.bin. Do not replace it with an intermediate OELF file.

## PKG installs but the app crashes

A successful CI build and package validation do not confirm runtime correctness. Record:
- PS4 firmware and homebrew environment.
- Project commit and PKG release tag.
- Exact error code or observed behavior.
- Whether the crash occurs at launch, during initialization or after a specific action.
- Relevant logs, if available.

Test changes on the console before marking a runtime fix verified.

## Keep a project-specific fix history

Record each issue, root cause, change and hardware test result. Do not assume a fix from one app applies to another without checking the technical cause.
