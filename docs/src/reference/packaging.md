# Packaging

This guide covers building and packaging Isocline for distributions and package managers.

## Source archives

Use `isocline-vX.Y.Z-source.tar.gz` from the [release assets](https://github.com/cjshell/isocline/releases).
The archive includes the `VERSION` file and builds without Git or network access.
Verify downloads against the release `SHA256SUMS` file.

## Build and install

Build a static or shared library with CMake 3.16 or newer and a C11 compiler.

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

Set `-DBUILD_SHARED_LIBS=OFF` to ship a static library (`libisocline.a`).

## Installed layout

`cmake --install` places these files under `CMAKE_INSTALL_PREFIX`:

- `include/isocline.h` (public forwarding header)
- `include/isocline/isocline.h`
- `include/isocline/keybinding/keybindings.h`
- `include/isocline/keybinding/keycodes.h`
- `include/isocline/single_header/isocline.h` (standalone single-file header)
- `lib/libisocline.a` or `lib/libisocline.so` / `lib/libisocline.dylib`
- `lib/cmake/isocline/isoclineConfig.cmake`
- `lib/cmake/isocline/isoclineConfigVersion.cmake`
- `lib/cmake/isocline/isoclineTargets.cmake`
- `lib/pkgconfig/isocline.pc`
- `share/licenses/isocline/LICENSE`
- `share/licenses/isocline/THIRD_PARTY_NOTICES`

Keep both `LICENSE` and `THIRD_PARTY_NOTICES` in the package at the path your distribution expects.

## Smoke test

Test the installed `pkg-config` file and library linkage:

```sh
pkg-config --modversion isocline
printf '#include <isocline.h>\nint main(void){return ic_term_get_color_bits()<0;}\n' \
  | cc -std=c11 -x c - $(pkg-config --cflags --libs isocline) -o /tmp/isocline-check
/tmp/isocline-check
```
