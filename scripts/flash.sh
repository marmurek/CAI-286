#!/usr/bin/env bash
# Flash firmware/build/gamebox.hex with stcgal from the toolchain container.
# Usage: scripts/flash.sh [/dev/ttyUSB0] [extra stcgal options]
#
# Connect a 3.3/5 V USB-UART adapter: adapter TX -> MCU pin 21 (P3.0/RxD),
# adapter RX -> MCU pin 22 (P3.1/TxD), GND -> GND. Start the script, then
# power-cycle the console: the STC bootloader only listens right after reset.
# A running Gamebox firmware also enters the bootloader when UP and DOWN are
# held together (IAP_CONTR = 0x60).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${IMAGE:-stc-konsolka-toolchain}"
PORT="${1:-/dev/ttyUSB0}"
shift || true
HEX="${HEX:-firmware/build/gamebox.hex}"

if [[ ! -e "$ROOT/$HEX" ]]; then
    echo "Missing $HEX; run scripts/build.sh first." >&2
    exit 1
fi

# Allocate a TTY only when there is one, so the script also runs non-interactively.
TTY_FLAG=()
[[ -t 0 && -t 1 ]] && TTY_FLAG=(-t)

# -t 24000: trim the internal RC oscillator to 24 MHz (FOSC in config.h).
docker run --rm -i "${TTY_FLAG[@]}" \
    --device "$PORT:$PORT" \
    -v "$ROOT:/work" -w /work \
    "$IMAGE" stcgal -P stc15 -p "$PORT" -t 24000 "$@" "$HEX"
