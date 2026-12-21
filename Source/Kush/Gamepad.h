#pragma once

#include <juce_events/juce_events.h>
#include <array>
#include <functional>
#include <memory>

namespace Kush
{
    /** Buttons by where they are on an Xbox pad. The triggers count as buttons. */
    enum class Button { A, B, X, Y, LB, RB, LT, RT, Up, Down, Left, Right, Start, Back, L3, R3 };
    inline constexpr int kButtons = 16;

    struct Sticks { float leftX = 0, leftY = 0, rightX = 0, rightY = 0; };   // -1..1; up is positive; 0 inside the dead zone

    /**
        Reads every connected controller through SDL3: Xbox, PlayStation, Switch and most others,
        wired or wireless. Pads come and go while running, and all of them play the same
        session, so a second controller can join in or the first can be passed along.
        Message thread only.
    */
    class Gamepads : private juce::Timer
    {
    public:
        Gamepads();
        ~Gamepads() override;

        std::function<void(Button, bool down)> onButton;
        /** Called with the names of what's connected whenever that changes. */
        std::function<void(const juce::StringArray&)> onConnection;

        Sticks getSticks() const;
        juce::StringArray getNames() const;
        void rumble(float strength, int ms);
        /** What's printed on a button: "A" on an Xbox pad, "Cross" on a PlayStation one. */
        juce::String label(Button) const;
        /** Reads the pads now. The timer does this; so can tests. */
        void poll();

        /** Trigger travel (0..1) that counts as pressed, and as let go: apart, so it can't flutter. */
        static constexpr float kTriggerOn = 0.5f, kTriggerOff = 0.3f;
        static constexpr float kDeadZone = 0.18f;
        /** Takes the dead zone out of a stick axis, so movement starts from 0 at its edge. */
        static float shape(float raw);

    private:
        void timerCallback() override { poll(); }
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
