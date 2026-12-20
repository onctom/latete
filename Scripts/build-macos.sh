#!/usr/bin/env bash
#
# Configures and builds LaTete on macOS (VST3, AU and Standalone).
#
#   ./Scripts/build-macos.sh            # release build (universal)
#   ./Scripts/build-macos.sh dev        # debug build with preview tool and tests
#   ./Scripts/build-macos.sh xcode      # Xcode project (Debug)
#
set -euo pipefail

preset="${1:-release}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

if [[ -z "${JUCE_DIR:-}" && -d "$HOME/JUCE" ]]; then
    export JUCE_DIR="$HOME/JUCE"
fi

echo "==> Configuring preset '$preset' (JUCE_DIR=${JUCE_DIR:-FetchContent})"
cmake --preset "$preset"

echo "==> Building"
if [[ "$preset" == "xcode" ]]; then
    cmake --build --preset xcode --config Debug --parallel
else
    cmake --build --preset "$preset" --parallel
fi

if [[ "$preset" == "dev" ]]; then
    echo "==> Running tests"
    ctest --preset dev --output-on-failure
fi

echo "==> Done. Artefacts live in build/$preset/LaTete_artefacts/"
