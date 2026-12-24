# Kush

A couch groovebox: make techno from the sofa with a game controller. Eight tracks, eight scenes, big
type, automatic saving and optional mouse controls. In the spirit of Music 2000 and Korg Gadget.

**[Read the Online Manual (GitHub Pages)](https://nicholaspratt.github.io/kush/)** — also accessible in-app from **Back → Options → Online manual**.

| Day | Night |
|---|---|
| ![Alien mushroom forest](docs/screenshots/0-title.png) | ![Neon skyline](docs/screenshots/0-night.png) |

Kush opens with a silent, looping light show inspired by [Acid Warp](https://eyecandyarchive.com/Acidwarp/).
The sky follows your computer’s local clock. The neon city fades into a mushroom forest from
6 to 8 am and returns from 5 to 7 pm, even if you leave the animation running all day.
Press **Y** or click **Full screen** to expand the light show. Press **A** or click the landscape to open the composition library. **F11** toggles fullscreen anywhere.


Kush is a fork of [Hachi Studio](https://github.com/NicholasPratt/hachi-studio) and uses its audio
engine, synth, samplers and effects.

## Testing with a mouse

Click the page tabs, the controller prompts along the bottom, or **Play** and **Menu**.
In the menu, click the arrows to change values. Click a tab or use **LT / RT** to cycle through **Music**, **Slicer**, **Audio settings**, **Options** and **Song**.
Click outside to go back.

- **Scenes** — Click a track name on the left to open its options, or a grid cell to launch its scene. Right-click a track to mute.
  Click **Scene** or **Song** at the bottom to choose what plays.
- **Steps** — Click to toggle a hit or note. Drag across a row to paint drums or stretch a note.
  Right-click to change loudness in Wizard Mode or edit the note in Goblin Mode. Scroll for more pitches and click a row label to audition it.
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
| Back | Menu: tempo, swing, key, scale, song mode, songs, export |
| LT / RT | Previous / next page or menu tab |
| LB / RB | Previous / next track |
| D-pad or left stick | Move |
| Right stick | The track's filter: up and down opens and closes it, across adds resonance |
| Click left / right stick | Undo / redo (on Scenes, Steps, Jam and drum tracks in Mix the right stick has its own job) |

The bottom of the screen always shows what the other buttons do.

- **Scenes** is the whole song as a grid. **A** plays a scene, coming in at the next bar. **X** mutes a
  track. Press **Y** on a clip to copy it and **Y** on an empty square to paste it. Copy drums to
  drums and pitched parts to pitched tracks. Hold **B** to clear. On a scene number, **Y** copies
  the whole scene to the next free column. On a scene's number, **X** sets how
  many times the song plays it. Click the right stick to switch **Start** between looping one **Scene** and
  playing the whole **Song**, scene after scene. Playing a scene with **A** goes back to **Scene**.
- **Steps** writes patterns. On drums, hold **A** and move to paint hits. On melodic tracks Wizard Mode shows the notes in key and Goblin Mode shows all semitones.
  To edit, hold **A** and move across to stretch a note, or up and down to change it. In Wizard Mode, **X** steps through
  normal, accent and quiet. **Y** rolls a new pattern that suits the track.
  Click the right stick for **All bars**: the whole pattern at once with the playhead, and notes outside the key in red.
  The left stick (or a click) goes from bar to bar, left and right on the D-pad from note to note, up and down move one along the key, **X** grabs the note you just heard,
  **Y** finds the next off-key note, and **B** removes it.
- **Jam** turns the D-pad and face buttons into eight pads, always in key. Click the right stick to
  record into the pattern as it loops. The strip under the pads shows the loop's notes, with new ones in red
  as you play them, and pads light up as the loop plays their notes. The left stick changes octave (eight
  positions, remembered for each track), or reaches the other drum pads.
- **Sound** picks from over 1,500 sounds and shapes them, with dirt, echo, reverb and **Duck**, which
  pumps the track against the kick. Synths also have **Pump**, which dips the sound on every beat
  without needing a kick. **Pump rate** sets one beat, half a beat or two beats.
- **Mix** has levels, pan, mute and solo. Press **B** for **Huge**. It balances bass and treble as
  you play, raises quiet passages and reins in loud ones. The peak limiter stays on in both modes.
  Your song remembers the switch and it applies to WAV exports too.

## Follow and mix a scene

In Song mode the header shows the playing scene and how many passes remain, including the current pass.
Each clip has its own playhead. You can move the selection without moving playback.
**Back** opens Music. Press **LT** once to reach Song and adjust **Tempo**. With Tempo highlighted, tap **Y** on each beat. The second tap sets the BPM and further taps average the last four intervals.
In Jam, use **- bar** and **+ bar** or flick the left stick vertically. The bar counter and strip follow
the selected pattern. Shortening a pattern trims notes, and **L3** undoes it.

On a drum track in **Mix**, press **R3**. Pick a voice with up or down.
**A** cycles through level, pan, reverb, delay and distortion. Try distortion on the Kick row
for a harder attack. Each voice has its own drive, initially off, before pan and both sends.
The same distortion control is on **Sound** for the selected pad. Left and right adjust the selected value.
Press **X** to audition the voice or click its name. Drag across a value to set it directly.
**B** returns to the track mixer.

## Switch modules

In **Scenes**, move left past the first scene to the track headers. Use up and down to choose a track, then press **A** or click its name. **Module** is selected first. Use left and right to switch between
Instrument, Drums, Beat slicer and Looper. Each keeps its sound choice and patterns across
the eight scenes. Switching back restores the part. The mixer channel stays in place.
Each track is named after what plays in it, such as **Super Saw**, **Drum Kit**, **Karplus** or **Looper**. A second
track with the same instrument gets a number, as in **Super Saw 2**.

The track menu is where a slot's sound is chosen. **Module** comes first, then **Engine** (Super Saw, Phat Pulse,
String Machine, Karplus, Analog, Pocket FM...), **Type** (Bass, Leads, Stabs, Plucks, Keys, Pads, Strings...) and
**Preset**. Left and right step through each one and you hear the change straight away. Changing Engine keeps the
Type when it can. **A** on a row lists every choice at that level and marks the current one **Playing**. **B** returns
to the row. **A** on **Module** walks the whole way down: **Synth**, **Drums**, **Sampler**, **Slicer** or **Looper**,
then engine, type and sound.
In Steps, the selected pitch stays near the middle of the piano roll.

**Back → Options → Mode** switches between **Goblin Mode** (the default, fun & casual couch experience with instant reach-in depth) and **Wizard Mode** (every pro studio control).
Goblin Mode keeps the slicer focused on choosing, trimming and playing a beat, and launches **Goblin Quest** on first run (skippable anytime, replayable in **Back → Options → Intro quest**).
Wizard Mode adds control over cut points, voices and resolution, deep analog oscillators/LFOs, chromatic micro-editing, and custom stick automation routing.

## Record a loop

Open **Back → Audio settings → Audio device** and enable one input for mono or two for stereo. Kush uses the
first two enabled inputs. Use headphones so the metronome stays out of the microphone.

Choose the Looper module and press **Y** on its scene cell. You can also choose **Record loops** in its track
menu. The looper screen shows that scene's four layers and everything needed to record them.
Up and down choose a row, left and right change it, and **A** acts. **Y** records right away and **B** leaves.
Click a layer to mute it. A looper track's Steps, Jam and Sound pages show the same screen for the current scene.
Choose **Record length** (1 to 64 bars), then **Record audio**. The scene starts with a
one-bar count-in. The input meter works during the count-in and the red bar shows recording
progress. Kush writes a 24-bit WAV into the song and plays the loop when the take finishes.
**Start** finishes early and **B** cancels. **L3** undoes a replacement. Choose **Overdub** to add a take at the current loop length while earlier layers play.
There are four layers including the first take. Select a layer to mute or unmute it.
**Undo last layer** removes the newest take. **Record audio** and **Load audio** replace the stack.

## Add an audio file

Audio lives in Looper tracks like any other part. Make any of the eight tracks a Looper, open its screen
and choose **Load audio**. Kush copies the file into the song. Use **Audio playback**. Choose 1 to 64 bars to retrigger
at that interval, or go left from one bar to **Single play**. Single play starts once per scene
in the song, even across repeats. Returning to the scene or wrapping the transport starts it again.
Audio runs at its original speed. A shorter interval cuts the file and a longer one leaves silence.
**Remove audio** clears the scene's loop. **L3** undoes the edit.

Songs made with the old **Audio** row open with that audio in a Looper track. Kush uses an existing
Looper track, otherwise the last track. Its instrument and notes are kept, so switching its Module back restores them.

## Play a long lead over a short beat

Open the lead's track header in **Scenes** and set **Pattern length** to eight bars. Leave the drums at one bar. In **Steps**, use the **Length** and **Bar** arrows above the notes or click a miniature bar at the bottom right. The outline follows your selection. The highlighted bar and moving line follow playback.

In **Goblin Mode**, press **X** over a note or right-click it to edit pitch or pad, velocity, length and position, or duplicate the note. **Set as beat one** rotates the current pattern so the selected note starts on step one. Earlier notes wrap to the end. A sustained note crossing the new boundary is split into two notes. **L3** undoes the rotation.

Each track in each scene can run from 1 to 64 bars. Extending a hand-written part repeats its notes. Shortening it trims the end. The longest part sets the scene length, including empty bars you leave for recording. Shorter parts loop independently and restart together at the scene boundary. For example, a three-bar phrase over an eight-bar lead plays twice and then plays its first two bars.

## Rename a profile or song

In the library choose **Rename profile** for the active player, or select a composition and choose **Rename song**. Click the on-screen keys or move with the D-pad and press **A** to type. **X** erases, **Y** changes case, **Start** saves and **B** cancels. Names can have up to 32 characters. Profile names are display names, so changing one keeps the same folder.

## Join consecutive slots

On Scenes, double-tap **A** on the first scene header. Choose **Join slots**, adjust the range with Left and Right, then press **A**. Kush puts the sequence in the first slot, including repeats, and clears the other selected slots. **L3** undoes the join. The result uses the first scene?s key and section and each track?s first populated pattern?s shuffle. The maximum is 64 bars. Empty slots and slots with recorded audio cannot be joined.

## Find a groove and build a song

![Groove browser](docs/screenshots/1-grooves.png)

In Scenes, double-tap **A** on a column header or double-click its number, then select **Groove**. For one track, click **Grooves** in Steps. **X** switches between them. Use **LB/RB** for families, **Up/Down** for styles and **Left/Right** for variations. Triggers jump eight variations. **Y** picks a surprise. Press **Start** to listen, **A** to keep it or **B** to go back.

The 5,120 choices combine 80 original style templates with 64 rhythmic and melodic variations each. They use your sounds and key. Applying a groove on Scene 1 sets the song tempo to the displayed BPM. Later scenes keep the current tempo. Individual parts can repeat across variations. Rhythmic references include [UK garage](https://www.musicradar.com/how-to/uk-garage-tutorial), [Amapiano](https://articles.roland.com/production-hacks-creating-amapiano-tracks/) and [jungle and drum and bass](https://www.musicradar.com/how-to/program-6-different-jungle-6-dnb-grooves).

In Scenes, copy a groove with **Y** on its column header. Move to the top of a column and press **Up** again to cycle its section, or click the section label. Try a **Breakdown**, **Build** and **Drop** in successive columns. Generated parts adapt to the section and keep their lengths. Editing notes by hand protects that part from further section changes. Applying another groove replaces notes in the selected scope.

## Automation

The **Auto** page, after Mix, puts the selected track's most-automated controls on the thumb sticks. The right stick
moves the filter: **Brightness** up and down and **Bite** across on synths, or the channel's **High cut** and **Low cut**
on drums, samplers and slicers. The left stick moves **Echo** up and down and **Reverb** across. Push further to move
faster. Each control stays where you leave it, so you can play with a sound and hear the change straight away.

Press **Y** to record, then **Start**. While the scene loops, whatever you move is written into that scene's part
step by step, and plays back on every pass after you let go. Moving a stick over recorded moves replaces them as the
playhead passes. **Y** again stops recording, and **L3** undoes the whole take. Up and down choose a stick, **X**
clears what's recorded for it in this scene, and holding **A** plays the sound. Each scene keeps its own moves, so a
breakdown can sweep while the drop stays open.

In **Goblin Mode**, left and right choose what each stick direction moves: any control on the track's Sound page,
including the deeper ones, or a single drum pad's controls such as **Pad 2 Tone**. Wizard Mode keeps the usual four.

## Try it from the couch

**Sound** only shapes the sound; choose it, or change the slot's module, in the track menu. Hold **A** to hear it.
On a drum track, left and right on the name pick the pad to shape. **B** on a control returns it to zero.

In **Goblin Mode** the Sound page goes deeper, depending on the slot:

- **Analog:** the voice itself: saw, pulse, pulse width and its source, sub, noise, range, low cut, key follow,
  envelope invert and type, the filter LFO, vibrato, LFO rate, delay and shape, voices, chorus and hiss.
- **Drum Kit and Slicer:** each pad's channel in the drum mixer (attack, choke, reverb and echo sends), plus the kit's
  volume and touch. On a Slicer track each pad is one slice of the break.
- **Sampler:** fine tune, start, loop, loop start, touch and volume.
- **Pocket engines** (Super Saw, Phat Pulse, String Machine, Karplus, Pocket FM, Strings, Wub): their volume.

- Try **Pulse 16** on Drums or Perc. Hold **A** and move up or down to hear each part.
  **Bounce** changes how far the pitch drops and **Clang** adds a metallic edge.
- On any melodic track try **Pocket FM** for plucks, **Strings** for swelling chords or **Wub Bass**
  for a moving bassline. Hold a long bass note and adjust **Wub speed** to hear the rhythm change.
  Each new bank includes 256 variations generated from 16 families and 16 playing styles.
- Melodic banks are grouped by type: **Pumping**, **Bass**, **Leads**, **Stabs**, **Plucks**, **Keys**, **Pads**,
  **Strings** and more. Each type mixes engines. **Super Saw** stacks seven detuned saws (**Detune**, **Width**).
  **Phat Pulse** layers two drifting pulses over a sub (**Motion**, **Sub**). **String Machine** runs octave
  saws through an ensemble (**Octaves**, **Ensemble**). **Karplus** plucks a modelled string (**Ring**, **Pick**).
  Each recipe has Bright, Dark, Wide, Soft, Tight, Long and Hollow versions, plus a ready-pumped
  version in **Pumping**.
- Open **Back → Options → Theme** and use left or right to switch between Kush, Ice Station, Solar Flare,
  After Hours, or Astral. The choice stays with the app.
- **Back → Music → Tuning** changes the pitch of the song’s melodic instruments. Start at the default
  440 Hz and tap left twice for 432 Hz. Left and right cycle through 415, 424, 432, 436,
  440, 442, 444 and 448 Hz. Lower settings make the same notes sound a little deeper.
  Drums, breaks, note positions and tempo stay the same. Tuning is saved per song and applies
  to the live keys and the WAV export.

![Astral theme](docs/screenshots/11-astral.png)

### Break slicer

On any track, choose **Back → Slicer → Break slicer**. Try the built-in beat or select a file
from Music, Music/Kush or Downloads. Press **X** to preview, then **Cut into 16 pads** to
switch the track to the slicer and write the selected scene's pattern.

For files, adjust **Start** and **Finish**. Hold **LB** for fine trim or **RB** for coarse trim.
For recordings over 32 seconds, **Move window** shifts the whole selection.
Kush estimates the number of four-beat bars from the repeating attacks and song tempo.
Adjust **Bars** if the estimate sounds too fast or slow. **Pitch** offsets the fitted speed
by up to an octave. Total playback speed is limited to a quarter through four times the original.

Goblin Mode lets you snap cuts to nearby transients or use 16 equal divisions. In **Mono**,
each pad cuts off the last one. **Poly** lets different pads overlap. **12-bit** reduces
amplitude resolution while keeping the sample rate. These settings are applied when you cut.

Press **Start** to listen, **Y** on Steps to remix and **L3** to undo. Jam plays slices 1–8,
then 9–16 when you move the left stick right from the centre octave. Cuts are stored in
Music/Kush/Slices. Keep that folder if you want to switch kits and undo back to your break.

### YouTube and MIDI

For audio you own or have permission to use, choose **Back → Slicer → Import YouTube audio**.
Copy a YouTube link before opening the screen or type the video ID using the D-pad and **A**.
**X** deletes a character and **Y** imports. Kush saves a WAV under Music/Kush. Stay on the Slicer tab to open the slicer when it finishes. Public videos up to 20 minutes are supported,
with a 150 MB download limit. Access restrictions or site changes can prevent downloads.

The importer calls yt-dlp and FFmpeg, and yt-dlp needs Node for most videos. Run
`scripts/youtube.sh` (in Git Bash on Windows) to put yt-dlp in `build/youtube`, plus FFmpeg on
Windows. Run it again when imports stop working: YouTube changes often and yt-dlp keeps up. On macOS
and Linux, install FFmpeg and Node on the system. Kush also finds yt-dlp and FFmpeg on your PATH.
The local environment is for the app in this checkout's build folder.

Open **Back → Audio settings → Audio device** to choose the audio device, channels, sample rate and buffer size.
Available choices depend on the driver.

For Mackie Control, pair a Bluetooth MIDI surface in Windows settings or use the Bluetooth MIDI
pairing panel on macOS. Select its ports under **Mackie input** and **Mackie output**.
Use the surface's MCU mode and keep **MIDI keyboard** on a separate input or Off.
Play and Stop control Kush transport. Record opens Jam and toggles pattern recording.

On macOS choose **Back → Audio settings → Pair Bluetooth MIDI** and connect in the system panel. That panel may
need a mouse. Select the paired device under **MIDI keyboard** with left or right. USB MIDI
works too. Play the selected track, or click the right stick in Jam to record the pitch and
velocity you play. Drums use MIDI notes 48–63. Select Off to disconnect.

In the menu, **Play** switches between looping one scene and playing the whole song. **Feel the kick**
rumbles the controller on every kick drum.

Choose **Switch or add profile** to create a numbered player or switch libraries. Scroll with the D-pad or mouse wheel. Select a composition to open, duplicate or archive it. **View archive** lets you restore songs. Choose **New composition** to start in Scenes. Return with **Back ? Song ? Profiles and compositions**.

Songs name and save themselves in `Documents/Kush Songs` for Default or `Documents/Kush Profiles/Player N` for other players. Exports go to `Music/Kush`.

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
