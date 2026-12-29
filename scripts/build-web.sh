#!/bin/bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"

serve=false
if [[ "${1:-}" == "serve" ]]; then
    serve=true
    shift
fi

export COMPOSE_BAKE=true

docker compose run --rm --remove-orphans --user "$(id -u):$(id -g)" \
    emscripten bash -c \
    'emcmake cmake -S . -B embuild && emmake cmake --build embuild --target px-emu -- -j"$(nproc)" "$@"' \
    -- "$@"

if [[ "$serve" == true ]]; then
    docker compose run --rm --remove-orphans -p 8000:8000 \
        emscripten python3 -m http.server 8000 \
        --bind 0.0.0.0 --directory embuild
fi
