"""Rev A's U1002 footprint fix: SMDIP-6_W7.62mm -> SMDIP-6_W9.53mm, the pads JLCPCB's H11L1SR2M
(C20082) needs (journal, "JLC's check (17 Oct)"; Rev B has had them since 2026-10-26).

    <KiCad python> tools/analogue_board/diag/reva_u1002_fix.py <board.kicad_pcb> [out.kicad_pcb]

Run with KiCad's own Python (it needs pcbnew), on the routed board
(teensy_core_midi/routed_trial/..._routed.kicad_pcb) and, for the record, on the unrouted one.
The wider pads sit 0.955 mm further out on each side, so on the routed board:

- the GND via at (52.707, 124.46), C1002's, would sit inside pin 6 (+3V3D): it moves to
  (53.75, 124.46), clear of the pad, with its B.Cu track lengthened;
- the GND via at (52.717, 127.0) would be a via in pin 5's pad: it moves to (53.75, 127.0);
- the GND via at (42.3, 123.268), C713's, would be 0.08 mm from pin 1: it moves to
  (42.05, 123.15), clear of pin 1, the In2.Cu D1002-K track and the In3.Cu GATE_OE_N track;
- MI_T left pin 2 on a diagonal that would now pass 0.07 mm from pin 1: it leaves to the left,
  runs up at x 41.45 and rejoins its old line at (41.606, 123.244);
- FID903's courtyard would overlap U1002's: it moves from (54.0, 131.6) to (54.7, 131.5), the one
  clear spot within 4 mm (courtyards, 1 mm of mask round its copper, the 0.5 mm edge rule).

Pin 4's and pin 6's tracks end inside the wider pads and stand. The zones are refilled. DRC on
the result is the check: no errors, no unconnected items, no warnings beyond the as-built board's.
"""
import math
import sys

import pcbnew

LIB = "/Applications/KiCad/KiCad.app/Contents/SharedSupport/footprints/Package_DIP.pretty"
mm, MM = pcbnew.ToMM, pcbnew.FromMM


def at(p, x, y, tol=0.005):
    return abs(mm(p.x) - x) < tol and abs(mm(p.y) - y) < tol


def V(x, y):
    return pcbnew.VECTOR2I(MM(x), MM(y))


def swap_footprint(b):
    old = b.FindFootprintByReference("U1002")
    assert old.GetFPID().GetLibItemName() == "SMDIP-6_W7.62mm", old.GetFPID().GetLibItemName()
    new = pcbnew.FootprintLoad(LIB, "SMDIP-6_W9.53mm")
    new.SetFPID(pcbnew.LIB_ID("Package_DIP", "SMDIP-6_W9.53mm"))
    b.Add(new)
    new.SetPosition(old.GetPosition())
    new.SetOrientation(old.GetOrientation())
    new.SetReference(old.GetReference())
    new.SetValue(old.GetValue())
    new.SetPath(old.GetPath())
    new.SetAttributes(old.GetAttributes())
    for f in old.GetFields():
        if f.GetName() in ("Reference", "Value", "Footprint"):
            continue
        new.SetField(f.GetName(), f.GetText())
    nets = {p.GetNumber(): p.GetNet() for p in old.Pads()}
    for p in new.Pads():
        p.SetNet(nets[p.GetNumber()])
    b.Remove(old)
    return new


# KiCad 9's Python can't list the tracks again once anything has been added or removed, so the
# list is read once, every change is made through it, and the removals come last.
def move_via(tracks, net, x0, y0, x1, y1):
    n = 0
    for t in tracks:
        if t.GetNetname() != net:
            continue
        if t.GetClass() == "PCB_VIA" and at(t.GetPosition(), x0, y0):
            t.SetPosition(V(x1, y1)); n += 1
        elif t.GetClass() == "PCB_TRACK":
            if at(t.GetStart(), x0, y0):
                t.SetStart(V(x1, y1)); n += 1
            if at(t.GetEnd(), x0, y0):
                t.SetEnd(V(x1, y1)); n += 1
    assert n, (net, x0, y0)
    return n


def track(b, net, layer, w, pts):
    netinfo = b.FindNet(net)
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        t = pcbnew.PCB_TRACK(b)
        t.SetStart(V(ax, ay)); t.SetEnd(V(bx, by))
        t.SetWidth(MM(w)); t.SetLayer(layer); t.SetNet(netinfo)
        b.Add(t)


def fix_routes(b):
    tracks = list(b.GetTracks())
    drop = []
    # C1002's GND via out of pin 6, and the via out of pin 5 (its old stub dropped, a new one drawn)
    move_via(tracks, "GND", 52.707, 124.46, 53.75, 124.46)
    drop += [t for t in tracks if t.GetClass() == "PCB_TRACK" and t.GetNetname() == "GND" and t.GetLayer() == pcbnew.F_Cu
             and at(t.GetStart(), 51.31, 127.0) and at(t.GetEnd(), 52.717, 127.0)]
    move_via(tracks, "GND", 52.717, 127.0, 53.75, 127.0)
    # C713's GND via, clear of pin 1
    move_via(tracks, "GND", 42.3, 123.268, 42.05, 123.15)
    # MI_T round pin 1
    diag = [t for t in tracks if t.GetClass() == "PCB_TRACK" and t.GetNetname() == "/TRS MIDI/MI_T"
            and at(t.GetStart(), 43.69, 127.0) and at(t.GetEnd(), 41.606, 124.916)]
    assert diag, "MI_T's diagonal not found"
    drop += diag
    for t in tracks:
        if t.GetClass() == "PCB_TRACK" and t.GetNetname() == "/TRS MIDI/MI_T" \
                and at(t.GetStart(), 41.606, 124.916) and at(t.GetEnd(), 41.606, 120.161):
            t.SetStart(V(41.606, 123.244))
    for t in drop:
        b.Remove(t)
    track(b, "GND", pcbnew.F_Cu, 0.3, [(52.265, 127.0), (53.75, 127.0)])
    track(b, "/TRS MIDI/MI_T", pcbnew.F_Cu, 0.127, [(42.735, 127.0), (41.45, 127.0), (41.45, 123.4), (41.606, 123.244)])


def main():
    src = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else src
    b = pcbnew.LoadBoard(src)
    routed = len(b.GetTracks()) > 0
    if routed:  # the tracks first, while they can still be listed (see move_via)
        fix_routes(b)
    swap_footprint(b)
    fid = b.FindFootprintByReference("FID903")  # the finished board's; the unrouted one has none
    if isinstance(fid, pcbnew.FOOTPRINT):
        fid.SetPosition(V(54.7, 131.5))
    if routed:
        pcbnew.ZONE_FILLER(b).Fill(b.Zones())
    b.Save(out)
    print("saved", out)


if __name__ == "__main__":
    main()
