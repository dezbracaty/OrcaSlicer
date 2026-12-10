# OrcaSlicer v2.5.3 headless core

This local preparation starts at official tag `v2.5.3`
(`40c05129f566f3aef354ef4f9a6b3761fc678365`). The desktop source trees,
application entry points, GUI dependencies and packaging targets are removed.
The target `libslicer` builds `src/libslic3r` as a static archive, without a
GPlatform API facade or product-specific algorithms and presets.

Use the maintained standalone presets:

```sh
cmake --preset macos-arm64-release -DCMAKE_PREFIX_PATH="<dependency install prefixes>"
cmake --build --preset macos-arm64-release
```

The expected artifact is
`build-libslicer/release/arm64/src/libslic3r/liblibslicer.a`.
Debug, macOS x86_64, Linux and Windows presets are also provided.

Dependencies must be installed separately and compatible with the official tag.
In particular, retain the tag's Expat >= 2.10.0, Eigen >= 5.0.1 and CGAL >= 6.2
requirements, Assimp, OpenVDB, OCCT and the other packages found by the root and
core CMake files. Historical dependency fetch recipes are not imported into this
preparation. Supply machine paths through cache parameters or a local user preset.

Profiles and runtime data remain in `resources`. Consumers must set the resource
directory using the existing kernel API. No desktop application, SDK facade,
installer, deployment or application acceptance result is produced here.

An optional kernel-only cube slicing smoke test uses the same build:

```sh
cmake --preset macos-arm64-release -DLIBSLICER_BUILD_SMOKE=ON -DCMAKE_PREFIX_PATH="<dependency install prefixes>"
cmake --build --preset macos-arm64-release --target libslicer_smoke
ctest --test-dir build-libslicer/release/arm64 -C Release -R '^headless_slicing_smoke$' --output-on-failure
```

It exports G-code using the existing `Print` pipeline and the checkout's resources.
It does not enable the original GUI-dependent test suites or provide App acceptance.
