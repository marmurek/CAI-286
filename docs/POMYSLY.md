# Pomysły: gry i funkcje (research 2026-12-13)

Wynik przeszukania sieci (angielskie, chińskie, rosyjskie i polskie źródła) i dokumentacji STC15.
Do wyboru, nic z tego nie jest jeszcze zrobione.

## Gotowe gry i firmware

**Nie istnieje publiczny firmware z dodatkowymi grami dla tej płytki.** Klony zestawu (HU-001,
GeekTeches, ICStation, Gotronik BTE-665, „8x16 Dot matrix game machine”) mają te same 4 gry i nie
publikują kodu.

Kod do przeniesienia (logika gier zostaje, warstwę wyświetlania trzeba przepisać):

| Projekt | Co zawiera | Uwagi |
|---|---|---|
| [CSDN W1561460589](https://blog.csdn.net/W1561460589/article/details/106244060) | STC15F2K60S2, Tetris, Snake, wyścigi, **Breakout** | prawie ten sam sprzęt, kod na Baidu-pan; strona była niedostępna (niesprawdzone) |
| [51hei dpj-108277](http://www.51hei.com/bbs/dpj-108277-1.html) | STC12C5A60S2, 2×8x8: Snake, Tetris, wyścigi, samoloty | niesprawdzone (timeout) |
| [Adafruit Mini LED Gamer](https://github.com/adafruit/Adafruit_Learning_System_Guides/tree/main/Mini_LED_Gamer) | 16x8: Tetris, Snake, Paint | licencja MIT, Arduino C++ |
| [hotchk155/AVRGame](https://github.com/hotchk155/AVRGame) | 8x8: Bird (Flappy), Breakout, Invaders, Lander, Memory, Ghost Maze, Four in a Row | każda gra w jednym małym pliku; brak licencji |
| [hackaday.io 12310](https://hackaday.io/project/12310) | 8x8: Pong, Invaders, Breakout, Car race, Jump… | brak licencji |
| [rileychh/8051-stack](https://github.com/rileychh/8051-stack) | Stacker, 8051 Keil C | brak licencji |
| [Andy Jackson Attiny games](https://github.com/andyhighnumber/Attiny-Arduino-Games) | Stacker, Frogger, Space Attack | |
| [CrispStrobe/ucsim-stc](https://github.com/CrispStrobe/ucsim-stc) | symulator z modelem STC15F2K60S2 | narzędzie do testów wsadu bez sprzętu |

Kod bez licencji to raczej inspiracja; własna implementacja w stylu istniejących gier jest prosta.

## Ograniczenia sprzętu (datasheet STC15, 2015-10-10)

- **EEPROM tylko 1 KB** (2 sektory po 512 B, 100k cykli). Wystarczy na rekordy i ustawienia,
  zapisywane naprzemiennie do dwóch sektorów.
- **Power-down** budzony dowolnym przyciskiem (wszystkie są na INT0–INT4), RAM zachowany.
- **Brak pomiaru baterii przez ADC** (referencją jest VCC). Działa natomiast flaga LVD
  (próg ustawiany w STC-ISP), czyli ostrzeżenie „słaba bateria”.
- STC15**F** jest specyfikowany na 4,2–5,5 V, a 3×AAA pod koniec dają ok. 3,6 V: tym bardziej warto
  ostrzegać o słabej baterii.
- Oscylator RC: ±0,3–1 %. Stoper i minutnik są w porządku, zegar ścienny nie (dryf kilka min/dobę,
  brak RTC).
- Dźwięk jednogłosowy. P3.4 to też wyjście T1CLKO, więc ton można generować sprzętowo i zwolnić Timer2.
- 3 cyfry bez kropki, LEFT współdzielony z RxD UART.

## Ranking (frajda / nakład; S < 1 dzień, M 1–3 dni)

**Wygoda (warto najpierw):**

1. **Rekordy w EEPROM + wyjście z gry przez UP + pauza** — S
2. **Uśpienie (power-down) po bezczynności, budzenie przyciskiem, ostrzeżenie o słabej baterii** — S–M

**Nowe gry:**

3. **Breakout/Arkanoid** — S–M (16 rzędów wysokości to idealny kształt)
4. **Stacker** (automat „ułóż wieżę”) — S
5. **Flappy / Dino** — S; przy okazji tryb poziomy 16x8 przydatny dla innych gier
6. **Pong** z komputerem i na 2 graczy — S
7. **Simon** (pamięć: 4 ćwiartki, 4 tony) — S
8. **Tron** (1P z komputerem lub 2P) — S–M
9. **Refleks / pojedynek refleksu na 2 graczy** (czas w ms na wyświetlaczu) — S
10. **Space Invaders** — M (można wykorzystać kod strzelanki)
11. **Frogger** — M
12. **2048** na polach 2x4 (wartość jako jasność) — M
13. **Lunar Lander** — M
14. **Sokoban** (ok. 50 poziomów w 1,6 KB) — M
15. **Pac-Man-lite** — M–L

**Zabawki i narzędzia (S każde):**

16. Gra w życie, kostka, moneta, rysowanie
17. Stoper, minutnik z alarmem, metronom, przewijany napis/plakietka z imieniem
18. Muzyka: odtwarzacz melodii, „pianino” na przyciskach, sekwencer 16 kroków

**Dodatki:**

19. Tryb demo w menu (sensowny dopiero z uśpieniem)

W pamięci jest miejsce na wszystko: ok. 48 KB flash i 1,2 KB XRAM wolne. Realnym ograniczeniem
jest 1 KB EEPROM, jeden głos dźwięku i czas procesora na skanowanie matrycy.

## Na później: multiplayer na dwóch konsolach (nRF24L01)

Zapisane na prośbę użytkownika; realizacja po serii gier 1–15.

- **Wolne piny DIP-40:** P1.7 (pin 16), P3.1/TxD (22; jako wyjście, np. CSN, żeby nie kolidował
  z ISP), P3.5 (26), P5.4/RST (17; w STC-ISP przestawić na I/O), P5.5 (19; wolny, bo brzęczyk jest na P3.4).
  To dokładnie 5 linii: SCK, MOSI, MISO, CSN, CE. IRQ nie jest potrzebne (polling).
  Sprzętowe SPI jest zajęte przez matrycę, więc SPI programowe (~0,5–1 Mbit/s, pakiet 8 B ≈ 0,1 ms).
- **Sprzęt:** nRF24L01 ma maks. 3,6 V, więc potrzebny stabilizator 3,3 V (HT7333 lub AMS1117)
  i 10 µF przy module. Wejścia nRF tolerują 5 V. Najlepiej moduł mini SMD (~12×15 mm) pod płytką.
  Pobór w RX ~13 mA. Alternatywa: HC-12 (UART, 2 piny), droższy i z większym opóźnieniem.
- **Protokół:** lockstep, czyli wymiana stanu przycisków co 20–30 ms i wspólne ziarno `rand` na starcie.
  Obie konsole liczą tę samą grę. Auto-ack i retransmisje robi nRF.
- **Gry:** Pong (piłka przelatuje między konsolami), Tron/Snake na wspólnej planszy, Tetris
  z wysyłaniem śmieciowych linii, pojedynek refleksu.
- **Kolejność:** najpierw „radio” w emulatorze (dwie instancje przez UDP), potem Pong na 2 konsole,
  na końcu sprzęt.
- **Zakupy:** druga konsola, 2× nRF24L01 mini, 2× stabilizator 3,3 V, 2× kondensator 10 µF.
