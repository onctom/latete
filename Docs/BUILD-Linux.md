# Building LaTete on Linux

LaTete builds as a **VST3** plug-in and a **Standalone** application on Linux.
An **LV2** bundle is available through the optional `linux-lv2` preset.

## Prerequisites

Tested on Ubuntu 24.04 and Debian 13 with GCC 14, but any recent distribution
with a C++20 compiler works.

| Tool | Minimum | Notes |
| --- | --- | --- |
| CMake | 3.22 | 3.25+ recommended |
| Ninja | any | Used by all Linux presets |
| GCC or Clang | GCC 11+ / Clang 14+ | C++20 support required |
| Git | any | Only needed for the automatic JUCE download |
| JUCE | 9.0.7 | Local checkout or automatic FetchContent |
| `pkg-config` | any | Find packages during configure |

### Ubuntu / Debian

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build git pkg-config \
    libasound2-dev libfreetype6-dev libfontconfig1-dev \
    libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
    libxinerama-dev libxrandr-dev libxrender-dev libglu1-mesa-dev
```

For the off-screen preview tool on a machine without a monitor, also install
`xvfb` and run it through `xvfb-run -a`.

### Fedora

```bash
sudo dnf install -y gcc-c++ cmake ninja-build git pkgconf-pkg-config \
    alsa-lib-devel freetype-devel fontconfig-devel \
    libX11-devel libXcomposite-devel libXcursor-devel libXext-devel \
    libXinerama-devel libXrandr-devel libXrender-devel mesa-libGLU-devel
```

### Arch Linux

```bash
sudo pacman -S --needed base-devel cmake ninja git pkgconf \
    alsa-lib freetype2 fontconfig libx11 libxcomposite libxcursor \
    libxext libxinerama libxrandr libxrender glu
```

## Getting JUCE

The build looks for JUCE in this order:

1. `JUCE_DIR` (environment or CMake cache variable)
2. `~/JUCE/CMakeLists.txt`
3. GitHub (`juce-framework/JUCE`, tag `9.0.7`) through CMake `FetchContent`

To use a local checkout (recommended, and required for offline builds):

```bash
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git ~/JUCE
```

The first configure compiles JUCE's `juceaide` helper, which takes a minute or
two. Later configures are fast.

## Build with the helper script

```bash
# Release build (VST3 + Standalone)
./Scripts/build-linux.sh

# Debug build with the preview tool and tests, then run ctest
./Scripts/build-linux.sh dev

# Release build including LV2
./Scripts/build-linux.sh linux-lv2
```

The script exports `JUCE_DIR="$HOME/JUCE"` automatically when that directory
exists.

## Build with CMake presets directly

```bash
# Release
JUCE_DIR=~/JUCE cmake --preset release
cmake --build --preset release --parallel

# Debug + tools + tests
JUCE_DIR=~/JUCE cmake --preset dev
cmake --build --preset dev --parallel
ctest --preset dev --output-on-failure

# Release + LV2
JUCE_DIR=~/JUCE cmake --preset linux-lv2
cmake --build --preset linux-lv2 --parallel
```

`JUCE_DIR` may be omitted if JUCE lives in `~/JUCE` or you are happy for CMake
to download it.

## Artefacts

| Preset | Path |
| --- | --- |
| `release` / `dev` (VST3) | `build/<preset>/LaTete_artefacts/<Config>/VST3/LaTete.vst3` |
| `release` / `dev` (Standalone) | `build/<preset>/LaTete_artefacts/<Config>/Standalone/LaTete` |
| `dev` (preview tool) | `build/dev/LaTetePreview_artefacts/Debug/LaTetePreview` |
| `dev` (tests) | `build/dev/LaTeteTests_artefacts/Debug/LaTeteTests` |
| `linux-lv2` (LV2) | `build/linux-lv2/LaTete_artefacts/Release/LV2/LaTete.lv2` |

`<Config>` is `Release` for the `release` and `linux-lv2` presets and `Debug`
for `dev`.

## Installing the plug-in

```bash
# VST3 for the current user
mkdir -p ~/.vst3
cp -r build/release/LaTete_artefacts/Release/VST3/LaTete.vst3 ~/.vst3/

# VST3 system-wide (requires sudo)
sudo cp -r build/release/LaTete_artefacts/Release/VST3/LaTete.vst3 /usr/local/lib/vst3/

# LV2 for the current user (after building linux-lv2)
mkdir -p ~/.lv2
cp -r build/linux-lv2/LaTete_artefacts/Release/LV2/LaTete.lv2 ~/.lv2/
```

Then rescan plug-ins in your host. To try LaTete without a DAW, launch
`build/release/LaTete_artefacts/Release/Standalone/LaTete` and pick an audio
device in the Standalone wrapper's options.

## Running the tests

```bash
ctest --preset dev --output-on-failure
```

or directly:

```bash
./build/dev/LaTeteTests_artefacts/Debug/LaTeteTests
```

The test executable prints one result per group, a short gain-sweep and
cabinet-voicing summary, and exits non-zero if any check fails. On a headless
machine run the tests and the preview tool through `xvfb-run -a`.

## Validating with pluginval

If [pluginval](https://github.com/Tracktion/pluginval) is installed:

```bash
pluginval --strictness-level 7 --validate \
    build/release/LaTete_artefacts/Release/VST3/LaTete.vst3
```

## Rendering the interface

```bash
DISPLAY=:0 ./build/dev/LaTetePreview_artefacts/Debug/LaTetePreview Docs/screenshot.png 1.5
DISPLAY=:0 ./build/dev/LaTetePreview_artefacts/Debug/LaTetePreview Docs/screenshot-pedalboard.png 1.5 --pedals --engaged
```

On a headless machine or CI runner:

```bash
xvfb-run -a ./build/dev/LaTetePreview_artefacts/Debug/LaTetePreview Docs/screenshot.png 1.5
xvfb-run -a ./build/dev/LaTetePreview_artefacts/Debug/LaTetePreview Docs/screenshot-pedalboard.png 1.5 --pedals --engaged
```

Optional state flags can be appended: `--bright`, `--bypass`, `--hot`,
`--pedals` (opens the pedalboard overlay) and `--engaged` (switches all four
pedals on with a musical spread of knob values). The output path is relative to
the current working directory.

## Regenerating the skins (optional)

`Assets/LaTeteSkin.jpg` and `Assets/PedalboardSkin.jpg` are committed to the
repository and embedded at build time, so ffmpeg and Python are **not** needed
to build LaTete. If you ever want to reproduce the cleaned backgrounds from the
supplied photographs:

```bash
python3 Tools/prepare-skin.py
python3 Tools/prepare-pedalboard-skin.py
```

This needs Python 3 (standard library only) and `ffmpeg` on `PATH`, and
rewrites the two committed JPEG skins from `Assets/source/`.

## Troubleshooting

**`Could NOT find ALSA` or missing X11 headers.**  
Install the development packages listed above. On Debian/Ubuntu the runtime
libraries alone are not enough; the `-dev` packages are required.

**Configure stops while building `juceaide`.**  
Make sure `g++` or `clang++`, `ninja` and `pkg-config` are installed and that
`pkg-config --modversion freetype2` succeeds. You can also pass
`-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++` to use Clang.

**The preview tool fails to open a display.**  
Set `DISPLAY` to a running X server, or wrap the command with `xvfb-run -a`.
The plug-in itself does not need a display during tests.

**Linker errors about `-lGL` or `-lGLU`.**  
Install `libglu1-mesa-dev` (Debian/Ubuntu) or `mesa-libGLU-devel` (Fedora).

**Host does not see the plug-in after copying.**  
Confirm you copied the whole `LaTete.vst3` directory (it is a bundle), check
the host is 64-bit and rescan plug-ins. Some hosts cache the plug-in list and
need to be restarted.
