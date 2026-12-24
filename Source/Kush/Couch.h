#pragma once

#include "Gamepad.h"
#include "Breaks.h"
#include "Onboarding.h"
#include "Session.h"

namespace Kush
{
    struct TapTempo
    {
        // Keep the latest four beat intervals. Zero means we need another tap.
        int tap(double milliseconds);
        std::vector<double> times;
    };

    /**
        What the controller does: the pages, their cursors, and what each button means on them.
        Nothing here draws (that's CouchView), so all of it can be tested by pressing buttons.

        The same everywhere: Start plays, Back opens the menu, the triggers turn pages, the
        bumpers change track, the left stick (clicked) undoes, and the right stick is the filter.
    */
    class Couch
    {
    public:
        explicit Couch(Session&);
        ~Couch() { previewBreak(false); }

        enum class Page { Scenes, Steps, Jam, Sound, Mix, Auto };
        static constexpr int kPages = 6;
        static const char* nameOf(Page);

        void showLibrary();
        void button(Button, bool down);
        /** Call at the screen's rate: held buttons repeat, sticks move, recordings land. */
        void tick(double seconds, const Sticks&);

        Page page() const { return currentPage; }
        int track() const { return currentTrack; }
        bool isDrums() const { return session.getGroove().tracks[(size_t) currentTrack].drums; }
        // Scenes page
        int sceneCursor() const { return sceneColumn; }
        bool onSceneHeader() const { return header; }
        // Steps page
        int playbackPitch(int pitch) const;
        juce::String partOctaveLabel() const;
        int cursorStep() const { return step; }
        int cursorPitch() const { return isDrums() ? kFirstDrumNote + drumRow : pitches[(size_t) currentTrack]; }
        /** Steps, zoomed out: every bar of the pattern at once, moving from note to note to find and fix wrong ones. */
        bool isOverview() const { return overview && currentPage == Page::Steps && !isLooper(); }
        void toggleOverview();
        /** How many bars All bars draws side by side. */
        static int barsPerLine(int bars) { return bars <= 16 ? juce::jmin(4, bars) : 8; }
        /** Goes to a bar, and to its first note if it has one. */
        void selectBar(int bar);
        const Note* selectedNote() const { return pattern().covering(step, cursorPitch()); }
        void selectNote(const Note&);
        bool isOutOfKey(int pitch) const { return !isDrums() && !session.getGroove().sceneKey(session.getScene()).contains(pitch); }
        // Jam page: eight pads, on the D-pad and the face buttons
        static constexpr std::array<Button, 8> kJamButtons { Button::Left, Button::Down, Button::Up, Button::Right,
                                                             Button::X, Button::A, Button::Y, Button::B };
        int jamPitch(int pad) const;
        /** Each track remembers its own. On drums, 1 is the kit's other eight pads. */
        int jamOctave() const { return jamOctaves[(size_t) currentTrack]; }
        void shiftJamOctave(int by);
        /** How the loop is playing a pad: 1 as its note starts, fading to a half as it ends, or 0. A note
            outside the pads' octave shows on the pad of the same name, with how many octaves away it is. */
        struct PadGlow { float level = 0; int octaves = 0; };
        std::array<PadGlow, 8> jamGlow() const;
        /** Notes played into this track's pattern that aren't written yet: still held, or only just let go. */
        std::vector<Note> notesBeingRecorded(int scene) const;
        bool isJamPadDown(int pad) const { return jamHeld[(size_t) pad] >= 0; }
        void midiNote(int pitch, int velocity);
        void releaseMidi();
        bool midiDown(int pitch) const { return midiHeld[(size_t) pitch] >= 0; }
        juce::String midiName;
        std::function<void(int)> selectMidi;
        std::function<void()> pairMidi, audioSettings, loadAudio;
        /** True when this track is a Looper with a Guitar, Bass, or Vocal rig that shapes sound on the Sound page. */
        bool hasLooperRigControls() const { return isLooper() && session.looperRig(currentTrack) != LooperRig::Clean; }
        /** The looper screen is showing: opened for one scene, or a looper track's Steps, Jam or Clean Sound page. */
        bool loopPage() const
        {
            return (looperOpen && isLooper())
                || (isLooper() && currentPage != Page::Scenes && currentPage != Page::Mix && currentPage != Page::Auto
                    && !(currentPage == Page::Sound && hasLooperRigControls()));
        }
        int targetScene() const
        {
            if (looperOpen) return looperScene;
            if (currentPage == Page::Scenes) return sceneColumn;
            if (currentPage == Page::Jam && session.isSongMode())
                return menuOpen ? jamMenuScene : session.position().scene;
            return session.getScene();
        }
        juce::String clipAction() const;
        bool isRecording() const { return recording; }
        void toggleRecording();
        void openDrumVoices();
        void undoAction();
        void redoAction();
        void onSoundControlTweak() { notifyQuest(quest.onSoundTweak()); }
        // Sound page: row 0 is the sound itself, then the macros
        int soundRow() const { return macroRow; }
        // Mix page: sends & insert FX rack drawer per track
        bool isMixRackOpen() const { return mixRack; }
        int mixRackCursor() const { return mixRackRow; }
        void openMixRack(int row = 0) { mixRack = true; mixRackRow = juce::jlimit(0, 1 + Session::kMixFxSlots, row); }
        void closeMixRack() { mixRack = false; }

        // Auto page: the sticks move controls of the selected track, and can record the moves into the scene.
        static constexpr int kAxes = 4;   // left stick across, left up and down, right across, right up and down
        static const char* axisName(int axis);
        /** The control a stick direction moves on this track: fixed in Wizard Mode, chosen in Goblin Mode. */
        juce::String axisControl(int axis);
        int autoRow() const { return autoCursor; }
        bool isAutoArmed() const { return armed; }
        /** How far a stick direction is pushed, -1 to 1, and whether it is moving its control. */
        float stickPush(int axis) const;
        bool isAxisTouched(int axis) const { return touchedFor[(size_t) axis] > 0; }
        /** The scene the Auto page shows and records into. */
        int autoScene() const { return session.isPlaying() ? session.position().scene : session.getScene(); }
        static constexpr const char* themes[] {
            "Kush", "Ice Station", "Solar Flare", "After Hours", "Astral",
            "Acid Warp", "Blacklight", "Mycelium", "Vaporwave", "420 Haze", "Phosphor", "Daytripper"
        };
        static constexpr const char* visualModes[] { "Off", "Chill", "Deep" };
        int theme() const { return themeIndex; }
        int visualMode() const { return visualModeIndex; }
        float visualIntensity() const { return visualModeIndex == 0 ? 0.0f : visualModeIndex == 1 ? 1.0f : 1.55f; }
        /** Wizard Mode is the deep pro studio mode (every control). Goblin Mode (the default) keeps couch jamming fun & immediate. */
        bool isAdvanced() const { return advanced; }
        /** True when Wizard Mode (deep pro mastery) is active; false when Goblin Mode (default casual couch fun) is active. */
        bool isWizard() const { return advanced; }
        bool isGoblin() const { return !advanced; }
        void toggleMode();

        // Gamified interactive onboarding ("Goblin Quest") — skippable and replayable anytime
        const GoblinQuest& onboarding() const { return quest; }
        bool isQuestVisible() const { return quest.isVisible(); }
        void startQuest();
        void skipQuest();
        static constexpr const char* kManualUrl = "https://nicholaspratt.github.io/kush/";

        // Menu
        bool isBreak() const { return session.getGroove().tracks[(size_t) currentTrack].sound.startsWith("Break "); }
        const Breaks* slicer() const { return slicing ? &cuts : nullptr; }
        const VideoImport* videoEntry() const { return typing ? &video : nullptr; }
        bool isMenuOpen() const { return menuOpen; }
        struct MenuItem { juce::String name, value; std::function<void(int)> change; std::function<void()> choose; };
        std::vector<MenuItem> menuItems();
        int menuRow() const { return menuCursor; }
        /** The looper screen's rows: recording, layers and playback for the track (or scene audio) in the target scene. */
        std::vector<MenuItem> looperItems();
        int loopRow() const { return loopCursor; }
        /** Shows the looper screen for the selected track in one scene. B leaves it. */
        void openLooper(int scene);
        juce::String menuTitle() const { if (library) return libraryTitle(); return pickLevel > 0 ? (pickLevel == 1 ? juce::String("Choose an instrument") : pickLevel == 2 ? pickKind + (pickKind == "Looper" ? "  /  Rigs" : "  /  Engines") : pickLevel == 3 ? pickEngine + (pickKind == "Looper" ? "  /  Presets" : "  /  Types") : pickEngine + "  /  " + pickType) : noteMenu ? "Note  /  Step " + juce::String(step + 1) : trackMenu && !slicing ? session.mixer(currentTrack).name + (isLooper() ? "  /  Looper  /  Scene " + juce::String(targetScene() + 1) : juce::String("  /  Track options")) : sceneMenu ? "Scene " + juce::String(sceneColumn + 1) : typing ? "YouTube   /   Enter video ID" : slicing ? "Break slicer" : choosingSong ? "Open a song" : juce::String(nameOf(currentPage)) + "  /  " + session.mixer(currentTrack).name + "  /  Scene " + juce::String(targetScene() + 1); }

        struct Hint { Button button; juce::String text; };
        std::vector<Hint> hints();

        /** A short message for the screen, until it fades. */
        juce::String message() const { return messageLeft > 0 ? messageText : juce::String(); }
        void say(const juce::String&);
        /** How far a held B is towards clearing something: 0 to 1. */
        double clearProgress() const { return clearing ? juce::jlimit(0.0, 1.0, clearHeld / kClearSeconds) : 0.0; }

        std::function<void(float strength, int ms)> onRumble;
        std::function<void()> onQuit, onToggleFullScreen;
        /** Visual feedback hook: "roll", "surprise", "jam:<pad>", "huge". Purely cosmetic. */
        std::function<void(const juce::String&)> onFlourish;

        static constexpr double kRepeatDelay = 0.35, kRepeatRate = 0.09, kClearSeconds = 0.6;

    private:
        friend class CouchView;
        enum class GrooveScope { OneTrack, FullScene, FullSong };
        bool browsing = false, wasPlaying = false, wasSong = false;
        GrooveScope grooveScope = GrooveScope::FullScene;
        double savedBpm = 130.0;
        int preset = 0;
        Scene candidate;
        void openGrooves();
        void selectGroove(int);
        void finishGrooves(bool apply);
        void changeSection(int by);
        /** Start plays the scenes in order, or loops the one that's chosen. */
        void playSong(bool);
        void transposePart(int by);
        void resizePattern(int by);
        void press(Button);
        void release(Button);
        void move(int dx, int dy);
        void moveInSteps(int dx, int dy);
        void turnPage(int by);
        void changeTrack(int by);
        void pressScenes(Button);
        void pressSteps(Button);
        void pressOverview(Button);
        void moveInOverview(int dx, int dy);
        void removeSelected();
        void pressSound(Button);
        void pressMix(Button);
        void pressAuto(Button);
        void tickAutomation(double seconds, const Sticks&);
        void commitTake();
        void clearHeldThing();
        void placeOrGrab();
        void paint();
        void preview(int pitch, int velocity);
        void stopPreview();
        void letGo();
        void jam(int pad, bool down);
        void rollPattern();
        void tickRecording(double seconds);
        void tickRumble();
        void tickSaving(double seconds);
        void openSong(const juce::File&);
        void exportSong();
        bool saveNow();
        const Pattern& pattern() const;
        /** Edits the pattern under the cursor; edits made during one hold of A are one undo step. */
        void editPattern(const std::function<void(Pattern&)>&);

        Session& session;
        juce::Random random;
        Page currentPage = Page::Scenes;
        int currentTrack = 0, sceneColumn = 0, step = 0, drumRow = 0, macroRow = 0;
        std::array<int, kTracks> jamOctaves {};
        std::array<int, kTracks> pitches {};
        bool header = false, voices = false, copiedDrums = false, lengthMoved = false;
        bool mixRack = false, mixPanned = false, mixArmedRack = false;
        int mixRackRow = 0;
        static constexpr int voiceColumns = 5;
        int recordBars = 1;
        bool advanced = false;
        std::unique_ptr<juce::ResamplingAudioSource> previewSource;
        juce::AudioSourcePlayer previewPlayer;
        bool looperOpen = false;   // the looper screen, opened for looperScene from Scenes or the track menu
        int looperScene = 0, loopCursor = 0;
        // The sound browser in the track menu: 1 engines, 2 an engine's types, 3 the sounds of one type.
        int pickLevel = 0;
        juce::String pickKind, pickEngine, pickType;
        std::vector<MenuItem> pickerItems();
        void openPicker(int level);
        int pickBase = 1, pickReturnRow = 0;   // where the browser was opened: B there returns to that track menu row
        /** Engine (2), type (3) or preset (4) rows of the track menu: the next or previous one, heard at once. */
        void stepSound(int level, int by);
        void audition(const Sound&);
        void closePickerLevel();
        juce::String kindOfTrack() const;   // Synth, Drums, Sampler, Slicer or Looper
        static juce::StringArray enginesOfKind(const juce::String& kind);
        bool isLooper() const { return session.getGroove().tracks[(size_t) currentTrack].module() == Module::Looper; }
        int loopLane() const { return currentTrack; }
        int voiceControl = 0, copiedOctave = 0, jamMenuScene = 0;
        std::optional<Pattern> clipboard;

        std::array<bool, kButtons> down {};
        GoblinQuest quest;
        void notifyQuest(bool completed);
        // Auto page
        std::array<std::array<juce::String, kAxes>, kTracks> chosenAxes {};
        int autoCursor = 0;
        bool armed = false;
        Sticks lastSticks;
        std::array<double, kAxes> touchedFor {};
        /** Moves recorded since the last write into the song: one lane per control, -1 where untouched. */
        struct MoveTake
        {
            int scene = -1, track = -1, lastStep = -1;
            std::map<juce::String, std::vector<float>> lanes;
            bool joined = false;   // later writes of one recording undo together
        } moves;
        int repeating = -1;       // the direction being held, as a Button
        double repeatIn = 0;
        int stickDirection = -1;

        bool stroke = false, strokeEdited = false;    // A is held on the Steps page
        bool erasing = false, grabbed = false, grabbedNew = false, grabbedMoved = false;
        int grabStep = 0;
        int previewTrack = -1, previewPitch = 0;
        double previewLeft = 0;

        bool clearing = false;
        double clearHeld = 0;

        std::array<int, 128> midiHeld;
        std::array<int, 128> midiOutput {};
        std::array<int, 8> jamOutput {};
        void recordNote(int pitch, int velocity);
        struct Take { int track, pitch, step, scene, velocity; double held = 0; bool released = false; };
        std::vector<Take> takes;
        std::array<int, 8> jamHeld;   // the pitch each pad is playing, or -1
        int jamTrack = 0;
        bool recording = false, octaveMoved = false, overview = false, barMoved = false;

        Breaks cuts;
        VideoImport video;
        bool typing = false, slicing = false;
        void chop();
        void previewBreak(bool);
        bool noteMenu = false, sceneMenu = false, trackMenu = false, trackHeader = false;
        int tappedHeader = -1;
        TapTempo tempoTaps;
        bool tempoSelected() const { return showingTabs() && menuTab == MenuTab::Song && menuCursor == 0; }
        double tapTime = 0;
        bool menuOpen = false, choosingSong = false;
        int themeIndex = 0;
        int visualModeIndex = 1;
        enum class MenuTab { Music, Audio, Devices, Options, Song };
        static constexpr const char* tabNames[] = { "Music", "Slicer", "Audio settings", "Options", "Song" };
        MenuTab menuTab = MenuTab::Music;
        bool showingTabs() const { return menuOpen && !noteMenu && !trackMenu && !sceneMenu && !typing && !slicing && !choosingSong && !browsing; }
        int menuCursor = 0;
        bool library = false, profiles = false, archived = false;
        enum class Rename { None, Profile, Song };
        Rename renaming = Rename::None;
        juce::String draftName;
        int nameKey = 0, joinCount = 2;
        bool lowerCase = false;
        juce::String profileName(int) const;
        juce::String nameKeyLabel(int) const;
        void beginRename(Rename);
        void pressNameKey(Button);
        void saveName();
        int profileCount = 0, libraryRow = 0;
        juce::File selectedSong;
        juce::String libraryTitle() const;
        void refreshLibrary();
        void libraryBack();
        std::vector<MenuItem> libraryItems();
        std::vector<juce::File> songs;
        juce::String messageText;
        double messageLeft = 0, unsavedFor = 0, checkpointIn = 5;
        int exportIn = 0, lastRumbleStep = -1;
        bool rumbleOn = true;
    };
}
