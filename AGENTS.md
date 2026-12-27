# Isocline agent instructions

## Repository boundaries

- Do not edit files under `cjsh-isocline/`. That directory mirrors `cjshell/cjsh` verbatim at the commit recorded in `CJSH_COMMIT`.
- Do not edit `isocline.h` by hand. Regenerate it with `python3 tools/amalgamate.py` only when syncing `cjsh-isocline/`.
- Edit CMake files, presets, `tools/`, `examples/`, `tests/`, `docs/`, workflows, and root Markdown files in this repository.

## Build and test

Run these commands from the repository root:

```sh
cmake --preset release
cmake --build --preset release --parallel 2
ctest --preset release -j 2
```

Test shared library symbols, consumer integration, and sanitizers after CMake or C/C++ test changes:

```sh
cmake --preset shared && cmake --build --preset shared --parallel 2 && ctest --preset shared -j 2
cmake --preset debug && cmake --build --preset debug --parallel 2 && ctest --preset debug -j 2
```

Run lint checks before opening a pull request:

```sh
python3 tools/lint.py
```

Build and check the documentation site after changing `docs/` or `docs/hooks/`:

```sh
mkdocs build --strict --config-file docs/mkdocs.yml
python3 tests/docs/check.py
```

## Pull request workflow

1. Create a worktree under `~/worktrees/isocline/<name>` from `origin/main`.
2. Commit focused changes and push the branch to `origin`.
3. Open a pull request against `main`.
4. Wait until all CI checks pass. Fix any failing check before merging.
5. Keep all GitHub Actions pinned to full 40-character commit SHAs.
