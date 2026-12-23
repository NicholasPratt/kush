#pragma once

#include "Gamepad.h"
#include <juce_core/juce_core.h>
#include <array>

namespace Kush
{
    /**
        Gamified 6-step interactive onboarding walkthrough ("Goblin Quest") for couch novices.
        Listens to real musical actions as the user makes their first beat, celebrates each win,
        is skippable at any moment, and can be replayed anytime from Back -> Options -> Intro quest.
    */
    struct GoblinQuest
    {
        static constexpr int kSteps = 6;

        struct StepInfo
        {
            const char* title;
            const char* prompt;
            const char* badge;
            Button hintButton;
            int targetPage; // 0=Scenes, 1=Steps, 2=Jam, 3=Sound, 4=Mix
        };

        static constexpr std::array<StepInfo, kSteps> kQuestSteps {{
            { "Drop the Beat",        "Press Start (or click Play) to fire up the groove!",                       "1 / 6", Button::Start, 0 },
            { "Jam In Key",           "Go to Jam (RT) and smash 3 pads - every note is in key!",                  "2 / 6", Button::A,     2 },
            { "Roll a Fresh Pattern", "Visit Steps and press Y to roll a fresh beat (or A to paint)!",            "3 / 6", Button::Y,     1 },
            { "Sculpt Your Sound",    "Head to Sound and dial Left/Right, or drag a card with the Right Stick pointer!", "4 / 6", Button::Right, 3 },
            { "Go HUGE & Add FX",     "Visit Mix and press B for HUGE, or tap A for Sends & FX!",                 "5 / 6", Button::B,     4 },
            { "Flip the Scene",       "Back in Scenes, press A on Scene 2 (or Y to copy a clip)!",                "6 / 6", Button::A,     0 },
        }};

        bool active = false;
        bool finishedBanner = false;
        int step = 0;
        int jamHits = 0;
        double bannerLeft = 0.0;
        double stepFlash = 0.0;

        void start()
        {
            active = true;
            finishedBanner = false;
            step = 0;
            jamHits = 0;
            bannerLeft = 0.0;
            stepFlash = 0.8;
        }

        void skip()
        {
            active = false;
            finishedBanner = false;
            bannerLeft = 0.0;
        }

        bool isVisible() const { return active || finishedBanner; }
        int currentStep() const { return juce::jlimit(0, kSteps - 1, step); }
        const StepInfo& info() const { return kQuestSteps[(size_t) currentStep()]; }
        float progress() const { return finishedBanner ? 1.0f : (float) step / (float) kSteps; }

        void tick(double seconds)
        {
            if (stepFlash > 0.0) stepFlash = juce::jmax(0.0, stepFlash - seconds);
            if (finishedBanner)
            {
                bannerLeft -= seconds;
                if (bannerLeft <= 0.0)
                    finishedBanner = false;
            }
        }

        /** Returns true if this event completed the current quest step! */
        bool advanceIf(int requiredStep)
        {
            if (!active || step != requiredStep)
                return false;
            ++step;
            stepFlash = 1.0;
            if (step >= kSteps)
            {
                active = false;
                finishedBanner = true;
                bannerLeft = 5.0;
            }
            return true;
        }

        bool onPlay()       { return advanceIf(0); }
        bool onJamPad()
        {
            if (!active || step != 1) return false;
            if (++jamHits >= 3) return advanceIf(1);
            stepFlash = 0.45;
            return false;
        }
        bool onStepsEdit()  { return advanceIf(2); }
        bool onSoundTweak() { return advanceIf(3); }
        bool onMixAction()  { return advanceIf(4); }
        bool onSceneFlip()  { return advanceIf(5); }
    };
}
