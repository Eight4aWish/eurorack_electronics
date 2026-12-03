# Noise test: five audio boards, screen off, still and redrawing

Designed with David on 2026-11-11, before anything was recorded. It replaces the plan of 6 November
on the Workbench ("Noise test: Rev A against the old boards").

## The question

How much noise does each board add on its **output**, and on its **input-to-output** path, and how
much does its **screen** add? Boards, tested one at a time in the same free slot of the rig, so the
power, the position and the cables are the same for each:

| Board | Short name | Codec | Screen | Test firmware |
|---|---|---|---|---|
| The hand-built Move companion (retired 2026-11-05): Teensy 4.1 on a Teensy Audio Shield | `oldboy` | SGTL5000 | none left | `eurorack_modules`, env `noise_oldboy` |
| Boy Rev A: Teensy 4.1 on the analogue board Rev A | `boy` | PCM3060 | 128x32 SSD1306, I2C 400 kHz | `eurorack_modules`, env `noise_boy` |
| The stock patch.init | `patchsm` | Patch SM's | none | `eurorack_daisy_patch_init/noise_test`, `BOARD=patchsm` |
| The patch.init with the OLED | `patchsm_oled` | Patch SM's | 64x48 SSD1306, soft I2C on A2/A3 | `BOARD=patchsm OLED=1` |
| The hand-built Daisy Seed module (MultiFX Seed) | `seed` | the Seed's | 128x64 SSD1306, I2C1 1 MHz | `BOARD=seed` |

## Decided (David, 2026-11-11)

- **The hand-built Move companion and Boy Rev A** are the two Teensy 4.1 boards. Rev B is still on order.
- **Three screen states:** off, still, redrawing. The hand-built Move companion's screen is gone, so it has off only.
- **48 kHz and 48-sample blocks on every board**, "feels fairest": the hardware compared, not each
  board's own rate. The audio block rate is then 1 kHz everywhere.
- **The inputs are fed silence from the ES-10**, ordinary cables rather than a shorting plug.

## The firmware

The same schedule on every board (`noise_schedule.h`, one copy in each repo, kept identical). It
starts by itself at power-on:

- **30 s of silence:** time to power up and start the recording while the ES-10 relocks.
- **Then three takes.** Each one:
  - sync, 0.25 s: 1500 Hz at −6 dBFS, so the analysis can find the take;
  - gap, 1.75 s: silence;
  - then for each screen state (off, still, redrawing):
    - **zero**, 20 s: digital silence out, input ignored. This is the output stage alone.
    - **tone**, 10 s: 997 Hz at −6 dBFS, the level reference.
    - **through**, 20 s: input copied to output at unity. This is input plus output.
- **Lengths:** 8.1 minutes on a board with a screen, 3.1 minutes without.

**The screen states:**
- **Off:** never started. Later in a run, off means display off and charge pump off (`0xAE`, `0x8D 0x10`).
- **Still:** a 50% checkerboard, drawn once.
- **Redrawing:** the checkerboard and its inverse alternately, a whole frame every 33 ms. That's the
  ~30 fps cap daisy_multifx_seed uses.

**Each board drives its screen as its own apps do:**
- the patch.init through `common/oled_soft_i2c.h`;
- the Seed through libDaisy's SSD130x driver;
- Boy through the Adafruit library at 400 kHz.

**Only audio and the screen run.** There is no ADC, CV or encoder scanning and no LED, so nothing else
on a board draws current on a schedule of its own. Boy's board is set up by `board::begin()`, as Boy
sets it: jack switches off, DAC at 0 V. The hand-built Move companion's SGTL5000 is set as the hand-built Move companion set it: line in
at 6, line out at 14, ADC high-pass frozen. It is set to 48 kHz, which Teensy's driver doesn't do
by itself.

## What to plug

**For each board,** in the free slot:

| From | To |
|---|---|
| ES-10 **OUT 1** | the module's audio **in L** |
| ES-10 **OUT 2** | the module's audio **in R** (the hand-built Move companion, Boy and the patch.inits are stereo in) |
| the module's audio **out L** | ES-10 **IN 1** |
| the module's audio **out R** | ES-10 **IN 2** |

- **Nothing else in the module.** Knobs anywhere: nothing reads them.
- **Its USB lead unplugged** while recording: a lead to the laptop is a second ground path.
- **The ES-10 sends silence:** `record.py` plays digital zeros on OUT 1 and 2.

**The ES-10's inputs are AC-coupled** (the factory jumper, put back after the filter work). That suits this test: it blocks the boards' DC offsets, and its corner sits below the 20 Hz the analysis starts at. The 11.97 V per full scale from the Swords rig still holds at audio frequencies.

**ES-10 IN 3 stays empty.** `record.py` records it beside every board, so each run carries the interface's own input floor, and the analysis takes it out of the output-only figure (as powers): "out only less ES-10 in".

**One control, once:** with no module, a cable from ES-10 OUT 1 to IN 1 and one from OUT 2 to IN 2.
That shows the interface's own floor, which every board's figures sit on.

## Procedure, per board

1. **Flash the test firmware** on the bench, over USB:
   - **Daisy boards:** `./build_all.sh` in `eurorack_daisy_patch_init/noise_test`, then DFU. On a
     patch.init take the SD card out first and catch the 2-second bootloader window.
   - **Teensys:** `pio run -e noise_boy -t upload` or `noise_oldboy`, in the foreground.
2. **Into the slot,** rack off; patch as above; USB lead out.
3. **Start the recording:**
   `~/GitHub/eurorack_daisy_patch_init/daisy_neural/.venv/bin/python tools/noise_test/record.py <short name>`
   (add `--no-screen` for `oldboy` and `patchsm`), then **power the rack within about 20 s**.
4. **Leave it** until the script finishes (8.5 or 3.5 minutes, with its margin).
5. **Analyse:** `.../python tools/noise_test/analyse.py tools/noise_test/recordings/<file>.wav`, and
   `--summary` once every board is in.
6. **Reflash the board's own firmware** afterwards.

The control: `record.py es10_loop --control`, then `analyse.py --control <file>`.

## Measures, fixed before recording

All levels are in **dB against a 10 Vpp sine** (3.54 V RMS), more negative is quieter. That's the
scale of the earlier figures: the patch.init running MultiFX measured −92 dB, the Seed module
−90 dB after its buck (`daisy_multifx_seed/NOISE.md`). Perfect 16-bit audio would be about −98 dB.

- **Out only, A-weighted:** the zero segments. The headline.
- **Through, A-weighted,** and the **input's share**: through minus zero, as powers. That holds if the
  two noises are uncorrelated.
- **Hum** at 50 and 100 Hz; the **1 kHz line**, the block rate, where the Seed's comb was; the
  **tallest spurs**, lines 10 dB over their neighbourhood, 20 Hz to 20 kHz.
- **Full scale,** from the tone: what a full-level output swings, Vpp.
- **Each segment's first 2 s and last 1 s** are dropped, which covers the screen switching.
- **Three takes per board:** median and range. A difference counts only when it clears the spread of
  the takes; inside it, "no detectable difference".

**The analysis was checked before any recording,** on a synthetic run with known levels and a missing
first sync. It found the three takes, and read the floor, the input's share, the lines and a
10.0 Vpp full scale back to within 0.1 dB. A-weighting is applied to the spectrum, so it matches
IEC 61672 exactly (−19.1, 0 and −2.5 dB at 100 Hz, 1 kHz and 10 kHz).

## Results

**The interface, 2026-11-11** (`es10_loop`, ES-10 OUT 1 → IN 1 and OUT 2 → IN 2): −96.2 dB A-weighted, −94.3 flat, no spurs; hum −122 dB at 50 Hz. A 1 kHz tone on each output came back on its own input only (leakage −79 dB), 2.0 dB down. The Swords rig's volts per full scale predict 0.8 dB, so absolute levels may be about 1 dB out. Comparisons between boards are unaffected, since every board goes through the same input. The earlier patch.init figure (−92 dB) was only 4 dB above this floor, which is why IN 3 is recorded with every board.

### The boards, 2026-11-11

The figures below are all **A-weighted, in dB against a 10 Vpp sine**, the median of three takes,
left channel. Right matches within 0.5 dB except where noted. The takes agreed within about
0.5 dB, so every difference below that clears it is a real one.

**With the screen off:**

| Board | Out only | Out, less the ES-10 | Through | The input's share | Hum 50 Hz | Full scale |
|---|---|---|---|---|---|---|
| patch.init, stock | −95.5 | −98.9 | −91.7 | −94.0 | −120 | 17.4 Vpp |
| patch.init, OLED | −95.7 | −99.5 | −91.8 | −94.1 | −120 | 17.2 Vpp |
| Boy Rev A | −94.1 | −96.3 | **−93.0** | **−99.5** | −118 | 19.3 Vpp |
| Move companion | −90.7 | −91.6 | −76.8 | −77.0 | −107 (R −102) | 9.9 Vpp (R 8.0) |
| Seed module | −89.0 | −89.6 | −85.3 | −87.8 | **−93** | 34.6 Vpp |

**What the screen costs,** on the output only:

| Board | Still | Redrawing | Lines the screen adds |
|---|---|---|---|
| patch.init, OLED | +0.2 dB | +0.5 dB | 6.8 kHz −112; redrawing, 30 Hz −98 |
| Boy Rev A | +1.7 dB | +1.9 dB | 6.0 kHz −100; redrawing, 30 Hz −90 |
| Seed module | **+11.1 dB** (R +6.0) | +11.4 dB (R +6.9) | **6.2 kHz −80** |

**Readings:**
- **The question from 6 Nov, is audio through Rev A cleaner than through the old boards?** Than the hand-built
  Move companion and the Seed module, clearly. Than the patch.init, no: once the gains are taken into account (below)
  they are on a par, Rev A 1.3 dB behind. As heard at the output, Rev A reads quietest input to output
  (−93.0 dB), because the patch.init's +2.9 dB of gain lifts its noise along with the signal.
- **The hand-built Move companion's through figure is its line-level input:** the input is gained up to the output.
  Its two outputs also differ in level (9.9 against 8.0 Vpp), with more hum on the right.
- **The Seed module's screen is the biggest effect found.** Switching the panel on costs 6–11 dB,
  dominated by a 6.2 kHz line about 30 dB above the patch.init's equivalent. Redrawing is no worse than
  a still frame, so it's the panel being powered (its charge pump), not the I2C traffic.
  `daisy_multifx_seed`'s "hibernate" stops redrawing but leaves the panel on. Turning the panel off
  (`0xAE`, charge pump off), which this firmware does, is what removes the line.
- **The Seed's hum, −93 dB, is about 27 dB worse than the patch.inits'.** That points at its grounding,
  as NOISE.md's "residual" foresaw. Its output stage has about twice the patch.init's gain. Against its
  own full scale its floor is about −100 dB, like the others, but a 10 Vpp signal sits 11 dB lower in
  its digital range.
- **Redrawing at 30 fps puts a 30 Hz line and its harmonics on every screen board:** −90 dB on Boy, −98 on
  the patch.init. A-weighting plays it down, but it's the I2C burst at the frame rate.
- **The block-rate line at 1 kHz** sits at −108 dB or below on every board. The Seed's old comb,
  fixed by its buck, hasn't come back.

### The Teensy Chaos, 2026-11-11

Added the same evening (David: "my perception is that it is not awful"): the Teensy Chaos, a
Teensy 4.1 on an Audio Shield (SGTL5000) with a 128x64 SSD1306 on **SPI**, through the same schedule
(`eurorack_modules` env `noise_chaos`, the codec set as Chaos sets it: line in 5, volume 0.7, line
out 13). It has one mono audio input, which feeds its right channel. ES-10 OUT 1 fed it silence.

| Chaos, A-wt against 10 Vpp | Left | Right |
|---|---|---|
| Out only, screen off | −85.5 | −86.7 |
| Out only, screen still | −74.1 | −77.2 |
| Out only, screen redrawing | −72.7 | −76.3 |
| Through (R, the mono input), off / still / redrawing | | −81.0 / −67.0 / −65.0 |

**Readings:**
- **With the screen off,** it's about 10 dB noisier than the patch.init and 3 dB noisier than the Seed. Hum is
  about −94 dB at 50 Hz, like the Seed's, with lines at 88, 107 and 117 Hz. Full scale is 10.1 Vpp.
- **The screen costs about 11 dB** (L), dominated by a 5.7 kHz line at −76 dB with its harmonics; redrawing
  adds a 91 Hz line. The screen also gets into the input path: through, the right channel goes from −81
  to −65 dB.
- **Audibility,** taking 10 Vpp to 100 dB SPL: screen off, the hiss is about 15 dB(A), at the edge of
  hearing in a silent room and masked by its own output in use. Screen on, the 5.7 kHz line is about
  24 dB SPL, audible in quiet passages, much as the Seed's.

### The gains, and the same signal in

**Measured the same day,** with the test firmware still on: 440 Hz into in L and 554 Hz into in R, about
0.5 Vpp, read in the first pass-through segment, against the plain-cable loopback, which cancels the ES-10's
calibration. "Per signal in" is the through noise less the gain: signal-to-noise for the same
signal going in, the fair way to compare audio passing through.

| Board | Gain, in to out | Through, per signal in | The input alone, referred to it |
|---|---|---|---|
| patch.init, stock | +2.9 dB | **−94.6** | −96.9 |
| patch.init, OLED | +2.8 dB | **−94.6** | −96.9 |
| Boy Rev A | +0.3 dB | −93.3 | **−99.8** |
| Seed module | +0.6 dB | −85.9 | −88.4 |
| Move companion (R) | +10.4 dB as read | −87.9 | −88.1 |

**Readings, corrected by the gains:**
- **Withdrawn 2026-11-20 (see "Rev A's input figure was flattered" below):** ~~For audio passing through, Boy
  Rev A is on a par with the factory patch.init.~~ It comes out 1.3 dB
  behind, which clears the 0.3 dB take spread but is far below hearing at −93 dB, and is within the variation
  to expect between two units. Its input stage alone is the quietest, about 3 dB under the patch.init's. Its
  output stage is about 2.6 dB noisier (−96.3 against −98.9, the ES-10 taken out). The patch.init's
  +2.9 dB of gain lifts the signal clear of its quieter output stage. It's well ahead of the earlier
  builds: about 8 dB cleaner than the Seed module.
- **The panels differ in size:** 64x48 on the patch.init, 128x32 on Boy, 128x64 on the Seed. The test
  lit half of every pixel, so its screen costs grow with the panel. A text menu lights far fewer, so the
  costs in use are lower than these.
- **Left and right come out swapped on Boy Rev A and on the Seed module**: each one's out L follows ES-10
  OUT 2. Both patch.inits follow OUT 1, so the rig is right. **Boy's is by design and handled:** Rev A's
  panel wires audio in L and R to the codec's right and left (`analogue_board_reva_firmware.md`), Warps
  mode swaps them back, and Chordal sums them; only this test firmware, copying straight through, showed
  it. This was the first bench check of that map, and it holds: inputs swapped, outputs straight. **The
  Seed's is undocumented,** on a hand-wired board.
- **The hand-built Move companion's left input is miswired on the module** (David): both inputs reach its right channel and
  the left gets almost nothing, 58.6 dB down. Its right channel's +10.4 dB was read with both ES-10 outputs on
  one input, which halves each tone, so its true gain is likely nearer +16 dB. That fits a line-level input
  brought up to a Eurorack output.

### Rev A's input figure was flattered (found 2026-11-20)

Health's input measured 7 dB noisier than Rev A's, on the same circuit: the codec and its input stage
have the same parts and values on both boards (`hardware/analogue_board/{teensy,pico_revb}/codec_audio.kicad_sch`),
only the layout differs. The difference is in the test firmware, not the boards:
- **Rev A's test firmware ran 16 bits.** The Teensy Audio Library's `AudioInputI2S` reads only the top
  16 bits of each I2S word (`input_i2s.cpp`, DMA from `I2S1_RDR0 + 2`, 16-bit transfers), and
  `noise_stream.h` turns it back with ÷32768, ×32767 and an `(int16_t)` cast, which rounds toward zero. A
  sample within one 16-bit step of zero comes out as exact zero.
- **The codec's hiss is a quarter of a 16-bit step.** The PCM3060's ADC has 99 dB dynamic range, A-weighted
  (`analogue_board_review/codec_pcm3060.md`, datasheet p. 4): 0.26 steps RMS. Simulated through Rev A's
  path, 99.9 % of samples come out zero and 30 dB of the hiss is lost
  (`tools/noise_test/checks/teensy_16bit_deadzone.py`: floor to 16 bits, then the firmware's round trip). So Rev A's through segment measured its
  output stage with the input's hiss deleted, and its −99.8 is 6 dB better than the codec can do.
- **Health's firmware passes 24 bits, and reads what the datasheet predicts.** 99 dB below the ADC's full
  scale, which is about 18.7 Vpp at Boy's jack, is −93.6 dB against 10 Vpp; Health measured −93.1. The
  patch.init (Patch SM, also a PCM3060, 24 bits through libDaisy) maps about 12.5 Vpp onto the same
  ADC (17.4 Vpp out at +2.9 dB of gain), predicting −97.1; it measured −96.9.
- **So Rev A's input is the same as Health's,** and the gap to the patch.init is the input range: Boy takes
  about ±9.3 V before the codec clips, the patch.init about ±6.2 V. The extra headroom costs about 3.5 dB
  of hiss on a 10 Vpp signal: a trade, not a fault.
- **Rev A's corrected figure, estimated:** out only (−94.1) plus Health's input hiss at Rev A's gain
  (−92.8) gives through −90.4, **per signal in about −90.7**: 4 dB behind the patch.init, ahead of the
  hand-built Move companion (−87.9) and the Seed (−85.9), and the same as Health (−90.4). Measured the same evening:
  "Rev A at 24 bits", below.
- **In use, Boy's modes run the same 16-bit path** (`warps_mode.cpp` and `chordal_mode.cpp` use
  `AudioInputI2S`). With a signal present, the 16 bits add their own quantisation noise, about −95 dB
  A-weighted against 10 Vpp, rather than deleting the hiss. Health's firmware isn't limited this way.
- **The hand-built Move companion and the Chaos** went through the same 16-bit library, but their input hiss, behind line-level
  gain, is far above one step, so their figures stand. The Daisy boards' are 24-bit.

Absolute levels may be about 1 dB out (the ES-10 calibration); comparisons between boards are not
affected, and the gains are free of it. `tools/noise_test/results/summary.md` once boards are recorded.

## Health (Rev B with the ESP32-P4), 2026-11-20

David asked for Health's audio path to be tested the same way, as part of the Boy video's preparation, **in
place**: Health stays beside the TLQ-SCREEN, not in the rig's slot. So its figures carry one difference from
11 Nov, the position in the rack, and the long leads from the ES-10 to it.

**What changes for Health:**
- **States instead of screen off/still/redrawing:** *idle* (the codec and CV outs only; no camera, the bridge's
  HDMI output turned off at boot, nothing sent to the screen), *screen* (the camera picture on the TLQ-SCREEN,
  about 43 frames/s), *detect* (the hand detector as well, about 11 pictures/s). Once started, the camera and
  screen have no safe way off (a stopped DSI leaves the bridge sending a blank signal, and the screen
  flashes), so the states can only be added. They run one after another, three takes of the one-state layout
  each (52 s: sync, gap, zero 20 s, tone 10 s, through 20 s), with a take's length of silence before each new
  state while it starts: 30 s + eleven 52 s slots, about 10 minutes from one power-up.
- **The firmware:** `firmware/revb_noise_test`, built on `p4_gesture` (the same EDID gate: 720x720p60r2 or
  nothing). The codec runs at 48 076.9 Hz, its MCLK the 160 MHz PLL ÷ 13 so the APLL stays free for the
  screen; segment lengths and tones are counted at that rate, so they come out at 11 Nov's. 48-frame blocks.
  The inputs invert, so the pass-through negates them. CV1 and CV3 run as in `p4_gesture`, at 0 V with nobody in
  view.
- **The tools:** `record.py health --health` records the run; `analyse.py --health` reads it, counting the
  nine takes back from the last sync and leaving out any that fall outside the recording. Checked before
  use on a synthetic run (+6 and +12 dB steps read back exactly, a dropped sync filled), and Boy's 11 Nov
  result reproduces byte for byte through the shared code.

**The patch:** ES-10 OUT 1 → IN-L, OUT 2 → IN-R, OUT-L → ES-10 IN 1, OUT-R → ES-10 IN 2; ES-10 IN 3 empty;
X1 and X2 unpatched from the Oneiroi; the camera and screen as they are.

**Procedure, in place:** flash with the rack on and the USB lead in (Health's rule: rack on, then USB in);
**USB lead out, then rack off** for a few seconds; start `record.py health --health`; power the rack within
about 20 s; nobody in view of the camera for the 10½ minutes. Then the gain run (`record.py health --gain`,
another power-up) and the loopback with the same long leads, no module (`record.py es10_loop_health
--control`). Afterwards, reflash `p4_gesture`.

**The first run, 2026-11-20 14:19, is void** (`recordings/health-usbin_2026-11-20_14-19.wav`): the USB lead
stayed in while the rack was off and on. Health ran on the laptop's power throughout, so it never restarted
(two of the three idle takes ran before the recording began), the laptop was a second ground path for the
whole run, and the analogue board came up after the P4 had tried to start it, so its CV outs were never set
up. The codec worked throughout (the tone came back at 19.4 Vpp). Its figures, for the record only:

| Health, USB lead in (void) | Out only | Out, less the ES-10 | Through | The input's share | Hum 50 Hz |
|---|---|---|---|---|---|
| idle, one take | −93.6 | −95.6 | −90.3 | −92.9 | −106 |
| screen | −94.2 | −96.4 | −90.6 | −93.2 | −107 |
| detect | −94.2 | −96.4 | −90.6 | −93.2 | −107 |

Screen and detect agreed within 0.3 dB, take to take and with each other. The hum, 11 dB over Rev A's on 11 Nov, and
the input's share, 6 dB over Rev A's, are the figures to watch on the re-run, with the lead out.

### Health's results, 2026-11-20

**The re-run, 19:37, USB lead out** (`recordings/health_2026-11-20_19-37.wav`, `results/health.json`): all
nine takes found, from a cold start. Median of three takes, left / right where they differ; the take spread
is 0.2 dB or less on every A-weighted figure, 1 dB or less on the lines.

| Health, A-wt against 10 Vpp | Out only | Out, less the ES-10 | Through | The input's share | Hum 50 Hz | Tallest lines |
|---|---|---|---|---|---|---|
| idle | −93.4 | −95.2 | −90.1 / −89.9 | −92.9 / −92.5 | −106 | 78 or 98 Hz −107 |
| screen | −93.4 | −95.1 | −89.9 / −89.7 | −92.5 / −92.2 | −106 | 43 Hz −100, 86 Hz −102 |
| detect | −93.1 | −94.7 | −89.8 / −89.6 | −92.5 / −92.2 | −106 | 86 Hz −102, 173 Hz −106 |

Full scale 19.4 / 19.8 Vpp, as on Rev A (19.3).

**The gain, 19:48** (`health-gain_…`, `results/health-gain.json`): +0.3 dB left, +0.5 dB right, unity like
Rev A. Out L follows ES-10 OUT 1: **not swapped**, unlike Rev A. Crosstalk from the other input −77 dB.

**The loopback with the long leads, 19:53** (`es10_loop_health_…`): ES-10 OUT 1 and 2 into IN 1 and 2
through the two leads that fed Health, laid along their route, no module, rack on. −96.1 dB A-wt, hum
−122.6, against the short cable's −96.2 and −122.3 on 11 Nov. **The long leads add nothing.**

| Board | Gain, in to out | Through, per signal in | The input alone, referred to it | Out only, less the ES-10 | Hum 50 Hz |
|---|---|---|---|---|---|
| patch.init, stock | +2.9 dB | **−94.6** | −96.9 | −98.9 | −120 |
| Boy Rev A, 16-bit test firmware (input flattered) | +0.3 dB | −93.3 | −99.8 | −96.3 | −118 |
| Boy Rev A, 24-bit (20 Nov) | +0.3 dB | −89.8 / −90.9 | −91.7 / −93.5 | −96.5 | −118 |
| Health (idle), in place | +0.3 / +0.5 dB | −90.4 | −93.1 | −95.2 | −106 |
| Move companion (R) | +10.4 dB as read | −87.9 | −88.1 | −92.2 | −102 |
| Seed module | +0.6 dB | −85.9 | −88.4 | −89.6 | −93 |

**Readings:**
- **Health's output is on a par with Rev A's:** 1.1 dB behind with the ES-10 taken out, on the same codec
  (PCM3060).
- **Its input is as the codec's datasheet predicts:** −93.1 referred to the input. It read 7 dB noisier than
  Rev A's −99.8, but Rev A's figure was flattered by its 16-bit test firmware ("Rev A's input figure was
  flattered", above): the circuits are the same. Audio passing through comes out at −90.4 per signal in,
  4.2 dB behind the patch.init (its smaller input range), 2.5 dB ahead of the hand-built Move companion and 4.5 dB ahead of
  the Seed, far below hearing.
- **The hum, −106 dB, is Health's or its slot's,** 12 dB over Rev A's. The leads are cleared by the loopback
  and the laptop by the re-run, and it's the same in every state. Telling Health from its place in the rack
  would mean moving it, which David didn't want. It's inaudible: taking 10 Vpp to 100 dB SPL it's about
  −6 dB SPL, against a hearing threshold around 40 dB SPL at 50 Hz.
- **The camera and the detector cost 0.3 dB at most.** The camera leaves its frame rate, 43 Hz, and harmonics
  at about −100 dB; the detector a line at 86 Hz. A-weighting plays them down, and they're below hearing.
- **The first run's figures stand:** the re-run reads within 0.5 dB of them, so the USB lead wasn't the
  cause of either the hum or the input's share.

Health went back to `p4_gesture` straight after (rack on, then the USB lead in); its boot log showed the
screen at 720x720p60 and the detector running.

### Like with like: dynamic range (2026-11-20)

"Per signal in" compares every board at the same 10 Vpp, which favours a board whose input range is
smaller (David: "we are not comparing like with like"). **Dynamic range** is the like-for-like measure: the
biggest signal a board passes before it clips, against its own hiss, in dB; bigger is better. It's the
figure a codec's datasheet gives. Both ends come from the same recordings: full scale less the input's
share for the input (the gain cancels), full scale less "out only, less the ES-10" for the output. Both
are read through the ES-10, so its calibration cancels too. A-weighted, median of three takes, L / R:

| Dynamic range | Input | Output |
|---|---|---|
| PCM3060 datasheet | 99 | 103 single-ended, 104 differential |
| patch.init, stock | 98.8 / 98.9 | 103.7 / 103.5 |
| patch.init, OLED | 98.8 / 98.8 | 104.2 / 104.0 |
| Boy Rev A, 16-bit (11 Nov) | not measurable: its test firmware hid the input's hiss | 102.0 / 102.2 |
| Boy Rev A, 24-bit (20 Nov) | **97.1 / 99.0** | 102.2 / 102.4 |
| Health | 98.7 / 98.4 | 101.0 / 101.0 |

- **The inputs are the same,** within half a dB, and at the chip's 99 dB: the patch.init's input is quieter
  at 10 Vpp only because it clips at about ±6.2 V where Boy takes about ±9.3 V. Rev A at 24 bits: its right
  input reads the same, its left 1.7 dB lower (below).
- **The outputs differ a little:** the patch.inits at the chip's figure, Rev A 1.5 dB behind, Health 2.7 dB.
  Real against the take spread, far below hearing.

### Rev A at 24 bits (2026-11-20)

`eurorack_modules` env `noise_boy24` (`src/noise_test/noise_boy24.cpp`): the same schedule, screen off only,
with its own DMA moving whole 32-bit I2S words both ways in place of the Audio library's 16-bit objects; the
library's own clock and pin set-up, so the codec sees what it saw on 11 Nov. Boy in the rig's slot, USB lead
out. `record.py boy24 --no-screen` (`recordings/boy24_2026-11-20_20-33.wav`) and `--gain`.

| Rev A, A-wt against 10 Vpp, L / R | 16-bit (11 Nov) | 24-bit (20 Nov) |
|---|---|---|
| Out only | −94.1 / −94.1 | −94.2 / −94.2 |
| Through | −93.0 / −93.3 | −89.5 / −90.6 |
| The input's share | −99.5 / −101.2 | **−91.4 / −93.2** |
| Gain | +0.3 / +0.3, L and R swapped | +0.3 / +0.3, L and R swapped |
| Hum 50 Hz | −118 / −119 | −118 / −118 |

- **The new firmware is sound:** out only and the gain read as on 11 Nov, so nothing moved but the input's
  bits; a word misaligned by a bit would have shown as 6 dB of gain.
- **The 16-bit firmware hid 8 dB of the input's hiss,** as the simulation said. Per signal in, Rev A is
  −89.8 / −90.9 (estimated −90.7), with Health at −90.4 and the patch.init at −94.6.
- **Rev A's right input is at the chip's figure** (dynamic range 99.0), level with the patch.init and Health.
  **Its left is 1.7 dB noisier** (97.1). The 16-bit run leaned the same way (−99.5 against −101.2), so it's
  this board's left channel, not the run; Health's two channels agree. Far below hearing. Out L carries in R's
  jack on Rev A (the swap), so the noisier input is the codec's left channel, the panel's in R.
- **Rev A's hum stays at −118:** Health's −106 belongs to Health or its place in the rack.

Boy went back to its own firmware (env `teensy41`) straight after.
