#!/usr/bin/env bash
#
# Configures and builds LaTete on Linux.
#
#   ./Scripts/build-linux.sh            # release build (VST3 + Standalone)
#   ./Scripts/build-linux.sh dev        # debug build with preview tool and tests
#   ./Scripts/build-linux.sh linux-lv2  # release build plus LV2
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
cmake --build --preset "$preset" --parallel

if [[ "$preset" == "dev" ]]; then
    echo "==> Running tests"
    ctest --preset dev --output-on-failure
fi

echo "==> Done. Artefacts live in build/$preset/LaTete_artefacts/"
