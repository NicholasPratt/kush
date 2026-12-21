#!/bin/sh
# Fetches Tracktion Engine, JUCE and SDL3 at the versions Kush is pinned to, and applies the patches
# in patches/. Safe to run again: what's already there is left alone.
set -eu
cd "$(dirname "$0")/.."

git submodule update --init ThirdParty/SDL
git submodule update --init tracktion_engine
# Tracktion's own JUCE submodule uses an SSH address; fetch it over HTTPS instead.
git -C tracktion_engine config submodule.modules/juce.url https://github.com/juce-framework/JUCE.git
git -C tracktion_engine submodule update --init modules/juce

apply_patch() {   # <folder> <patch>
    if git -C "$1" apply --reverse --check "$2" 2>/dev/null; then
        echo "$1: already patched"
    else
        git -C "$1" apply "$2"
        echo "$1: patched"
    fi
}
apply_patch tracktion_engine "$PWD/patches/tracktion_engine.patch"
apply_patch tracktion_engine/modules/juce "$PWD/patches/juce.patch"
