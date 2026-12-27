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

## Pull request and merge rules

GitHub rejects a direct push to `main`. Send each change through a pull request.

1. Create a branch from `origin/main` in a separate worktree under `~/worktrees/isocline/<name>`. Commit there.
2. Push the branch to `origin`.
3. Open a pull request against `main`.
4. Wait until all required checks pass (`gh pr checks <number> --required --watch`). If a check fails, fix the cause.
5. If GitHub reports the branch as behind, merge `origin/main` into it. Then repeat step 4.
6. Merge with the GitHub merge API: `gh api -X PUT repos/cjshell/isocline/pulls/<number>/merge -f merge_method=squash -f sha=<head commit>`.
   `gh pr merge --squash` refuses pull requests with unsigned commits. Do not use `--admin`.
7. Do not change the ruleset. Do not run `git reset --hard` in the shared checkout.
8. Remove each temporary worktree with `git worktree remove` after its pull request merges.
9. Keep all GitHub Actions pinned to full 40-character commit SHAs.
