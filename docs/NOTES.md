# Notes: CAI-268 Pixel Game Console

Last updated 2026-12-13.

## 1. Where the firmware comes from

| When | What | Source |
|---|---|---|
| 2014-01 – 2014-10 | "Jaup" (Jaupin@126.com) writes "Gamebox": Snake, Tetris, Racing, Shooter, menu, brightness, sound. Original PCB with an IAP15F2K60S2 in LQFP44. | history in the header of `Main.c`, `vendor/factory-archive/程序/Gamebox原理图_PCB.pdf` |
| 2017-12 | The code (Keil 5, "GAMEBOX_CODE_Keil5_v1.1") ships with a DIY kit sold on Taobao. DIP-40 version, buzzer on P5.5. | `vendor/factory-archive/` (build log path: `171228可以编译的程序`) |
| 2018 | The archive "俄罗斯方块配套资料" circulates on forums (51hei). | 51hei thread tid=139010 |
| 2022-03 | The archive is posted on Google Drive in mogoreanu/8x16 issue #1. | `vendor/README.md` |
| 2023-05 | A copy appears on Gitee (Chunter1024/STC15-Gamebox) with small changes. | `vendor/STC15-Gamebox/` |
| later | CAI-268: a clone of the kit with a redesigned board, buzzer on **P3.4**. | kit manual (`docs/img/cai268-*.jpg`) |

The games and menu built from this code are identical to the stock CAI-268 games (confirmed on a
real console). The CAI-268 firmware is therefore this code with at most a different pin map
(buzzer on P3.4).

The CAI-268 manual describes a few things the code does not do literally: "Exit Game: press UP"
(in the code UP only closes the score screen after a game) and the letters "N/F" on the sound
screen (the code draws "ON"/"OFF"). Most likely an imprecise manual, not a different firmware.

Searched sources (English, Chinese, Russian): GitHub, Gitee, CSDN, 51hei, RadioKot, EEWorld,
vendor pages. **No public firmware with more games exists for this board.** Related projects:

- [mogoreanu/8x16](https://github.com/mogoreanu/8x16), `8x16_snake`, `8x16_draw`, `8x16_blink`:
  alternative programs (drawing, Snake) for an older board revision with a different matrix pin map.
- [AlexeyBond/pixel-play-boy](https://github.com/AlexeyBond/pixel-play-boy): a music
  instrument/sequencer firmware (as31 assembler). Matrix, digit and button pins match the
  CAI-268; sound needs a hardware change (expects P3.5).
- [IllusionMZX/51MCU-MGamepad](https://github.com/IllusionMZX/51MCU-MGamepad): different hardware (OLED).

## 2. CAI-268 hardware

MCU: **STC15F2K60S2**, DIP-40, 1T 8051 core, 60 KB flash, 256 B IRAM + 1792 B XRAM, 1 KB data
EEPROM, internal RC oscillator (the firmware assumes 24 MHz). Power: micro USB 5 V (power only,
no data lines) or 3×AAA (4.5 V), selected with switch S1.

### 8x16 matrix (2× 1388B, common anode on the rows)

A row is selected with **1** on its `LED_Rn` line; a pixel lights with **0** on its column line
`LED_Dn`. Row index in the code is `p = n-1`: `p = 0` is the **bottom** row, `p = 15` the top.
Bit 7 of `DispRAM[p]` is the **leftmost** column (`LED_D7`), bit 0 the rightmost.

| Row | Pin | | Row | Pin |
|---|---|---|---|---|
| R16 (top) | P2.6 | | R8 | P0.5 |
| R15 | P4.5 | | R7 | P0.7 |
| R14 | P0.4 | | R6 | P1.3 |
| R13 | P2.7 | | R5 | P0.6 |
| R12 | P0.0 | | R4 | P1.0 |
| R11 | P0.3 | | R3 | P1.2 |
| R10 | P0.1 | | R2 | P1.1 |
| R9 | P0.2 | | R1 (bottom) | P1.6 |

R9–R16 drive the upper module (LED1), R1–R8 the lower one (LED2). This matches the schematic in the
CAI-268 manual (LED1 C0..C7 = P26,P45,P04,P27,P00,P03,P01,P02; LED2 C0..C7 =
P05,P07,P13,P06,P10,P12,P11,P16). The Gitee copy swaps the two modules.

| Column | D0 | D1 | D2 | D3 | D4 | D5 | D6 | D7 |
|---|---|---|---|---|---|---|---|---|
| Pin | P1.5 | P4.1 | P2.2 | P1.4 | P2.1 | P4.4 | P2.0 | P2.4 |

### 3-digit display (3361AS, common cathode)

The segments share their lines with the matrix columns. A segment lights with **1**, a digit is
selected with **0**.

| a | b | c | d | e | f | g | dp |
|---|---|---|---|---|---|---|---|
| P4.1 | P2.4 | P2.1 | P2.0 | P4.4 | P2.2 | P1.4 | not connected |

Digits: d1 = P2.3, d2 = P2.5, d3 = P4.2.

### Buttons (active low, on external interrupts, falling edge)

| Button | Pin | Interrupt | `keypad` |
|---|---|---|---|
| S2 UP | P3.2 | INT0 | 0 |
| S4 RIGHT | P3.3 | INT1 | 1 |
| S6 DOWN | P3.6 | INT2 | 2 |
| S5 OK | P3.7 | INT3 | 3 |
| S3 LEFT | P3.0 (also RxD) | INT4 | 4 |

### Buzzer

Passive buzzer LS1 driven by PNP transistor Q1 (8550) through 1 kΩ: **P3.4 on the CAI-268**, P5.5
on the DIP kit from the archive and on the original design. Idle level is 1 (silent). The SDCC
build uses P3.4 by default; `-DBEEP_P55` selects P5.5.

## 3. Firmware internals

- **Timer0**: 1T mode, 16-bit auto-reload, interrupt every 1 ms. Counts `tms` (game timer) and
  `clock_ms` (free-running clock), times the key repeat lock, sequences melodies (tables of
  `{note, duration×10 ms}`) and writes `IAP_CONTR = 0x60` (reset into the ISP bootloader) while UP
  and DOWN are both held.
- **Timer2**: tone generator. Reload `65536 - FOSC/f`; its interrupt toggles the buzzer pin. Note 0
  is a rest (inaudible frequency).
- **Display**: `MatxDisp()` scans the matrix **pixel by pixel** (128 slots, about 3.5 ms per frame);
  brightness is software PWM through the `Tns(100-duty)` / `Tns(duty)` loops. `SMG_Display()`
  multiplexes the three digits. The game loops refresh the display themselves; there is no display
  interrupt. A pixel is dimmed by lighting it only every n-th refresh.
- **Splash** (`Splash.c`, replaces the stock beep and start animation): a hyperspace jump (stars
  with acceleration and streaks), "TYMEK" scrolling up (5x7 font) and expanding frames on the last
  note, played over the Star Wars main theme (about 6.4 s, the animation lasts as long). Any button
  skips it. Preview: `docs/img/splash.gif`.
- **Tone range**: a `prime_freq` entry is the Timer2 overflow rate; the tone is an octave lower
  because the pin toggles once per overflow. The lowest possible entry is FOSC/65536 ≈ 366, so
  indices 15–17 (392/440/494 → G3/A3/B3) were added for the Star Wars theme. Indices 1–7 play
  C4–B4, 8–14 C5–B5.
- **Menu** (`GUI_Main`): items 1..`GAME_COUNT` are games, followed by brightness (UP/DOWN in 10%
  steps, minimum 10%) and sound (OK). LEFT/RIGHT scroll with a slide animation; the item number has
  one or two digits. Every action clicks. The selected game's record is shown on the score display.
  Games: 1 Tetris, 2 Snake, 3 Racing, 4 Shooter (original), 5 Breakout, 6 Stacker, 7 Flappy
  (landscape, console turned left), 8 Pong vs CPU, 9 Simon, 10 Tron vs CPU, 11 Reaction, 12 Space
  Invaders, 13 Frogger, 14 Sokoban (10 levels from `tools/sokoban_levels.py`), 15 Pac-Man lite, 16 Tanks.
  2048 and Lunar Lander were tried and dropped after testing.
- **Shared helpers for the new games** (`Common.c`): the 1 ms `clock_ms`, the press time `key_time`
  recorded in the button interrupts (millisecond-accurate reaction times), auto-repeat for held
  buttons and landscape-mode macros (`LAND_*`).
- **EEPROM storage** (`Eeprom.c`, `Save.c`): brightness, sound and records for up to 24 games in the
  1 KB data EEPROM (two 512-byte sectors). Saves rotate through sixteen 64-byte slots; each save goes
  to the slot after the newest one and a sector is erased only when the rotation enters it, so the
  other sector always holds the previous save. The magic byte is written last; every record has a
  checksum and a sequence number, and the newest valid record wins at start-up. That is about 8 saves
  per sector erase (100k erase cycles per sector). Settings are saved when leaving their menu item,
  records after a game. In Reaction a lower score is better; in Pong and Tron own points count first,
  then fewer points conceded. stcgal does not erase the EEPROM when flashing
  (`eeprom_erase_enabled=False`), so saves survive firmware updates.
- **Sound effects**: menu clicks (move, end of list, brightness with rising pitch, game start) and
  effects for moves, bounces, hits and starts in the games. In Tetris the added effects play only
  while no melody is running.
- After a game: melody, wipe animation, score on the matrix and the display; UP returns to the menu.
- Memory: Keil build (large model) 9073 B code, 383 B XRAM. Current SDCC build 38 KB code,
  1.2 KB XRAM of 60 KB / 1.75 KB. Directly addressable IRAM (0x00-0x7F) is full: `DispRAM` lives
  in indirect `__idata`, and the stack has 114 bytes above it.

## 4. Keil C51 → SDCC port (`firmware/`)

The game logic is unchanged. Changes:

| Change | Reason |
|---|---|
| `sbit X = P1^5;` → `__sbit __at(0x95) X;`, SFR header generated from the Keil header | SDCC syntax |
| `code/data/bit` → `__code/__data/__bit`, `interrupt n` → `__interrupt(n)` | SDCC syntax |
| `~bit` → `!bit` (three places, e.g. `beep = !beep`) | in Keil `~` on a bit negates it; in SDCC `~1 = -2` is always true, which silences the buzzer and garbles the matrix |
| `--fsigned-char` | Keil's `char` is signed; without it `Check_Down() == -1` is always false and Tetris never ends |
| `typedef.h` based on `<stdint.h>` | fixed type widths in the PC build too |
| `using 1` removed from the Timer0 ISR | the ISR calls `Sound_Tone()`, whose code assumes register bank 0 |
| local `__code` arrays made `static` | SDCC requirement |
| `--model-large` | matches the Keil project (MemoryModel 2) |
| row map, UP to leave the score screen, 28 ms turbo | as in the factory source, not the Gitee copy |
| buzzer on P3.4 | CAI-268 board |

### Bugs in the original code

| Bug | Effect | Status |
|---|---|---|
| A boot `Sound_Tone()` without `Play_Music()` makes the ISR read a melody through `music_p == NULL` | reads a random memory byte on the 8051 (possible stray sounds after boot), crashes on a PC | **fixed** (`music_p` check) |
| `Sound_Init()` writes `(*music_p)[2] = 0` through a NULL pointer | overwrites the byte at address 2 | **removed** |
| Brightness could be lowered to 0% | blank screen, which would persist once settings are saved | **fixed** (minimum 10%) |
| `Sound_Tone()` called from the main loop and from the ISR (Keil warning L15) | note parameters may be corrupted | unchanged |
| Delay loops tuned for 33 MHz while FOSC is 24 MHz | delays about 1.375× longer | unchanged |
| `Create_Food()` (Snake) recurses while its locals are static | after a collision the check loop continues with an overwritten counter | unchanged |
| `int8 k` compared with `K_NULL = 255` in Tetris | dead `case`, harmless | unchanged |

### Verification

- SDCC builds without errors. Remaining warnings: optimizer notes (110), `signed char` vs
  `unsigned char` comparisons (185; the same promotion to `int` as in Keil) and the dead branch in
  Tetris (94).
- ucsim (`ucsim_51 -t 8052`): after 2.6 s of simulation interrupts are enabled (IE = 0x87), Timer2
  runs in 1T mode (AUXR = 0x94) and the program loops in `MatxDisp`. ucsim counts classic 8051
  (12T) cycles, so its timing does not match the STC15.
- Emulator: every game was driven by scripted key presses in headless mode; Sokoban levels 1–3
  were solved with the solver's move sequences; save rotation through both EEPROM sectors was
  checked with 23 consecutive saves.
- **Hardware test (2026-12-13):** firmware with the 15 games flashed to a CAI-268; splash, sound on
  P3.4, matrix orientation, menu and games work. The later build with menu clicks, EEPROM saves and
  the extra game sounds is flashed but not yet confirmed on the console.

## 5. Flashing

1. USB-UART adapter (CH340, CP2102, FT232). Wiring: adapter TX to MCU pin 21 (P3.0/RxD), RX to pin
   22 (P3.1/TxD), GND to pin 20. The CAI-268 has no UART header, so connect to the socket or the
   pins, or program the chip outside the board. A ~300 Ω resistor and a diode in the TX line stop
   the adapter from powering the MCU through its pins (see the pixel-play-boy README and the STC15
   datasheet, p. 29).
2. `scripts/build.sh`, then `scripts/flash.sh /dev/ttyUSB0`.
3. Switch the console off and on: the STC bootloader only listens right after power-up. A running
   Gamebox firmware also enters it while UP and DOWN are held.
4. `stcgal -t 24000` trims the RC oscillator to 24 MHz. Another frequency detunes the sound and the
   1 ms timer.

Windows alternative: STC-ISP, MCU type STC15F2K60S2, IRC 24 MHz.

First flash (2026-12-13, FT232 adapter, BSL 7.2.5S): problems and fixes.

- **No answer ("Waiting for MCU")**: TX/RX swapped. They must be crossed: adapter TXD → pin 21.
- **"Trimming frequency: pulse timeout"**, cause 1: the FTDI driver buffers data for 16 ms. Before
  flashing (the setting is lost when the adapter is unplugged):
  `echo 1 | sudo tee /sys/bus/usb-serial/devices/ttyUSB0/latency_timer`
- **"pulse timeout"**, cause 2: battery power. Trimming runs the MCU through frequencies above
  30 MHz and the STC15F resets on low voltage. Flash with the console on USB power (5 V).
- After trimming the clock measured 24.029 MHz (23.981 MHz on a later flash).

## 6. PC emulator (`emulator/`)

- gcc compiles **the same** game sources (`firmware/src`). Only the hardware modules are replaced:
  - `hal_display.c` instead of `Display_Drives.c`: records what the matrix and display show and
    the scan time,
  - `hal_delay.c` instead of `Delay.c`,
  - `hal_eeprom.c` instead of `Eeprom.c`: the data EEPROM in a file (`emulator/build/eeprom.bin`,
    option `--eeprom`),
  - `regs.c`: SFRs and pins as variables,
  - `include/pc_compat.h`: maps the SDCC extensions to plain C.
- Virtual time: the firmware "spends" time in `MatxDisp` (3.5 ms), `SMG_Display` (0.15 ms) and the
  delays. Every virtual millisecond the Timer0 ISR runs; a button press calls the matching INTx ISR;
  sound is generated from `AUXR`/`T2H`/`T2L` (square wave through SDL audio).
- LED brightness: each pixel's on-time is integrated over a 16.7 ms window, so the brightness PWM,
  short bullet flashes and the food in Snake (drawn with `DisPoint`) look right.
- Headless test mode: `--headless --seed N --press T:KEY[:MS] --shot T:file.bmp --quit T`
  (up to 1024 scripted events). Example:

  ```bash
  emulator/build/konsolka-emu --headless --seed 3 --press 2600:RIGHT --press 3300:OK --shot 7000:snake.bmp --quit 7100
  ```
- Background: an optional `emulator/assets/board.jpg`, converted to `build/board.bmp` at build time.
  Without it the board is drawn from primitives. Element positions are in `emulator/src/layout.h`
  (reference photo 726×1000).
- Limits: the pin level and `Display_Drives.c` are not emulated (a wrong pin map would not show),
  interrupts only run at points where time advances (no true concurrency), and `int` is 16 bits
  only where the code uses the `typedef.h` types. Dimmed pixels look stronger in the emulator than
  on the LEDs.

## 7. Adding a game

1. Write the game in its own `firmware/src/<Game>.c/.h`; use the helpers from `Common.h`
   (`Game_Show`, `Game_Wait`, `Key_Repeat`, `Clock_Elapsed`, `PIX`, `LAND_*`).
2. Include the header in `config.h`, increase `GAME_COUNT`, add the `case` in `main()` and a 4×8
   byte preview animation plus its `case` in `GUI_Preview_Load()`.
3. Set `scores` during the game; the record is handled by `main()` after the game returns. If a
   lower score is better, add the game to `Record_Key()` in `Save.c`.
4. Check it in the emulator (`scripts/emu.sh`) and with `scripts/build.sh`.

Further ideas: [IDEAS.md](IDEAS.md).
