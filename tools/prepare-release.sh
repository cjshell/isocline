#!/usr/bin/env bash
# Run in a clean standalone checkout. Only the editor subtree comes from cjsh.
set -euo pipefail
tag=${1:?Specify the cjsh release tag.}
[[ $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "Use a stable vX.Y.Z tag." >&2; exit 1; }
git diff --quiet HEAD -- cjsh-isocline isocline.h CJSH_COMMIT VERSION
published=$(gh api "repos/cjshell/cjsh/releases/tags/$tag" \
    --jq 'select(.draft == false and .prerelease == false) | .tag_name')
[[ $published == "$tag" ]]
git fetch --no-tags --depth=1 https://github.com/cjshell/cjsh.git "refs/tags/$tag"
source_commit=$(git rev-parse 'FETCH_HEAD^{commit}')
git diff --no-renames --binary HEAD "$source_commit" -- cjsh-isocline/ | git apply --allow-empty --index
[[ $(git write-tree --prefix=cjsh-isocline/) == "$(git rev-parse "$source_commit:cjsh-isocline")" ]]
printf '%s\n' "$source_commit" > CJSH_COMMIT
printf '%s\n' "${tag#v}" > VERSION
python3 tools/amalgamate.py
git add CJSH_COMMIT VERSION isocline.h
