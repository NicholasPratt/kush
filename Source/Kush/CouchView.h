#pragma once

#include "Couch.h"
#include "CouchVisuals.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace Kush
{
    class TitleScreen;
    void writeSnapshots(const juce::File& folder);

    /** Draws the couch interface, big enough to read across a room, and feeds it the controllers
        (or the keyboard). Laid out on a 1280 x 720 canvas that's scaled to fit the screen. */
    class CouchView : public juce::Component, private juce::Timer, private juce::MidiInputCallback
    {
    public:
        CouchView();
        ~CouchView() override;

        void paint(juce::Graphics&) override;
        bool keyPressed(const juce::KeyPress&) override;
        bool keyStateChanged(bool) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseMove(const juce::MouseEvent&) override;
        void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void focusLost(FocusChangeType) override;

        Couch& getCouch() { return couch; }
        Session& getSession() { return session; }

    private:
        juce::Image appIcon;
        friend struct TitleTests;
        friend void writeSnapshots(const juce::File&);
        std::unique_ptr<TitleScreen> title;
        double titleTime = 0;
        std::optional<double> snapshotHour;
        void routeButton(Button, bool);
        void timerCallback() override;
        void pollKeyboard();
        using Area = juce::Rectangle<float>;
        using Point = juce::Point<float>;
        struct Target { Area bounds; std::function<void(Point, bool)> press; };
        std::vector<Target> targets;
        std::function<void(Point)> drag;
        std::optional<Button> mouseButton;
        Point stickPointer { 640.0f, 360.0f };
        bool stickPointerActive = false;
        double stickPointerIdle = 0.0;
        std::optional<Button> stickPointerButton;
        bool dispatchingPointer = false;
        int menuFirst = 0;
        juce::AffineTransform layoutTransform() const;
        void pointerDown(Point, bool right);
        void pointerDownCanvas(Point, bool right);
        void releasePointer();
        void tickStickPointer(double seconds, Sticks&);
        void paintStickPointer(juce::Graphics&);
        void hold(Button);
        void buttonTarget(Area, Button);
        void paintHeader(juce::Graphics&);
        void paintFooter(juce::Graphics&);
        void grooveButton(juce::Graphics&, Area);
        void paintLibrary(juce::Graphics&, Area);
        void paintScenes(juce::Graphics&, Area);
        void paintSteps(juce::Graphics&, Area);
        void paintOverview(juce::Graphics&, Area, const Pattern&, juce::Colour);
        void paintJam(juce::Graphics&, Area);
        void paintJamNotes(juce::Graphics&, Area strip, juce::Colour);
        void paintSound(juce::Graphics&, Area);
        void paintMix(juce::Graphics&, Area);
        void paintAuto(juce::Graphics&, Area);
        void paintMenu(juce::Graphics&);
        /** Draws a button as it looks on the controller, and returns how wide it was. */
        float paintButton(juce::Graphics&, Button, float x, float centreY, float size = 28.0f);
        juce::Colour kBack, kPanel, kCell, kText, kDim, kLeaf, kRecord;
        juce::Colour colourOf(int track)
        {
            const auto& spec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
            if (spec.tracks[(size_t) track] != 0)
                return juce::Colour(spec.tracks[(size_t) track]);
            auto colour = juce::Colour(session.mixer(track).colour);
            return couch.theme() == 0 ? colour : colour.withRotatedHue(.21f * (float) couch.theme())
                .withBrightness(.98f).interpolatedWith(juce::Colours::white, .22f);
        }

        void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage&) override;
        void updateMidi(int direction);
        juce::CriticalSection midiLock;
        std::vector<juce::MidiMessage> pendingMidi, incoming;
        juce::String midiID;
        std::unique_ptr<juce::MidiInput> keyboard;
        juce::MidiDeviceListConnection deviceChanges;

        Session session;
        Couch couch { session };
        std::unique_ptr<juce::FileChooser> audioChooser;
        juce::Component::SafePointer<juce::DialogWindow> settingsWindow;
        Gamepads pads;
        std::array<bool, kButtons> keys {};
        std::array<float, kTracks> meters {};
        double lastTick = 0;
        float beatGlow = 0, masterPeak = 0;
        AudioReactor reactor;
        VisualEffects fx;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CouchView)
    };
}
