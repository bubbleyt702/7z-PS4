# File Manager Development Plan

This draft pull request is the development and testing area for the next 7z-PS4 features. Changes stay on `feature/file-manager-and-pointer` until they have been built and tested on a real PS4.

## Planned work

- [ ] Replace the ZIP-only start screen with a file browser rooted at `/data/`.
- [ ] Browse directories and display files and folders.
- [ ] Add copy and move operations for files and folders.
- [ ] Add paste, rename, and delete operations with confirmation where appropriate.
- [ ] Add a Windows 11-style white arrow pointer controlled by the left analog stick.
- [ ] Keep D-pad navigation and controller confirmation/back controls fully usable.
- [ ] Preserve ZIP archive inspection and extraction to `/data/7z/extracted/`.

## Verification checklist

- [ ] GitHub Actions build succeeds.
- [ ] App launches on the PS4 without crashing.
- [ ] Browser opens at `/data/` and navigates directories correctly.
- [ ] Pointer movement and hover selection work on the PS4.
- [ ] D-pad navigation works independently of the pointer.
- [ ] Copy, move, paste, rename, and delete are tested with sample files and folders.
- [ ] ZIP extraction still works and retains its existing destination.
- [ ] No unintended overwrite or path traversal is possible.

## Merge policy

Do not merge this pull request until the build passes and each implemented feature has been tested on the PS4. Record any failures here, fix them on this branch, rebuild, and retest before merging.
