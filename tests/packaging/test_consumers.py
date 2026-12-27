#!/usr/bin/env python3
"""End-to-end integration tests for installed and embedded library consumers."""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import platform
import shlex
import shutil
import subprocess
import sys
import tempfile


def run(cmd: list[str], cwd: Path | None = None, env: dict[str, str] | None = None) -> str:
    result = subprocess.run(
        cmd,
        cwd=cwd,
        env=env,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    if result.returncode != 0:
        raise AssertionError(
            f"Command failed ({result.returncode}): {' '.join(cmd)}\n"
            f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}"
        )
    return result.stdout


def verify_installed_tree(prefix: Path, is_shared: bool) -> tuple[Path, Path]:
    required_files = [
        prefix / "include/isocline.h",
        prefix / "include/isocline/isocline.h",
        prefix / "include/isocline/keybinding/keybindings.h",
        prefix / "include/isocline/keybinding/keycodes.h",
        prefix / "include/isocline/single_header/isocline.h",
        prefix / "share/licenses/isocline/LICENSE",
        prefix / "share/licenses/isocline/THIRD_PARTY_NOTICES",
    ]
    for path in required_files:
        if not path.is_file():
            raise AssertionError(f"Missing installed file: {path}")

    leaked = [
        p.relative_to(prefix).as_posix()
        for p in (prefix / "include").rglob("*.h")
        if p.name in {"common.h", "env.h", "history.h", "term.h", "tty.h", "undo.h"}
    ]
    if leaked:
        raise AssertionError(f"Internal headers leaked into install prefix: {leaked}")

    pc_files = list(prefix.glob("lib*/pkgconfig/isocline.pc"))
    if len(pc_files) != 1:
        raise AssertionError(f"Expected exactly one isocline.pc, found: {pc_files}")
    pc_file = pc_files[0]

    cmake_configs = list(prefix.glob("lib*/cmake/isocline/isoclineConfig.cmake"))
    if len(cmake_configs) != 1:
        raise AssertionError(f"Expected isoclineConfig.cmake, found: {cmake_configs}")

    libdir = pc_file.parents[1]
    if is_shared:
        libs = list(libdir.glob("libisocline*.so*")) + list(libdir.glob("libisocline*.dylib"))
    else:
        libs = list(libdir.glob("libisocline.a"))
    if not libs:
        raise AssertionError(f"Missing built library under {libdir}")

    return pc_file, libdir


def verify_shared_symbols(libdir: Path) -> None:
    nm = shutil.which("nm")
    if not nm:
        return

    system = platform.system()
    if system == "Darwin":
        candidates = sorted(libdir.glob("libisocline*.dylib"))
        target = next((p for p in candidates if not p.is_symlink()), candidates[0])
        out = run([nm, "-gU", str(target)])
        symbols = {line.split()[-1].lstrip("_") for line in out.splitlines() if line.strip()}
    elif system == "Linux":
        candidates = sorted(libdir.glob("libisocline.so*"))
        target = next((p for p in candidates if not p.is_symlink()), candidates[0])
        out = run([nm, "-D", "--defined-only", str(target)])
        symbols = {line.split()[-1] for line in out.splitlines() if line.strip()}
    else:
        return

    for public_symbol in ("ic_readline", "ic_readline_with_status", "ic_style_def", "ic_free"):
        if public_symbol not in symbols:
            raise AssertionError(f"Missing exported public symbol {public_symbol} in {target}")

    for private_symbol in ("ic_memmove", "unicode_to_qutf8", "sbuf_new"):
        if private_symbol in symbols:
            raise AssertionError(f"Private symbol {private_symbol} leaked from {target}")


def verify_find_package_consumer(
    work_dir: Path,
    prefix: Path,
    c_compiler: str,
    cxx_compiler: str | None,
    generator: str | None,
) -> None:
    src = work_dir / "find_package_consumer"
    build = work_dir / "find_package_build"
    src.mkdir(parents=True)

    (src / "main.c").write_text(
        """#include <isocline.h>
#include <isocline/isocline.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    if (strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_SUBMIT), "submit") != 0) {
        return 1;
    }
    char* esc = ic_escape_bbcode("[ok]");
    if (esc == NULL || strcmp(esc, "\\\\[ok]") != 0) {
        return 1;
    }
    ic_free(esc);
    puts("find_package_c_ok");
    return 0;
}
""",
        encoding="utf-8",
    )

    cxx_block = ""
    if cxx_compiler:
        (src / "main.cpp").write_text(
            """#include <isocline.h>
#include <iostream>
#include <string>

int main() {
    if (std::string(ic_readline_disposition_name(IC_READLINE_DISPOSITION_EOF)) != "eof") {
        return 1;
    }
    std::cout << "find_package_cpp_ok\\n";
    return 0;
}
""",
            encoding="utf-8",
        )
        cxx_block = """
enable_language(CXX)
add_executable(consumer_cpp main.cpp)
target_link_libraries(consumer_cpp PRIVATE isocline::isocline)
set_target_properties(consumer_cpp PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)
"""

    (src / "CMakeLists.txt").write_text(
        f"""cmake_minimum_required(VERSION 3.16)
project(isocline_find_package_consumer LANGUAGES C)

find_package(isocline REQUIRED CONFIG)

add_executable(consumer_c main.c)
target_link_libraries(consumer_c PRIVATE isocline::isocline)
set_target_properties(consumer_c PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
{cxx_block}
""",
        encoding="utf-8",
    )

    cfg = [
        "cmake",
        "-S",
        str(src),
        "-B",
        str(build),
        f"-DCMAKE_PREFIX_PATH={prefix}",
        f"-DCMAKE_C_COMPILER={c_compiler}",
    ]
    if cxx_compiler:
        cfg.append(f"-DCMAKE_CXX_COMPILER={cxx_compiler}")
    if generator:
        cfg.extend(["-G", generator])

    run(cfg)
    run(["cmake", "--build", str(build), "--parallel", "2"])

    out_c = run([str(build / "consumer_c")]).strip()
    if out_c != "find_package_c_ok":
        raise AssertionError(f"Unexpected find_package C output: {out_c!r}")
    if cxx_compiler:
        out_cpp = run([str(build / "consumer_cpp")]).strip()
        if out_cpp != "find_package_cpp_ok":
            raise AssertionError(f"Unexpected find_package C++ output: {out_cpp!r}")


def verify_pkg_config_consumer(
    work_dir: Path,
    pc_file: Path,
    libdir: Path,
    c_compiler: str,
    is_shared: bool,
) -> None:
    pkg_config = shutil.which("pkg-config")
    if not pkg_config:
        return

    env = os.environ.copy()
    env["PKG_CONFIG_PATH"] = str(pc_file.parent)

    modversion = run([pkg_config, "--modversion", "isocline"], env=env).strip()
    if not modversion:
        raise AssertionError("pkg-config --modversion isocline returned empty output")

    cflags = shlex.split(run([pkg_config, "--cflags", "isocline"], env=env))
    libs = shlex.split(run([pkg_config, "--libs", "isocline"], env=env))

    src_file = work_dir / "pc_consumer.c"
    exe_file = work_dir / "pc_consumer"
    src_file.write_text(
        """#include <isocline.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    if (strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_IDLE), "idle") != 0) {
        return 1;
    }
    puts("pkg_config_ok");
    return 0;
}
""",
        encoding="utf-8",
    )

    compile_cmd = [c_compiler, "-std=c11", "-Wall", "-Wextra", "-Werror", str(src_file)]
    compile_cmd.extend(cflags)
    compile_cmd.extend(libs)
    if is_shared:
        compile_cmd.append(f"-Wl,-rpath,{libdir}")
    compile_cmd.extend(["-o", str(exe_file)])
    run(compile_cmd, env=env)

    out = run([str(exe_file)]).strip()
    if out != "pkg_config_ok":
        raise AssertionError(f"Unexpected pkg-config output: {out!r}")


def verify_add_subdirectory_consumer(
    work_dir: Path,
    source_dir: Path,
    c_compiler: str,
    generator: str | None,
) -> None:
    src = work_dir / "subdir_consumer"
    build = work_dir / "subdir_build"
    src.mkdir(parents=True)

    (src / "main.c").write_text(
        """#include <isocline.h>
#include <stdio.h>

#if defined(__has_include)
#if __has_include("common.h")
#error "Internal header common.h leaked into consumer include path"
#endif
#if __has_include("env.h")
#error "Internal header env.h leaked into consumer include path"
#endif
#endif

int main(void) {
    puts(ic_readline_disposition_name(IC_READLINE_DISPOSITION_SUBMIT));
    return 0;
}
""",
        encoding="utf-8",
    )

    (src / "CMakeLists.txt").write_text(
        f"""cmake_minimum_required(VERSION 3.16)
project(isocline_subdir_consumer LANGUAGES C)

add_subdirectory("{source_dir.as_posix()}" isocline EXCLUDE_FROM_ALL)

if(TARGET isocline_api_library)
    message(FATAL_ERROR "Subdirectory consumer unexpectedly enabled Isocline tests")
endif()
if(TARGET isocline_example_basic)
    message(FATAL_ERROR "Subdirectory consumer unexpectedly enabled Isocline examples")
endif()

add_executable(subdir_app main.c)
target_link_libraries(subdir_app PRIVATE isocline::isocline)
set_target_properties(subdir_app PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
""",
        encoding="utf-8",
    )

    cfg = [
        "cmake",
        "-S",
        str(src),
        "-B",
        str(build),
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_C_COMPILER={c_compiler}",
    ]
    if generator:
        cfg.extend(["-G", generator])

    run(cfg)
    run(["cmake", "--build", str(build), "--parallel", "2"])

    out = run([str(build / "subdir_app")]).strip()
    if out != "submit":
        raise AssertionError(f"Unexpected add_subdirectory output: {out!r}")


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", required=True)
    parser.add_argument("--build-dir", required=True)
    parser.add_argument("--c-compiler", required=True)
    parser.add_argument("--cxx-compiler", default="")
    parser.add_argument("--generator", default="")
    parser.add_argument("--is-shared", action="store_true")
    parser.add_argument("--sanitizers", action="store_true")
    args = parser.parse_args(argv)

    source_dir = Path(args.source_dir).resolve()
    build_dir = Path(args.build_dir).resolve()
    cxx_compiler = args.cxx_compiler or None
    generator = args.generator or None

    with tempfile.TemporaryDirectory(prefix="isocline-consumer-") as tmp:
        work_dir = Path(tmp)
        prefix = work_dir / "prefix"

        run(["cmake", "--install", str(build_dir), "--prefix", str(prefix)])
        pc_file, libdir = verify_installed_tree(prefix, args.is_shared)

        if args.is_shared and not args.sanitizers:
            verify_shared_symbols(libdir)

        if not args.sanitizers:
            verify_find_package_consumer(work_dir, prefix, args.c_compiler, cxx_compiler, generator)
            verify_pkg_config_consumer(work_dir, pc_file, libdir, args.c_compiler, args.is_shared)

        verify_add_subdirectory_consumer(work_dir, source_dir, args.c_compiler, generator)

    print("All installed, pkg-config, and add_subdirectory consumer tests passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
