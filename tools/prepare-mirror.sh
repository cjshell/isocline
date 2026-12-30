#!/usr/bin/env bash
# Run in a clean standalone checkout. Only the editor subtree comes from cjsh.
set -euo pipefail
ref=${1:?Specify master or a stable cjsh release tag.}
git diff --quiet HEAD -- cjsh-isocline isocline.h CJSH_COMMIT VERSION
if [[ $ref == master ]]; then
    # An unrelated shell commit must not invalidate an editor update during CI.
    source_ref=$(gh api 'repos/cjshell/cjsh/commits?sha=master&path=cjsh-isocline&per_page=1' --jq '.[0].sha')
    [[ $source_ref =~ ^[0-9a-f]{40}$ ]]
    release=latest
else
    [[ $ref =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "Use a stable vX.Y.Z tag." >&2; exit 1; }
    source_ref="refs/tags/$ref"
    release="tags/$ref"
fi
tag=$(gh api "repos/cjshell/cjsh/releases/$release" \
    --jq 'select(.draft == false and .prerelease == false) | .tag_name')
[[ $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ && ( $ref == master || $tag == "$ref" ) ]]
git fetch --no-tags --depth=1 https://github.com/cjshell/cjsh.git "$source_ref"
source_commit=$(git rev-parse 'FETCH_HEAD^{commit}')
git diff --no-renames --binary HEAD "$source_commit" -- cjsh-isocline/ | git apply --allow-empty --index
[[ $(git write-tree --prefix=cjsh-isocline/) == "$(git rev-parse "$source_commit:cjsh-isocline")" ]]
printf '%s\n' "$source_commit" > CJSH_COMMIT
printf '%s\n' "${tag#v}" > VERSION
python3 tools/amalgamate.py
git add CJSH_COMMIT VERSION isocline.h
