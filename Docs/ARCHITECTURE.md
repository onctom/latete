# LaTete Architecture

This document describes how LaTete is put together: parameters, DSP, GUI,
asset pipeline, build targets and tests.

## High-level structure

```
LaTeteAudioProcessor              juce::AudioProcessor
 ├─ juce::AudioProcessorValueTreeState (10 parameters)
 ├─ dsp::AmpEngine                 4x oversampled valve amp core, trims, limiter, bypass
 └─ LaTeteAudioProcessorEditor     juce::AudioProcessorEditor
      ├─ ui::MainPanel             1344 × 756 design canvas, scaled as one piece
      │    ├─ ui::Knob × 8         rotary sliders with APVTS attachments
      │    ├─ ui::ToggleSwitch × 2 Bright and Activate/Bypass toggles
      │    ├─ ui::Lamp             jewel pilot lamp driven by the Bypass parameter
      │    ├─ embedded skin photo  with title, legends and logo painted on top
      │    └─ TooltipWindow        owned by the editor
      └─ aspect-locked 16:9 scaling transform
```

The processor and editor communicate only through the APVTS, and the audio
thread takes no locks and performs no allocations.

## Source map

| File | Responsibility |
| --- | --- |
| `Source/Version.h` | Product name, company and version constants |
| `Source/Parameters.h/.cpp` | Parameter IDs, defaults, physical conversions, display formatting, `createParameterLayout()` |
| `Source/dsp/Biquad.h` | Stereo RBJ cookbook biquad (double-precision coefficients and state) |
| `Source/dsp/AmpEngine.h/.cpp` | Complete amp DSP: oversampling, valve stages, tone stack, cabinet voicing, trims, limiter and dry bypass |
| `Source/PluginProcessor.h/.cpp` | JUCE processor, bus layout, APVTS, host bypass and state |
| `Source/PluginEditor.h/.cpp` | Aspect-locked, scaling 16:9 editor shell |
| `Source/ui/Theme.h/.cpp` | Layout constants, palette, embedded typefaces, skin/logo images, label drawing |
| `Source/ui/Knob.h/.cpp` | Spun-brass `Knob` rotary control |
| `Source/ui/ToggleSwitch.h/.cpp` | Chrome baton toggle switch |
| `Source/ui/Lamp.h/.cpp` | Jewel pilot lamp |
| `Source/ui/MainPanel.h/.cpp` | Skin painting, title, legends, brand mark, control layout and APVTS attachments |
| `Tools/PreviewRender.cpp` | Off-screen editor renderer for documentation and CI |
| `Tools/prepare-skin.py` | Optional, reproducible skin-cleaning script (Python stdlib + ffmpeg) |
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

The parameter order in the layout follows the front panel, left to right:
Input Volume, Gain, Bass, Middle, Treble, Contour, Master, Output Volume,
Bright, Bypass.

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

The trim parameters also accept text entry in dB (`+6.0 dB`, `-12 dB`,
`-inf dB`), converting back to the knob value.

### Host bypass

`LaTeteAudioProcessor::getBypassParameter()` returns the `bypass` parameter
itself. A host bypass command therefore moves the panel toggle and goes
through the same 8 ms click-free crossfade as a click on the chrome switch.

## DSP engine (`dsp::AmpEngine`)

### Signal flow

```
host input ──► 4x oversample ──► brightShelf (2.4 kHz, +4 dB × bright)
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

`reset()` clears the oversampler, all biquad states, the dry delay lines and
the control counter, and arms the next `setParameters()` call to snap every
smoother to its target so no stale ramp replays.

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
2. Upsample the chunk with `processSamplesUp()`.
3. Run `processOversampledChunk()`: for every oversampled frame, advance the
   core smoothers, refresh coefficients when the control counter expires, then
   process the Bright shelf, first valve stage, coupling high-pass, tone stack,
   Contour filters, driver valve, second coupling high-pass, output valve
   stage, Master and cabinet voicing filters.
4. Downsample in place with `processSamplesDown()`.
5. At host rate, for every sample and channel: read the latency-aligned dry
   sample from the delay line (and write the new dry sample into it), run the
   wet signal through `outputDcBlocker`, multiply by `inputTrim × outputTrim`,
   pass it through `safetyLimit()`, and blend with the aligned dry sample by
   the bypass mix.

### Neutral trims

Input Volume and Output Volume are converted to linear gains by
`Params::trimToGain()` and applied to the wet signal **after** the whole valve,
tone and speaker chain has been downsampled. They therefore scale the
amplitude linearly and never affect the drive into any valve stage or the
frequency response. At either trim set to 0 the gain is exactly 0 and the wet
path is silent. The trim smoothers mean a fast volume change ramps over 20 ms
rather than stepping.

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
Bypass `ToggleSwitch`es at x 1006.5 and 1075; and the `Lamp` at x 1146.5. All
are 68 × 68 px except the 74 × 74 px lamp.

### Live controls

- **Knob** derives from `juce::Slider` (`RotaryVerticalDrag`, no text box,
  240 px drag sensitivity, mouse wheel enabled, double-click resets to the
  factory default). It paints a 270° scale of graduated tick marks around a
  knurled brass body with collar, face, specular wedge highlights and a cream
  pointer. Knob position and pointer angle follow the value from 0 to 10.
- **ToggleSwitch** derives from `juce::ToggleButton` with
  `setClickingTogglesState (true)`. It paints a hex mounting nut, washer,
  threaded bushing, chrome baton and a soft amber hover halo. The constructor
  takes `upWhenOn` so Bright points up when On and Bypass points up when
  Active (i.e. `bypassed == false`).
- **Lamp** is a non-interactive component that paints a chrome bezel, jewel
  lens, inner faceted ring, specular highlight and warm panel spill when lit.
  `MainPanel` listens to the `bypass` parameter and updates the lamp on the
  message thread through `AsyncUpdater`: lit while Active, dark while
  Bypassed.
- All controls are bound to the APVTS with `SliderAttachment` or
  `ButtonAttachment` created in `MainPanel`'s constructor. Their tooltips show
  the display name and formatted current value.
- `juce::TooltipWindow` is owned by the editor (650 ms delay).

### Embedded assets

`juce_add_binary_data(LaTeteAssets ...)` embeds the following at compile time:

| File | Generated symbol | Use |
| --- | --- | --- |
| `Assets/LaTeteSkin.jpg` | `LaTeteAssets::LaTeteSkin_jpg` | Control-free panel and cabinet skin |
| `Assets/onctom_logo.png` | `LaTeteAssets::onctom_logo_png` | Bottom-right brand mark and plug-in icon |
| `Assets/fonts/BarlowCondensed-Medium.ttf` | `LaTeteAssets::BarlowCondensedMedium_ttf` | Secondary typeface |
| `Assets/fonts/BarlowCondensed-SemiBold.ttf` | `LaTeteAssets::BarlowCondensedSemiBold_ttf` | Title, legends and labels |

No fonts need to be installed on the user's system. The typefaces are created
once via `juce::Typeface::createSystemTypefaceFor()` from the embedded bytes,
and the images are decoded lazily and cached in `ui::skinImage()` and
`ui::logoImage()`.

### Skin pipeline

The supplied photograph (`Assets/source/LaTete-source.jpg`) shows the complete
amp with its original hardware. Because the plug-in draws live 3D controls in
those positions, `Tools/prepare-skin.py` repaints the control strip
(x 232 – 1198, y 488 – 583) using the horizontal panel gradient, vertical
falloff and brushed-metal grain sampled from the clean areas of the same
photograph, feathering the edges into the untouched panel. The input jack,
cabinet, grille, piping, corners and background are left untouched. The
resulting `Assets/LaTeteSkin.jpg` is committed to the repository, so Python
and ffmpeg are not needed to build LaTete.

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
```

`--hot` loads the classic-rock crunch showcase used for
`Docs/screenshot-hot.png`; `--bright` enables Bright, Gain 6 and Treble 6;
`--bypass` moves the switch to Bypassed.

## Tests

`Tests/SmokeTests.cpp` is a single dependency-free executable with a small
check harness (no Catch2/GoogleTest fetch required). It links the same sources
as the plug-in and covers eleven groups:

1. **Parameters, conversions and metadata** – IDs, names, defaults, panel
   order, trim/drive/master/tone formulas, display strings, text parsing, and
   host bypass identity.
2. **APVTS state round trip** – save, restore into a fresh processor, ignore
   invalid blobs.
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
11. **Editor layout, branding and lamp state** – editor size and resize limits,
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
