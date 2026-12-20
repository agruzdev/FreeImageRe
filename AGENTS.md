# AGENTS.md

FreeImageRe is a maintained fork of FreeImage 3.18. C++20, CMake >= 4.2. Keep the public C API/ABI compatible with FreeImage 3.18 and treat file input as untrusted.

## Commands

Run from the repository root. Presets are in `CMakePresets.json`; this Windows example uses `msvc-release`:

```powershell
cmake --preset msvc-release -DFREEIMAGE_BUILD_TESTS=ON
cmake --build build-vs18-release --config Release
ctest --test-dir build-vs18-release -C Release --output-on-failure
```

- Build only the library: add `--target FreeImage` to `cmake --build`.
- Python bindings: configure with `-DFREEIMAGE_WITH_PYTHON_BINDINGS=ON`.
- Linux: `cmake --preset linux-release -DFREEIMAGE_BUILD_TESTS=ON`, then `cmake --build build-linux-release`.
- Android: `cmake --preset android-release-unix` (or `android-release-windows` on Windows); `ANDROID_NDK_HOME` must point to the installed NDK.

## Project layout

- `Source/FreeImage/` — core; register plugins in `Plugin.cpp`. Conversion, IO/memory, quantization, tone mapping, multipage.
- `Source/FreeImageToolkit/` — resize, rotation, filters, channels, colors.
- `Source/Plugins/` — format loaders/savers. Built-in plugins use `FREEIMAGE_WITH_PLUGIN_*`; library-backed plugins use `FREEIMAGE_WITH_LIB*`. Values are generated in `FreeImageOptions.h` in the build tree.
- `Source/Metadata/`, `Source/Python/`, `Source/FreeImage.h`, `Source/FreeImage.hpp` — metadata, Python bindings (nanobind), public C/C++ API.
- `cmake/dependency.*.cmake` pins external libraries; `dependencies/` is generated. `3rdParty/LibJXR` is vendored.
- `TestAPI/` — GoogleTest; new `*.cpp` files are picked up by a glob. Fixtures live in `TestAPI/Input`; outputs go to `TestAPI/Output`.
- `TestSamples/` — CVE samples and `samples.py`; open samples only through that script.
- `.github/workflows/cmake-multi-platform.yml` — CI for Windows x64/ARM64, Linux and Android.
- `Changelog.md`, `CONTRIBUTING.md`, `Readme.md`, `SECURITY-CVE.md` — project documentation.

## Rules

**Always**
- Follow `CONTRIBUTING.md` for branch/PR grouping, code style and test conventions; put review follow-ups in the same branch.
- Update `Changelog.md` under the current version for user-visible changes. For CVE fixes, also update `SECURITY-CVE.md` and `TestSamples` when a sample exists.
- Keep the C API/ABI compatible; do not change existing signatures or structs without need.

**Ask first**
- Before changing the public API/ABI, build presets, or adding/updating a dependency.
- Before touching files or doing refactors outside the requested change.

**Never**
- Commit generated/ignored files (`dependencies/`, `build-*`, `install-*`, `.vs/`, `TestAPI/Output/`), local configs, or secrets.
- Weaken or delete tests to make CI pass.
- Cache dependencies or their build trees in CI; only the Android NDK may be cached.
- Edit sources under `dependencies/`; change dependency versions in `cmake/dependency.*.cmake` instead.

## Before you finish

- Build the affected target and run the relevant tests (see **Commands**).
- Run `git diff --check` and inspect `git status` for accidental files.
