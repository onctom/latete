# LaTete

**A vintage classic rock amp head for your DAW.**  
Eight spun-brass knobs, a Bright switch, an Activate/Bypass toggle and a
glowing pilot lamp on a brushed dark control panel, sitting in the cabinet of a
famous classic rock amp head. LaTete is an original JUCE 9 plug-in that pairs
that vintage look with a warm, valve-driven tone: clear and clean at low Gain,
crunchy blues-rock at high Gain, and never fizzy, harsh or hard-clipped.

![LaTete interface](Docs/screenshot.png)

| Classic rock crunch | Bright cleans | Bypassed |
| --- | --- | --- |
| ![Crunch setting](Docs/screenshot-hot.png) | ![Bright cleans](Docs/screenshot-bright.png) | ![Bypassed](Docs/screenshot-bypass.png) |

## Features

- **Clear, warm valve voice** – three soft-saturating asymmetric valve stages
  (input stage, driver, output stage) with a clear, dynamic low-Gain range and
  crunchy classic rock / blues drive at high Gain. Gain tops out in musical
  overdrive, never metal-style fuzz.
- **4× oversampling** – the whole valve and tone chain runs at four times the
  host sample rate through maximum-quality polyphase IIR half-band filters, so
  harmonic aliasing stays out of the top end. The oversampler latency is
  rounded to an integer and reported to the host.
- **Authentic tone stack** – interactive Bass (100 Hz shelf), Middle (700 Hz
  peak) and Treble (3.2 kHz shelf) plus a Contour control that scoops the mids
  around 600 Hz with gentle low and high compensation.
- **Bright switch** – adds an extra high-shelf bite ahead of the first valve
  stage for glassy cleans and biting crunch.
- **Three-stage gain structure** – Gain pushes the first valve stage (up to
  30 dB of drive); Master drives the output stage (mute to +9 dB) for
  power-amp-style compression.
- **Drive- and tone-neutral Input Volume / Output Volume trims** – clean
  level trims for DAW gain staging that sit outside the valve core, so they
  never change how hard the amp is driven or how it sounds.
- **Final safety limiter** – a soft-knee exponential safety stage after the
  level trims guarantees the output stays below full scale, even with every
  control at maximum.
- **Click-free Active/Bypass** – a short crossfade between the amp and a
  latency-aligned dry path makes A/B comparisons seamless. The Bypass switch is
  exposed as the host bypass parameter.
- **Speaker-voiced output** – a 4x12-inspired cabinet and output-transformer
  voicing (tight lows, woody low-mids, vocal presence, smooth top-end roll-off)
  keeps high-Gain settings punchy instead of buzzy.
- **Photo-real 3D front panel** – the supplied amp photograph is used as the
  skin, with procedurally drawn knurled brass knobs, chrome toggle switches, a
  jewel pilot lamp, white engraved legends, the centred **LaTete Amp** title and
  the oncTom logo bottom-right.
- **Wide format support** – VST3 and Standalone on Linux, macOS and Windows,
  AU on macOS, and optional LV2 on Linux. Mono and stereo buses, 44.1 kHz to
  192 kHz.

## Quick start

You need CMake 3.22+, a C++20 compiler and JUCE 9.0.7. The build scripts use a
local JUCE checkout at `~/JUCE` (or `%USERPROFILE%\JUCE`) when present and
otherwise fetch JUCE automatically.

```bash
# Linux – release build (VST3 + Standalone)
./Scripts/build-linux.sh

# Linux – debug build with tests and preview tool
./Scripts/build-linux.sh dev

# macOS – universal release build (VST3 + AU + Standalone)
./Scripts/build-macos.sh

# Windows – from a Developer PowerShell for Visual Studio
.\Scripts\build-windows.ps1
```

Or use the CMake presets directly:

```bash
JUCE_DIR=~/JUCE cmake --preset release
cmake --build --preset release --parallel
```

Platform guides with prerequisites, plug-in install paths, signing notes and
troubleshooting:

- [Building on Linux](Docs/BUILD-Linux.md)
- [Building on macOS](Docs/BUILD-macOS.md)
- [Building on Windows](Docs/BUILD-Windows.md)

## Controls

| Control | Range | Default | What it does |
| --- | --- | --- | --- |
| **Input Volume** | 0 – 10 | 5.0 | Clean level trim for DAW gain staging. 5 is 0 dB, 2.5 is −12 dB, 10 is +12 dB and 0 mutes. Neutral: it never changes drive or tone. |
| **Gain** | 0 – 10 | 4.0 | Drive into the first valve stage, 0 – 30 dB. Low settings stay clean and warm; high settings crunch. |
| **Bass** | 0 – 10 | 5.0 | Low shelf at 100 Hz, ±9 dB. 5 is flat. |
| **Middle** | 0 – 10 | 5.0 | Peak at 700 Hz, ±8.5 dB. 5 is flat. |
| **Treble** | 0 – 10 | 5.0 | High shelf at 3.2 kHz, −7.3 dB to +8.7 dB. 5 is a gentle +0.7 dB lift. |
| **Contour** | 0 – 10 | 2.5 | Broad mid scoop around 600 Hz (up to −8 dB) with a little low and high compensation. 0 is flat. |
| **Master** | 0 – 10 | 5.0 | Output-stage drive. 5 is 0 dB, lower settings attenuate down to −60 dB, higher settings push the output valves up to +9 dB. 0 mutes. |
| **Output Volume** | 0 – 10 | 5.0 | Clean output level trim with the same law as Input Volume. Neutral: it only changes level. |
| **Bright** | Off / On | Off | High-shelf boost (+4 dB at 2.4 kHz) ahead of the first valve stage. Up is On. |
| **Bypass** | Active / Bypassed | Active | Up is Active (lamp lit), down is Bypassed (true bypass through the latency-aligned dry path). |

The **Power** lamp glows amber while the amp is Active and goes dark in Bypass.
Knobs respond to vertical drags and the mouse wheel; double-click a knob to
reset it to its default. Hovering any control shows its current value in a
tooltip.

## Using LaTete in a DAW

- **VST3 (Linux / macOS / Windows):** copy `LaTete.vst3` into your system or
  user VST3 folder and rescan plug-ins in your host.
- **AU (macOS):** copy `LaTete.component` into
  `~/Library/Audio/Plug-Ins/Components` and restart your host.
- **Standalone (all platforms):** run the `LaTete` application for a quick
  audition without a DAW.
- **LV2 (Linux, optional):** build with the `linux-lv2` preset and copy the
  bundle to `~/.lv2`.

Every control is exposed to host automation, including Bright and the
Activate/Bypass switch, which is also returned by
`AudioProcessor::getBypassParameter()`. LaTete reports its processing latency to
the host, so it stays sample-aligned in parallel chains. Full details, sound
recipes and tips are in the [User Guide](Docs/USER-GUIDE.md).

## Testing

```bash
./Scripts/build-linux.sh dev                 # configures, builds and runs ctest
ctest --preset dev --output-on-failure       # re-run the smoke tests
```

The dependency-free smoke tests cover parameter ranges, conversions and
formatting, APVTS state round-trips, mono/stereo bus support, latency reporting,
bit-transparent latency-aligned bypass, click-free bypass crossfades, the Gain
range and harmonic content (clean → crunch, never hard-clipped), the
drive-neutrality of the Input/Output trims, Master drive and the final safety
limiter, the tone stack, Contour, Bright and cabinet frequency response,
stability across sample rates and channel counts, chunk-size invariance,
channel isolation, and the editor layout, branding and lamp state.

To validate the built VST3 with [pluginval](https://github.com/Tracktion/pluginval):

```bash
pluginval --strictness-level 7 --validate \
    build/release/LaTete_artefacts/Release/VST3/LaTete.vst3
```

To regenerate the interface screenshots headlessly (Linux with an X display, or
`xvfb-run -a`):

```bash
DISPLAY=:0 ./build/dev/LaTetePreview_artefacts/Debug/LaTetePreview Docs/screenshot.png 1.5
DISPLAY=:0 ./build/dev/LaTetePreview_artefacts/Debug/LaTetePreview Docs/screenshot-hot.png 1.25 --hot
DISPLAY=:0 ./build/dev/LaTetePreview_artefacts/Debug/LaTetePreview Docs/screenshot-bypass.png 1.25 --bypass
```

## Project layout

```
Assets/                 Embedded skin, brand logo and Barlow Condensed fonts
  LaTeteSkin.jpg        Control-free skin derived from the supplied photograph
  source/               Original supplied amp photograph (provenance)
Docs/                   Build guides, user guide, architecture notes, screenshots
Scripts/                One-step build scripts for Linux, macOS and Windows
Source/
  PluginProcessor.*     JUCE processor, APVTS wiring, host bypass and state
  PluginEditor.*        Aspect-locked, scaling 16:9 editor shell
  Parameters.*          Parameter layout, ranges, conversions and formatting
  Version.h             Product, company and version constants
  dsp/Biquad.h          Double-precision RBJ biquad
  dsp/AmpEngine.*       4x oversampled valve amp core, trims, limiter and bypass
  ui/                   Theme, brass knob, toggle switch, jewel lamp, main panel
Tests/SmokeTests.cpp    Dependency-free C++ smoke test suite
Tools/PreviewRender.cpp Off-screen PNG renderer for documentation and CI
Tools/prepare-skin.py   Reproducible skin cleaning script (optional, needs ffmpeg)
.github/workflows/      CI: smoke tests, screenshot rendering, release builds
CMakeLists.txt          Cross-platform build (VST3, Standalone, AU, LV2, tools)
CMakePresets.json       dev, release, linux-lv2, xcode and windows presets
```

More technical detail is available in [Docs/ARCHITECTURE.md](Docs/ARCHITECTURE.md).

## Licence

The source code is released under the [MIT Licence](LICENSE). The oncTom name
and logo are brand assets of oncTom. Barlow Condensed is bundled under the SIL
Open Font License; see `Assets/fonts/`. JUCE is used under its own licence.

LaTete is an original project. It is not affiliated with, endorsed by or
sponsored by any amplifier manufacturer; its look and sound are a tribute to a
famous classic rock amp head.
