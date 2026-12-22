# p4_sd_check

Can the Waveshare ESP32-P4-WIFI6 read and write its microSD card? It mounts the card (never formats it), prints the
card's details, lists the root folder, then writes an 8 MB file, reads it back, compares every byte and deletes it.
The last line is `RESULT: PASS` or the reason it failed.

What the card needs before it answers (Waveshare schematic, `ESP32-P4-WIFI6-datasheet.pdf`):
- **Power:** the card's 3.3 V comes through Q1, a P-channel SI2301, whose gate is GPIO45. Drive it low to power the card.
- **I/O voltage:** the card's pins (SDMMC slot 0, GPIO39-44) are in the bank powered by the P4's on-chip LDO channel 4,
  held here at 3.3 V through `sd_pwr_ctrl_new_on_chip_ldo`. Never enable UHS-I: it would take that bank to 1.8 V,
  and on Rev B the bank also carries CS_DAC, CS_ADC and SPIA_SCK (`docs/analogue_board_esp32p4.md`).

**Run on 2026-12-22,** the P4 off Health on USB-C, a 32 GB SDHC card ("SD32G") with one FAT32 partition, formatted
on the Mac: PASS. 4-bit bus at 40 MHz. Write 0.53 MB/s, read 1.73 MB/s. Those speeds are for this program as written
(stdio, 32 KB writes from an ordinary buffer, no pre-allocation), not the card's or the P4's best. Eight channels
at 48 kHz need 0.77 MB/s at 16 bits or 1.15 MB/s at 24, so the recorder needs faster writes than this: try
DMA-capable, cache-aligned buffers and larger writes first.

The LDO driver logs one warning at start, "The voltage value 0 is out of the recommended range", before it sets 3.3 V.
It is harmless.

**Build and flash** (ESP-IDF 5.5.4; the port is the board's USB-C):

```
PATH="$HOME/esp/py312:/opt/homebrew/bin:$PATH" bash -c '. ~/esp/esp-idf/export.sh && idf.py set-target esp32p4 && idf.py -p /dev/cu.usbmodem* flash monitor'
```

Flash `p4_gesture` again before the board goes back on Health.
