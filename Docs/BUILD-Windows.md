# Building LaTete on Windows

On Windows LaTete builds as a 64-bit **VST3** plug-in and a **Standalone**
application using MSVC (Visual Studio 2022) and CMake.

## Prerequisites

| Tool | Minimum | Notes |
| --- | --- | --- |
| Windows | 10 / 11 (64-bit) | |
| Visual Studio 2022 | 17.x | Build Tools are sufficient; install the **Desktop development with C++** workload |
| Windows SDK | 10.0.19041 or newer | Included with the C++ workload |
| CMake | 3.22 | 3.25+ recommended; the copy bundled with Visual Studio also works |
| Ninja | any | Needed for the `release` and `dev` presets |
| Git | any | Only needed for the automatic JUCE download |
| JUCE | 9.0.7 | Local checkout or automatic FetchContent |

### Installing the compiler toolchain

1. Download **Visual Studio 2022 Build Tools** (or Visual Studio 2022
   Community) from <https://visualstudio.microsoft.com/downloads/>.
2. In the installer, check **Desktop development with C++**. Make sure it
   includes:
   - MSVC v143 x64/x86 build tools
   - Windows 11 SDK (or Windows 10 SDK)
   - C++ CMake tools for Windows (optional if you install CMake separately)
3. Install **CMake** and **Ninja** with one of:

   ```powershell
   winget install Kitware.CMake
   winget install Ninja-build.Ninja
   ```

   or with Chocolatey:

   ```powershell
   choco install cmake ninja -y
   ```

4. Install Git from <https://git-scm.com/download/win> or with
   `winget install Git.Git`.

Open a new **Developer PowerShell for VS 2022** (or an *x64 Native Tools
Command Prompt for VS 2022*) after installing so that `cl`, `cmake` and
`ninja` are on `PATH`:

```powershell
cl
cmake --version
ninja --version
```

## Getting JUCE

The build looks for JUCE in this order:

1. `JUCE_DIR` (environment or CMake cache variable)
2. `%USERPROFILE%\JUCE\CMakeLists.txt`
3. GitHub (`juce-framework/JUCE`, tag `9.0.7`) through CMake `FetchContent`

To use a local checkout (recommended, and required for offline builds):

```powershell
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git "$HOME\JUCE"
```

## Build with the helper script

From a Developer PowerShell for Visual Studio, in the repository root:

```powershell
# Release build with Ninja (VST3 + Standalone) - default
.\Scripts\build-windows.ps1

# Debug build with the preview tool and tests, then run ctest
.\Scripts\build-windows.ps1 -Preset dev

# Visual Studio 17 2022 solution, Release configuration
.\Scripts\build-windows.ps1 -Preset windows

# Point at a JUCE checkout in a custom location
.\Scripts\build-windows.ps1 -Preset release -JuceDir C:\JUCE
```

If script execution is disabled on your machine, either run
`Set-ExecutionPolicy -Scope Process Bypass` in the current PowerShell session
or invoke `cmake` directly as shown below.

## Build with CMake presets directly

```powershell
# Release (Ninja + MSVC)
$env:JUCE_DIR = "$HOME\JUCE"
cmake --preset release
cmake --build --preset release --parallel

# Debug + tools + tests
$env:JUCE_DIR = "$HOME\JUCE"
cmake --preset dev
cmake --build --preset dev --parallel
ctest --preset dev --output-on-failure

# Visual Studio 2022 solution
cmake --preset windows
cmake --build --preset windows --config Release --parallel
```

After configuring the `windows` preset, open `build\windows\LaTete.sln` in
Visual Studio to build and debug from the IDE. Pick `LaTete_VST3` or
`LaTete_Standalone` as the startup project.

### Note on PowerShell environment variables

`$env:JUCE_DIR = "C:\JUCE"` sets the variable only for the current PowerShell
session. To persist it:

```powershell
[Environment]::SetEnvironmentVariable("JUCE_DIR", "C:\JUCE", "User")
```

The presets and scripts fall back to `%USERPROFILE%\JUCE` when `JUCE_DIR` is
not set.

## Artefacts

| Preset | Artefact | Path |
| --- | --- | --- |
| `release` | VST3 | `build\release\LaTete_artefacts\Release\VST3\LaTete.vst3` |
| `release` | Standalone | `build\release\LaTete_artefacts\Release\Standalone\LaTete.exe` |
| `dev` | VST3 | `build\dev\LaTete_artefacts\Debug\VST3\LaTete.vst3` |
| `dev` | Standalone | `build\dev\LaTete_artefacts\Debug\Standalone\LaTete.exe` |
| `dev` | Preview tool | `build\dev\LaTetePreview_artefacts\Debug\LaTetePreview.exe` |
| `dev` | Tests | `build\dev\LaTeteTests_artefacts\Debug\LaTeteTests.exe` |
| `windows` | VST3 | `build\windows\LaTete_artefacts\Release\VST3\LaTete.vst3` |
| `windows` | Standalone | `build\windows\LaTete_artefacts\Release\Standalone\LaTete.exe` |

The `LaTete.vst3` bundle is a directory; copy the whole folder, not only the
DLL inside it.

## Installing the plug-in

Copy the `LaTete.vst3` folder to the system-wide VST3 directory. This needs
an elevated PowerShell:

```powershell
Copy-Item -Recurse -Force `
    "build\release\LaTete_artefacts\Release\VST3\LaTete.vst3" `
    "C:\Program Files\Common Files\VST3\"
```

Some hosts also scan per-user VST3 locations such as
`%LOCALAPPDATA%\Programs\Common\VST3`; refer to your host's documentation. In
REAPER, for example, you can add the build folder itself under
*Options → Preferences → Plug-ins → VST* instead of copying anything.

Rescan plug-ins in your host. To audition without a DAW, run
`build\release\LaTete_artefacts\Release\Standalone\LaTete.exe` and select an
audio device from the Standalone wrapper options.

## Running the tests

```powershell
ctest --preset dev --output-on-failure
```

or directly:

```powershell
.\build\dev\LaTeteTests_artefacts\Debug\LaTeteTests.exe
```

## Validating with pluginval

Download `pluginval.exe` from <https://github.com/Tracktion/pluginval/releases>
and run:

```powershell
pluginval.exe --strictness-level 7 --validate `
    "build\release\LaTete_artefacts\Release\VST3\LaTete.vst3"
```

## Rendering the interface

Windows desktop sessions have a window station, so the preview tool can render
directly:

```powershell
.\build\dev\LaTetePreview_artefacts\Debug\LaTetePreview.exe Docs\screenshot.png 1.5
.\build\dev\LaTetePreview_artefacts\Debug\LaTetePreview.exe Docs\screenshot-pedalboard.png 1.5 --pedals --engaged
```

Add `--bright`, `--bypass` or `--hot` for the alternate amp states; `--pedals`
opens the pedalboard overlay and `--engaged` switches all four pedals on.

## Troubleshooting

**`cl` is not recognized.**  
Open a **Developer PowerShell for VS 2022** (not a plain PowerShell window).
You can also use the *x64 Native Tools Command Prompt for VS 2022* and run the
commands from there. If you only installed Build Tools, look for *Developer
PowerShell for VS 2022* in the Start menu.

**`cmake --preset release` says the Ninja generator was not found.**  
Install Ninja and make sure it is on `PATH` (`where.exe ninja`). Alternatively
use `-Preset windows`, which uses the Visual Studio 17 2022 generator.

**CMake fails while downloading JUCE (FetchContent).**  
Configure behind a proxy, or clone JUCE manually and set `JUCE_DIR`:

```powershell
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git C:\JUCE
.\Scripts\build-windows.ps1 -Preset release -JuceDir C:\JUCE
```

**`LaTeteTests.exe` fails to start with a missing DLL.**  
Run it from the Developer PowerShell so the MSVC runtime and JUCE runtime DLLs
are on `PATH`, or run `ctest --preset dev --output-on-failure`, which sets the
working directory and environment correctly.

**The host does not list the plug-in after copying.**  
Make sure the host is 64-bit, that the complete `LaTete.vst3` folder (not just
`LaTete.vst3\Contents\x86_64-win\LaTete.vst3`) is in the VST3 folder, and
rescan or restart the host.

**Builds are slow or antivirus scans every object file.**  
Add the `build` folder (and your JUCE checkout) to Windows Defender exclusions
for faster iteration.
