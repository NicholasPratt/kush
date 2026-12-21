#!/bin/sh
# Sets up what Back -> Import YouTube audio needs, in build/youtube where Kush looks first:
# yt-dlp (with its YouTube helper) in a Python environment, and on Windows a copy of FFmpeg.
# Run it again to update yt-dlp, which needs keeping current as YouTube changes.
set -eu
cd "$(dirname "$0")/.."
env=build/youtube

case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) windows=1; bin=$env/Scripts ;;
    *)                    windows=0; bin=$env/bin ;;
esac

if [ ! -x "$bin/python" ] && [ ! -x "$bin/python.exe" ]; then
    # On Windows the py launcher finds python.org's Python, not an MSYS2 one with a different layout.
    if [ $windows = 1 ] && command -v py >/dev/null; then py -3 -m venv "$env"
    else python3 -m venv "$env"
    fi
fi
"$bin/python" -m pip install --quiet --disable-pip-version-check -U yt-dlp yt-dlp-ejs
echo "yt-dlp $("$bin/yt-dlp" --version)"

if [ $windows = 1 ]; then
    if [ ! -f "$bin/ffmpeg.exe" ]; then
        echo "Downloading FFmpeg..."
        zip=$env/ffmpeg.zip
        curl -fL --progress-bar -o "$zip" \
            https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip
        unzip -q -j -o "$zip" '*/bin/ffmpeg.exe' '*/bin/ffprobe.exe' -d "$bin"
        rm "$zip"
    fi
    echo "FFmpeg in $bin"
elif command -v ffmpeg >/dev/null; then
    echo "FFmpeg at $(command -v ffmpeg)"
else
    echo "FFmpeg is missing: brew install ffmpeg (macOS) or sudo apt install ffmpeg (Linux)"
    exit 1
fi

# yt-dlp runs YouTube's JavaScript with Node. Without it some videos won't download.
if command -v node >/dev/null; then
    echo "Node at $(command -v node)"
else
    echo "Node is missing. Most imports need it: https://nodejs.org or brew install node"
fi
