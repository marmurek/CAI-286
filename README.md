# CAI-268 Pixel Game Console: firmware mod

Extended firmware and a PC emulator for the **CAI-268 Pixel Game Console**, a DIY soldering kit
built around an STC15F2K60S2 (8051) microcontroller with an 8x16 LED matrix, a 3-digit
7-segment display, five buttons and a buzzer.

The stock firmware ("Gamebox v1.1", four games) was ported from Keil C51 to the free SDCC
compiler and extended to **15 games**, a new boot splash, menu sounds and persistent settings
and high scores. Everything builds in Docker; the same game code also runs on a PC in an SDL2
emulator.

![Emulator: racing game](docs/img/emulator-racing.png) ![Boot splash](docs/img/splash.gif)

## Features

- **16 games**: the four originals (Tetris, Snake, Racing, Shooter) plus Breakout, Stacker,
  Flappy (landscape), Pong vs CPU, Simon, Tron vs CPU, Reaction test, Space Invaders, Frogger,
  Sokoban (10 solver-checked levels), Pac-Man lite and Tanks.
- **Boot splash**: hyperspace star field, the name "TYMEK" scrolling up like an opening crawl,
  and the Star Wars main theme. Any button skips it.
- **Menu**: click sounds, one- or two-digit item numbers, brightness and sound settings, and the
  selected game's record on the score display.
- **Persistent data** in the chip's data EEPROM: brightness, sound on/off and a record per game,
  written with wear levelling and power-loss protection. A new record makes the end screen blink.
- **Sound effects** for moves, bounces, hits and game starts in every game.
- **Bug fixes** in the original code (a NULL pointer read in the sound ISR, brightness 0% that
  blanked the screen).
- **PC emulator** that compiles the unmodified game code with SDL2: keyboard and mouse input,
  buzzer audio, LED brightness from integrated on-time, and a headless mode with scripted key
  presses and screenshots for automated checks.

Tested on real hardware (CAI-268, December 2026): the 15 games, splash and sound. The newest
additions (menu clicks, EEPROM saves, extra game sounds) are verified in the emulator.

## Repository layout

| Path | Contents |
|---|---|
| `firmware/` | SDCC firmware: `src/` (games, drivers), `include/` (STC15 SFRs, Keil intrinsics), `Makefile` |
| `emulator/` | PC build (SDL2): the same game sources with substitutes for the display, delay, EEPROM and interrupt layer |
| `tools/` | `sokoban_levels.py`: level definitions, breadth-first solver check, C table generator |
| `docker/` | toolchain image: SDCC 4.5, ucsim, stcgal 1.10, gcc, SDL2 |
| `scripts/` | `build.sh`, `flash.sh`, `emu-build.sh`, `emu.sh` |
| `vendor/` | original sources and documentation, kept byte for byte (see [vendor/README.md](vendor/README.md)) |
| `docs/` | [NOTES.md](docs/NOTES.md) (hardware, firmware internals, port, flashing, emulator), [IDEAS.md](docs/IDEAS.md), images |

## Quick start

Requires Docker. The `stc-konsolka-toolchain` image is built automatically on first use.

Build the firmware (`firmware/build/gamebox.hex`):

```bash
scripts/build.sh
```

For the original Gamebox board wiring (buzzer on P5.5 instead of P3.4):

```bash
EXTRA_CFLAGS=-DBEEP_P55 scripts/build.sh clean all
```

Build and run the emulator (built in Docker, runs on the host; needs `libSDL2-2.0.so.0`):

```bash
scripts/emu.sh
```

Emulator keys: arrows or WASD, Enter/Space = OK, M = mute, Esc = quit; the buttons can also be
clicked. UP+DOWN together resets into the bootloader on the console (restarts the emulator).

## Flashing

You need a USB-UART adapter (CH340, CP2102, FT232, ...). The CAI-268 has no UART header, so
connect to the MCU socket or program the chip outside the board:

| Adapter | STC15F2K60S2 (DIP-40) |
|---|---|
| GND | pin 20 |
| TXD | pin 21 (P3.0/RxD) |
| RXD | pin 22 (P3.1/TxD) |

```bash
scripts/flash.sh /dev/ttyUSB0
```

When stcgal prints `Waiting for MCU`, switch the console off and on; the STC bootloader only
listens right after power-up. The script trims the internal RC oscillator to 24 MHz.

Lessons from the first flash:

- **Power the console from USB (5 V)** while flashing. During oscillator trimming the MCU runs
  above 30 MHz and resets on battery voltage ("pulse timeout").
- **FTDI adapters** buffer for 16 ms by default, which also breaks trimming. Before flashing
  (resets when the adapter is unplugged):

  ```bash
  echo 1 | sudo tee /sys/bus/usb-serial/devices/ttyUSB0/latency_timer
  ```
- The stock firmware cannot be read back. This firmware contains the four original games, but a
  spare STC15F2K60S2 (a few euro) lets you swap back at any time.
- Flashing does not erase the data EEPROM, so settings and records survive firmware updates.

## Credits and original sources

- **Gamebox v1.1** by *Jaup* (Jaupin@126.com), 2014: the original game console design, firmware
  (Tetris, Snake, Racing, Shooter, menu) and schematics. The CAI-268 is a clone of this design.
- **Factory kit material** ("俄罗斯方块配套资料": schematics, PCB, Protel project, BOM, Keil
  project and hex), shared by *Kalixtan* in
  [mogoreanu/8x16 issue #1](https://github.com/mogoreanu/8x16/issues/1). Kept in
  `vendor/factory-archive/`.
- **[Chunter1024/STC15-Gamebox](https://gitee.com/Chunter1024/STC15-Gamebox)** on Gitee: a copy
  of the same source with a Proteus project. Kept in `vendor/STC15-Gamebox/`.
- **CAI-268 assembly manual**: photos of the schematic and instructions in `docs/img/`.
- Related projects that helped to understand the hardware:
  [mogoreanu/8x16](https://github.com/mogoreanu/8x16) and
  [AlexeyBond/pixel-play-boy](https://github.com/AlexeyBond/pixel-play-boy).
- Tools: [SDCC](https://sdcc.sourceforge.net/), [stcgal](https://github.com/grigorig/stcgal),
  [SDL2](https://www.libsdl.org/).

## License

The new work in this repository (emulator, tools, scripts, Docker setup, new firmware modules
and documentation) is released under the [MIT License](LICENSE): anyone may use, copy, modify
and distribute it freely.

The original Gamebox firmware, the factory documentation and the CAI-268 manual photos belong
to their respective authors and came without a license. They are included for reference and
preservation, and the MIT License does not apply to them; see [LICENSE](LICENSE) for the
exact split.
