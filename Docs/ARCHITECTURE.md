# LaTete Architecture

This document describes how LaTete is put together: parameters, DSP, GUI,
asset pipeline, build targets and tests.

## High-level structure

```
LaTeteAudioProcessor              juce::AudioProcessor
 ├─ juce::AudioProcessorValueTreeState (26 parameters)
 ├─ dsp::AmpEngine                 4x oversampled valve amp core + pre-amp pedalboard, trims, limiter, bypass
 │    └─ dsp::Pedalboard            compressor, tube drive, phaser, delay + reverb
 └─ LaTeteAudioProcessorEditor     juce::AudioProcessorEditor
      ├─ ui::MainPanel             1344 × 756 design canvas, scaled as one piece
      │    ├─ ui::Knob × 8         rotary sliders with APVTS attachments
      │    ├─ ui::ToggleSwitch × 2 Bright and Activate/Bypass toggles
      │    ├─ ui::Lamp             jewel pilot lamp driven by the Bypass parameter
      │    ├─ ui::PedalboardButton dark-glass dock overlay toggle
      │    ├─ ui::PedalboardPanel  hidden-by-default overlay over the grille
      │    │    ├─ ui::Knob × 12   3 live knobs per pedal, draw-scaled to 54 px
      │    │    └─ ui::PedalFootswitch × 4  chrome stomp switches + painted LEDs
      │    ├─ embedded skin photos with title, legends and logo painted on top
      │    └─ TooltipWindow        owned by the editor
      └─ aspect-locked 16:9 scaling transform
```

The processor and editor communicate only through the APVTS, and the audio
thread takes no locks and performs no allocations.

## Source map

| File | Responsibility |
| --- | --- |
| `Source/Version.h` | Product name, company and version constants |
| `Source/Parameters.h/.cpp` | Parameter IDs, defaults, physical conversions, display formatting, `createParameterLayout()`, `PedalboardParameters` raw-pointer mapping |
| `Source/dsp/Biquad.h` | Stereo RBJ cookbook biquad (double-precision coefficients and state) |
| `Source/dsp/Pedalboard.h/.cpp` | Four series pedals: Compressor, Tube Drive, four-stage phaser, Delay + Reverb |
| `Source/dsp/AmpEngine.h/.cpp` | Complete amp DSP: pre-amp pedalboard, oversampling, valve stages, tone stack, cabinet voicing, trims, limiter and dry bypass |
| `Source/PluginProcessor.h/.cpp` | JUCE processor, bus layout, APVTS, host bypass and state |
| `Source/PluginEditor.h/.cpp` | Aspect-locked, scaling 16:9 editor shell |
| `Source/ui/Theme.h/.cpp` | Layout constants, palette, embedded typefaces, amp/pedalboard skin and logo images, label drawing |
| `Source/ui/Knob.h/.cpp` | Spun-brass `Knob` rotary control (supports a draw scale for the pedal overlay) |
| `Source/ui/ToggleSwitch.h/.cpp` | Chrome baton toggle switch |
| `Source/ui/Lamp.h/.cpp` | Jewel pilot lamp |
| `Source/ui/PedalboardButton.h/.cpp` | Dark-glass dock toggle for the pedalboard overlay |
| `Source/ui/PedalboardPanel.h/.cpp` | Overlay board: cleaned photo, 12 attached knobs, 4 footswitches, painted LEDs/legends |
| `Source/ui/MainPanel.h/.cpp` | Skin painting, title, legends, brand mark, control layout, overlay placement and APVTS attachments |
| `Tools/PreviewRender.cpp` | Off-screen editor renderer for documentation and CI |
| `Tools/prepare-skin.py` | Optional, reproducible amp skin-cleaning script (Python stdlib + ffmpeg) |
| `Tools/prepare-pedalboard-skin.py` | Optional, reproducible pedalboard skin-cleaning script (Python stdlib + ffmpeg) |
| `Tests/SmokeTests.cpp` | Dependency-free C++ smoke test suite |

## Parameters

All parameters live in `Source/Parameters.h/.cpp`. IDs are stable strings:

| ID | Host name | Type | Range | Default | Display |
| --- | --- | --- | --- | --- | --- |
| `inputVolume` | Input Volume | float, linear | 0 – 10, step 0.01 | 5.0 | `0.0 dB`, `+6.0 dB`, `-12.0 dB`, `-inf dB` |
| `gain` | Gain | float, linear | 0 – 10, step 0.01 | 4.0 | `0.0` – `10.0` |
| `bass` | Bass | float, linear | 0 – 10, step 0.01 | 5.0 | `0.0` – `10.0` |
| `middle` | Middle | float, linear | 0 – 10, step 0.01 | 5.0 | `0.0` – `10.0` |
| `treble` | Treble | float, linear | 0 – 10, step 0.01 | 5.0 | `0.0` – `10.0` |
| `contour` | Contour | float, linear | 0 – 10, step 0.01 | 2.5 | `0.0` – `10.0` |
| `master` | Master | float, linear | 0 – 10, step 0.01 | 5.0 | `0.0` – `10.0` |
| `outputVolume` | Output Volume | float, linear | 0 – 10, step 0.01 | 5.0 | same as Input Volume |
| `bright` | Bright Boost | bool | Off (false) / On (true) | false | `Off` / `On` |
| `bypass` | Bypass | bool | Active (false) / Bypassed (true) | false | `Active` / `Bypassed` |
| `compEnabled` | Compressor | bool | Off (false) / On (true) | false | `Off` / `On` |
| `compLevel` | Comp Level | float, linear | 0 – 10, step 0.01 | 5.0 | trim dB like Input Volume |
| `compSens` | Comp Sens | float, linear | 0 – 10, step 0.01 | 5.0 | threshold dB, e.g. `-27.0 dB` |
| `compAttack` | Comp Attack | float, linear | 0 – 10, step 0.01 | 5.0 | time, e.g. `2.83 ms` |
| `driveEnabled` | Drive | bool | Off (false) / On (true) | false | `Off` / `On` |
| `driveGain` | Drive Gain | float, linear | 0 – 10, step 0.01 | 5.0 | `x5.62` |
| `driveTone` | Drive Tone | float, linear | 0 – 10, step 0.01 | 5.0 | `1.90 kHz` |
| `driveLevel` | Drive Level | float, linear | 0 – 10, step 0.01 | 5.0 | trim dB like Input Volume |
| `modEnabled` | Modulation | bool | Off (false) / On (true) | false | `Off` / `On` |
| `modRate` | Mod Rate | float, linear | 0 – 10, step 0.01 | 5.0 | `0.55 Hz` |
| `modDepth` | Mod Depth | float, linear | 0 – 10, step 0.01 | 5.0 | `50%` |
| `modMix` | Mod Mix | float, linear | 0 – 10, step 0.01 | 5.0 | `50%` |
| `delayEnabled` | Delay + Reverb | bool | Off (false) / On (true) | false | `Off` / `On` |
| `delayTime` | Delay Time | float, linear | 0 – 10, step 0.01 | 5.0 | `127 ms` |
| `delayReverb` | Reverb Decay | float, linear | 0 – 10, step 0.01 | 5.0 | `894 ms` / `1.26 s` |
| `delayMix` | Delay Mix | float, linear | 0 – 10, step 0.01 | 5.0 | `50%` |

The parameter order in the layout follows the front panel, left to right:
Input Volume, Gain, Bass, Middle, Treble, Contour, Master, Output Volume,
Bright, Bypass. The 16 pedalboard parameters are appended after them in signal
order (Compressor, Tube Drive, Modulation, Delay + Reverb), each switch first
followed by its three knobs. All 26 are stored through JUCE's APVTS.

### Physical conversions

| Knob | Formula | Notes |
| --- | --- | --- |
| Input / Output Volume | `0` → 0; otherwise linear in dB: `-24 + 48·(x/10)` for `x ≤ 5`, `24·(x/10) − 12` for `x > 5` | Mute at 0, −24…0 dB below centre, 0…+12 dB above; exactly unity at 5.0 |
| Gain | `driveDb = 30 · (x/10)^1.25` | 0 – 30 dB, musical taper |
| Bass | `(x − 5) · 1.8` dB | Low shelf at 100 Hz, ±9 dB |
| Middle | `(x − 5) · 1.7` dB | Peak at 700 Hz, ±8.5 dB |
| Treble | `(x − 5) · 1.6 + 0.7` dB | High shelf at 3.2 kHz, −7.3 … +8.7 dB |
| Contour | `amount = x/10` | 0 = flat, 1 = full scoop |
| Master | `0` → 0; otherwise `-60 + 120·(x/10)` dB for `x ≤ 5`, `9·(2·x/10 − 1)` dB for `x > 5` | Mute at 0, −60…0 dB below centre, 0…+9 dB above |
| Comp Sens | `-6 − 42·(x/10)` dB | −6 dB at 0, −27 dB at 5, −48 dB at 10 |
| Comp Attack | `0.2 · 200^(x/10)` ms | 0.2 ms at 0, 2.83 ms at 5, 40 ms at 10 |
| Drive Gain | `10^(1.5·x/10)` linear | ×1 at 0, ×5.62 at 5, ×31.6 at 10 |
| Drive Tone | `600 · 10^(x/10)` Hz | 600 Hz at 0, 1.90 kHz at 5, 6 kHz at 10 |
| Mod Rate | `0.05 · 120^(x/10)` Hz | 0.05 Hz at 0, 0.55 Hz at 5, 6 Hz at 10 |
| Mod Depth / Mix, Delay Mix | `x/10` | 0 – 1 |
| Delay Time | `0.02 · 40^(x/10)` s | 20 ms at 0, 127 ms at 5, 800 ms at 10 |
| Reverb Decay | `0.2 · 20^(x/10)` s | 0.2 s at 0, 0.894 s at 5, 4 s at 10 |
| Comp Level / Drive Level | same clean trim law as Input / Output | `trimToGain()`, 0 dB at 5.0 |

`PedalboardParameters::RawPointers::cache()` grabs the 16 `std::atomic<float>*`
parameter pointers once, and `PedalboardParameters::toParams()` converts the
plain parameter values into a `dsp::Pedalboard::Params` snapshot on the audio
thread without allocation.

The trim parameters also accept text entry in dB (`+6.0 dB`, `-12 dB`,
`-inf dB`), converting back to the knob value.

### Host bypass

`LaTeteAudioProcessor::getBypassParameter()` returns the `bypass` parameter
itself. A host bypass command therefore moves the panel toggle and goes
through the same 8 ms click-free crossfade as a click on the chrome switch.

## DSP engine (`dsp::AmpEngine`)

### Signal flow

```
host input ──► dsp::Pedalboard (host rate, at amp input)
               Compressor → Tube Drive → Modulation → Delay + Reverb
                                   │
                                   ▼
              4x oversample ──► brightShelf (2.4 kHz, +4 dB × bright)
                                   │
                                   ▼
                              valveStage(x · drive · 0.38, bias 0.16)    [Gain]
                                   │
                              stage1Coupling HP 28 Hz
                                   │
                              bassShelf → midPeak → trebleShelf
                              contourLowShelf → contourPeak → contourHighShelf
                                   │
                              valveStage(x · 1.25, bias 0.09)
                                   │
                              stage2Coupling HP 22 Hz
                                   │
                              valveStage(x · master · 1.15, bias 0.07)   [Master]
                                   │
                              cabHighPass → cabLowResonance → cabLowMidDip
                              cabPresence → cabLowPassA → cabLowPassB
                                   │
                             4x downsample
                                   │
                              outputDcBlocker HP 18 Hz
                                   │
                              × inputTrim × outputTrim
                                   │
                              safetyLimit (soft ceiling at 0.97)
                                   │
                              crossfade with latency-aligned dry input  [Bypass]
                                   │
                                 output
```

The pedalboard is deliberately placed at the amp input ahead of the valve core,
and its output is not scaled by Input or Output Volume. Keeping the two volume
trims after the valve core means they stay tone- and drive-neutral for DAW gain
staging whether or not any pedal is engaged; the pedals have their own level
trims and drive controls. With all four pedals bypassed the pedalboard is an
exact wire, so the original amp sound is unchanged.

### Valve stage

Each valve stage uses the asymmetric soft transfer curve

```
valveStage(x, bias) = (tanh(x + bias) − tanh(bias)) / (1 − tanh²(bias))
```

The bias sets the quiescent operating point (mostly even-order harmonics at
low drive), while the normalisation makes the small-signal gain around zero
exactly unity so clean settings stay clear. The curve compresses both peaks
smoothly and never hard-clips.

### Preparation

`prepare (sampleRate, maximumBlockSize, numChannels)` clamps the base sample
rate to at least 8 kHz, the channel count to 1 – 2 and the block size to at
least 1. It creates a `juce::dsp::Oversampling<float>` with:

- factor `2^oversamplingLog2 = 4` (`oversamplingLog2 = 2`),
- `filterHalfBandPolyphaseIIR` filters,
- maximum quality enabled,
- integer latency enabled.

The oversampler is initialised for `maximumBlockSize`, and its latency is
rounded to an integer and stored in `latencySamples`. A per-channel dry delay
line of `latencySamples` floats and a `dryScratch` buffer of
`numChannels × maximumBlockSize` are allocated so that all processing after
`prepare()` is allocation-free.

Fixed filters (all referenced to the 4× oversampled rate unless noted):

| Filter | Type | Frequency | Parameter |
| --- | --- | --- | --- |
| `stage1Coupling` | high-pass | 28 Hz | Q 0.7071 |
| `stage2Coupling` | high-pass | 22 Hz | Q 0.7071 |
| `cabHighPass` | high-pass | 68 Hz | Q 0.75 |
| `cabLowResonance` | peaking | 112 Hz | +1.8 dB, Q 1.5 |
| `cabLowMidDip` | peaking | 340 Hz | −1.2 dB, Q 1.0 |
| `cabPresence` | peaking | 2.1 kHz | +1.5 dB, Q 0.75 |
| `cabLowPassA` | low-pass | 5 kHz | Q 0.65 |
| `cabLowPassB` | low-pass | 6.8 kHz | Q 0.55 |
| `outputDcBlocker` | high-pass | 18 Hz (host rate) | Q 0.7071 |

`prepare()` also allocates the pedalboard delay/reverb lines through
`pedalboard.prepare (baseSampleRate, maxBlockSize, numChannels)`; the effect
runs entirely at the host rate with zero added latency.

`reset()` clears the oversampler, the pedalboard (all filters, envelopes, delay
lines and reverb buffers), all biquad states, the dry delay lines and the
control counter, and arms the next `setParameters()` call to snap every smoother
to its target so no stale ramp replays.

### Parameters and smoothing

`setParameters()` updates the smoother targets from an `AmpParams` snapshot.
The first call after `prepare()` / `reset()` snaps all smoothers and forces an
immediate coefficient update.

| Smoother | Rate | Time |
| --- | --- | --- |
| `inputTrimSm`, `outputTrimSm` | host rate | 20 ms |
| `bypassMixSm` | host rate | 8 ms |
| `driveSm`, `bassSm`, `middleSm`, `trebleSm`, `contourSm`, `masterSm`, `brightSm` | 4× rate | 25 ms |

Amp-core smoothers are advanced once per oversampled frame. Filter
coefficients are recalculated from the smoothed values every 32 oversampled
samples (`controlInterval`) to keep the filter-modulation cost low while
remaining smooth.

### Processing

`process (buffer)` splits the incoming buffer into chunks of at most the
prepared block size and calls `processBaseChunk()` for each. Per chunk, per
channel:

1. Copy the dry input into `dryScratch`.
2. Run the four-pedal `pedalboard.process()` in place at the host rate.
3. Upsample the chunk with `processSamplesUp()`.
4. Run `processOversampledChunk()`: for every oversampled frame, advance the
   core smoothers, refresh coefficients when the control counter expires, then
   process the Bright shelf, first valve stage, coupling high-pass, tone stack,
   Contour filters, driver valve, second coupling high-pass, output valve
   stage, Master and cabinet voicing filters.
5. Downsample in place with `processSamplesDown()`.
6. At host rate, for every sample and channel: read the latency-aligned dry
   sample from the delay line (and write the new dry sample into it), run the
   wet signal through `outputDcBlocker`, multiply by `inputTrim × outputTrim`,
   pass it through `safetyLimit()`, and blend with the aligned dry sample by
   the bypass mix.

### Pedalboard DSP (`dsp::Pedalboard`)

`Pedalboard` processes one or two channels in series at the host sample rate.
Each stage has its own smoothed controls, engage crossfade (about 8 ms), and
bypass path; when a stage is fully bypassed its processing is skipped and its
state is reset so a fresh engage starts silent. Parameter smoothing runs per
sample with linear ramps; an unengaged stage consumes its ramps without touching
the audio.

- **Compressor** – 4:1 gain reduction with a −6 to −48 dB threshold, 0.2 – 40 ms
  attack and 140 ms release, followed by a clean make-up trim. The detector runs
  on linked channel peaks so stereo images stay stable.
- **Tube Drive** – pre-gain ×1 – ×31.6 into an asymmetric soft-clipping bias
  (`tanh(x + 0.14) − tanh(0.14)`), DC blocker, one-pole tone low-pass
  (600 Hz – 6 kHz) and clean output level.
- **Modulation** – four cascaded first-order all-pass stages swept around a
  600 Hz centre over 1.4 octaves by a sine LFO (0.05 – 6 Hz), with depth and
  dry/phaser mix controls.
- **Delay + Reverb** – a 20 – 800 ms delay line with 0.35 feedback in parallel
  with four damped comb filters and two series all-pass stages for a 0.2 – 4 s
  reverb tail, blended by the mix control. Buffer lengths are capped at 1.15 s
  and scaled to the prepared sample rate.

When a delay or reverb is bypassed its delay and reverb buffers are cleared, so
the next engage starts from silence instead of replaying old echoes. The
pedalboard adds zero latency; `getTailLengthSeconds()` reports 5.0 s to cover
delay/reverb tails.

### Neutral trims

Input Volume and Output Volume are converted to linear gains by
`Params::trimToGain()` and applied to the wet signal **after** the whole
pedalboard, valve, tone and speaker chain has been downsampled. They therefore
scale the amplitude linearly and never affect the drive into the pedalboard,
any valve stage or the frequency response. At either trim set to 0 the gain is
exactly 0 and the wet path is silent. The trim smoothers mean a fast volume
change ramps over 20 ms rather than stepping.

### Safety limiter

```
safetyLimit(x):  |x| ≤ 0.86  →  x
                 |x| > 0.86  →  sign(x) · (0.86 + 0.11 · (1 − exp(−(|x| − 0.86) / 0.11)))
```

The stage is completely transparent up to 0.86 and approaches a 0.97 ceiling
asymptotically, so no combination of Gain, Master, tone settings, Bright and
volume trims can hard-clip the output. Because it is a smooth exponential
curve, even a heavily overdriven signal keeps a rounded waveform rather than a
flat top.

### Bypass

The dry input is copied before the oversampler and delayed by exactly
`latencySamples` samples. The bypass smoother (`bypassMixSm`, 8 ms) crossfades
between the limited wet signal and the aligned dry signal. At the Bypassed
endpoint the output equals the input delayed by the reported latency, with no
trim, filtering or limiting applied; the short crossfade keeps transitions
click-free and phase-coherent. The same dry/wet blend also means the active
path's own latency is consistent whether the amp is Active or Bypassed.

### Channels and bus layout

The engine processes one or two channels, each with its own biquad state and
dry delay slot; there is no cross-channel mixing or linked gain, so stereo
images are untouched. `isBusesLayoutSupported()` accepts only mono-in/mono-out
and stereo-in/stereo-out layouts. Any extra output channels the host provides
are cleared in `LaTeteAudioProcessor::processBlock()`.

## GUI

### Design canvas and scaling

Everything is authored on a fixed **1344 × 756** canvas, the native resolution
of the supplied amp photograph (constants in `latete::ui::layout`).
`MainPanel` always has those logical bounds. The editor's `resized()` applies a
single `AffineTransform` to scale and centre the panel inside a 16:9
aspect-locked window (806 × 453 minimum, 2016 × 1134 maximum, 1344 × 756
default). JUCE transforms child hit-testing and painting, so knobs, switches
and the lamp stay aligned at any size.

### Painting layers

`MainPanel::paint()` draws, in order:

1. The embedded control-free skin photograph (`Assets/LaTeteSkin.jpg`),
   stretched to the local bounds with high-quality resampling.
2. The centred `LaTete Amp` title in ivory Barlow Condensed SemiBold, with a
   dark drop shadow and fading amber pinstripes terminated by small diamonds.
3. White legends under every control: `INPUT VOL`, `GAIN`, `BASS`, `MIDDLE`,
   `TREBLE`, `CONTOUR`, `MASTER`, `OUTPUT VOL`, `BRIGHT`, `BYPASS`, plus the
   smaller `POWER` and `INPUT` markings, each with a subtle engraved shadow.
4. The oncTom logo, cropped from the embedded 1024 × 1024 PNG to its visible
   bounds and drawn bottom-right over a soft dark seat.

Live child components sit on top: eight `Knob`s centred at y 516.5 with x
positions `274.5, 357, 464, 547, 630.5, 713.5, 821.5, 904.5`; the Bright and
Bypass `ToggleSwitch`es at x 1006.5 and 1075; the `Lamp` at x 1146.5; and the
pedalboard dock button at `(104, 664, 244, 60)`. The knobs and switches are
68 × 68 px and the lamp is 74 × 74 px.

### Pedalboard overlay

`MainPanel` owns a `PedalboardPanel` child (`layout::pedalboardX/Y/Width/Height`
= `(214, 120, 916, 515)`) with a 16 px painted shadow margin around it, and a
`PedalboardButton` in the bottom-left dock (`(104, 664, 244, 60)`). The overlay
is hidden by default. Clicking the dock button calls `setPedalboardOpen()`,
which shows the panel, lifts it to the front over the cabinet/title and lights
the button's amber LED; clicking again hides it. `MainPanel` exposes
`getPedalboardButton()`, `getPedalboardPanel()`, `setPedalboardOpen()` and
`isPedalboardOpen()` for tests and the preview tool.

The overlay draws the embedded cleaned pedalboard photograph stretched to its
content bounds, rounded corners with a drop shadow and vignette, then the
tracked `PEDALBOARD` title, a `PRE-AMP PEDALBOARD / BEFORE THE VALVE CORE`
subtitle, white legends over the photographed knob positions, and painted
amber status LEDs for each pedal. Its 12 live `Knob`s are created with a
`visualScale` of `54/68` so the standard spun-brass knob paints at 54 px inside
the control bounds; each has a `SliderAttachment` to the matching pedalboard
parameter. Four `PedalFootswitch` components (`juce::ToggleButton` subclasses
painted as chrome stomp switches) are attached to the four pedal-enable
parameters with `ButtonAttachment`s. A parameter listener keeps
`isPedalEngaged()` (and the painted LEDs) in sync with the enable parameters
through an `AsyncUpdater`.

### Live controls

- **Knob** derives from `juce::Slider` (`RotaryVerticalDrag`, no text box,
  240 px drag sensitivity, mouse wheel enabled, double-click resets to the
  factory default). It paints a 270° scale of graduated tick marks around a
  knurled brass body with collar, face, specular wedge highlights and a cream
  pointer. Knob position and pointer angle follow the value from 0 to 10. An
  optional `visualScale` constructor argument scales the painted geometry about
  the knob centre while the component keeps its normal hit area.
- **ToggleSwitch** derives from `juce::ToggleButton` with
  `setClickingTogglesState (true)`. It paints a hex mounting nut, washer,
  threaded bushing, chrome baton and a soft amber hover halo. The constructor
  takes `upWhenOn` so Bright points up when On and Bypass points up when
  Active (i.e. `bypassed == false`).
- **PedalboardButton** is a custom `juce::Button` drawn as a dark-glass pill
  with a pedal icon, tracked `PEDALBOARD` title, `Open`/`Close` state and an
  amber LED. Its `onClick` toggles `MainPanel::setPedalboardOpen()`.
- **PedalboardPanel** is the hidden-by-default overlay described above. Its
  `Knob`s read 0 – 10 with the same tooltip formatting and default-double-click
  behaviour as the front panel; its `PedalFootswitch`es toggle between `Off`
  and `On`.
- **Lamp** is a non-interactive component that paints a chrome bezel, jewel
  lens, inner faceted ring, specular highlight and warm panel spill when lit.
  `MainPanel` listens to the `bypass` parameter and updates the lamp on the
  message thread through `AsyncUpdater`: lit while Active, dark while
  Bypassed.
- All controls are bound to the APVTS with `SliderAttachment` or
  `ButtonAttachment` created in `MainPanel` / `PedalboardPanel` constructors.
  Their tooltips show the display name and formatted current value.
- `juce::TooltipWindow` is owned by the editor (650 ms delay).

### Embedded assets

`juce_add_binary_data(LaTeteAssets ...)` embeds the following at compile time:

| File | Generated symbol | Use |
| --- | --- | --- |
| `Assets/LaTeteSkin.jpg` | `LaTeteAssets::LaTeteSkin_jpg` | Control-free panel and cabinet skin |
| `Assets/PedalboardSkin.jpg` | `LaTeteAssets::PedalboardSkin_jpg` | Control-free pedalboard photograph for the overlay |
| `Assets/onctom_logo.png` | `LaTeteAssets::onctom_logo_png` | Bottom-right brand mark and plug-in icon |
| `Assets/fonts/BarlowCondensed-Medium.ttf` | `LaTeteAssets::BarlowCondensedMedium_ttf` | Secondary typeface |
| `Assets/fonts/BarlowCondensed-SemiBold.ttf` | `LaTeteAssets::BarlowCondensedSemiBold_ttf` | Title, legends and labels |

No fonts need to be installed on the user's system. The typefaces are created
once via `juce::Typeface::createSystemTypefaceFor()` from the embedded bytes,
and the images are decoded lazily and cached in `ui::skinImage()`,
`ui::pedalboardImage()` and `ui::logoImage()`.

### Skin pipelines

The supplied amp photograph (`Assets/source/LaTete-source.jpg`) shows the
complete amp with its original hardware. Because the plug-in draws live 3D
controls in those positions, `Tools/prepare-skin.py` repaints the control strip
(x 232 – 1198, y 488 – 583) using the horizontal panel gradient, vertical
falloff and brushed-metal grain sampled from the clean areas of the same
photograph, feathering the edges into the untouched panel. The input jack,
cabinet, grille, piping, corners and background are left untouched. The
resulting `Assets/LaTeteSkin.jpg` is committed to the repository, so Python and
ffmpeg are not needed to build LaTete.

The supplied pedalboard photograph (`Assets/source/pedalboard-photo.jpg`,
1344 × 756) is similarly converted by `Tools/prepare-pedalboard-skin.py` into
`Assets/PedalboardSkin.jpg` at the same resolution. The script detects the
photographed knob and footswitch centres and smooths out their painted controls
and legends while keeping the pedal shells, cables, board and background. The
cleaned photo is embedded as `PedalboardSkin_jpg` and exposed by
`pedalboardImage()`; live knobs, footswitches, LEDs and white legends are drawn
on top. Python and ffmpeg are only needed to regenerate the skins.

## Build system

`CMakeLists.txt` requires CMake 3.22+, C++20 and JUCE 9.0.7. JUCE resolution
order:

1. `JUCE_DIR` environment variable / cache variable.
2. `~/JUCE` (or `%USERPROFILE%\JUCE`).
3. `FetchContent` of `juce-framework/JUCE` tag `9.0.7`.

Targets:

| Target | Preset | Description |
| --- | --- | --- |
| `LaTete` (shared code + `LaTete_VST3` + `LaTete_Standalone`, plus `LaTete_AU` on Apple) | `release`, `dev`, `xcode`, `windows` | The plug-in |
| `LaTete` + LV2 format | `linux-lv2` | Linux LV2 bundle |
| `LaTetePreview` | `dev` (`LATETE_BUILD_TOOLS=ON`) | Console app that creates the editor and writes a PNG |
| `LaTeteTests` | `dev` (`LATETE_BUILD_TESTS=ON`) | Console smoke-test executable registered with CTest |

Plug-in metadata: company `oncTom`, product/plug-in name `LaTete`, bundle id
`com.onctom.latete`, manufacturer code `Onct`, plug-in code `LttA`, version
`1.0.0`, VST3 category `Fx|Distortion`, AU type `kAudioUnitType_Effect`, LV2
URI `urn:onctom:latete`. On Apple platforms builds are universal
(`arm64;x86_64`) with a minimum deployment target of macOS 11.0.

`LaTetePreview` and `LaTeteTests` are compiled with
`JUCE_MODAL_LOOPS_PERMITTED=1` so they can pump the message loop briefly while
the editor and lamp state settle.

`Tools/PreviewRender.cpp` accepts:

```
LaTetePreview [output.png] [scale] [--bypass] [--bright] [--hot]
                         [--pedals] [--engaged]
```

`--hot` loads the classic-rock crunch showcase used for
`Docs/screenshot-hot.png`; `--bright` enables Bright, Gain 6 and Treble 6;
`--bypass` moves the switch to Bypassed; `--pedals` opens the pedalboard overlay
and fills its knobs with a musical spread; `--engaged` also switches all four
pedals on (used with `--pedals` for `Docs/screenshot-pedalboard.png`).

## Tests

`Tests/SmokeTests.cpp` is a single dependency-free executable with a small
check harness (no Catch2/GoogleTest fetch required). It links the same sources
as the plug-in and covers thirteen groups:

1. **Parameters, conversions and metadata** – IDs, names, defaults, panel
   order (all 26 parameters), trim/drive/master/tone/pedalboard formulas,
   display strings, text parsing, and host bypass identity.
2. **APVTS state round trip** – save, restore into a fresh processor (including
   the 16 pedalboard parameters), ignore invalid blobs.
3. **Buses, latency and host bypass** – accepted layouts, reported latency and
   oversampled rate, host bypass parameter, bit-exact latency-aligned dry path
   in Bypass, driven amp when Active again.
4. **Bypass crossfade is click-free** – repeated bypass toggles mid-stream keep
   sample-to-sample steps smooth, settle to the exact dry signal, and the
   active path is clearly different from dry.
5. **Gain range, harmonic content and soft clipping** – peak rises and THD
   grows monotonically across Gain 0 – 10 (≈1.8 % at 0 to ≈27 % at 10 at
   1 kHz), output stays below 0.9701, nothing is pinned to the ceiling and DC
   stays low, including a hot input at Gain 10.
6. **Input/Output Volume trims are tone- and drive-neutral** – +3 dB, −3 dB
   and combined +6 dB trims scale the overdriven waveform exactly by the trim
   ratio with the same THD; zero mutes; Bypass ignores the trims.
7. **Master drive and safety limiter** – Master 0 mutes, peak rises across
   Master settings, and every control at 10 with Bright on and a 0.95-peak
   input stays finite, bounded by the 0.97 ceiling with low DC.
8. **Tone stack, Contour, Bright and cabinet voicing** – measured level
   changes at 100 Hz / 700 Hz / 3.2 kHz / 600 Hz / 2.4 kHz against the
   matching reference, plus the default cabinet response relative to 1 kHz
   (≈+2.1 dB at 100 Hz, ≈−1.4 dB at 400 Hz, ≈+1.4 dB at 2 kHz, ≈−7.6 dB at
   6 kHz, ≈−20 dB at 10 kHz).
9. **Stability across sample rates, channel counts and re-prepare** – extreme
   settings at 44.1, 48, 88.2, 96 and 192 kHz in mono and stereo with
   noise-plus-tone input; all samples finite and below the ceiling; repeated
   `prepare()` calls with different rates and block sizes.
10. **Chunk-size invariance and channel isolation** – one large buffer versus
    uneven host blocks gives identical output (after reset); driving the left
    channel leaves the right channel silent; processing without `prepare()`
    is a harmless no-op.
11. **Pedalboard DSP and pre-amp signal order** – exact bypass wire; compressor
    reduction/quiet pass-through/make-up trim; tube-drive harmonics, tone and
    level; phaser modulation and zero-mix wire; delay echo timing, reverb tail
    and zero-mix wire; all four pedals finite at 44.1/48/96 kHz mono and
    stereo; engine output equals pedalboard(input) → valve core; trims stay
    neutral with drive engaged; Bypass ignores engaged pedals; `reset()` clears
    delay/reverb state.
12. **Pedalboard processor mapping and editor overlay** – 16 parameter
    conversions through `PedalboardParameters`, 5 s tail, engaged processing,
    editor overlay hidden initially, dock button opens/closes it, 12 live knobs
    and 4 footswitches attached to APVTS, overlay bounds and pixels over the
    grille, LED/switch visual changes, and decoded pedalboard skin dimensions.
13. **Editor layout, branding and lamp state** – editor size and resize limits,
    non-empty snapshot with white legends/title, blue oncTom logo pixels, brass
    knob pixels, amber lamp pixels while Active, dark lamp after Bypass, and
    decoded skin/logo dimensions (1344 × 756 and 1024 × 1024).

Run them with:

```bash
ctest --preset dev --output-on-failure
```

The suite needs a windowing environment for the editor snapshot test, so on
headless machines wrap it in `xvfb-run -a`.

## Formatting and conventions

- C++20, four-space indentation, Allman braces, `camelCase` functions and
  `PascalCase` types, following JUCE conventions.
- User-visible strings and source files are plain ASCII (the ONC/oncTom name
  and UI text use only ASCII characters).
- No allocations, locks, file I/O or logging occur in `processBlock()` or
  `AmpEngine::process()`.
- Asset files are embedded at compile time; nothing is loaded from disk at run
  time.
