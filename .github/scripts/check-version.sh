#!/usr/bin/env bash
# Fails unless the release tag is v<VERSION> for the VERSION in the project() call of CMakeLists.txt.
# Usage: check-version.sh <tag>
set -euo pipefail

tag=${1:?usage: check-version.sh <tag>}
version=$(sed -n 's/^[[:space:]]*VERSION[[:space:]]\{1,\}\([0-9][0-9.]*\).*/\1/p' CMakeLists.txt | head -n 1)
if [[ -z $version ]]; then
    echo "Could not find the project VERSION in CMakeLists.txt."
    exit 1
fi
if [[ $tag != "v$version" ]]; then
    echo "Tag $tag does not match the project version $version in CMakeLists.txt."
    exit 1
fi
echo "Tag $tag matches the project version."
