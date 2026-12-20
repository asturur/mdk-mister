#!/bin/bash
# Recreate the two upstream checkouts and the SDK without resetting existing work.
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/versions.sh
checkout_upstream() {
    local repo=$1 dir=$2 rev=$3
    if [ ! -e "$dir" ]; then
        if [[ $repo == "$MDK_REPO" ]]; then
            git clone --branch main --single-branch --no-checkout "https://github.com/$repo.git" "$dir"
        else
            git clone --no-checkout "https://github.com/$repo.git" "$dir"
        fi
        git -C "$dir" switch --detach "$rev"
    fi
    # Older local worktrees may already carry the port on a development branch.
    if [[ $repo == "$MDK_REPO" && -d $dir/.git && $(git -C "$dir" branch --show-current) == pinedra-mister ]] &&
       git -C "$dir" merge-base --is-ancestor "$rev" HEAD; then
        return 0
    fi
    if [ ! -e "$dir/.git" ] || [ "$(git -C "$dir" rev-parse HEAD)" != "$rev" ]; then
        echo "Expected $repo at $rev in $dir. Existing files were left in place." >&2
        exit 1
    fi
}
if [[ $# -gt 1 || ( $# -eq 1 && $1 != --snapshot ) ]]; then
    echo "Usage: bash scripts/setup.sh [--snapshot]" >&2
    exit 2
fi
if [[ ${1:-} == --snapshot && ! -e mdk-sdl ]]; then
    bash scripts/restore-mdk.sh
fi
if [[ ! -d mdk-sdl/.git || $(git -C mdk-sdl rev-parse 'HEAD^{tree}') != "$MDK_SNAPSHOT_TREE" ]]; then
    checkout_upstream "$MDK_REPO" mdk-sdl "$MDK_REV"
fi
checkout_upstream catallo/pinedra-gpu pinedra-gpu "$PINEDRA_REV"
patch="$PWD/patches/mdk-sdl.patch"
if git -C mdk-sdl apply --reverse --check "$patch" 2>/dev/null; then
    echo "MDK patch already applied"
else
    git -C mdk-sdl apply --check "$patch"
    git -C mdk-sdl apply "$patch"
fi
mkdir -p .tools
sdk=pinedra-sdk-$SDK_VERSION
archive=$sdk.tar.gz
if [ ! -f ".tools/$archive" ]; then
    curl -fsSL --retry 3 "https://github.com/catallo/pinedra-driver/releases/download/v$SDK_VERSION/$archive" -o ".tools/$archive.part"
    (cd .tools && printf '%s  %s\n' "$SDK_SHA256" "$archive.part" | shasum -a 256 -c -)
    mv ".tools/$archive.part" ".tools/$archive"
fi
(cd .tools && printf '%s  %s\n' "$SDK_SHA256" "$archive" | shasum -a 256 -c -)
if [ ! -d ".tools/$sdk" ]; then
    tar -xzf ".tools/$archive" -C .tools
fi
test -f ".tools/$sdk/core/Pinedra SDK.rbf"
echo "Sources and SDK ready"
