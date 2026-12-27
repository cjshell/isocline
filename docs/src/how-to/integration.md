# Integration

Isocline supports four integration workflows on macOS and Linux: single-header compilation, CMake `FetchContent` or `add_subdirectory`, installed CMake `find_package`, and `pkg-config`.

## Requirements

- A C11 compiler (GCC or Clang)
- POSIX threads (`-pthread`)
- CMake 3.16 or newer for CMake builds (CMake 3.25 or newer for `CMakePresets.json`)
- Python 3.9 or newer only when regenerating `isocline.h` or running the Python test suites

## Single-header library

Download `isocline.h` from the [GitHub releases](https://github.com/cjshell/isocline/releases) page.
In one C11 translation unit, define `ISOCLINE_IMPLEMENTATION` before any system headers.

```c
#define ISOCLINE_IMPLEMENTATION
#include "isocline.h"
```

Include `"isocline.h"` normally without `ISOCLINE_IMPLEMENTATION` in all other C or C++ files.
Compile and link with C11 and `-pthread`.

```sh
cc -std=c11 -pthread impl.c app.c -o app
```

### C++ single-header usage

Compile the implementation unit with a C11 compiler, then link that object into your C++ program.

```sh
cc -std=c11 -c isocline_impl.c -o isocline_impl.o
c++ -std=c++17 -pthread app.cpp isocline_impl.o -o app
```

## CMake `FetchContent`

Pin a stable release tag when pulling Isocline into a CMake project.

```cmake
include(FetchContent)
FetchContent_Declare(
    isocline
    GIT_REPOSITORY https://github.com/cjshell/isocline.git
    GIT_TAG        v2.2.0
)
FetchContent_MakeAvailable(isocline)

target_link_libraries(my_app PRIVATE isocline::isocline)
```

When you add Isocline as a subproject, it disables tests, examples, and install rules by default.
Consumers receive only the public headers (`<isocline.h>` and `<isocline/isocline.h>`). Internal implementation headers never leak into the consumer include path.

## CMake `add_subdirectory`

Clone or vendor this repository as `isocline/` inside your project tree.

```cmake
add_subdirectory(isocline EXCLUDE_FROM_ALL)
target_link_libraries(my_app PRIVATE isocline::isocline)
```

You can also link `isocline::single_header` if you prefer the amalgamated header target.

## System install and `find_package`

Build and install the static or shared library into a prefix.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build --parallel 2
cmake --install build
```

Pass `-DBUILD_SHARED_LIBS=ON` to build `libisocline.so` or `libisocline.dylib` instead of `libisocline.a`.
Shared builds export public `ic_*` symbols and keep internal `ic_private` helpers hidden.

Consume the installed package from CMake:

```cmake
find_package(isocline REQUIRED CONFIG)
target_link_libraries(my_app PRIVATE isocline::isocline)
```

## `pkg-config`

Installing the library writes `isocline.pc` under `<libdir>/pkgconfig`.

```sh
cc -std=c11 app.c $(pkg-config --cflags --libs isocline) -o app
```

For a custom prefix, point `PKG_CONFIG_PATH` at `<prefix>/lib/pkgconfig`.

## CMake build options

| Option | Default (top-level) | Default (subproject) | Purpose |
| --- | --- | --- | --- |
| `BUILD_SHARED_LIBS` | `OFF` | `OFF` | Build a shared library instead of a static library |
| `ISOCLINE_BUILD_TESTS` | `ON` | `OFF` | Build and register the CTest suites |
| `ISOCLINE_BUILD_EXAMPLES` | `ON` | `OFF` | Build the example programs under `examples/` |
| `ISOCLINE_INSTALL` | `ON` | `OFF` | Enable `cmake --install`, CMake config, and `isocline.pc` |
| `ISOCLINE_ENABLE_ASAN` | `OFF` | `OFF` | Build with AddressSanitizer |
| `ISOCLINE_ENABLE_UBSAN` | `OFF` | `OFF` | Build with UndefinedBehaviorSanitizer |
| `ISOCLINE_USE_CCACHE` | `ON` | `OFF` | Use `ccache` as compiler launcher when installed |
