# Dual Pingable LPG — pot re-range mod

**Status:** rev 0.27 (the steps further down) was never built and is superseded.
**Driver rev 0.28 is built and working on channel 1 (2026-12-06); channel 2 is still the
original circuit, with a no-desoldering plan given on 2026-12-12.** See "Driver rev 0.28" below.
**Why:** in use, very little of DEPTH's and MANUAL's travel does anything audible.
**Source of the diagnosis:** [lpg_netlist.md](lpg_netlist.md) → "Pot re-range".
**Bench checklist:** Phase 6 in the visualiser (`tools/visualizer/index.html`).

---

## Review, 2026-12-04: the fault is in the driver design, and this mod only treats part of it

A re-read of the netlist against the reference schematics in `refs/` (Bergmann, White,
AI017). Worked out from the netlist values, then checked with two meter readings the same day
(below).

**What the references do.** The op-amp drives the vactrol LEDs *inside its feedback loop*:
output → 470R → LEDs → a node with a 3v9 zener to ground → 33K + trimmer → back to the
inverting input. That makes LED current follow the control voltage from zero, with no
threshold. Their depth control is a 500K from the output back to the inverting input, a
second feedback path beside the LEDs. It is not in series with them.

**What ours does.** Block 5 is an ordinary inverting summer whose output *voltage* pushes
the LEDs through DEPTH and 470R. Block 5 calls this the canonical scheme. It isn't.
Four things follow:

1. **A dead zone, then everything at once.** No current flows until the driver output
   passes the two LEDs' forward voltage, about 3 V. From there the LEDs go from dark to
   about 1 mA within the next volt. So the whole gate, closed to open, sits between about
   3 V and 4 V of a 0 to 10 V drive.
2. **The pots are loaded.** The 4K7 summing resistors drag down the 100K MANUAL and ATTEN
   wipers, so the drive creeps for most of the travel and shoots up at the end. Together
   with 1, MANUAL does all its work between about 72% and 80% of its travel. ATTEN at
   half way passes about 10% of the CV, not 50%.
3. **DEPTH** is a series resistor on a log pot whose taper runs the wrong way for that
   job. The diagnosis in this note stands: all the action is in the last few percent
   before full clockwise.
4. **The zener does not limit anything.** VD5/VD6 sit across the LED chain, which never
   rises above about 3.9 V, so a 6v8 never conducts. The real ceiling is about 14 mA, set
   by the op-amp's swing and the 470R, not the 7.7 mA quoted. The zener still earns its
   place: it protects the LEDs when a negative CV swings the driver positive.

**What that means for the steps below.**

- **Step 3 (DEPTH rewire):** still a fair test, still reverses the knob.
- **Step 4 (MANUAL, 10K pots or the ×10 resistor set):** moves the live band from about
  three-quarters of the way up to about a third of the way up. It stays a narrow band,
  roughly a tenth of the travel, because of point 1. Not worth buying pots for.
- **Step 5 (zener swap):** does nothing. The reading it asks for will be about −3.5 V
  whichever zener is fitted.

**Measured on the board, 2026-12-04 (David).** Both readings agree with the account above.

1. *Voltage across the LED-chain zener, MANUAL and DEPTH at maximum:* −4.00 V on channel 1
   (David's own vactrols), −4.20 V on channel 2 (commercial vactrols). Both status LEDs
   bright. A working 6v8 clamp would read −6.8 V, so the zeners are idle and the reading
   is the two LEDs' forward voltage. Point 4 confirmed.
2. *Driver output (DA3 pin 1) against MANUAL, channel 1:*

   | MANUAL knob | Predicted | Measured |
   |---|---|---|
   | minimum | 0 V | 0 V |
   | 12 o'clock | −1.8 V | −1.87 V |
   | 2 o'clock | −2.8 V | −3.34 V |
   | 3 o'clock | −3.8 V | −4.82 V |
   | maximum | −10.3 V | −10.90 V |

   The drive creeps to under 2 V over the first half of the travel and covers the last
   6 V in the final two hours of the knob. It passes through the 3 V to 4 V window, where
   the gate goes from shut to open, between about 1:40 and 2:30: under an hour of the
   knob's ten. The live band sits a little lower on the knob than predicted (the pot's
   electrical travel is shorter than its mechanical travel) and is as narrow as predicted.
   Points 1 and 2 confirmed. The board is doing what the design says, so the build is not
   the fault.

**The drawing of rev 0.27 is also wrong.** In `layouts/lpg.json` the driver jumpers
(`JW_P3cA`, `JW_P7cB`) still land on leg c, rows 6 and 22, which the same revision marks
as shorted to the wiper. Built as drawn, DEPTH would be bypassed. The words in step 3
below are right (driver to rows 4 and 20). The picture is not.

**As built, from photos taken 2026-12-04:** DEPTH A is still in its original wiring (the
driver wire lands on right edge position 6), VD5's band is at its ground end, and the
deck has the MANUAL and ATTEN ground links where the plan puts them. The photos are not
sharp enough to trace every joint.

## Vactrol curves, measured 2026-12-04 (David)

One vactrol of each kind on a breadboard: LED fed from the board's +12 V through a series
resistor, meter on ohms across the LDR. Currents are nominal (10 V across the resistor).

| LED current | Channel 1, David's own | Channel 2, commercial |
|---|---|---|
| dark | over range | over range |
| 10 µA (1M) | 1M | 72K |
| 0.1 mA (100K) | 20K | 2.89K |
| 1 mA (10K) | 2.1K | 467 Ω |
| 10 mA (1K) | 496 Ω | 139 Ω |

Both do all their useful work far below the 13 mA the module gives them: the commercial
one between about 1 µA and 80 µA, David's between about 10 µA and 0.5 mA. David's needs
roughly six times the current of the commercial one for the same resistance, so the two
channels need different drive scaling.

### Which vactrols these are (David, 2026-12-10)

David's home-made vactrols are **numbered**, and he has at least three types, which differ
by their LDR. **Every one has a red LED.** A table once set out which LDR is in which
numbered vactrol. It was made during the build, in the chat that ran alongside it, and it
is in none of this repo's files or history, nor anywhere else that was searched on
2026-12-10: see "The lost table" below.

**Channel A's pair is GL5537 (David, 2026-12-22, from the LDR box).** What he found:
- **GL5528:** four used, all accounted for by two bags of built vactrols, "28" and "28 spare".
- **GL5516:** two used, accounted for by one bag, "16".
- **Commercial:** a bag of spares, "commercial spare".
- **GL5537:** seven used, and one spare is in a bag. So the two in the module (6 and 7) are GL5537s:
  every 28 and 16 is in a bag. The other four GL5537s used are unaccounted for.

This replaces his earlier memory of four of one type with 6 and 7 the best pair of them; the four
of one type were probably the 28s. **The build chat held each vactrol's measured electrical
characteristics**, not only its LDR type, so finding it would still save re-measuring them.

- **Channel 1 (A): vactrols 6 and 7**, GL5537s (see below), the best-matched pair David built.
- **Channel 2 (B):** commercial vactrols: the ones David bought are YINETTECH's "VTL5C3", a pack of four,
  DIP-4, from Amazon UK (ASIN B0DHCHWF8B; £8.49 the pack on 2026-12-22). Sold as VTL5C3, but treat them as
  unknown parts, not genuine VTL5C3s: the listing gives no electrical figures and makes no RoHS or cadmium
  claim, and one buyer who measured them against a real VTL5C3 found the resistance curve "FAR from" it and
  sent them back for a synth filter (review, 30 Nov 2025). So VTL5C3 datasheet figures don't describe
  channel B; measure two of them on the jig below at 0.1 mA and 1 mA, as for the home-made types.

So the "David's own" column above is one of vactrols 6 and 7 (the top-left one of channel
A's pair, as the board sits in the photos), and the rev 0.28 values below fit that pair.
They say nothing about the other types.

**Heard under strike (David, 2026-12-12):** "the decay on circuit B is very much slower"
than on A. Not yet separated: how much is the commercial vactrols' own slower recovery, and
how much is channel B's original driver hitting them with about 13 mA, far above the 80 µA
where they are already fully open. Free test: bring DEPTH B down a little from full and
listen for the ping getting shorter as well as quieter.

**The lost table.** Searched without finding it: this repo and its whole history,
build123d, the private repo, the Claude Code transcripts (which start in mid-September 2026;
the build was in May), the Mac by Spotlight, and Google Drive. Also searched on 2026-12-22: David's claude.ai
artifacts ("vactrol", "LPG", "LDR") and Gmail. None had it. Not searched, because it
cannot be reached from a Claude Code session: David's chat history on claude.ai, where the
build chat most likely lives. Two ways in: David searches his claude.ai chats for "vactrol" (May 2026), or
exports his claude.ai data (Settings, Privacy, Export data) and the conversations file is searched here. If it turns up, copy the table here. If it does not, the
numbers on the vactrols still stand, and the table can be rebuilt by measuring each one on
the breadboard jig above at 0.1 mA and 1 mA: two readings a vactrol sort them into their
types.

## Driver rev 0.28: built on channel 1, 2026-12-06

The references' scheme, fitted to this board with stock values. Per channel, channel 1
(A) positions from the layout. The photos could not confirm most of them, so each was
found on the board with a meter (which strip reads 0 Ω to DA3 pin 2, and so on) before
anything was cut.

| # | Change | Where (channel A) |
|---|---|---|
| 1 | Pull the 6v8 zener VD5 | its socket, rows 8–10 left |
| 2 | Replace the vactrol's ground wire with a **3v9 zener**, band to the ground rail | row 8 right → right rail |
| 3 | Move R36 (10K): keep its row-16 end, take its row-17 end to row 8 right | DA3, right side |
| 4 | Add a **1N4148** from row 17 right to row 16 right, band on row 16 | adjacent strips, underside is easiest |
| 5 | R32: 4K7 → **100K** | MANUAL wiper → row 16 right |
| 6 | Add **10K** from the MANUAL wiper to ground | deck pads B to A, or the board |
| 7 | R38: 4K7 → **100K** | ATTEN wiper → row 16 right |
| 8 | Channel 1 only: **10K** from row 8 right to ground (first built with 2K, which was too much: see below) | sets the ×2 for David's vactrols |

Unchanged: R34, R29, R37, R6, the DEPTH wiring, the status LED and everything else.

What each does:

- **2 and 3 put the LEDs in the op-amp's feedback path.** LED current now equals the
  current into the summing node, from zero, with no threshold. Row 8 right stops being
  ground and becomes the feedback node.
- **The 3v9 is the references' knee.** Below it the drive is proportional. A strike big
  enough to pull the node past 3.9 V (gates of about 6 V and up) saturates the op-amp and
  hits the LEDs with about 6 mA, as now.
- **4 keeps the loop closed when the input goes negative** (negative CV, or the op-amp's
  own offset), so the output rests near +0.6 V and the LEDs see no reverse voltage. That
  was VD5's only real job.
- **5 and 6 scale MANUAL to 0–77 µA into the summing node.** The 10K load flattens the
  middle of the pot's law; it does nothing for the bottom few percent, where the slope is
  the bare pot's. How the gate then spreads over the knob is set by change 8.
- **7 makes ATTEN close to linear** and lifts the CV input's impedance from about 5K to
  over 30K. 5 V at full ATTEN gives 50 µA.
- **8** multiplies channel 1's LED current by 1 + 10K/R. With 10K that is ×2.
- **DEPTH stays in series, so it becomes a ceiling:** it caps how far CV and strikes can
  open the gate. Its taper still crowds the top of the knob, as in step 3 further down.

### Channel 1 as built and heard (David, 2026-12-06)

Row 16 right has no free hole, so the 1N4148 stands in the row 17 hole the old feedback
10K left and is soldered to a leg on row 16.

With MANUAL near 9 o'clock and DEPTH at full: DA3 pin 2 = 0 V, pin 1 = −3.42 V, row 8
right = −0.06 V. So the loop is closed and 6 µA is coming in from MANUAL, as designed.

**The first value for change 8 was wrong.** With 2K (×6) the whole gate opened in the
first tenth of the knob, narrower than the original fault. David's vactrol goes from shut
to nearly open between about 5 µA and 50 µA, and ×6 put that span below 10% of the
travel. The earlier forecast quoted only the −3 dB frequency, which hid it. The better
measure is the level of a 1 kHz tone against the gate fully open (0 dB open, −20 dB a
tenth, −40 dB silent), modelled from the four measured points:

| MANUAL | 2K (×6) | 10K (×2) | none (×1) |
|---|---|---|---|
| 5% | −11 dB | −30 dB | −48 dB |
| 10% | −6 dB | −22 dB | −37 dB |
| 20% | −3 dB | −16 dB | −28 dB |
| 50% | −1 dB | −8 dB | −17 dB |
| 75% | 0 dB | −3 dB | −10 dB |
| 100% | 0 dB | 0 dB | −1 dB |
| −3 dB point at 100% | 7.5 kHz | 4 kHz | 2 kHz |

Below 10 µA the vactrol was not measured, so the low rows of the last two columns are
extrapolated. **With 10K fitted: "sounds fine" (David).**

Side effects, both from the new topology:

- **The status LED** now glows as soon as any LED current flows, because the op-amp
  output sits near −3.4 V (two LED drops) from the first microamp. It is no longer a
  level indicator at the low end.
- **DEPTH** is a ceiling in series with the LEDs. It only matters to strikes, and has to
  be nearly at full before much comes through. Its wiring and taper are unchanged.

### Channel 2: the plan given 2026-12-12, not yet built

The same circuit as channel 1, reached without desoldering: three cuts on the top side, the
new parts soldered flat on the underside, where the strips are bare and the row numbers are
printed. Positions were read from the photos of 2026-12-04 and each carries a meter check.
Pictures `chB_1` to `chB_7` are in `~/Desktop/DLPG/` (not in this repo).

| # | Side | What | Where | Check, power off |
|---|---|---|---|---|
| 1 | top | Pull the 6v8 zener VD6 | its two-pin socket, left of the left vactrol socket | |
| 2 | top | Snip the feedback 10K's bare loop and bend the ends apart; the resistor stays, out of circuit | standing beside DA3; the loop comes down into row 16 left | 10K between DA3 pins 6 and 7 before, gone after |
| 3 | top | Cut the short grey ground wire | from the round rail pad level with row 23 into the far end of row 24 right, under the tilted 1K | row 24 right reads 0 Ω to ground before, not after |
| 4 | under | 1N4148 across two strips, band on row 15 | rows 16 and 15, right of the numbers | diode test: about 0.6 V with red on row 16 |
| 5 | under | New 10K, leads sleeved | row 15 (right of the numbers) to row 24 (left of the numbers), down the centre | about 10K between the two rows |
| 6 | under | 3v9 zener, band on the rail | far end of row 24 (left of the numbers) to a round rail pad a row up or down; the square pad level with row 24 is −12 V | diode test: about 0.7 V with red on row 24, black on ground |
| 7 | under | 330K spliced into each of two orange wires | the wire that starts on the left-edge pad level with row 15 (MANUAL: that pad reads 0 Ω to row 15) and the one level with row 13 (CV: that pad reads about 4.7K to row 15) | |
| 8 | deck | 10K from the MANUAL B wiper to ground | deck back, fifth row, middle column: pad B to pad D | |

The two 4K7s stay in circuit in series with the 330Ks. No resistor for change 8: the
commercial vactrols need far less current.

**Why 330K.** Modelled level of a 1 kHz tone by MANUAL B position, from the commercial
vactrol's four measured points (below 10 µA, so everything under about a third of the knob,
is extrapolated):

| MANUAL | 220K | 330K | 470K | channel 1 as built |
|---|---|---|---|---|
| 5% | −22 dB | −29 dB | −36 dB | −30 dB |
| 20% | −12 dB | −17 dB | −21 dB | −16 dB |
| 50% | −6 dB | −10 dB | −14 dB | −8 dB |
| 100% | 0 dB | −1 dB | −1 dB | 0 dB |
| −3 dB point at 100% | 4.1 kHz | 2.8 kHz | 1.9 kHz | 4 kHz |

330K matches channel 1's spread over the knob and ends a little darker; 220K matches
channel 1's top and opens sooner.

**First power-up, vactrols still out, MANUAL B at minimum:** row 24 right should read near
0 V. About −11 V means the zener is on the −12 V pad: power off.

**Expected afterwards:** a strike flashes the LEDs at about 5 mA where the original driver
gave about 13 mA, so channel 2's long decay (above) will probably shorten.

**Do not power the board with a channel half converted and its vactrols in.** Between
moving the feedback 10K and fitting the 3v9 and the 1N4148, the op-amp has no feedback and
can sit at +11 V, reverse-biasing the LEDs.

---

## Read this before you order anything

**The DEPTH rewire reverses which way the knob opens the gate.**

Today, fully clockwise = most open. After the rewire, fully **counter-clockwise** =
most open. That is not a mistake in the procedure — it is unavoidable. A rheostat's
useful travel and its direction of rotation are set by the same choice of which end is
shorted, so you cannot fix the range by rewiring without also flipping the direction.

That gives two routes:

| Route | Cost | Direction | Use when |
|---|---|---|---|
| **A — rewire** (this doc, step 3) | free, 10 minutes | **reverses** | Proving the diagnosis is right |
| **B — reverse-log pot** | a new 500K **C-taper** pot per channel | unchanged | Making it permanent |

Do **route A first**, even if you intend to end up at route B. It costs nothing, it
takes ten minutes, and it answers the only question that matters: *is the taper
orientation really what is eating the range?* If route A widens the usable travel, the
diagnosis is confirmed and route B buys the same width back with the original knob
direction. If route A does **not** widen it, the theory is wrong, the pot's taper does
not run the way this assumed, and you should put the wiring back rather than order parts.

**Parts to have in hand before starting:**

- **Step 3 (DEPTH): nothing.** Two wires move between holes that already exist, at the
  edge connector. The panel does not come apart.
- **Step 4 (MANUAL):** either 2 × **10K linear** pots (route 1 — fewer parts, but the
  panel comes apart), or 6 × **47K** and 4 × **100K** resistors (route 2 — more parts,
  all on the breadboard, panel untouched). Same result either way.
- **Step 5 (optional):** 2 × **BZX55C9V1** zeners. Already in the BOM as a stocked bench
  alternative, so probably in the zener strip.

---

## 0. Orientation — what you are looking at

The LPG lives on an **n8synth solderable breadboard**. Two independent channels, each a
Buchla 292 audio path whose brightness and level are set by a vactrol that a small op-amp
driver lights. The four pots per channel are **off-board**, on the panel, wired back to
holes on the **control board** — the columns outboard of the power rails, called `ctrlL`
(left) and `ctrlR` (right) in the layout.

Only two of the four controls are touched here: **DEPTH** and **MANUAL**. CV ATTEN and
the Strike jack are not involved.

Open `tools/visualizer/index.html` in a browser and select **Phase 6**. It highlights
exactly the holes named below, which is much faster than reading row numbers off a table.

### Where the relevant control holes are

| Control | Channel | Column | Rows (a / wiper / c) |
|---|---|---|---|
| DEPTH | A | right (`ctrlR`) | 4 / **5** / 6 |
| DEPTH | B | left (`ctrlL`) | 20 / **21** / 22 |
| MANUAL | A | left (`ctrlL`) | 4 / **5** / 6 |
| MANUAL | B | right (`ctrlR`) | 35 / **36** / 37 |

The wiper row is the one in bold. On DEPTH, the wiper hole is also where the 470R
(**R6** channel A, **R12** channel B) lands — that resistor does **not** move in any step
below. If you find yourself unsoldering a 470R, stop; something has gone wrong.

### The panel never has to come apart

Each edge-connector position is a **doublet**: two holes joined to each other and to
nothing else. The **outer** hole carries the deck connection — the run out to the pot via
the control deck — and the **inner** hole is a free tie point on the same node. The pot's
three legs arrive as JPS pads A/B/C at three consecutive positions, and the driver wire
and the link wire land on the inner holes there.

So **DEPTH is rewired entirely at the edge connector.** Nothing is unsoldered at the pot,
the panel does not come off, and the pot is never removed. Two wires move, one position
each. (MANUAL in step 4 is different — changing a pot's *value* does need the pot, unless
you take the board-side alternative given there.)

### Identify which position is the CW end — by measuring

The procedure needs "the CW end" and "the CCW end". Do not infer them from the a/b/c
labels or from which lug looks left: the mapping depends on how the pot was wired to the
deck when it was built, and getting it backwards undoes the whole mod.

Measure at the edge-connector positions, power off:

1. **Lift the link wire first.** While position 4 is shorted to the wiper, a meter across
   them reads 0 Ω at every shaft angle and tells you nothing.
2. Meter between the **wiper position** (DEPTH A: 5, right edge) and each outer position
   (4 and 6) in turn, using the free inner holes.
3. Turn the shaft **fully clockwise**. The position now reading **≈ 0 Ω** to the wiper is
   the **CW end**; the one reading ≈ 500K is the **CCW end**.
4. Write down which is which. On channel A the layout expects CW = position 6 and
   CCW = position 4, but confirm rather than assume.

---

## 1. Safety and setup

1. Power the rack **down**. Unplug the LPG's power cable from the bus board.
2. Wait a few seconds; the decoupling caps are small but there is no reason to rush.
3. Have ready: soldering iron, solder sucker or braid, meter, small screwdriver,
   and something to write the step-2 numbers on.
4. Work one channel at a time, A first. Channel B is a mirror and you will have learned
   the moves by then.

---

## 2. Record the "before" — do not skip this

This is the only way to know afterwards whether the mod helped. It takes five minutes.

1. Power up. Patch an oscillator into **CH A IN** and **CH A OUT** to your monitor.
2. Set **MANUAL A** to minimum. Set **DEPTH A** fully clockwise.
3. Turn DEPTH A slowly from fully CW to fully CCW. Note, as a **fraction of travel**,
   where the sound starts changing and where it stops changing.
   Write it down, e.g. _"DEPTH A: all the action in the first ~10% from CW; rest dead."_
4. Set DEPTH A fully open again. Sweep **MANUAL A** from minimum to maximum and note the
   same thing. Expect the gate to stay shut for most of the travel and open near the top.
5. Repeat 2–4 for channel B.
6. **Ping test:** with MANUAL at minimum, send a gate into **STRIKE A** and listen to the
   decay tail. Record roughly how long it rings. You will compare this at the end —
   the tail should be *unchanged* by everything in this doc.

---

## 3. DEPTH rewire — free, reverses the knob direction

Per channel. Nothing is added or removed; two wires swap which pot lug they land on.

**What is true now:** the driver output feeds the **CW** lug, and the **CCW** lug is
shorted to the wiper with a short link wire.

**What you want:** the driver output feeds the **CCW** lug, and the **CW** lug is shorted
to the wiper.

All of it happens at the edge connector, on the free inner holes. The pot stays where it
is and the panel stays together.

Steps, **channel A — right edge connector, positions 4 / 5 / 6**:

1. Power off.
2. Find the two wires to move:
   - the **link wire**, a short jumper tying position **4** to position **5** (the wiper);
   - the **driver wire**, running from position **6** back to the driver (R6's node).
3. Lift the **link wire** end off position 4.
4. Now confirm CW/CCW by the measurement in section 0. Expected: 6 = CW, 4 = CCW.
5. Lift the **driver wire** off position 6.
6. Land the **link wire** on position **6** (its other end stays on the wiper, 5).
7. Land the **driver wire** on position **4**.
8. Meter check, still powered off: wiper (5) to position 6 should read ≈ 0 Ω at every
   shaft angle — that is the new short. Wiper (5) to position 4 should sweep 0 → 500K as
   you turn the shaft.

Then **channel B — left edge connector, positions 20 / 21 / 22**, exactly the same moves:
link wire from 20 to 22, driver wire from 22 to 20, wiper stays at 21.

Nothing else moves. **R6** (channel A) and **R12** (channel B) stay on the wiper
positions throughout — if you find yourself lifting a 470R, stop and re-read.

**Test now — Phase 6 test 6.2.** Power up and repeat the DEPTH sweep from step 2.

- **Usable travel is much wider, but the knob works backwards** → the diagnosis is
  confirmed. Decide: live with the reversed direction and re-legend the panel, or order
  C-taper pots (route B) and put this wiring back.
- **Usable travel is the same narrow sliver, just at the other end** → the theory was
  wrong for this pot. Undo steps 3–6 and stop here; do not order anything.

---

## 4. MANUAL — two routes to the same result

This one does not change direction, only how much of the travel is alive.

**Why it is dead at the bottom:** the 4K7 summing resistor (**R32** ch A, **R33** ch B)
loads the wiper into the driver's virtual ground. Against a 100K pot that is roughly a
20:1 load at mid-rotation, collapsing the wiper to well under a volt where open-circuit
would be ~5.7V. With the driver's 10K/4K7 gain the output then stays under the ~3.2V the
two vactrol LEDs in series need to conduct until about three-quarters of the way up.

The cure is to make the pot's source impedance small compared with what loads it. You can
do that from either end, and the two are electrically equivalent:

### Route 1 — swap the pots (2 parts, panel comes apart)

Fit **10K linear** pots in place of the 100K. Wiring is unchanged.

1. Power off.
2. At **MANUAL A**, photograph the wiring before unsoldering. Expect: one outer lug to
   GND, the other outer lug to the top feed, the middle (wiper) to the wiper position.
3. Unsolder the three wires, remove the 100K, fit the 10K.
4. Re-solder the three wires to the same lugs. **If the two outer lugs swap, MANUAL runs
   backwards** — GND must return to the same lug it came off.
5. Repeat for **MANUAL B**.

### Route 2 — scale the driver network ×10 (10 parts, no panel work)

Keep the 100K pots and raise every resistor around the driver tenfold. All ten are on the
breadboard, so this is the route that never opens the panel. Because *every* ratio in the
summing network is preserved, CV and Strike scaling are untouched — that is the whole
point of scaling all of them together rather than just R32.

| Designator (A / B) | Role | Was | Becomes |
|---|---|---|---|
| R29 / R30 | VCC → MANUAL top | 4K7 | **47K** |
| R32 / R33 | MANUAL wiper → summing node | 4K7 | **47K** |
| R38 / R39 | CV wiper → summing node | 4K7 | **47K** |
| R34 / R35 | Strike pulse → summing node | 10K | **100K** |
| R36 / R20 | driver feedback | 10K | **100K** |

R37 / R14 (the 10K from the op-amp's +in to ground) can stay as they are — the TL072 is
FET-input, so the bias-current match they provide is irrelevant at these values.

**Do not do half of this.** Raising R32 alone without R36 drops the MANUAL gain; raising
R36 alone multiplies CV and Strike by ten. The table is all-or-nothing, per channel.

### Either way — test now (Phase 6 test 6.3)

Sweep MANUAL and compare against your step-2 note. The gate should now start opening
around a quarter of the travel rather than three-quarters.

---

## 5. Optional — zener swap, if the top still feels compressed

Only if, after steps 3 and 4, both controls still bunch up near maximum.

The zeners **VD5** (channel A) and **VD6** (channel B) cap the vactrol LED current. They
are **socketed**, so this needs no soldering.

1. Power off.
2. With MANUAL and DEPTH both fully open, power up and measure DC from **VC pin 1 to
   GND**. If it sits right at about **−6.8 V**, the clamp is limiting and the swap is
   worth doing. If it sits well short of that, the clamp is not your problem — skip this.
3. Power off. Pull the **6v8** zener from its socket and fit a **9v1** in the same
   orientation (banded end toward GND, exactly as the one you removed).
4. Repeat for the other channel.

This lifts the ceiling from about 7.7 mA to about 12.6 mA.

---

## 6. Final check

1. **Ping both channels** and compare the decay tail against your step-2 note. It should
   be **unchanged** — none of this touches the vactrol itself, so a changed tail means
   something moved that should not have. Recheck your work.
2. Sweep both controls on both channels and confirm A and B behave alike. They will not
   match perfectly; LDR part spread is wide. A gross difference means a wiring error.
3. Write the result — including the "before" and "after" travel fractions — into
   [lpg_netlist.md](lpg_netlist.md) under "Pot re-range", and change rev 0.27 from
   *proposed* to *as-built* in
   [lpg_breadboard_placement.md](lpg_breadboard_placement.md).

## If it all went wrong

Every step is reversible with no parts lost:

- **Step 3:** move the link wire back to the CCW position and the driver wire back to CW
  (channel A: link to 4, driver to 6; channel B: link to 20, driver to 22).
- **Step 4, route 1:** refit the original 100K pots, same three lugs.
  **Route 2:** put the original 4K7 and 10K resistors back per the table.
- **Step 5:** refit the 6v8 zeners.

The as-built wiring before this mod is recorded in the layout history — the rev note in
`tools/visualizer/layouts/lpg.json` describes the original DEPTH orientation in full.
