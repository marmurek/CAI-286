#!/usr/bin/env bash
# Build the PC emulator in the toolchain container.
# The binary links against the host's libSDL2-2.0.so.0 at run time.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${IMAGE:-stc-konsolka-toolchain}"

if ! docker image inspect "$IMAGE" >/dev/null 2>&1 || [[ "${REBUILD_IMAGE:-0}" == 1 ]]; then
    docker build -t "$IMAGE" "$ROOT/docker"
fi

docker run --rm \
    --user "$(id -u):$(id -g)" \
    -v "$ROOT:/work" -w /work/emulator \
    "$IMAGE" make "$@"
