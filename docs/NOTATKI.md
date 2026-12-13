# Notatki: CAI-268 Pixel Game Console

Stan na 2026-12-13.

## 1. Pochodzenie firmware'u

| Etap | Co | Źródło |
|---|---|---|
| 2014-01 – 2014-10 | Autor „Jaup” (Jaupin@126.com) pisze „Gamebox”: Snake, Tetris, wyścigi, strzelanka, menu, jasność, dźwięk. Oryginalne PCB z IAP15F2K60S2 w LQFP44. | historia w nagłówku `Main.c`, `vendor/factory-archive/程序/Gamebox原理图_PCB.pdf` |
| 2017-12 | Kod (Keil 5, „GAMEBOX_CODE_Keil5_v1.1”) trafia do zestawu DIY sprzedawanego na Taobao. Wersja DIP-40, brzęczyk na P5.5. | `vendor/factory-archive/` (ścieżka w logu kompilacji: `171228可以编译的程序`) |
| 2018 | Archiwum „俄罗斯方块配套资料” krąży po forach (51hei). | wątek 51hei tid=139010 |
| 2022-03 | Archiwum wrzucone na Google Drive w issue mogoreanu/8x16#1. | `vendor/README.md` |
| 2023-05 | Kopia na Gitee (Chunter1024/STC15-Gamebox) z drobnymi zmianami. | `vendor/STC15-Gamebox/` |
| później | CAI-268: klon zestawu z przeprojektowaną płytką. Brzęczyk na **P3.4**. | instrukcja zestawu (`docs/img/cai268-*.jpg`) |

Gry i menu w emulatorze zbudowanym z tego kodu są identyczne z fabrycznymi grami CAI-268
(potwierdzone przez właściciela konsoli). Firmware CAI-268 jest więc tym samym kodem,
co najwyżej z inną mapą pinów (brzęczyk P3.4).

Instrukcja CAI-268 opisuje kilka zachowań, których kod nie zawiera wprost: „Exit Game: press UP”
(w kodzie UP tylko zamyka ekran wyniku po przegranej) i litery „N/F” na ekranie dźwięku
(w kodzie są grafiki „ON”/„OFF”). Najpewniej to nieprecyzyjny opis, nie inny firmware.

Przeszukane źródła (angielskie, chińskie, rosyjskie): GitHub, Gitee, CSDN, 51hei, RadioKot,
EEWorld, strony producenta. **Nie istnieje publiczny firmware z większą liczbą gier dla tej płytki.**
Pokrewne projekty:

- [mogoreanu/8x16](https://github.com/mogoreanu/8x16), `8x16_snake`, `8x16_draw`, `8x16_blink`:
  alternatywne programy (rysowanie, Snake) dla starszej rewizji płytki, z inną mapą pinów matrycy.
- [AlexeyBond/pixel-play-boy](https://github.com/AlexeyBond/pixel-play-boy): firmware typu
  instrument muzyczny/sekwencer (asembler as31). Mapa matrycy, cyfr i przycisków zgodna z CAI-268,
  dźwięk wymaga przeróbki (oczekuje P3.5).
- [IllusionMZX/51MCU-MGamepad](https://github.com/IllusionMZX/51MCU-MGamepad): inny sprzęt (OLED).

## 2. Sprzęt CAI-268

MCU: **STC15F2K60S2**, DIP-40, rdzeń 8051 1T, 60 KB flash, 256 B IRAM + 1792 B XRAM,
wewnętrzny oscylator RC (firmware zakłada 24 MHz). Zasilanie: micro USB 5 V (tylko zasilanie,
bez linii danych) albo 3×AAA (4,5 V), przełącznik S1.

### Matryca 8x16 (2× 1388B, wspólna anoda w wierszach)

Wiersz wybiera się stanem **1** na linii `LED_Rn`, piksel zapala stan **0** na linii kolumny `LED_Dn`.
Indeks wiersza w kodzie `p = n-1`: `p = 0` to **dolny** wiersz, `p = 15` górny.
Bit 7 bajtu `DispRAM[p]` to **lewa** kolumna (`LED_D7`), bit 0 prawa.

| Wiersz | Pin | | Wiersz | Pin |
|---|---|---|---|---|
| R16 (góra) | P2.6 | | R8 | P0.5 |
| R15 | P4.5 | | R7 | P0.7 |
| R14 | P0.4 | | R6 | P1.3 |
| R13 | P2.7 | | R5 | P0.6 |
| R12 | P0.0 | | R4 | P1.0 |
| R11 | P0.3 | | R3 | P1.2 |
| R10 | P0.1 | | R2 | P1.1 |
| R9 | P0.2 | | R1 (dół) | P1.6 |

R9–R16 to górny moduł (LED1), R1–R8 dolny (LED2). Zgadza się to ze schematem w instrukcji CAI-268
(LED1 C0..C7 = P26,P45,P04,P27,P00,P03,P01,P02; LED2 C0..C7 = P05,P07,P13,P06,P10,P12,P11,P16).
Kopia z Gitee ma te moduły zamienione.

| Kolumna | D0 | D1 | D2 | D3 | D4 | D5 | D6 | D7 |
|---|---|---|---|---|---|---|---|---|
| Pin | P1.5 | P4.1 | P2.2 | P1.4 | P2.1 | P4.4 | P2.0 | P2.4 |

### Wyświetlacz 3 cyfry (3361AS, wspólna katoda)

Segmenty współdzielą linie z kolumnami matrycy. Segment świeci przy stanie **1**, cyfrę wybiera **0**.

| a | b | c | d | e | f | g | dp |
|---|---|---|---|---|---|---|---|
| P4.1 | P2.4 | P2.1 | P2.0 | P4.4 | P2.2 | P1.4 | niepodłączony |

Cyfry: d1 = P2.3, d2 = P2.5, d3 = P4.2.

### Przyciski (aktywne niskim stanem, na przerwaniach zewnętrznych, zbocze opadające)

| Przycisk | Pin | Przerwanie | `keypad` |
|---|---|---|---|
| S2 UP | P3.2 | INT0 | 0 |
| S4 RIGHT | P3.3 | INT1 | 1 |
| S6 DOWN | P3.6 | INT2 | 2 |
| S5 OK | P3.7 | INT3 | 3 |
| S3 LEFT | P3.0 (RxD!) | INT4 | 4 |

### Brzęczyk

Pasywny brzęczyk LS1 sterowany przez tranzystor PNP Q1 (8550) z rezystorem 1 kΩ:
**P3.4 na CAI-268**, P5.5 w wersji DIP z archiwum i w oryginale. Stan spoczynkowy 1 (cisza).
Port SDCC domyślnie używa P3.4 (`-DBEEP_P55` przełącza na P5.5).

## 3. Budowa firmware'u

- **Timer0**: tryb 1T, 16-bit autoreload, przerwanie co 1 ms. Liczy `tms` (zegar gry),
  odlicza blokadę powtórzeń klawiszy, sekwencjonuje melodie (tablice `{nuta, czas×10 ms}`)
  i przy wciśniętych UP+DOWN zapisuje `IAP_CONTR = 0x60`, czyli reset do bootloadera ISP.
- **Timer2**: generator tonu. Przeładowanie `65536 - FOSC/f`, a przerwanie przełącza pin brzęczyka.
  Nuta 0 to pauza (częstotliwość niesłyszalna).
- **Wyświetlanie**: `MatxDisp()` skanuje matrycę **piksel po pikselu** (128 slotów, ok. 3,5 ms na klatkę),
  a jasność to programowe PWM przez pętle `Tns(100-duty)` / `Tns(duty)`. `SMG_Display()` multipleksuje
  3 cyfry. Pętle gier same wywołują odświeżanie, nie ma przerwania od wyświetlacza.
- **Splash** (`Splash.c`, zastępuje fabryczne „piknięcie” i animację startową): skok w nadprzestrzeń
  (gwiazdy z przyspieszeniem i smugą), napis „TYMEK” przewijany w górę (czcionka 5x7), rozchodzące się
  ramki na ostatniej nucie. Gra motyw ze Star Wars (ok. 6,4 s, cała animacja trwa tyle samo).
  Dowolny przycisk przerywa. Podgląd: `docs/img/splash.gif`.
- **Dźwięk – zakres**: wpis `prime_freq` to częstotliwość przepełnień Timer2, a ton jest o oktawę niższy
  (pin przełącza się co przepełnienie). Najniższy możliwy wpis to FOSC/65536 ≈ 366, stąd indeksy 15–17
  (392/440/494 → G3/A3/H3) dopisane pod motyw Star Wars. Indeksy 1–7 grają C4–H4, a 8–14 C5–H5.
- **Menu** (`GUI_Main`): pozycje 1..`GAME_COUNT` to gry, za nimi jasność (UP/DOWN, krok 10%)
  i dźwięk (OK). LEFT/RIGHT przewijają pozycje z animacją przesunięcia, numer jest jedno- lub dwucyfrowy.
  Gry: 1 Tetris, 2 Snake, 3 wyścigi, 4 strzelanka (oryginalne), 5 Breakout, 6 Stacker,
  7 Flappy (tryb poziomy, konsola obrócona w lewo), 8 Pong z komputerem, 9 Simon, 10 Tron z komputerem,
  11 Refleks, 12 Space Invaders, 13 Frogger, 14 Sokoban (10 poziomów z `tools/sokoban_levels.py`),
  15 Pac-Man lite. 2048 i Lunar Lander były, ale zostały odrzucone po testach.
- **Zapis w EEPROM** (`Eeprom.c`, `Save.c`): jasność, dźwięk i rekordy 24 gier w 1 KB danych EEPROM
  (2 sektory po 512 B). Zapisy krążą po 16 slotach po 64 B: kolejny zapis idzie do następnego slotu,
  a sektor jest kasowany dopiero przy wejściu do niego, więc drugi sektor zawsze trzyma poprzedni zapis.
  Bajt „magic” jest zapisywany na końcu, każdy rekord ma sumę kontrolną i numer kolejny, a przy starcie
  wygrywa najnowszy poprawny. Daje to ok. 8 zapisów na jedno kasowanie sektora (100 tys. cykli na sektor).
  Ustawienia zapisują się przy opuszczeniu ich pozycji w menu, rekord po grze. W menu rekord wybranej gry
  widać na wyświetlaczu, a nowy rekord sprawia, że wynik na ekranie końcowym miga. W Refleksie lepszy jest
  mniejszy wynik, a w Pongu i Tronie liczą się najpierw własne punkty, potem mniej straconych.
  stcgal przy wgrywaniu nie kasuje EEPROM (`eeprom_erase_enabled=False`), więc zapis przetrwa nowe wsady.
  Emulator trzyma EEPROM w pliku `emulator/build/eeprom.bin` (opcja `--eeprom`).
- **Dźwięki**: menu ma kliknięcia (ruch, granica listy, jasność z tonem rosnącym z poziomem, wybór gry).
  Gry mają efekty dla ruchu, odbić, trafień i startu; w Tetrisie nowe efekty grają tylko wtedy, gdy nie
  gra melodia.
- **Wspólne funkcje nowych gier** (`Common.c`): zegar 1 ms `clock_ms` z Timer0, czas naciśnięcia
  `key_time` zapisywany w przerwaniach przycisków, auto-powtarzanie przytrzymanego przycisku,
  makra trybu poziomego (`LAND_*`). Przygaszanie piksela uzyskuje się, zapalając go co n-te odświeżenie.
- Po przegranej: melodia, animacja, wynik na matrycy i wyświetlaczu, wyjście przyciskiem UP.
- Pamięć (Keil, model large): 9073 B kodu, 383 B XRAM. SDCC ze splashem: 12 853 B kodu, 571 B XRAM.

## 4. Port Keil C51 → SDCC (`firmware/`)

Logika gier pozostała bez zmian. Zmiany:

| Zmiana | Powód |
|---|---|
| `sbit X = P1^5;` → `__sbit __at(0x95) X;`, nagłówek SFR wygenerowany z nagłówka Keila | składnia SDCC |
| `code/data/bit` → `__code/__data/__bit`, `interrupt n` → `__interrupt(n)` | składnia SDCC |
| `~bit` → `!bit` (trzy miejsca, m.in. `beep = !beep`) | w Keilu `~` na bicie neguje, w SDCC `~1 = -2` daje zawsze 1, czyli brak dźwięku i zła matryca |
| `--fsigned-char` | w Keilu `char` jest ze znakiem; bez tego `Check_Down() == -1` jest zawsze fałszem i Tetris nigdy się nie kończy |
| `typedef.h` na `<stdint.h>` | stałe szerokości typów także w wersji PC |
| usunięty `using 1` w ISR Timer0 | ISR wywołuje `Sound_Tone()`, którego kod zakłada bank rejestrów 0 |
| lokalne tablice `__code` jako `static` | wymaganie SDCC |
| `--model-large` | odpowiednik ustawień projektu Keil (MemoryModel 2) |
| mapa wierszy, wyjście z ekranu wyniku UP, turbo 28 ms | zgodnie z kodem fabrycznym, nie z Gitee |
| brzęczyk P3.4 | płytka CAI-268 |

### Błędy w oryginalnym kodzie

| Błąd | Skutek | Stan |
|---|---|---|
| Po starcie `Sound_Tone()` bez `Play_Music()`: ISR czyta melodię spod `music_p == NULL` | na 8051 odczyt przypadkowej komórki pamięci (możliwe losowe dźwięki po starcie), na PC crash | **naprawiony** (sprawdzenie `music_p`) |
| `Sound_Init()` zapisuje `(*music_p)[2] = 0` przez wskaźnik NULL | nadpisuje bajt pamięci pod adresem 2 | **usunięty** |
| `Sound_Tone()` wołane z pętli głównej i z ISR (Keil: ostrzeżenie L15) | możliwe uszkodzenie parametrów nuty | bez zmian |
| Pętle opóźnień strojone pod 33 MHz przy FOSC 24 MHz | opóźnienia ok. 1,375× dłuższe | bez zmian |
| `Create_Food()` (Snake) wywołuje się rekurencyjnie, a zmienne lokalne są statyczne | po kolizji pętla sprawdzania kontynuuje z nadpisanym licznikiem | bez zmian |
| `int8 k` porównywane z `K_NULL = 255` w Tetrisie | martwa gałąź `case`, nieszkodliwe | bez zmian |

### Weryfikacja

- Kompilacja SDCC bez błędów. Pozostałe ostrzeżenia: komunikaty optymalizatora (110), porównania
  `signed char` z `unsigned char` (185; ta sama promocja do `int` co w Keilu) i martwa gałąź w Tetrisie (94).
- ucsim (`ucsim_51 -t 8052`): po 2,6 s symulacji przerwania włączone (IE = 0x87), Timer2 w trybie 1T
  (AUXR = 0x94), program w pętli `MatxDisp`. ucsim liczy takty klasycznego 8051 (12T), więc czasy nie
  odpowiadają STC15.
- **Test na sprzęcie (2026-12-13):** wsad z 15 grami wgrany do CAI-268; splash, dźwięk na P3.4,
  orientacja matrycy, menu i gry działają poprawnie. Fabrycznego wsadu nie da się odczytać,
  ale ten zawiera wszystkie 4 oryginalne gry.

## 5. Wgrywanie

1. Przejściówka USB‑UART (CH340, CP2102). Połączenia: TX przejściówki do pinu 21 MCU (P3.0/RxD),
   RX do pinu 22 (P3.1/TxD), GND do GND. CAI-268 nie ma złącza UART, więc trzeba podpiąć się do
   podstawki lub nóżek albo zaprogramować układ poza płytką. Można dodać rezystor ~300 Ω i diodę w linii
   TX, żeby przejściówka nie zasilała MCU przez piny (zob. README pixel-play-boy, datasheet STC15 s. 29).
2. `scripts/build.sh`, potem `scripts/flash.sh /dev/ttyUSB0`.
3. Wyłączyć i włączyć zasilanie konsoli: bootloader STC nasłuchuje tylko tuż po starcie.
   W działającym firmware Gamebox wystarczy przytrzymać UP+DOWN.
4. `stcgal -t 24000` ustawia oscylator RC na 24 MHz. Inna częstotliwość rozstroi dźwięk i timer 1 ms.

Alternatywa pod Windows: STC-ISP, typ MCU STC15F2K60S2, IRC 24 MHz.

Pierwsze wgranie (2026-12-13, przejściówka FT232, BSL 7.2.5S) — problemy i rozwiązania:

- **Brak odpowiedzi („Waiting for MCU”)**: zamienione TX/RX. Muszą być skrzyżowane: TXD przejściówki → pin 21.
- **„Trimming frequency: pulse timeout”**, przyczyna 1: sterownik FTDI buforuje dane przez 16 ms.
  Przed wgrywaniem (ustawienie znika po odłączeniu przejściówki):
  `echo 1 | sudo tee /sys/bus/usb-serial/devices/ttyUSB0/latency_timer`
- **„pulse timeout”**, przyczyna 2: zasilanie z baterii. Podczas strojenia procesor przechodzi przez
  częstotliwości powyżej 30 MHz, a STC15F przy zbyt niskim napięciu się resetuje. Wgrywać przy
  zasilaniu z USB (5 V).
- Po strojeniu zegar ma 24,029 MHz; UID układu: F408C4072113F6.

## 6. Emulator PC (`emulator/`)

- Kompiluje **te same** pliki gier (`firmware/src`) gcc. Podmienione są tylko moduły sprzętowe:
  - `hal_display.c` zamiast `Display_Drives.c`: rejestruje stan matrycy i wyświetlacza oraz czas skanowania,
  - `hal_delay.c` zamiast `Delay.c`,
  - `regs.c`: SFR i piny jako zmienne,
  - `include/pc_compat.h`: rozszerzenia SDCC na zwykłe C.
- Czas wirtualny: firmware „zużywa” czas przez `MatxDisp` (3,5 ms), `SMG_Display` (0,15 ms) i opóźnienia.
  Co 1 ms wirtualny wywoływany jest ISR Timer0, wciśnięcie przycisku wywołuje odpowiedni ISR INTx,
  a dźwięk powstaje z `AUXR`/`T2H`/`T2L` (fala prostokątna przez SDL audio).
- Jasność LED: czas świecenia piksela całkowany w oknie 16,7 ms, więc widać PWM jasności, krótkie
  błyski pocisku i jedzenie w Snake (rysowane przez `DisPoint`).
- Tryb testowy bez okna: `--headless --seed N --press T:KEY[:MS] --shot T:plik.bmp --quit T`.
  Przykład:

  ```bash
  emulator/build/konsolka-emu --headless --seed 3 --press 2600:RIGHT --press 3300:OK --shot 7000:snake.bmp --quit 7100
  ```
- Tło: `emulator/assets/board.jpg`, konwertowane przy budowie do `build/board.bmp`. Bez pliku płytka jest
  rysowana z prymitywów. Współrzędne elementów są w `emulator/src/layout.h` (zdjęcie wzorcowe 726×1000).
- Ograniczenia: nie emuluje poziomu pinów ani sterownika `Display_Drives.c` (błąd mapy pinów nie będzie
  widoczny w emulatorze), przerwania są wywoływane tylko w punktach upływu czasu (bez prawdziwej
  współbieżności), a `int` ma 16 bitów tylko tam, gdzie kod używa typów z `typedef.h`.

## 7. Pomysły na dalszą pracę

- Nowe gry w menu: logika w osobnym pliku `.c` jak `Shot.c`, wpis w `GUI_Main`/`GUI_Preview_Load`,
  animacja podglądu 4×8 bajtów. W pamięci jest miejsce na ok. 50 KB kodu.
- Wyjście z gry przyciskiem UP (opisane w instrukcji CAI-268).
- Zapis rekordów w EEPROM (IAP) STC15F2K60S2.
- Emulacja na poziomie pinów, która uruchamiałaby gotowy `.hex`, np. rdzeń 8051 z modelem portów.
