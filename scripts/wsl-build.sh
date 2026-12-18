#!/usr/bin/env bash
# Builds and tests Aurora Reverb inside WSL (Ubuntu), without touching Windows security.
#
#   From Windows (repo root):   wsl -d Ubuntu-24.04 -- bash scripts/wsl-build.sh
#
#   1. installs the Linux build dependencies (first run only)
#   2. builds the DSP tests, the offline renderer and the Standalone app
#   3. runs the DSP tests
#   4. renders the demo through every preset into <repo>/renders/*.wav
#
# Then, to open the UI:  bash scripts/wsl-build.sh --run
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$HOME/aurora-build"          # Linux filesystem: much faster than /mnt/d
STANDALONE="$BUILD/AuroraReverb_artefacts/Release/Standalone/Aurora Reverb"

if [[ "${1:-}" == "--run" ]]; then
    exec "$STANDALONE"
fi

if ! dpkg -s libxi-dev >/dev/null 2>&1; then
    echo "==> Installing build dependencies (sudo password = your Ubuntu password)"
    sudo apt-get update
    sudo apt-get install -y build-essential cmake git pkg-config \
        libasound2-dev libasound2-plugins libfreetype-dev libfontconfig1-dev \
        libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
        libxrandr-dev libxrender-dev libxi-dev libgl1-mesa-dev libegl-dev \
        fonts-noto-core
fi

# WSLg exposes a PulseAudio server: route ALSA (used by JUCE) to it
if [[ ! -f "$HOME/.asoundrc" ]]; then
    printf 'pcm.!default pulse\nctl.!default pulse\n' > "$HOME/.asoundrc"
fi

if [[ ! -f "$REPO/libs/JUCE/CMakeLists.txt" ]]; then
    git clone --depth 1 --branch "${JUCE_TAG:-9.0.7}" https://github.com/juce-framework/JUCE.git "$REPO/libs/JUCE"
fi

echo "==> Configuring"
cmake -S "$REPO" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release

echo "==> Building"
cmake --build "$BUILD" -j"$(nproc)" --target AuroraDspTests AuroraRender AuroraReverb_Standalone

echo "==> DSP tests"
"$BUILD/AuroraDspTests" || echo "!! some DSP tests failed (see above)"

echo "==> Rendering presets to $REPO/renders"
"$BUILD/AuroraRender" - "$REPO/renders"

echo
echo "Done. Listen to the WAV files in renders\\ from Windows."
echo "Open the plugin UI with:  wsl -d Ubuntu-24.04 -- bash \"$REPO/scripts/wsl-build.sh\" --run"
