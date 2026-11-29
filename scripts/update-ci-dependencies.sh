#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$repo_root"

update_version() {
    local file="$1" remote="$2" tag_pattern="$3" current latest
    current=$(cat "$file")
    latest=$(git ls-remote --tags --refs "$remote" |
        sed -nE "s/^[[:xdigit:]]+[[:space:]]+refs\/tags\/${tag_pattern}$/\1/p" |
        sort -V | tail -n 1)
    if [[ -z "$latest" ]]; then
        printf 'No stable release tags found for %s\n' "$remote" >&2
        return 1
    fi
    if [[ "$latest" != "$current" &&
          "$(printf '%s\n' "$current" "$latest" | sort -V | tail -n 1)" == "$latest" ]]; then
        printf '%s\n' "$latest" > "$file"
        printf '%s: %s -> %s\n' "$file" "$current" "$latest"
    else
        printf '%s: %s\n' "$file" "$current"
    fi
}

update_version versions/ffmpeg.txt https://github.com/FFmpeg/FFmpeg.git 'n([0-9]+\.[0-9]+(\.[0-9]+)?)'
update_version versions/qt.txt https://github.com/qt/qtbase.git 'v(6\.[0-9]+\.[0-9]+)'
