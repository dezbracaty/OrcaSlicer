# libslicer headless preparation

Standalone static library extracted from official OrcaSlicer v2.5.3.
Use `cmake --preset macos-arm64-release` then `cmake --build --preset macos-arm64-release`.
Supply separately built compatible dependencies using CMAKE_PREFIX_PATH.
Other maintained presets cover Linux, Windows and macOS x86_64.
The target is libslicer; no desktop executable or product facade is built.
Preserve official slicing behavior, profiles and required runtime data.
