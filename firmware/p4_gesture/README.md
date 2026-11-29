# p4_gesture: Health's first gesture program

The camera shows on the TLQ-SCREEN, as in [`p4_camera_screen`](../p4_camera_screen), or on the USB capture card
(since 2026-11-29, when the TLQ-SCREEN went back to Tiliqua), and Espressif's hand detector (esp-dl) looks at the same
square picture.

**The display mode comes from its EDID.** A 720×720 screen gets the TLQ-SCREEN's exact 720×720p60r2 in DVI, turned a
quarter, or nothing. Any other display gets the slowest mode it lists of 800×600p60 (VESA, DVI), 640×480p60 or
1280×720p60, the square upright in the middle. The capture card lists 800×600. The picture still jumps sideways on
the capture card at 800×600 as it did at 1280×720 (David, 2026-11-29), so it isn't the memory bandwidth of the bigger
frame; it's unexplained. The next route is USB, not HDMI: the board's MX1.25 4-pin socket is the P4's USB 2.0
high-speed port, usable as a device (Waveshare), so Health could be a USB webcam. Leave its 5 V pin unconnected. The player stands in the middle, about 2.5 m away. Each half of the
picture is a vertical fader, and the height of the hand on it sets a CV out.

| Hand | Out (panel) | Range | Patched to (Oneiroi) |
|---|---|---|---|
| on the screen's left | CV1 (X1) | 0–10 V | supersaw volume jack: the fader sets the ceiling |
| on the screen's right | CV3 (X2) | 0–10 V | echo dry/wet mixer jack: the fader sets the ceiling (David, 2026-11-20: moved from the filter cutoff, as the echo made a better demo) |

- **The fader's range:** a lane is 0 V with its hand's centre in the bottom tenth of the picture and 10 V in the top
  tenth, in proportion between (`END_STOP` in `main/main.c`). A hand's centre can't reach the very edge, so the end
  stops sit a little in. Only the height counts, and the middle of the picture divides the two hands.
- **When a hand is lost:** like a fader let go of, a lane holds its value while its hand goes unseen.
- **Smoothing:** the CV glides between detections with a 50 ms time constant. The other four CV jacks stay switched
  off.
- **No head detection:** it was tried and dropped for now (David, 2026-11-19); see the bench notes below.

**The screen** shows a grey line down the middle, hands found in this picture in white, held hands in grey, and each
fader's level as a grey line across its half at the hand's height.

**The console** (115200 on the board's USB-C) prints every 5 seconds:
- detections a second, and the model's time;
- how often each hand was found;
- how high each hand went, for setting `END_STOP` from real playing.

**The pipeline:**
- The OV5647 delivers 1280×960; the ISP turns it into RGB565.
- The PPA takes the middle 960×960 square and makes two copies:
  - 720×720, turned a quarter clockwise, for the screen;
  - 320×320, upright, for the detector, whenever it is ready for another picture.
- Detection runs on core 0, at about 11 pictures a second (66 ms each). The screen and the CV outs run on core 1.

**The analogue board starts in its spec order (§15):**
1. LDO channel 4 at 3.3 V.
2. The EEPROM must answer; nothing else starts until it does.
3. Every jack switch off.
4. 0 V codes to the DAC, then its reference on.
5. The switches of CV1 and CV3.

Without the rack on, the screen still runs, but there's no CV out.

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
  brightness of 28.
- **The first version** dropped a lane to 0 V a second after its hand or the head went unseen. David's verdict:
  "amazing, but as it stands pretty useless", because the supersaw dropped out with every miss. Holding the lanes
  came from that.
- **Head detection dropped** (David): the face models found the head too rarely at 2.5 m to be the reference. The
  lanes became vertical faders on each half of the picture (hands only, about 11 detections a second). That version
  works for David; it is less reliable for a player with smaller hands.

**Status (2026-11-19): a proof of concept**, good enough for the Boy/Health video (David). These are left for a
proper session:
- **Colour, done 2026-11-29:** Health's own IPA tuning file, `camera/ov5647_health.json` (in `sdkconfig.defaults`):
  colour correction always on (Espressif's default turns it off below an average luma of 28), grey-world white
  balance (the default has none), saturation 140. David: "the hand tracking is significantly better albeit the
  colours on the screen are only a fraction better". Still flat on screen; the OV5647 default also has no gain control.
- **Colour, tried and ruled out 2026-11-29.** One flash carried three IPA files, switched live with BTN1, using
  `esp_video_isp_pipeline_set_ipa_config()`. David's verdict: "basically all three are bad". The file above is the
  least bad, and it has the best tracking, so it stays.
  - **Not the black level.** With the lens capped, the file above shows black, not grey. Espressif's OV5647 file has
    no `acc.blc`. Waveshare's and Pi's tuning subtract 1024 in 16-bit units, which is 4 in the P4's 8-bit BLC units:
    Espressif's other sensors whose black is 64 in 10-bit, such as the IMX500 and OV9281, get 15–16. Adding that
    changed nothing worth keeping.
  - **Not Waveshare's colour calibration, as ported.** Waveshare publishes a libcamera file for this camera
    (`rpi_b_tuning.json` on its RPi Camera (B) wiki): black level 1024, and five CCMs from 2600 to 9900 K.
    - **What was ported:** those CCMs (`ccm.model` 1), plus the white-balance curve as `awb` model 2 reference points
      and zones, with the sensor's own white balance switched off.
    - **The result:** it came out pink, and the white balance never exported a colour temperature (`ct`).
    - **Unexplained,** so it needs the AWB statistics logged before another try. The library's model-2 messages are
      at debug level.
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
