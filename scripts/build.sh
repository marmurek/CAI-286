#!/usr/bin/env bash
# Build the firmware in the toolchain container.
# Usage: scripts/build.sh [make arguments], e.g. scripts/build.sh clean all
#        EXTRA_CFLAGS=-DBEEP_P55 scripts/build.sh   (original Gamebox buzzer wiring)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${IMAGE:-stc-konsolka-toolchain}"

if ! docker image inspect "$IMAGE" >/dev/null 2>&1 || [[ "${REBUILD_IMAGE:-0}" == 1 ]]; then
    docker build -t "$IMAGE" "$ROOT/docker"
fi

docker run --rm \
    --user "$(id -u):$(id -g)" \
    -v "$ROOT:/work" -w /work/firmware \
    -e EXTRA_CFLAGS="${EXTRA_CFLAGS:-}" \
    "$IMAGE" make "$@"
