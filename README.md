# Kush

A couch groovebox: make techno from the sofa with a game controller. Eight tracks, eight scenes, big
type, automatic saving and optional mouse controls. In the spirit of Music 2000 and Korg Gadget.

| Day | Night |
|---|---|
| ![Alien mushroom forest](docs/screenshots/0-title.png) | ![Neon skyline](docs/screenshots/0-night.png) |

Kush opens with a silent, looping light show inspired by [Acid Warp](https://eyecandyarchive.com/Acidwarp/).
The sky follows your computer’s local clock. The neon city fades into a mushroom forest from
6 to 8 am and returns from 5 to 7 pm, even if you leave the animation running all day.
Press **Y** or click **Full screen** to expand the light show. Press **A** or click the landscape to enter Scenes. **F11** toggles fullscreen anywhere.


Kush is a fork of [Hachi Studio](https://github.com/NicholasPratt/hachi-studio) and uses its audio
engine, synth, samplers and effects.

## Testing with a mouse

Click the page tabs, the controller prompts along the bottom, or **Play** and **Menu**.
In the menu, click the arrows to change values. Scroll or use the arrows at the top to see more rows.
Click outside to go back.

- **Scenes** — Click a track name to select it, or a grid cell to launch its scene. Right-click a track to mute.
  Click **Scene** or **Song** at the bottom to choose what plays.
- **Steps** — Click to toggle a hit or note. Drag across a row to paint drums or stretch a note.
  Right-click to change loudness. Scroll for more pitches and click a row label to audition it.
- **Jam** — Hold a pad to play. Scroll to change octaves or drum banks.
- **Sound** — Click a preset name to go forward, right-click to go back. Click the drum label to change pads.
  Drag a colored bar to shape the sound. The wheel adjusts the selected control.
- **Mix** — Drag faders vertically and pan labels horizontally. Click a track name to mute,
  right-click its strip to solo and click the Huge panel to toggle it.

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
| Click left / right stick | Undo / redo (on Scenes, Jam and drum tracks in Mix the right stick has its own job) |

The bottom of the screen always shows what the other buttons do.

- **Scenes** is the whole song as a grid. **A** plays a scene, coming in at the next bar. **X** mutes a
  track. Press **Y** on a clip to copy it and **Y** on an empty square to paste it. Copy drums to
  drums and pitched parts to pitched tracks. Hold **B** to clear. On a scene number, **Y** copies
  the whole scene to the next free column. On a scene's number, **X** sets how
  many times the song plays it. Click the right stick to switch **Start** between looping one **Scene** and
  playing the whole **Song**, scene after scene. Playing a scene with **A** goes back to **Scene**.
- **Steps** writes patterns. On drums, hold **A** and move to paint hits. On other tracks every row is in
  key: hold **A** and move across to stretch a note, or up and down to change it. **X** steps through
  normal, accent and quiet. **Y** rolls a new pattern that suits the track.
- **Jam** turns the D-pad and face buttons into eight pads, always in key. Click the right stick to
  record into the pattern as it loops. The left stick changes octave, or reaches the other drum pads.
- **Sound** picks from over 1,000 sounds and shapes them, with dirt, echo, reverb and **Duck**, which
  pumps the track against the kick.
- **Mix** has levels, pan, mute and solo. Press **B** for **Huge**. It balances bass and treble as
  you play, raises quiet passages and reins in loud ones. The peak limiter stays on in both modes.
  Your song remembers the switch and it applies to WAV exports too.

## Follow and mix a scene

In Song mode the header shows the playing scene and how many passes remain, including the current pass.
Each clip has its own playhead. You can move the selection without moving playback.
**Back** opens controls for the current page, track and scene. In Jam, use **- bar** and **+ bar**,
flick the left stick vertically or change **Jam loop** in the menu. The bar counter and strip follow
the selected pattern. Shortening a pattern trims notes, and **L3** undoes it.

On a drum track in **Mix**, press **R3** or choose **Drum mixer**. Pick a voice with up or down.
**A** cycles through level, pan, reverb, delay and distortion. Try distortion on the Kick row
for a harder attack. Each voice has its own drive, initially off, before pan and both sends.
The same distortion control is on **Sound** for the selected pad. Left and right adjust the selected value.
Press **X** to audition the voice or click its name. Drag across a value to set it directly.
**B** returns to the track mixer.

## Record a loop

Open **Back > Audio settings** and enable one input for mono or two for stereo. Kush uses the
first two enabled inputs. Use headphones so the metronome stays out of the microphone.

On Scenes, right-click the **Audio** square or select the column and open **Back**.
Choose **Record length** (1 to 64 bars), then **Record audio**. The scene starts with a
one-bar count-in. The input meter works during the count-in and the red bar shows recording
progress. Kush writes a 24-bit WAV into the song and plays the loop when the take finishes.
**Start** finishes early and **B** cancels. **L3** undoes a replacement. Recording replaces
the audio slot and leaves the instrument clips alone. Jam's **R3** still records notes.

## Add scene audio

Click **+** in the **Audio** row or select **Load audio** in the menu. Kush copies the file into
the song. Click the loaded slot or open **Audio playback**. Choose 1 to 64 bars to retrigger
at that interval, or go left from one bar to **Single play**. Single play starts once per scene
in the song, even across repeats. Returning to the scene or wrapping the transport starts it again.
Audio runs at its original speed. A shorter interval cuts the file and a longer one leaves silence.
**Remove audio** clears the slot. **L3** undoes the edit.

## Play a long lead over a short beat

Select the lead in **Steps**, press **Back** and move left or right on the row with the track name and **pattern**. Try eight bars. Leave the drums at one bar. Use **Edit bar** to jump to bar five and write an answer to the opening melody. With a mouse, use the **Length** and **Bar** arrows above the notes.

Each track in each scene can run from 1 to 64 bars. Extending a hand-written part repeats its notes. Shortening it trims the end. The longest part sets the scene length, including empty bars you leave for recording. Shorter parts loop independently and restart together at the scene boundary. For example, a three-bar phrase over an eight-bar lead plays twice and then plays its first two bars.

## Find a groove and build a song

![Groove browser](docs/screenshots/1-grooves.png)

Click **Grooves** or press **Back**, **Down**, **A**. Start from Scenes for the whole scene or Steps for one track. **X** switches between them. Use **LB/RB** for families, **Up/Down** for styles and **Left/Right** for variations. Triggers jump eight variations. **Y** picks a surprise. Press **Start** to listen, **A** to keep it or **B** to go back.

The 5,120 choices combine 80 original style templates with 64 rhythmic and melodic variations each. They use your sounds and key. Applying a groove on Scene 1 sets the song tempo to the displayed BPM. Later scenes keep the current tempo. Individual parts can repeat across variations. Rhythmic references include [UK garage](https://www.musicradar.com/how-to/uk-garage-tutorial), [Amapiano](https://articles.roland.com/production-hacks-creating-amapiano-tracks/) and [jungle and drum and bass](https://www.musicradar.com/how-to/program-6-different-jungle-6-dnb-grooves).

In Scenes, copy a groove with **Y** on its column header. Move to the top of a column and press **Up** again to cycle its section, or click the section label. Try a **Breakdown**, **Build** and **Drop** in successive columns. Generated parts adapt to the section and keep their lengths. Editing notes by hand protects that part from further section changes. Applying another groove replaces notes in the selected scope.

## Try it from the couch

On **Sound**, move up to the sound name. **X/Y** switch banks. Hold **A** while moving left or
right to listen, or hold **A** and tap **LB/RB** to skip 16 sounds. **B** picks a surprise from
the same bank and keeps your notes. Click the left stick to undo a sound change.

- Try **Pulse 16** on Drums or Perc. Hold **A** and move up or down to hear each part.
  **Bounce** changes how far the pitch drops and **Clang** adds a metallic edge.
- On any melodic track try **Pocket FM** for plucks, **Strings** for swelling chords or **Wub Bass**
  for a moving bassline. Hold a long bass note and adjust **Wub speed** to hear the rhythm change.
  Each new bank includes 256 variations generated from 16 families and 16 playing styles.
- Open **Back → Theme** and use left or right to switch between Kush, Ice Station, Solar Flare,
  After Hours, or Astral. The choice stays with the app.
- **Back → Tuning** changes the pitch of the song’s melodic instruments. Start at the default
  440 Hz and tap left twice for 432 Hz. Left and right cycle through 415, 424, 432, 436,
  440, 442, 444 and 448 Hz. Lower settings make the same notes sound a little deeper.
  Drums, breaks, note positions and tempo stay the same. Tuning is saved per song and applies
  to the live keys and the WAV export.

![Astral theme](docs/screenshots/11-astral.png)

### Break slicer

Select Drums or Perc, then **Back → Break slicer**. Try the built-in break or choose a file from
Music, Music/Kush or Downloads. Use left and right on Start and Length. Press **X** to listen before cutting. Hold **LB** for fine
adjustments or **RB** on Start to jump ten seconds. Select **Cut into 16 pads** to replace the
track's kit across your song and write the current scene's pattern. The cuts are equal in time.
Kush adjusts pitch to fit one bar at the current tempo, up to two octaves either way.

Press **Start** to listen, **Y** on Steps to remix and **L3** to undo. Jam plays slices 1–8,
then 9–16 when you move the left stick right from the centre octave. Cuts are stored in
Music/Kush/Slices. Keep that folder if you want to switch kits and undo back to your break.

### YouTube and MIDI

For audio you own or have permission to use, choose **Back → Import YouTube audio**.
Copy a YouTube link before opening the screen or type the video ID using the D-pad and **A**.
**X** deletes a character and **Y** imports. Kush saves a WAV under Music/Kush. Stay in the menu
on a drum track to open the slicer when it finishes. Public videos up to 20 minutes are supported,
with a 150 MB download limit. Access restrictions or site changes can prevent downloads.

The importer calls yt-dlp and FFmpeg, and yt-dlp needs Node for most videos. Run
`scripts/youtube.sh` (in Git Bash on Windows) to put yt-dlp in `build/youtube`, plus FFmpeg on
Windows. Run it again when imports stop working: YouTube changes often and yt-dlp keeps up. On macOS
and Linux, install FFmpeg and Node on the system. Kush also finds yt-dlp and FFmpeg on your PATH.
The local environment is for the app in this checkout's build folder.

Open **Back > Audio settings** to choose the audio device, channels, sample rate and buffer size.
Available choices depend on the driver.

For Mackie Control, pair a Bluetooth MIDI surface in Windows settings or use the Bluetooth MIDI
pairing panel on macOS. Select its ports under **Mackie input** and **Mackie output**.
Use the surface's MCU mode and keep **MIDI keyboard** on a separate input or Off.
Play and Stop control Kush transport. Record opens Jam and toggles pattern recording.

On macOS choose **Back → Pair Bluetooth MIDI** and connect in the system panel. That panel may
need a mouse. Select the paired device under **MIDI keyboard** with left or right. USB MIDI
works too. Play the selected track, or click the right stick in Jam to record the pitch and
velocity you play. Drums use MIDI notes 48–63. Select Off to disconnect.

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
- More drum kits, Windows and Linux builds
- The bootable USB version in `Linux/usb` still builds Hachi. Pointed at Kush, it would make any PC a groovebox.

## Third-party code

[Tracktion Engine](https://github.com/Tracktion/tracktion_engine) (GPLv3 or commercial), [JUCE](https://juce.com) (AGPLv3 or
commercial), [SDL3](https://libsdl.org) (zlib) and [Ultramaster KR-106](https://github.com/kayrockscreenprinting/ultramaster_kr106)
(GPLv3). The rest, including the CC0 samples, is listed in [docs/HACHI.md](docs/HACHI.md#third-party-code).
