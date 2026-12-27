#!/usr/bin/env bash
# Publish only the tree that both test runners built.
set -euo pipefail
bash tools/prepare-release.sh "$TAG"
[[ $(git write-tree) == "$TESTED_TREE" ]]
source_commit=$(cat CJSH_COMMIT)
previous=$(git show HEAD:CJSH_COMMIT)
repo=cjshell/isocline
gh auth setup-git

if [[ -n $(git ls-remote --tags origin "refs/tags/$TAG") ]]; then
    git fetch --no-tags origin "refs/tags/$TAG"
    [[ $(git rev-parse 'FETCH_HEAD^{tree}') == "$TESTED_TREE" ]] || {
        echo "The release tag points to a different tree." >&2
        exit 1
    }
else
    comparison=$(gh api "repos/cjshell/cjsh/compare/$previous...$source_commit" --jq .status)
    git config user.name 'github-actions[bot]'
    git config user.email '41898282+github-actions[bot]@users.noreply.github.com'
    if ! git diff --cached --quiet; then
        git commit -m "Sync Isocline with cjsh $TAG ($source_commit)"
    fi
    refs=("HEAD:refs/tags/$TAG")
    # An older release must never replace newer development sources.
    if [[ $comparison == ahead ]]; then
        refs+=("HEAD:refs/heads/main")
    fi
    git push --atomic origin "${refs[@]}"
fi

release=$(gh release view "$TAG" -R "$repo" --json isDraft --jq .isDraft 2>/dev/null || true)
if [[ $release == false ]]; then
    echo "Isocline $TAG already exists."
    exit 0
fi

archive="isocline-$TAG-source.tar.gz"
git archive --format=tar.gz --prefix="isocline-$TAG/" -o "$archive" "$TAG"

if [[ -z $release ]]; then
    notes=$(cat <<EOF
Built from [cjsh $TAG](https://github.com/cjshell/cjsh/releases/tag/$TAG) at [\`$source_commit\`](https://github.com/cjshell/cjsh/tree/$source_commit/cjsh-isocline).

- Download \`isocline.h\` for the single-header C11 library.
- Download \`$archive\` for the full CMake, \`pkg-config\`, examples, and test tree.
- Verify downloads with \`SHA256SUMS\`.
- Read the [documentation](https://cjshell.github.io/isocline/) for integration guides and the C API reference.
EOF
    )
    gh release create "$TAG" -R "$repo" --verify-tag --draft --title "Isocline $TAG" --notes "$notes"
fi

sha256sum isocline.h "$archive" LICENSE THIRD_PARTY_NOTICES > SHA256SUMS
gh release upload "$TAG" -R "$repo" --clobber isocline.h "$archive" LICENSE THIRD_PARTY_NOTICES SHA256SUMS
latest=$(gh api repos/cjshell/cjsh/releases/latest --jq .tag_name)
if [[ $latest == "$TAG" ]]; then
    gh release edit "$TAG" -R "$repo" --draft=false --latest
else
    gh release edit "$TAG" -R "$repo" --draft=false --latest=false
fi
