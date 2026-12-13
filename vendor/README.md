# Materiały zewnętrzne

Pliki w tym katalogu są kopiami bajt w bajt (kodowanie GBK, końce linii CRLF; zob. `.gitattributes`).
Nie edytować — zmiany idą do `firmware/` i `emulator/`.

## STC15-Gamebox/

- Źródło: <https://gitee.com/Chunter1024/STC15-Gamebox>, gałąź `master`, commit `ccba581` (2023-05-24).
- Pierwszy commit (`7d06a47`, 2023-05-18) jest identyczny z kodem z archiwum fabrycznego.
  Późniejsze commity autora repo zmieniają:
  - kolejność wierszy matrycy (zamienione moduły górny/dolny) — **nie pasuje do CAI-268**,
  - klawisz wyjścia z ekranu wyniku: UP → OK,
  - prędkość „turbo” w Tetrisie i wyścigach: 28 → 30 ms,
  - dodają projekt Proteus (`Proteus工程/`).
- Brak pliku licencji.

## factory-archive/

Archiwum „俄罗斯方块配套资料” (materiały do zestawu Tetris), wrzucone przez użytkownika Kalixtan
w <https://github.com/mogoreanu/8x16/issues/1> (2022-03-04) jako kod „od kogoś z fabryki”.

- Plik: `1PPoQzjSBBf56hC0j88NpE-BPuN4MxSsc` z Google Drive, RAR v4, 588 293 B,
  SHA-256 `28ac74bb0fabc6e2ee4753a6fbde4cc1f5e3c5ed32fbbd5720d9ce5366b3f3af`. Rozpakowany przez `unar`.
- Najpewniej ten sam materiał co załącznik „俄罗斯方块配套资料.zip” w wątku
  <http://www.51hei.com/bbs/forum.php?mod=viewthread&tid=139010> (2018): ta sama nazwa
  i podobny rozmiar (~1,9 MB). Załącznika nie pobierano, więc zawartość nie jest porównana.

| Plik | Opis |
|---|---|
| `电路图.jpg` | schemat wersji DIP-40 (zestaw ze sklepu, 2017/2018), brzęczyk na P5.5 |
| `程序/Gamebox原理图_PCB.pdf` | oryginalny projekt autora: „Gamebox v1.1”, Jaup (Jaupin@126.com), 2014-10-27, IAP15F2K60S2 w LQFP44; strona 1 schemat, strona 2 PCB |
| `俄罗斯方块.ddb` | projekt Protel 99 SE (baza Access) wersji DIP |
| `俄罗斯方块布线截图.jpg` | zrzut ekranu z trasowania PCB wersji DIP |
| `万用板俄罗斯方块器件清单.xls` | lista elementów wersji na płytce uniwersalnej |
| `器件引脚等资料/` | pinout STC15F2K60S2 DIP-40 i wyświetlacza 3-cyfrowego 0,56" |
| `程序/` | projekt Keil uVision 5 z kodem (`src/`), wynikami kompilacji i `output/Gamebox.hex` |
| `程序/PCB_BOM.CSV` | BOM oryginalnego PCB (LQFP44) |
