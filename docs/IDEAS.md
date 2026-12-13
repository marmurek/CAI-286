# Ideas: games and features

Research from 2026-12-13 (English, Chinese, Russian and Polish sources, STC15 datasheet), with the
current status.

## Existing games and firmware

**No public firmware with extra games exists for this board.** Clones of the kit (HU-001,
GeekTeches, ICStation, Gotronik BTE-665, "8x16 Dot matrix game machine") ship the same four games
and publish no code.

Code that could be ported (the game logic stays, the display layer has to be rewritten):

| Project | Contents | Notes |
|---|---|---|
| [CSDN W1561460589](https://blog.csdn.net/W1561460589/article/details/106244060) | STC15F2K60S2, Tetris, Snake, Racing, **Breakout** | nearly the same hardware, code on Baidu-pan; page was unreachable (unverified) |
| [51hei dpj-108277](http://www.51hei.com/bbs/dpj-108277-1.html) | STC12C5A60S2, 2×8x8: Snake, Tetris, Racing, Plane | unverified (timeout) |
| [Adafruit Mini LED Gamer](https://github.com/adafruit/Adafruit_Learning_System_Guides/tree/main/Mini_LED_Gamer) | 16x8: Tetris, Snake, Paint | MIT license, Arduino C++ |
| [hotchk155/AVRGame](https://github.com/hotchk155/AVRGame) | 8x8: Bird (Flappy), Breakout, Invaders, Lander, Memory, Ghost Maze, Four in a Row | one small file per game; no license |
| [hackaday.io 12310](https://hackaday.io/project/12310) | 8x8: Pong, Invaders, Breakout, Car race, Jump… | no license |
| [rileychh/8051-stack](https://github.com/rileychh/8051-stack) | Stacker, 8051 Keil C | no license |
| [Andy Jackson Attiny games](https://github.com/andyhighnumber/Attiny-Arduino-Games) | Stacker, Frogger, Space Attack | |
| [CrispStrobe/ucsim-stc](https://github.com/CrispStrobe/ucsim-stc) | simulator with an STC15F2K60S2 model | for testing firmware without hardware |

The new games in this repository are written from scratch; the projects above served only as
inspiration.

## Hardware limits (STC15 datasheet, 2015-10-10)

- **Only 1 KB of data EEPROM** (two 512-byte sectors, 100k cycles): enough for settings and records.
- **Power-down** can be woken by any button (all are on INT0–INT4); RAM is kept. Not needed on the
  CAI-268, which has a power switch.
- **No battery measurement via the ADC** (its reference is VCC). The LVD flag (threshold set in
  STC-ISP) could give a "low battery" warning.
- The STC15**F** is specified for 4.2–5.5 V, while 3×AAA drop to about 3.6 V near the end.
- RC oscillator: ±0.3–1 %. Fine for timers, not for a wall clock (minutes per day, no RTC).
- Single-voice sound. P3.4 is also T1CLKO, so tones could be generated in hardware and free Timer2.
- Three digits without a decimal point; LEFT shares its pin with the UART RxD.

## Status

Done:

- Games: Breakout, Stacker, Flappy, Pong vs CPU, Simon, Tron vs CPU, Reaction, Space Invaders,
  Frogger, Sokoban, Pac-Man lite, Tanks.
- Records and settings in EEPROM.
- Menu click sounds and game sound effects.

Tried and dropped after testing: 2048 (hard to read as bars), Lunar Lander.

Rejected: two-player modes on one console (uncomfortable), stopwatch, kitchen timer, piano,
scrolling name badge (the splash already has one), sleep mode (the console has a power switch).

Open:

- Exit a running game with UP and a pause (described in the CAI-268 manual).
- Toys: Game of Life, dice, drawing.
- Music player or a 16-step sequencer.
- Demo/attract mode in the menu.
- Pin-level emulation that runs a finished `.hex` (an 8051 core with a port model).

## More ideas (research from 2026-12-13, second round)

No firmware written for an 8x16 board turned up; all of these would be written from scratch.

Games:

| Idea | Seen in | Notes |
|---|---|---|
| Tanks (done) | Brick Game "9999 in 1" handhelds | 3x3 tank shooting in four directions, enemy tanks, brick walls. |
| Minesweeper | [NeoMatrix Minesweeper](https://www.hackster.io/djair-guilherme/arduino-game-minesweeper-with-8x8-neomatrix-fe030f) | The matrix shows the cursor and revealed cells; the 7-segment display shows the mine count around the cursor. OK reveals, a long press flags. |
| Dino runner | Chrome dinosaur clones on OLED | One-button endless runner with growing speed. |
| Lights Out | [Tacoyaki](https://www.hackster.io/john-bradnam/tacoyaki-lights-out-game-fa1519) | Toggling a cell flips its neighbours; 4x4 or 5x5 boards with a level table like Sokoban. |
| Row filler | Brick Game "Supplement Shooting", Rowfiller | The reverse of the shooter: fill gaps so rows close before the wall reaches the bottom; reuses the shooter code. |
| UFO escape / asteroids | [ATtiny1614 Arcade](https://www.hackster.io/john-bradnam/attiny1614-arcade-91564a) | Low priority: close to Racing and Invaders. |

Console features:

- Speed and level selection before a game (UP/DOWN, number on the digits), as on Brick Game
  handhelds; most games already have a variable speed.
- Kids mode: slower Tetris and Breakout, as in Mirko Pavleski's Tetris.
- Auto-play in the demo mode: Snake or Breakout with a simple autopilot after ~30 s idle in the
  menu, as in John Bradnam's [Snake](https://www.hackster.io/john-bradnam/snake-game-099d18).
- Statistics in EEPROM: play count per game.
- Low-battery warning from the LVD flag (see the hardware limits).

Not games:

- Hardware self-test: all pixels and digits, each button lights its own pattern, a buzzer sweep.
  Useful for people who solder the kit.
- Screensavers for the idle menu: fire, falling "digital rain", starfield.
- Decision toys: dice (already open), coin flip, a magic 8-ball style yes/no/maybe, lottery
  numbers on the digits.
- Metronome: BPM on the digits, the beat flashes on the matrix and clicks.
- Morse trainer: OK as the telegraph key, the decoded letter on the matrix; or a listening drill.
- Pixel-art editor with a few frames saved in EEPROM (extends the open "drawing" idea).
- Quizzes: a binary number on the matrix, the answer typed on the digits; multiplication table.
- PC link over the UART (the flashing adapter on P3.0/P3.1): a PC script streams frames, text or
  notifications. LEFT shares its pin with RxD, so the link mode cannot use LEFT.

## Later: multiplayer on two consoles (nRF24L01)

- **Free DIP-40 pins:** P1.7 (pin 16), P3.1/TxD (22; as an output such as CSN so it does not clash
  with ISP), P3.5 (26), P5.4/RST (17; switch it to I/O in STC-ISP), P5.5 (19; free because the buzzer
  is on P3.4). Exactly five lines: SCK, MOSI, MISO, CSN, CE. IRQ is not needed (polling).
  The hardware SPI pins are taken by the matrix, so software SPI (~0.5–1 Mbit/s, an 8-byte packet
  takes about 0.1 ms).
- **Hardware:** the nRF24L01 is rated for 3.6 V maximum, so it needs a 3.3 V regulator (HT7333 or
  AMS1117) and 10 µF at the module. Its inputs tolerate 5 V. A mini SMD module (~12×15 mm) fits under
  the board. About 13 mA in RX. Alternative: HC-12 (UART, two pins), more expensive and slower.
- **Protocol:** lockstep. Exchange the button state every 20–30 ms and share a `rand` seed at the
  start; both consoles compute the same game. The nRF handles auto-ack and retransmission.
- **Games:** Pong with the ball crossing between consoles, Tron/Snake on a shared field, Tetris
  sending garbage lines, a reaction duel.
- **Order:** "radio" in the emulator first (two instances over UDP), then two-console Pong, then
  the hardware.
- **Shopping list:** a second console, 2× nRF24L01 mini, 2× 3.3 V regulator, 2× 10 µF capacitor.
