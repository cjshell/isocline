# Packaging Isocline

This guide is for people who package `libisocline` for a Linux distribution, BSD port, Homebrew, vcpkg, or another package manager.

## Source

Use `isocline-vX.Y.Z-source.tar.gz` from the [release assets](https://github.com/cjshell/isocline/releases).
The archive contains `VERSION`, `CJSH_COMMIT`, `cjsh-isocline/`, `isocline.h`, CMake configuration, examples, and tests.
It builds without Git or network access.
Check the file against `SHA256SUMS` from the same release.

## Build

Isocline requires CMake 3.16 or newer, a C11 compiler, and POSIX threads.
It has no third-party runtime dependencies.

```sh
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DBUILD_SHARED_LIBS=ON \
    -DISOCLINE_BUILD_TESTS=OFF \
    -DISOCLINE_BUILD_EXAMPLES=OFF \
    -DISOCLINE_USE_CCACHE=OFF
cmake --build build --parallel 2
DESTDIR="$pkgdir" cmake --install build
```

Set `-DBUILD_SHARED_LIBS=OFF` to build a static library (`libisocline.a`).
Shared builds set `VERSION` to `X.Y.Z`, set `SOVERSION` to `X`, export public `ic_*` symbols, and keep internal `ic_private` functions hidden.

## Test

Run the test suite before packaging by leaving `-DISOCLINE_BUILD_TESTS=ON` (requires Python 3.9+ and a C++17 compiler for the C++ and consumer suites):

```sh
ctest --test-dir build -j 2 --output-on-failure
```

For a minimal installed smoke test:

```sh
pkg-config --modversion isocline
printf '#include <isocline.h>\nint main(void){return ic_term_get_color_bits()<0;}\n' \
    | cc -std=c11 -x c - $(pkg-config --cflags --libs isocline) -o /tmp/isocline-smoke
/tmp/isocline-smoke
```

## Installed files

The build installs these files under `CMAKE_INSTALL_PREFIX`:

- `include/isocline.h`
- `include/isocline/isocline.h`
- `include/isocline/keybinding/keybindings.h`
- `include/isocline/keybinding/keycodes.h`
- `include/isocline/single_header/isocline.h`
- `lib/libisocline.a` or `lib/libisocline.so` / `lib/libisocline.dylib`
- `lib/cmake/isocline/isoclineConfig.cmake`
- `lib/cmake/isocline/isoclineConfigVersion.cmake`
- `lib/cmake/isocline/isoclineTargets.cmake`
- `lib/pkgconfig/isocline.pc`
- `share/licenses/isocline/LICENSE`
- `share/licenses/isocline/THIRD_PARTY_NOTICES`

Keep both `LICENSE` and `THIRD_PARTY_NOTICES` in your package at the path your distribution expects.
