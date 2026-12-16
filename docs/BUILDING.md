# Build and customization

## 1. Configure the project

Edit `project.mk` before building:

| Setting | Purpose |
|---|---|
| `APP_NAME` | Name displayed in the PS4 UI |
| `PKG_NAME` | Safe filename prefix for the generated PKG |
| `VERSION` | PS4 application version, e.g. `01.00` |
| `TITLE_ID` | Unique 9-character title identifier |
| `CONTENT_ID` | Unique 36-character package content ID |
| `PAID` | Identifier passed to `create-fself` |
| `USE_SDL2` | `1` to enable SDL2; `0` to disable it |
| `EXTRA_LIBS` | Additional linker libraries |

Use unique identifiers for every app. Do not publish with the example IDs. Keep `PKG_NAME` to letters, numbers, dots, underscores and hyphens.

## 2. Add source and assets

- Put `.c` and `.cpp` files in `src/`.
- Put project headers in `include/`.
- Put runtime files that must ship with the app in `assets/`. The folder structure is retained in the package.
- Put additional PS4 modules in `sce_module/`.
- Replace `assets/icon0.svg`. The workflow converts it to a 512×512 RGB `sce_sys/icon0.png`.

The default starter source uses SDL2. If `USE_SDL2=0`, replace `src/main.cpp` with code that does not include SDL headers or call SDL functions.

## 3. Build with GitHub Actions

Push to `main` or run **Actions → Build PS4 Homebrew → Run workflow**. The workflow downloads/caches OpenOrbis, installs SDL2 only when enabled, compiles the project, creates the configured PKG filename, validates and extracts it for structural checks, then uploads the PKG artifact.

The artifact is named after `PKG_NAME` and `VERSION`. If GitHub artifact storage is unavailable, the build log reports that separately; a manual release can still be published.

## 4. Publish a release

Run the workflow manually, enable **Publish GitHub Release**, and provide a unique tag. The tag is chosen manually; there is no automatic version counter.

The repository must allow workflows to create releases: Settings → Actions → General → Workflow permissions → Read and write permissions.

## 5. Add libraries and dependencies

Add headers to `include/` or a project-specific include directory and add the corresponding include flag in the Makefile. Add linker flags/libraries through `EXTRA_LIBS` in `project.mk` where possible.

For third-party libraries, document the exact source, version, build steps and license. Do not assume desktop Linux libraries are compatible with the PS4 target; dependencies generally need to be built for the OpenOrbis target.

## 6. Native or specialized projects

Set `USE_SDL2=0`, replace the SDL2 starter source, and adjust `LIBS`, include paths and compiler flags for the APIs your project actually uses. Some ports require upstream patches, generated files, custom build steps or extra runtime modules. This template provides a reusable packaging pipeline, not a universal porting layer.
