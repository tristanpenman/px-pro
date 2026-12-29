#!/bin/bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"

run=false
if [[ "${1:-}" == "run" ]]; then
    run=true
    shift
fi

cmake -S . -B build && cmake --build build --target px-emu -- "$@"

if [[ "$run" == true ]]; then
    exec "$repo_root/build/px-emu"
fi
