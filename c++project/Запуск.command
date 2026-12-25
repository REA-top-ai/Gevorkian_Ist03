#!/bin/zsh
set -e
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"

# Временные файлы сборки остаются за пределами папки проекта.
build_dir=$(mktemp -d "${TMPDIR:-/tmp}/billiards.XXXXXX")
trap 'rm -rf -- "$build_dir"' EXIT
cmake -S . -B "$build_dir"
cmake --build "$build_dir" -j 4
open "Battle Billiards.app"
