# Neuro N6 adapter for the analogue board

Started 2026-12-17. A small board that lets an Ohm Lab **Neuro N6** (STM32N657, Cortex-M55 at 800 MHz,
64 MB PSRAM) plug into the module socket of an analogue board, Rev A (Teensy 4.1 socket) or Rev B
(Pico socket). The codec, CV, gates, pots and MIDI on those boards are already proved, so only the
processor is new.

**Status: pin map from documents only. Nothing here has been tried on hardware, and there is no layout.**

Sources: Neuro N6 datasheet OL-DEV-N6-001 Rev E and schematic Rev C
(<https://github.com/ohmlab-ltd/Neuro-N6-Hardware>); ST's STM32N6 datasheet for the alternate functions;
the socket nets of `hardware/analogue_board/teensy` and `hardware/analogue_board/pico_revb`.

## One circuit, two outlines

| | Rev A | Rev B |
|---|---|---|
| Socket | Teensy 4.1, 2 × 24, rows 15.24 mm apart | Pico, 2 × 20, rows 17.78 mm apart |
| Lines besides audio | 20 | 19 |
| Gap between the N6's pin rows (20.32 mm apart) and the socket's | 2.54 mm each side | 1.27 mm each side: stagger the holes by half a pitch |

The N6's edge has exactly 20 usable lines: two SPI buses, I2C2, UART4 and the rest as plain I/O. So both fit,
with nothing over on Rev A and one line over on Rev B. Eight more come out on the 30-pin connector
(PB5, PG0, PB6, PD9, and USART6 on PC6, PC7, PD3, PD4).

The plan is one schematic and two layouts. Rev A first: its rows leave more room.

## Pin map

| Net | N6 pin | MCU | Function | Rev A pin | Rev B pin |
|---|---|---|---|---|---|
| SPIA_SCK | SCK | PF2 | SPI2 | 35 | 24 |
| SPIA_MOSI | MOSI | PD7 | SPI2 | 13 | 25 |
| SPIA_MISO | MISO | PD11 | SPI2 | 14 | 26 |
| CS_ADC | D9 | PD12 | I/O | 12 | 22 |
| CS_DAC | D10 | PF10 | I/O | 11 | 21 |
| SPIB_SCK | D11 | PF15 | SPI5 | 19 | 14 |
| SPIB_MOSI | A1 | PF11 | SPI5 | 18 | 15 |
| SPIB_MISO | A2 | PF12 | SPI5 | 31 | 11 |
| CS_595 | A3 | PF3 | I/O | 30 | 20 |
| CS_POT | D12 | PA3 | I/O | 29 | 19 |
| SCL | SCL | PD14 | I2C2 | 41 | 5 |
| SDA | SDA | PD15 | I2C2 | 40 | 4 |
| MIDI out | TX | PD1 | UART4 | 3 (SPARE1) † | 1 |
| MIDI in | RX | PD0 | UART4 | 2 (SPARE2) † | 2 |
| GATE_IN1 | D5 | PE9 | I/O | 4 | 9 |
| GATE_IN2 | D6 | PF5 | I/O | 5 | 10 |
| GATE_IN3 | D13 | PG14 | I/O | 6 | 6 |
| GATE_IN4 | A0 | PF13 | I/O | 7 | 12 |
| LED_DATA | A4 | PF14 | TIM2_CH2 | 39 | 7 |
| EXP_INT | A5 | PG15 | I/O | 44 | not used |

† Teensy pins 1 (TX) and 0 (RX), which reach MIDI through J101's links.

Audio, on the N6's 30-pin connector. **The socket's pin numbers are mirrored against the N6's plug**
(datasheet Table 9: 30 − n for odd n, 32 − n for even n):

| Net | MCU | Function | N6 plug pin | Adapter socket pin | Rev A pin | Rev B pin |
|---|---|---|---|---|---|---|
| MCLK | PG12 | SAI1_MCLK_B | 30 | 2 | 45 | 27 |
| BCK | PG1 | SAI1_SCK_B | 16 | 16 | 43 | 31 |
| LRCK | PG2 | SAI1_FS_B | 4 | 28 | 42 | 32 |
| I2S_DOUT (to the codec) | PE3 | SAI1_SD_B | 14 | 18 | 9 | 34 |
| I2S_DIN (from the codec) | PB7 | SAI1_SD_A | 2 | 30 | 10 | 29 |
| MOD_5V | | VIN rail | 9, 11, 13, 15, 17 | 21, 19, 17, 15, 13 | 48 | 39 |
| GND | | | 8 | 24 | 1, 34, 47 | 3, 8, 13, 18, 23, 28, 33, 38 |

Audio in has SAI1's block A listening while block B plays, both on block B's clocks. Ohm Lab's own driver
only plays out, so the two-way driver is ours to write.

## Power

The N6's Vin **header** pin is joined to USB 5 V, so feeding it from the rack while USB is plugged in would
short the two supplies together. The VIN contacts on the 30-pin connector come after the N6's ideal diodes.
Feeding MOD_5V in there should let USB and the rack be connected at once: the N6's diode keeps
rack power out of the USB port, and the analogue board's Schottky keeps USB power out of the rack.
The datasheet describes those contacts as an output, so this needs Ohm Lab's word first. Leave the Vin
header pin unconnected, and fit no battery.

## To settle before a layout

1. **The connector's exact position** against the N6's pin rows. It isn't in the published files.
2. **The socket's height.** Datasheet: 3.5 mm between the boards. HC-PBB40C-30DS-0.4V-3.5-02 (LCSC C19089301)
   had 31 in stock on 2026-12-17; the 3.0 mm one (C19089286) had 1,903. The N6's tallest part underneath is
   1.75 mm. Whether the 3.0 mm socket takes the same plug is to be confirmed.
3. **The edge pins at that height.** Ordinary header sockets are far too tall. Soldered pins, or low-profile
   sockets.
4. **Feeding VIN through the connector** (above).
5. **Depth behind the panel:** roughly 8 mm more than a Teensy or Pico (an estimate, not measured).
6. **Inputs while the N6 is off.** Its datasheet forbids driving them. Both share the rack's 5 V, but check the
   order the rails come up.

## Order of work

1. Answers to the points above.
2. Schematic and the Rev A layout; check the mirrored connector by printing it at 1:1 against the N6.
3. First power-up on the spare Rev A board: rails, then audio out, audio in, and both together.
4. The Rev B layout, from the same schematic.
