# p4_gesture: Health's first gesture program

The camera shows on the TLQ-SCREEN, as in [`p4_camera_screen`](../p4_camera_screen), or on the USB capture card
(since 2026-11-29, when the TLQ-SCREEN went back to Tiliqua), and Espressif's hand detector (esp-dl) looks at the same
square picture.

**The display mode comes from its EDID.** A 720×720 screen gets the TLQ-SCREEN's exact 720×720p60r2 in DVI, turned a
quarter, or nothing. Any other display gets the slowest mode it lists of 800×600p60 (VESA, DVI), 640×480p60 or
1280×720p60, the square upright in the middle. The capture card lists 800×600.

**The capture card's jumps aren't memory; they're the link** (David, 2026-11-29 and 30):
- **The evidence:**
  - The picture jumps sideways on the capture card at 800×600 just as at 1280×720.
  - It still jumps in the fader view, which sends no camera picture to the screen.
  - It never jumped on the TLQ-SCREEN with this program running, although the pixel rate (39.07 MHz against 40 MHz)
    and so the screen's PSRAM load were much the same.
  - Tiliqua drives the same card smoothly at 1280×720.
  - It isn't the viewing app: OBS on the Mac mini locks no better than the viewer David used before (2026-11-30).
  - It didn't settle soon after the true-colours flash (2026-11-30), as it had after the earlier one.
- **So the fault is the LT8912B's output against this card** (an MS2109), which Tiliqua's signal and the TLQ-SCREEN's
  TFP401 don't show. One candidate is the bridge's pixel clock, which its DDS regenerates from the DSI stream; that's
  untested.
- **The route around it is USB, not HDMI:** the board's MX1.25 4-pin socket is the P4's USB 2.0 high-speed port,
  usable as a device (Waveshare), so Health could be a USB webcam with no bridge or capture card. Leave its 5 V pin
  unconnected.
- **Settled as the link (David, 2026-11-30): the colour bars jump too.** The 3 s of bars at start come from the DSI
  pattern generator, with no frame buffer and no PSRAM involved.
- **Espressif's bridge driver against Linux's** (2026-11-30, desk only; `esp_lcd_lt8912b` 0.2.1 against
  `drivers/gpu/drm/bridge/lontium-lt8912b.c` on Linux master). The bridge rebuilds the pixel clock from the DSI
  stream with a DDS, a digital clock-recovery loop that steers the clock to keep its line FIFO between thresholds.
  The card locks to that clock.

  | | Espressif (Health) | Linux |
  |---|---|---|
  | DDS seed (0x4E–0x50, CEC/DSI page) | 0x293E93: 29.0 MHz, fixed (0x16C16 a MHz, the driver's own formula) | 0x6956FF: 74.1 MHz (720p) |
  | When the receiver and DDS are reset | before the P4 starts the DSI stream | in the bridge's enable step, with the stream running |
  | HS settle (0x11) / trail (0x12) | 0x10 / not set | 0x04 at ≤600 lines, 0x08, 0x0A at 1080 / 0x04 |
  | HDMI drive (0x31, 0x32, main page) | 0xE1 | 0xB1 |
  | DDS loop thresholds and steps, timing registers, sync polarity | the same | the same |

  - **Health's modes run at 40 MHz (card) and 39.07 MHz (TLQ-SCREEN).** So the loop starts 28 % slow, with no
    stream to lock to yet, and has to pull in on its own. That fits "it settles after a while", and a capture card
    locking to a wandering clock where a TFP401 doesn't mind.
  - **Against it:** the TLQ-SCREEN had the same seed and order and never jumped.
  - `pclk_mhz` in the driver's timing struct is not the seed: only the driver's compiled-out test pattern reads it.
  - **The clock lane:** ESP-IDF's DPI panel leaves the DSI clock lane under the host's automatic control
    (`MIPI_DSI_LL_CLOCK_LANE_STATE_AUTO`). With `disable_lp` the data lanes stay in high speed through blanking, so
    the clock most likely runs continuously, as Linux asks.
  - **Measured on the bench (2026-11-30, a test build):**
    - **The DDS can be read back.** 0x0C–0x0E of the CEC/DSI page, high byte last, in MHz × 0x16C16: it reads
      40.00 MHz.
    - **It locks fast.** It reads 22 MHz at start and 40.008 MHz half a second later, so the 29 MHz seed doesn't
      matter.
    - **It hunts.** Sampled twice a second, most readings are within ±0.03 MHz, but 13–14 % are more than 0.1 MHz
      off, up to 40.64 MHz (+1.6 %). The card jumps "every second or so" (David).
    - **Restarting it the Linux way changed nothing.** BTN2 restarted it from 40 MHz with the stream running: 14 % of
      readings off before, 13 % after, and still "jumping after BTN2" (David).
    - **The P4 keeps it fed:** no DSI underrun in the log.
  - **Next lead: the P4 sends in bursts.** ESP-IDF's DPI panel hard-codes burst mode
    (`MIPI_DSI_LL_VIDEO_BURST_WITH_SYNC_PULSES`, "energy-efficient"). The driver's bus config runs 2 lanes at
    960 Mbps, twice the 480 Mbps that 40 MHz RGB888 needs, so each line arrives in half its time and the bridge's FIFO
    swings by half a line, every line. Linux's driver asks its host for non-burst video (no `MIPI_DSI_MODE_VIDEO_BURST`).
  - **The bridge is never reset by Health:** `reset_gpio_num = -1`, so the driver's "software reset" writes 0x01,
    which isn't a reset on this chip. It keeps its state across a flash, and only a power cycle clears it.
- **It settles** (David, 2026-11-30). After a while the jumps stopped in the fader view, and then the camera view was
  steady too. A link that settles fits: the bridge's clock locking on, or warming up. Memory contention wouldn't fade.
  So expect jumps for a while after each start or flash.

**No display, no screen:** with no bridge, no EDID, or a screen side that fails to start, nothing is sent to a display
and the camera, detector and CV run on (David, 2026-11-29: the screen is a development aid). The capture card answers
its EDID only while it has power, so with the Mac mini asleep Health starts without a screen; restart it to look again.

**Four faders across** (David, 2026-11-29: two lanes per hand). The player stands in the middle, about 2.5 m away. The
picture is four vertical strips, a quarter of its width each (about 28 cm at 2.5 m). The middle divides the hands: the
left hand plays strips 1 and 2, the right hand 3 and 4, and the height of the hand in whichever strip it's in sets that
strip's CV. With a plainer background, all four strips work (David, 2026-11-30).

| Strip | Out (panel) | Range | Patched to (Oneiroi) |
|---|---|---|---|
| 1 (left hand) | CV1 (X1) | 0–10 V | supersaw volume jack: the fader sets the ceiling |
| 2 (left hand) | CV5 (Y1) | 0–10 V | free |
| 3 (right hand) | CV3 (X2) | 0–10 V | echo dry/wet mixer jack: the fader sets the ceiling (David, 2026-11-20: moved from the filter cutoff, as the echo made a better demo) |
| 4 (right hand) | CV2 (Y2) | 0–10 V | free |

- **Five lanes, tried and dropped (2026-11-30, da09ff0).**
  - **The idea:** "hands out to the side work better than those over the head/body", so the picture became five lanes
    of about 22 cm, with the middle one (head and body) ignored.
  - **The result:** David found it "does not seem to track at all", so it's back to four.
  - **No log was caught** to show why (a read restarted Health), so the cause is unknown. Narrower lanes and ignoring a
    hand whose centre strays into the middle are the obvious suspects.
- **The fader's range:** a strip is 0 V with its hand's centre in the bottom tenth of the picture and 10 V in the top
  tenth, in proportion between (`END_STOP` in `main/main.c`). A hand's centre can't reach the very edge, so the end
  stops sit a little in.
- **Changing strip:** a hand's centre has to pass a strip's edge by `STRIP_HYST` (6 detector pixels, about 2 cm) to
  change strip, so a hand on the edge doesn't flicker between two.
- **When a hand leaves or is lost:** like a fader let go of, a strip holds its value. A strip is 0 V until a hand has
  first been in it. Z1 and Z2 stay switched off.
- **BTN1: smooth or 16 steps** (David, 2026-11-29: "the glide delay looks on the long side"). The old glide was a fixed
  50 ms time constant, 95 % of the way after 150 ms, on top of about 120 ms from camera to model.
  - **Smooth** (at start): the 1€ filter's rule (Casiez et al., 2012). The glide's corner rises with the hand's speed,
    from 2 Hz at rest (80 ms, hiding the detector's wobble) by 1.6 Hz per V/s, to 25 Hz (6 ms). Half the fader's
    travel a second gives 10 Hz (16 ms).
  - **16 steps:** 0 to 10 V, 0.67 V apart. A level changes only once the hand is a quarter of a step into the next,
    and a 5 ms glide just takes the click off; the Oneiroi smooths its own CV reading over about 33 ms as well.
    Expect a stepped swell on volume, most of all at the quiet end, and little to hear on dry/wet.
- **No head detection:** it was tried and dropped for now (David, 2026-11-19); see the bench notes below.

**The MENU push steps the screen** through three views:
1. **The camera picture** (at start): the strips' edges as grey lines, hands found in this picture in white, held hands
   in grey, and each strip's level as a grey line across it. After BTN1, one white square in the top left means smooth
   and two mean steps, for 3 s.
2. **The faders only:** four slots with a handle each on black, the 16 levels marked in steps. No
   camera picture goes to the screen, and a handle is redrawn only when it moves (David, 2026-11-29: a picture that
   may not glitch). It jumped at first too, then settled; so did the camera view (2026-11-30).
3. **Off.**

**The console** (115200 on the board's USB-C) prints every 5 seconds:
- detections a second, the model's time, and smooth or steps;
- how often each hand was found;
- each strip's range of hand heights, for setting `END_STOP` from real playing;
- camera frames a second, and what the screen shows.

**The pipeline:**
- The OV5647 delivers 1280×960; the ISP turns it into RGB565.
- The PPA takes the middle 960×960 square and makes two copies:
  - the screen's, in the camera view only: 720×720 turned a quarter clockwise for the TLQ-SCREEN, or the frame's height
    across, upright, for the capture card;
  - 320×320, upright, for the detector, whenever it is ready for another picture.
- Detection runs on core 0, at about 11 pictures a second (66 ms each). The screen and the CV outs run on core 1.

**The analogue board starts in its spec order (§15):**
1. LDO channel 4 at 3.3 V.
2. The EEPROM must answer; nothing else starts until it does.
3. Every jack switch off.
4. 0 V codes to the DAC, then its reference on.
5. The switches of the four strips' jacks: CV1, CV5, CV3 and CV2.

Without the rack on, the screen still runs, but there's no CV out, and the buttons aren't read.

**First bench, 2026-11-19** (2.5 m from the camera, with the background cleared of pictures and dark objects):
- **Detections:** about 8 a second. The face model takes 68 ms on every third run, and the hands 65 ms on every run.
  Espressif quotes 45 ms for the hand model alone.
- **Hands:** each hand was found in 60–90 % of runs while playing. The face was found in 3–12 of every 14 face runs,
  and the held reference covers the gaps.
- **Lane range:** the lanes used 0.7–2.6 head-widths, so with `FAR_HW` at 4 a lane peaked at about 5 V.
- **Screen:** the picture runs at about 22 frames a second while the detectors run, against 43 without them. The
  camera, the screen and the models all share the PSRAM.
- **Colour:** the camera picture was close to black and white in that room. The OV5647's default tuning
  (`esp_cam_sensor/sensors/ov5647/cfg/ov5647_default.json`) turns its colour correction off below an average
  brightness of 28. The bigger cause, found on 2026-11-30, was the flip (below, "Colour, fixed").
- **The first version** dropped a lane to 0 V a second after its hand or the head went unseen. David's verdict:
  "amazing, but as it stands pretty useless", because the supersaw dropped out with every miss. Holding the lanes
  came from that.
- **Head detection dropped** (David): the face models found the head too rarely at 2.5 m to be the reference. The
  lanes became vertical faders on each half of the picture (hands only, about 11 detections a second). That version
  works for David; it is less reliable for a player with smaller hands.

**Status (2026-11-19): a proof of concept**, good enough for the Boy/Health video (David). These are left for a
proper session:
- **Colour, fixed 2026-11-30: the flip had swapped green and magenta.** The OV5647's colour-filter order depends on
  its flip bits. The Raspberry Pi kernel driver's `ov5647_get_mbus_code()` gives GBRG with the mirror bit on and the
  flip bit off, and RGGB with both on. Espressif's 1280×960 format declares GBRG, right for its registers as written
  (0x3821 = 0x03, mirror on; 0x3820 = 0x01, flip off).
  - **The bug:** since the first camera picture (bring-up step 10, 2026-11-18), the program turned the picture upright
    with `V4L2_CID_VFLIP`. That set the flip bit, but the declared order stayed GBRG. So the ISP read every green
    pixel as red or blue and the other way round: green came out magenta, skin grey. David: "my green sweatshirt shows
    as dark pink"; "the colours have never been anywhere near reality". (The `V4L2_CID_HFLIP` call did nothing: the
    format already sets the mirror bit.)
  - **The fix:** `camera_upright()` starts the sensor from Health's own copy of the format (`VIDIOC_S_SENSOR_FMT`):
    the same registers with the flip bit set, and RGGB. It has its own register table, because esp_video swaps a copy
    that points at the driver's table back to the driver's entry, GBRG and all.
  - **David's verdict:** "it works really well. The colours are great. the tracking is really strong. it even follows
    my hands with fists closed".
  - **Before the fix,** the four-lane program tracked well at first that morning, then barely at all once natural
    light came in, on the same code. The detector had been fed a picture unlike its training images, so it depended
    on the light.
  - **Everything below about colour was judged on the swapped picture.** It is kept as the record, not as findings.
- **Colour, done 2026-11-29:** Health's own IPA tuning file, `camera/ov5647_health.json` (in `sdkconfig.defaults`):
  colour correction always on (Espressif's default turns it off below an average luma of 28), grey-world white
  balance (the default has none), saturation 140. David: "the hand tracking is significantly better albeit the
  colours on the screen are only a fraction better". It stays with the fix, and gives the colours David called great.
- **Colour, tried and ruled out 2026-11-29, on the swapped picture.** One flash carried three IPA files, switched live
  with BTN1, using `esp_video_isp_pipeline_set_ipa_config()`. David's verdict: "basically all three are bad". The file
  above is the least bad, and it has the best tracking, so it stays.
  - **Not the black level.** With the lens capped, the file above shows black, not grey. Espressif's OV5647 file has
    no `acc.blc`. Waveshare's and Pi's tuning subtract 1024 in 16-bit units, which is 4 in the P4's 8-bit BLC units:
    Espressif's other sensors whose black is 64 in 10-bit, such as the IMX500 and OV9281, get 15–16. Adding that
    changed nothing worth keeping.
  - **Not Waveshare's colour calibration, as ported.** Waveshare publishes a libcamera file for this camera
    (`rpi_b_tuning.json` on its RPi Camera (B) wiki): black level 1024, and five CCMs from 2600 to 9900 K.
    - **What was ported:** those CCMs (`ccm.model` 1), plus the white-balance curve as `awb` model 2 reference points
      and zones, with the sensor's own white balance switched off.
    - **The result:** it came out pink, and the white balance never exported a colour temperature (`ct`).
    - **Most likely the swap:** a white balance and CCMs calibrated on true colours, fed the swapped ones. It hasn't
      been tried again since the fix, and isn't needed while the colours are right.
  - **A fact found on the way:** with Espressif's driver, the OV5647's own white balance is on (0x5001 reads `01`).
    Espressif's driver never writes it; Linux's ov5647 driver writes it from `V4L2_CID_AUTO_WHITE_BALANCE`, default off.
  - **A different camera** was looked into the same night. The SC2336 has Espressif's full tuning and Waveshare names
    it for this board. But Espressif's module comes only in the ESP32-P4-Function-EV-Board kit, the AliExpress ones
    don't state their pinout, and it's fixed focus.
- **Smaller hands:** detection is less reliable for a player with smaller hands. In order:
  1. stand at about 2 m;
  2. lower the detector's score threshold from 0.25 to about 0.15;
  3. light and contrast on the hands.
  Measure each hand's "found in" share for each player before and after.
- **End stops:** set `END_STOP` from the logged range of real playing.
- **Screen rate:** the picture runs at 22 frames a second against 43 while the detector runs, because they share the
  PSRAM.
- **Head reference:** dropped for now. A held, smoothed ESPDet-224 head on every third run half worked, or the job
  could go to an NPU board if the P4 falls short.
- **The other four CV outs** are unused. The original plan was each hand's x, y and size.
- **Calibration** of the outs is still pending from the bring-up (OUT-R −140 mV; the encoder counts down
  clockwise).

**Build and flash** (ESP-IDF 5.5.4, as in `docs/analogue_board_esp32p4.md`):

```sh
PATH="$HOME/esp/py312:/opt/homebrew/bin:$PATH" bash -c '. ~/esp/esp-idf/export.sh && idf.py build flash monitor'
```

**Flicker in dim light** (2026-11-20): at night, with only the room's LEDs on, the picture flickered. Another lamp
cured it; fixing the camera at 50 Hz mains did not. So it's the low light, most likely the IPA's colour correction:
the default JSON (`ov5647_default.json`, `acc.ccm.low_luma`) turns it off below an average luma of 28 and on above,
with no margin, so a scene sitting near 28 flips between the two. **Film with enough light.** A custom JSON
(`CONFIG_CAMERA_OV5647_CUSTOMIZED_IPA_JSON_CONFIGURATION_FILE`) could remove the switch if that's ever needed.

**Mains:** `camera_mains_50hz()` sets the OV5647's banding filter to 50 Hz by hand once the camera has started
(0x3C01 bit 7, 0x3C00 bit 2, 0x3A00 bit 5); it had picked 60 Hz for itself. Right for UK mains, kept, but it wasn't
the flicker. The boot log says what the sensor had before. Elsewhere, at 60 Hz mains, change it.

**The MENU push turns the screen off and on** (David, 2026-11-20). It switches the bridge's HDMI output (LT8912B
register 0x33), so the TLQ-SCREEN just sees no signal and the timing never changes; the camera, detector and CV run
on. The push is SW6 on the TCA9555 (P15, low while pressed), polled every 20 ms, two reads to a press.

**Starting dark** (the camera picture flickers in low light): the same program, with the screen off from start-up
until the first MENU press. Its own build folder, so the setting never reaches `build/`:

```sh
PATH="$HOME/esp/py312:/opt/homebrew/bin:$PATH" bash -c '. ~/esp/esp-idf/export.sh && idf.py -B build_dark -DSCREEN_DARK=1 build flash'
```

Rack on before the USB goes in. The model (`espressif/hand_detect`) is built into the app
image, so the partition table gives the app 12 MB.
