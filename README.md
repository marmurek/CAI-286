# STC-Konsolka

Firmware i emulator PC dla zestawu **CAI-268 Pixel Game Console** (STC15F2K60S2,
matryca 8x16, wyświetlacz 3 cyfry, 5 przycisków, brzęczyk).

Bazą jest kod źródłowy fabrycznego firmware'u „Gamebox v1.1” (Tetris, Snake,
wyścigi, strzelanka, jasność, dźwięk), przeniesiony z Keil C51 na darmowy SDCC.
Szczegóły sprzętu, historii kodu i znalezionych błędów: [docs/NOTATKI.md](docs/NOTATKI.md).

![Emulator: gra w wyścigi](docs/img/emulator-racing.png) ![Splash](docs/img/splash.gif)

## Struktura

| Katalog | Zawartość |
|---|---|
| `firmware/` | port na SDCC: `src/` (kod gier), `include/` (rejestry STC15, zamienniki intrinsics), `Makefile` |
| `emulator/` | wersja PC (SDL2): te same pliki gier, podmienione sterowniki wyświetlacza, opóźnień i przerwań |
| `docker/` | obraz z toolchainem: SDCC 4.5, ucsim, stcgal 1.10, gcc, SDL2 |
| `scripts/` | `build.sh`, `flash.sh`, `emu-build.sh`, `emu.sh` |
| `vendor/` | materiały źródłowe bez zmian: repo z Gitee i archiwum fabryczne (schematy, PCB, Keil, hex) |
| `docs/` | notatki i obrazy |

## Szybki start

Wymagany Docker. Obraz `stc-konsolka-toolchain` buduje się automatycznie przy pierwszym uruchomieniu.

Wsad dla mikrokontrolera (`firmware/build/gamebox.hex`):

```bash
scripts/build.sh
```

Wariant dla oryginalnej płytki Gamebox (brzęczyk na P5.5 zamiast P3.4):

```bash
EXTRA_CFLAGS=-DBEEP_P55 scripts/build.sh clean all
```

Emulator (budowany w Dockerze, uruchamiany na hoście; wymaga `libSDL2-2.0.so.0`):

```bash
scripts/emu.sh
```

Sterowanie: strzałki/WASD, Enter/Spacja = OK, M = wycisz, Esc = koniec; przyciski można też klikać myszą.
UP+DOWN razem = reset do bootloadera (w emulatorze restart programu).

Wgrywanie przez przejściówkę USB‑UART (opis połączeń w [docs/NOTATKI.md](docs/NOTATKI.md#5-wgrywanie)):

```bash
scripts/flash.sh /dev/ttyUSB0
```

## Stan

- 15 gier w menu (4 oryginalne + 11 nowych). Port SDCC kompiluje się (31,3 KB kodu z 60 KB, 1,1 KB XRAM) i uruchamia w symulatorze ucsim.
  **Przetestowany na konsoli CAI-268 (2026-12-13): splash, dźwięk, menu i gry działają.**
- Emulator odtwarza wszystkie gry i ekrany ustawień 1:1 z kodu firmware'u.
- Widok emulatora: rysowany z prymitywów. Po zapisaniu zdjęcia płytki jako
  `emulator/assets/board.jpg` emulator użyje go jako tła (pozycje elementów w `emulator/src/layout.h`).
