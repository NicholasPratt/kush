# Kush

A couch groovebox: make techno from the sofa with a game controller. Eight tracks, eight scenes, big
type, and no mouse, dialogs or save button. In the spirit of Music 2000 and Korg Gadget.

![Scenes](docs/screenshots/1-scenes.png)

Kush is a fork of [Hachi Studio](https://github.com/NicholasPratt/hachi-studio) and uses its audio
engine, synth, samplers and effects.

## Playing it

Works with Xbox, PlayStation, Switch and most other controllers, wired or Bluetooth. Plug in more than
one and they all control the same session.

| Everywhere | |
|---|---|
| Start | Play / stop |
| Back | Menu: tempo, swing, key, scale, pattern length, song mode, songs, export |
| LT / RT | Previous / next page |
| LB / RB | Previous / next track |
| D-pad or left stick | Move |
| Right stick | The track's filter: up and down opens and closes it, across adds resonance |
| Click left / right stick | Undo / redo |

The bottom of the screen always shows what the other buttons do.

- **Scenes** is the whole song as a grid. **A** plays a scene, coming in at the next bar. **X** mutes a
  track, **Y** copies a scene to the next free one, holding **B** clears. On a scene's number, **X** sets how
  many times the song plays it.
- **Steps** writes patterns. On drums, hold **A** and move to paint hits. On other tracks every row is in
  key: hold **A** and move across to stretch a note, or up and down to change it. **X** steps through
  normal, accent and quiet. **Y** rolls a new pattern that suits the track.
- **Jam** turns the D-pad and face buttons into eight pads, always in key. Click the right stick to
  record into the pattern as it loops. The left stick changes octave, or reaches the other drum pads.
- **Sound** picks from over 100 sounds and shapes them, with dirt, echo, reverb and **Duck**, which
  pumps the track against the kick.
- **Mix** is levels, pan, mute and solo.

In the menu, **Play** switches between looping one scene and playing the whole song. **Feel the kick**
rumbles the controller on every kick drum.

Songs name and save themselves, in `Documents/Kush Songs`. Exports go to `Music/Kush`.

**No controller?** Arrows move; A, B, X, Y are themselves; Q / W are LB / RB; 1 / 2 are LT / RT; Space is
Start; Esc is Back; U and R click the sticks; I J K L is the right stick.

## Building

Needs CMake 3.22+ and clang 16 or newer (Xcode 16, or `brew install llvm`). Ninja is used if it's there.

```bash
scripts/bootstrap.sh   # fetches Tracktion Engine, JUCE and SDL3, and patches the first two
scripts/build.sh       # builds the app and its tests into build/
scripts/test.sh        # runs the tests
open build/Kush_artefacts/Release/Kush.app
```

`Kush --snapshots <folder>` draws every page to a PNG without touching your songs. The engine's own tests
still build: `cmake --build build --target HachiStudioTests`.

Kush has only been built and run on an Intel Mac so far.

## How it fits together

```
Source/Kush/
  Groove       the song as plain data: scenes, patterns, notes, and the pattern roller
  Session      plays a Groove through the engine; undo, sounds, saving, export
  Sounds       the sound list
  Gamepad      controllers, through SDL3
  Couch        what each button does on each page (no drawing, so it can be tested)
  CouchView    the screen
Source/Audio, Model, Project    Hachi's engine
Source/UI                       Hachi's desktop interface: used by the engine's tests, not by Kush
```

`Source/Model/AppIdentity.h` holds the app's name and folders, so Kush and Hachi never share files.

To bring in engine fixes from Hachi: `git fetch hachi && git merge hachi/main`, after
`git remote add hachi https://github.com/NicholasPratt/hachi-studio.git`.

## Next

- Record your own samples (the engine can; Kush keeps inputs closed so Bluetooth headphones stay in stereo)
- Record filter sweeps into the pattern
- More drum kits, a hand-made icon, Windows and Linux builds
- The bootable USB version in `Linux/usb` still builds Hachi. Pointed at Kush, it would make any PC a groovebox.

## Third-party code

[Tracktion Engine](https://github.com/Tracktion/tracktion_engine) (GPLv3 or commercial), [JUCE](https://juce.com) (AGPLv3 or
commercial), [SDL3](https://libsdl.org) (zlib) and [Ultramaster KR-106](https://github.com/kayrockscreenprinting/ultramaster_kr106)
(GPLv3). The rest, including the CC0 samples, is listed in [docs/HACHI.md](docs/HACHI.md#third-party-code).
