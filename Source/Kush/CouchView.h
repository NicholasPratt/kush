#pragma once

#include "Couch.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace Kush
{
    /** Draws the couch interface, big enough to read across a room, and feeds it the controllers
        (or the keyboard). Laid out on a 1280 x 720 canvas that's scaled to fit the screen. */
    class CouchView : public juce::Component, private juce::Timer
    {
    public:
        CouchView();
        ~CouchView() override;

        void paint(juce::Graphics&) override;
        bool keyPressed(const juce::KeyPress&) override;
        bool keyStateChanged(bool) override;
        void focusLost(FocusChangeType) override;

        Couch& getCouch() { return couch; }
        Session& getSession() { return session; }

    private:
        void timerCallback() override;
        void pollKeyboard();
        using Area = juce::Rectangle<float>;
        void paintHeader(juce::Graphics&);
        void paintFooter(juce::Graphics&);
        void paintScenes(juce::Graphics&, Area);
        void paintSteps(juce::Graphics&, Area);
        void paintJam(juce::Graphics&, Area);
        void paintSound(juce::Graphics&, Area);
        void paintMix(juce::Graphics&, Area);
        void paintMenu(juce::Graphics&);
        /** Draws a button as it looks on the controller, and returns how wide it was. */
        float paintButton(juce::Graphics&, Button, float x, float centreY, float size = 28.0f);
        juce::Colour colourOf(int track) { return juce::Colour(session.mixer(track).colour); }

        Session session;
        Couch couch { session };
        Gamepads pads;
        std::array<bool, kButtons> keys {};
        std::array<float, kTracks> meters {};
        double lastTick = 0;
        float beatGlow = 0;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CouchView)
    };
}
