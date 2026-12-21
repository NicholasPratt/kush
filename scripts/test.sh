#!/bin/sh
# Runs Kush's tests, a process for each part so they finish together. Fails if any part does.
cd "$(dirname "$0")/.." || exit 1
logs=$(mktemp -d)
trap 'rm -rf "$logs"' EXIT
parts="Groove Session Export Loudness Playback Jam Couch Gamepad"
for part in $parts; do
    ( ./build/KushTests_artefacts/Release/KushTests "$part" > "$logs/$part" 2>&1; echo $? > "$logs/$part.exit" ) &
done
wait
failed=0
for part in $parts; do
    if [ "$(cat "$logs/$part.exit")" = 0 ]; then
        echo "ok      $part"
    else
        echo "FAILED  $part"
        grep '!!!' "$logs/$part" || tail -5 "$logs/$part"
        failed=1
    fi
done
exit $failed
