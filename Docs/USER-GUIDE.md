# LaTete User Guide

LaTete is a vintage classic rock amp head in plug-in form. Eight knurled brass
knobs, a Bright switch, an Activate/Bypass toggle and a glowing pilot lamp sit
on a brushed dark panel inside the photographed cabinet of a famous classic
rock amp head. This guide explains every control, the signal path and a few
starting points for dialling in your own tones.

## Installation

| Platform | Format | Where to put it |
| --- | --- | --- |
| Linux | VST3 | `~/.vst3/LaTete.vst3` or `/usr/local/lib/vst3/LaTete.vst3` |
| Linux (optional) | LV2 | `~/.lv2/LaTete.lv2` |
| macOS | VST3 | `~/Library/Audio/Plug-Ins/VST3/LaTete.vst3` |
| macOS | AU | `~/Library/Audio/Plug-Ins/Components/LaTete.component` |
| Windows | VST3 | `C:\Program Files\Common Files\VST3\LaTete.vst3` |
| All | Standalone | Run the `LaTete` application from the build folder or an install location of your choice |

After copying the plug-in, rescan plug-ins (or restart the host). LaTete
supports mono-to-mono and stereo-to-stereo signal paths at sample rates from
44.1 kHz up to 192 kHz. It uses 4× oversampling internally and reports the
oversampler's latency to the host, so it stays sample-aligned in parallel
chains and the host's delay compensation can compensate for it.

## Interface overview

The front panel follows the classic amp-head layout, left to right:

- **Input jack** – the photographed input socket at the far left of the panel,
  marked `INPUT`.
- **Eight knobs** – **Input Volume**, **Gain**, **Bass**, **Middle**, **Treble**,
  **Contour**, **Master** and **Output Volume**, each with a white legend
  underneath.
- **Bright switch** – chrome toggle marked `BRIGHT`.
- **Activate/Bypass switch** – chrome toggle marked `BYPASS`. Up is Active,
  down is Bypassed.
- **Power lamp** – jewel pilot lamp marked `POWER`. It glows amber while the
  amp is Active and goes dark in Bypass.
- **Title and brand** – the centred `LaTete Amp` title sits above the knobs
  between two fine amber pinstripes, and the oncTom logo is printed
  bottom-right on the concrete backdrop.

The window is resizable. It keeps a 16:9 aspect ratio and scales smoothly from
806 × 453 to 2016 × 1134; the default size is 1344 × 756, which shows the
embedded photograph at its native resolution.

## Controls

All eight knobs read **0 – 10** with a 0.01 step. The switches are two-state.

### Input Volume (0 – 10, default 5.0)

Clean input level trim for DAW gain staging. It is deliberately **neutral**:
it sits outside the valve core, so it only changes level and never alters how
hard the amp is driven or how it sounds. Use it to tame a hot interface or to
leave headroom before an amp sim; use **Gain** when you want more distortion.

| Knob | Level |
| --- | --- |
| 0 | Mute (`-inf dB`) |
| 2.5 | −12 dB |
| 5.0 | Unity (0.0 dB) |
| 7.5 | +6 dB |
| 10 | +12 dB |

The law is piecewise-linear in decibels so the centre detent is exactly 0 dB
and small movements around unity are easy to make. Because the trim works
after the valve core, turning Input Volume down does not clean up an overdriven
amp — it simply makes the already-shaped signal quieter. Turn **Gain** down
for a cleaner voice.

### Gain (0 – 10, default 4.0)

Drive into the first valve stage, from 0 dB at 0 to +30 dB at 10 on a musical
taper (`30 × (x/10)^1.25` dB).

- **0 – 2** – clear, warm and dynamic, with just a hint of valve sheen.
- **3 – 5** – full, round cleans that start to bloom when you dig in; the
  factory default of 4 is a warm, slightly edgy clean.
- **6 – 8** – crunchy classic rock and blues, with singing sustain and clear
  note separation.
- **9 – 10** – thick, saturated classic rock roar. The three-stage valve
  structure and speaker voicing keep it musical; it never turns into fizzy,
  scooped high-gain metal or a hard-clipped fuzz.

### Bass (0 – 10, default 5.0)

Low shelf at **100 Hz**, ±9 dB (`(x − 5) × 1.8` dB). 5 is flat. Raise it for
chunky palm-muted lows and chugging rhythms; lower it for a tight, focused
low end on dark humbucker guitars.

### Middle (0 – 10, default 5.0)

Peaking EQ at **700 Hz**, ±8.5 dB (`(x − 5) × 1.7` dB). 5 is flat. This is the
main midrange voice: push it for vocal, honking blues leads and cut through a
dense mix; pull it back for a more scooped modern-rock tone.

### Treble (0 – 10, default 5.0)

High shelf at **3.2 kHz**, −7.3 dB to +8.7 dB (`(x − 5) × 1.6 + 0.7` dB). The
centre position includes a gentle +0.7 dB lift so the default voice stays open
rather than dull. Turn it down to tame a bright single-coil bridge pickup or a
fizzy IR; turn it up for bite and cut.

### Contour (0 – 10, default 2.5)

A broad, musical mid scoop centred at **600 Hz** (up to −8 dB), balanced by a
little low-end reinforcement (+1.5 dB at 110 Hz) and a touch of top-end
compensation (+1.2 dB at 3.5 kHz) at full travel. 0 is completely flat, and the
factory default of 2.5 adds just a light −2 dB dip around 600 Hz. Turn it up
for a deeper, more aggressive scooped tone, or back to 0 when you want the
Middle knob to do all the talking.

### Master (0 – 10, default 5.0)

Drives the output valve stage after the tone stack, and then attenuates the
amp for level matching. Lower settings are simply quieter; higher settings push
the output stage into power-amp-style compression and extra sustain.

| Knob | Behaviour |
| --- | --- |
| 0 | Mute |
| 2.5 | −30 dB, very quiet output stage |
| 5.0 | 0 dB, the output stage runs at its sweet spot |
| 7.5 | +4.5 dB, noticeably compressed and thicker |
| 10 | +9 dB, maximum output-stage drive and sustain |

Because the Master sits after Gain and the tone stack, you can use it to keep
the overall level constant while changing how much the output stage cooks.
Push it together with Gain for singing lead sustain; the safety stage at the
output keeps extreme settings polite.

### Output Volume (0 – 10, default 5.0)

Clean output level trim with the same law as Input Volume: mute at 0, unity at
5, up to +12 dB at 10. Like Input Volume it sits outside the valve core, so it
only changes level and never colours the sound. It is applied just before the
final safety stage, which means a large Output Volume boost is transparent
until the last stage approaches full scale.

### Bright switch (Off / On, default Off)

Adds a fixed **+4 dB high shelf at 2.4 kHz** ahead of the first valve stage,
like the bright capacitor on a classic amp input. **Up is On**, down is Off.
It is not just a top-end EQ after the distortion: because it sits ahead of the
valves, it also adds a little extra bite and harmonic sparkle when the amp is
driven. Best on cleans with single coils or darker humbuckers, and for cutting
classic-rock crunch.

### Activate/Bypass switch (default Active)

**Up is Active** (the Power lamp glows amber); **down is Bypassed**. Switching
crossfades over 8 ms between the amp and a latency-aligned copy of the dry
input, so there are no clicks or pops and A/B comparisons stay phase-coherent.
In Bypass the dry signal passes untouched at unity, ignoring the volume trims
and the limiter.

LaTete exposes this switch as its host bypass parameter, so generic host bypass
buttons and automation lanes move the same toggle.

### Power lamp

The jewel lamp glows warm amber with a soft spill onto the panel while the amp
is Active and goes dark when it is Bypassed.

## Interaction

- **Rotate a knob:** drag up or down, or use the mouse wheel. Dragging the full
  range takes 240 px of vertical travel, so the controls feel precise.
- **Reset to default:** double-click a knob.
- **Tooltips:** hover any knob or switch to see its name and current value
  (for example `Input Volume: +6.0 dB` or `Bypass: Active`).
- **Text entry:** in hosts that expose parameter text entry, Input Volume and
  Output Volume also accept strings such as `+6 dB`, `0 dB` or `-inf dB`.
- **Host automation:** all ten parameters are automatable. Values are smoothed
  internally, so automation steps and preset changes do not click.

## Sound design starting points

| Sound | Input Vol | Gain | Bass | Middle | Treble | Contour | Master | Output Vol | Bright |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Warm clean | 5.0 | 2.0 | 5.5 | 5.0 | 5.0 | 2.0 | 5.0 | 5.0 | Off |
| Glassy clean | 5.0 | 2.5 | 4.5 | 5.0 | 6.5 | 1.5 | 5.0 | 5.0 | On |
| Blues edge | 5.0 | 5.5 | 5.5 | 5.5 | 5.5 | 2.5 | 5.0 | 5.0 | Off |
| Classic rock crunch | 5.0 | 7.5 | 6.0 | 5.0 | 6.0 | 4.0 | 5.5 | 5.0 | On |
| Lead sustain | 5.0 | 8.5 | 5.5 | 6.0 | 6.0 | 3.0 | 7.0 | 4.5 | Off |
| Beefy rhythm | 5.0 | 8.0 | 6.5 | 4.5 | 5.5 | 5.0 | 5.5 | 5.0 | Off |

*Note: the **Classic rock crunch** row is the setting used for
`Docs/screenshot-hot.png`. With very high Gain and hot pickups, lower Output
Volume if you want more headroom; the safety stage will keep the output bounded
regardless.*

## How it works

```
input ──► 4x upsample ──► Bright shelf (2.4 kHz)
                              │
                              ▼
                         first valve stage ◄── Gain (0 .. +30 dB)
                              │
                         coupling high-pass
                              │
              Bass (100 Hz) ─┴─ Middle (700 Hz) ─ Treble (3.2 kHz)
              Contour (110 Hz / 600 Hz / 3.5 kHz)
                              │
                         driver valve ──► coupling high-pass
                              │
                         output valve stage ◄── Master (mute .. +9 dB)
                              │
              4x12 speaker & transformer voicing:
              68 Hz HP, 112 Hz resonance, 340 Hz dip,
              2.1 kHz presence, 5 kHz + 6.8 kHz LP
                              │
                       4x downsample
                              │
               DC blocker ─► × Input Volume × Output Volume
                              │
               safety waveshaper (transparent below 0.86, ceiling 0.97)
                              │
              click-free crossfade ◄──► latency-aligned dry input (Bypass)
                              │
                            output
```

The valve stages use an asymmetric soft `tanh` transfer curve with a small DC
operating-point bias and unity small-signal gain. That produces mostly
even-order harmonics at low drive and grows smoothly into rounded, symmetric
compression as the stage is pushed, never a hard clip. A 32-sample control
interval and 25 ms smoothers keep knob changes glitch-free while the audio path
itself stays allocation-free.

## Compatibility notes

- **Latency:** the 4× oversampler uses linear-phase-style polyphase IIR
  half-band filters with integer latency. LaTete reports the exact value
  through `getLatencySamples()`, and the dry bypass path is delayed by the same
  amount so bypass is sample-aligned with the processed signal.
- **Channels:** mono and stereo buses are supported (input and output layouts
  must match). The left and right channels are processed independently with
  identical settings, so stereo imaging is preserved and there is no crosstalk.
- **Sample rates:** 44.1 kHz, 48 kHz, 88.2 kHz, 96 kHz and 192 kHz are covered
  by the test suite; the amp core runs at four times the host rate.
- **No MIDI:** LaTete is a pure audio effect; it neither accepts nor produces
  MIDI.
- **State:** all ten parameters, including Bright and Bypass, are saved with
  the project through JUCE's XML state format.
- **Denormals:** disabled on the audio thread, so long decays and silent
  passages do not cause CPU spikes.
- **Safety:** the final waveshaper approaches a 0.97 ceiling asymptotically.
  Even with every knob at 10, Bright on and an input touching full scale, the
  output stays finite, free of runaway DC and below full scale.

## Troubleshooting

**The amp sounds thin or quiet at low Gain.**  
Gain 0 – 2 is intentionally clean and dynamic. Raise Gain into the 4 – 7 range,
raise Master for more output-stage thickness, or trim Output Volume up. Check
that Input Volume is not below 5.

**Turning Input Volume down does not clean up the distortion.**  
That is by design: Input Volume is a post-core level trim, not a drive control.
Lower Gain (and Master) to reduce distortion and use Input Volume only for
level.

**There is no sound when I click the Bypass switch.**  
Check that the Bypass switch points **up** for Active. In Bypass the Power lamp
is dark and the input passes straight to the output, so if you hear silence in
Bypass the audio is not reaching the plug-in at all.

**A DAW does not list the plug-in.**  
Make sure the plug-in matches your host architecture (64-bit on desktop), that
you copied the whole `LaTete.vst3` bundle rather than a single file, and rescan.
On macOS you may need to approve the plug-in in Privacy & Security the first
time it is loaded.

**The interface looks soft at very large sizes.**  
The panel photograph is embedded at its native 1344 × 756 resolution and scaled
smoothly with a high-quality resampler. At sizes above roughly 1800 px wide the
photo softens slightly while the vector-drawn knobs, switches, legends and
logo stay crisp.
