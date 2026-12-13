#!/usr/bin/env bash
# Build (if needed) and start the PC emulator on the host.
# Usage: scripts/emu.sh [emulator options], see scripts/emu.sh --help
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
"$ROOT/scripts/emu-build.sh" >/dev/null
exec "$ROOT/emulator/build/konsolka-emu" "$@"
