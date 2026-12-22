#pragma once

#include "Gamepad.h"
#include "Breaks.h"
#include "Session.h"

namespace Kush
{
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

        enum class Page { Scenes, Steps, Jam, Sound, Mix };
        static constexpr int kPages = 5;
        static const char* nameOf(Page);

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
        // Jam page: eight pads, on the D-pad and the face buttons
        static constexpr std::array<Button, 8> kJamButtons { Button::Left, Button::Down, Button::Up, Button::Right,
                                                             Button::X, Button::A, Button::Y, Button::B };
        int jamPitch(int pad) const;
        bool isJamPadDown(int pad) const { return jamHeld[(size_t) pad] >= 0; }
        void midiNote(int pitch, int velocity);
        void releaseMidi();
        bool midiDown(int pitch) const { return midiHeld[(size_t) pitch] >= 0; }
        juce::String midiName;
        std::function<void(int)> selectMidi;
        std::function<void()> pairMidi, audioSettings, loadAudio;
        int targetScene() const
        {
            if (currentPage == Page::Scenes) return sceneColumn;
            if (currentPage == Page::Jam && session.isSongMode())
                return menuOpen ? jamMenuScene : session.position().scene;
            return session.getScene();
        }
        juce::String clipAction() const;
        bool isRecording() const { return recording; }
        // Sound page: row 0 is the sound itself, then the macros
        int soundRow() const { return macroRow; }
        static constexpr const char* themes[] {
            "Kush", "Ice Station", "Solar Flare", "After Hours", "Astral",
            "Acid Warp", "Blacklight", "Mycelium", "Vaporwave", "420 Haze", "Phosphor", "Daytripper"
        };
        static constexpr const char* visualModes[] { "Off", "Chill", "Deep" };
        int theme() const { return themeIndex; }
        int visualMode() const { return visualModeIndex; }
        float visualIntensity() const { return visualModeIndex == 0 ? 0.0f : visualModeIndex == 1 ? 1.0f : 1.55f; }

        // Menu
        bool isBreak() const { return session.getGroove().tracks[(size_t) currentTrack].sound.startsWith("Break "); }
        const Breaks* slicer() const { return slicing ? &cuts : nullptr; }
        const VideoImport* videoEntry() const { return typing ? &video : nullptr; }
        bool isMenuOpen() const { return menuOpen; }
        struct MenuItem { juce::String name, value; std::function<void(int)> change; std::function<void()> choose; };
        std::vector<MenuItem> menuItems();
        int menuRow() const { return menuCursor; }
        juce::String menuTitle() const { return sceneMenu ? "Scene " + juce::String(sceneColumn + 1) : typing ? "YouTube   /   Enter video ID" : slicing ? "Break slicer" : choosingSong ? "Open a song" : juce::String(nameOf(currentPage)) + "  /  " + session.mixer(currentTrack).name + "  /  Scene " + juce::String(targetScene() + 1); }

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
        bool browsing = false, onePart = false, wasPlaying = false, wasSong = false;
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
        void pressSound(Button);
        void pressMix(Button);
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
        int currentTrack = 0, sceneColumn = 0, step = 0, drumRow = 0, macroRow = 0, octave = 0;
        std::array<int, kTracks> pitches {};
        bool header = false, voices = false, copiedDrums = false, lengthMoved = false;
        static constexpr int voiceColumns = 5;
        int recordBars = 1;
        int voiceControl = 0, copiedOctave = 0, jamMenuScene = 0;
        std::optional<Pattern> clipboard;

        std::array<bool, kButtons> down {};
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
        bool recording = false, octaveMoved = false;

        Breaks cuts;
        VideoImport video;
        bool typing = false, slicing = false;
        void chop();
        void previewBreak(bool);
        bool sceneMenu = false;
        int tappedHeader = -1;
        double tapTime = 0;
        bool menuOpen = false, choosingSong = false;
        int themeIndex = 0;
        int visualModeIndex = 1;
        int menuCursor = 0;
        std::vector<juce::File> songs;
        juce::String messageText;
        double messageLeft = 0, unsavedFor = 0, checkpointIn = 5;
        int exportIn = 0, lastRumbleStep = -1;
        bool rumbleOn = true;
    };
}
