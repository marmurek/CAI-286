# Third-party material

The files in this directory are byte-for-byte copies (GBK encoding, CRLF line endings; see
`.gitattributes`). Do not edit them; changes belong in `firmware/` and `emulator/`. They are kept
for reference and preservation and are **not** covered by the repository's MIT License (see
`LICENSE`).

## STC15-Gamebox/

- Source: <https://gitee.com/Chunter1024/STC15-Gamebox>, branch `master`, commit `ccba581`
  (2023-05-24).
- The first commit (`7d06a47`, 2023-05-18) is identical to the code in the factory archive. The
  later commits of the repository author change:
  - the matrix row order (upper and lower module swapped), which **does not match the CAI-268**,
  - the button that leaves the score screen: UP → OK,
  - the "turbo" speed in Tetris and Racing: 28 → 30 ms,
  - and add a Proteus project (`Proteus工程/`).
- No license file.

## factory-archive/

The archive "俄罗斯方块配套资料" (Tetris kit material), posted by user Kalixtan in
<https://github.com/mogoreanu/8x16/issues/1> (2022-03-04) as code "from someone at the factory".

- File `1PPoQzjSBBf56hC0j88NpE-BPuN4MxSsc` on Google Drive, RAR v4, 588 293 bytes,
  SHA-256 `28ac74bb0fabc6e2ee4753a6fbde4cc1f5e3c5ed32fbbd5720d9ce5366b3f3af`. Extracted with `unar`.
- Most likely the same material as the attachment "俄罗斯方块配套资料.zip" in the thread
  <http://www.51hei.com/bbs/forum.php?mod=viewthread&tid=139010> (2018): same name and a similar
  size (~1.9 MB). That attachment was not downloaded, so the contents are not compared.

| File | Description |
|---|---|
| `电路图.jpg` | schematic of the DIP-40 version (kit sold in 2017/2018), buzzer on P5.5 |
| `程序/Gamebox原理图_PCB.pdf` | original design by the author: "Gamebox v1.1", Jaup (Jaupin@126.com), 2014-10-27, IAP15F2K60S2 in LQFP44; page 1 schematic, page 2 PCB |
| `俄罗斯方块.ddb` | Protel 99 SE project (Access database) of the DIP version |
| `俄罗斯方块布线截图.jpg` | screenshot of the DIP version's PCB routing |
| `万用板俄罗斯方块器件清单.xls` | parts list for the perfboard version |
| `器件引脚等资料/` | pinouts of the STC15F2K60S2 DIP-40 and of the 0.56" 3-digit display |
| `程序/` | Keil uVision 5 project with the source (`src/`), build output and `output/Gamebox.hex` |
| `程序/PCB_BOM.CSV` | BOM of the original PCB (LQFP44) |

Rendered pages of the PDF are in `docs/img/gamebox-v1.1-schematic.png` and
`docs/img/gamebox-v1.1-pcb.png`.
