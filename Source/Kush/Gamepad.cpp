#include "Gamepad.h"
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <map>

namespace Kush
{
    namespace
    {
        constexpr std::array<std::pair<SDL_GamepadButton, Button>, 14> kMap {{
            { SDL_GAMEPAD_BUTTON_SOUTH, Button::A }, { SDL_GAMEPAD_BUTTON_EAST, Button::B },
            { SDL_GAMEPAD_BUTTON_WEST, Button::X }, { SDL_GAMEPAD_BUTTON_NORTH, Button::Y },
            { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, Button::LB }, { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, Button::RB },
            { SDL_GAMEPAD_BUTTON_DPAD_UP, Button::Up }, { SDL_GAMEPAD_BUTTON_DPAD_DOWN, Button::Down },
            { SDL_GAMEPAD_BUTTON_DPAD_LEFT, Button::Left }, { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, Button::Right },
            { SDL_GAMEPAD_BUTTON_START, Button::Start }, { SDL_GAMEPAD_BUTTON_BACK, Button::Back },
            { SDL_GAMEPAD_BUTTON_LEFT_STICK, Button::L3 }, { SDL_GAMEPAD_BUTTON_RIGHT_STICK, Button::R3 } }};
    }

    struct Gamepads::Impl
    {
        struct Pad { SDL_Gamepad* handle = nullptr; std::array<bool, kButtons> down {}; };
        std::map<SDL_JoystickID, Pad> pads;
        SDL_JoystickID lastUsed = 0;
        bool ready = false;

        static float axis(SDL_Gamepad* pad, SDL_GamepadAxis a) { return juce::jlimit(-1.0f, 1.0f, (float) SDL_GetGamepadAxis(pad, a) / 32767.0f); }
    };

    float Gamepads::shape(float raw)
    {
        const float size = std::abs(raw);
        return size <= kDeadZone ? 0.0f : std::copysign(juce::jmin(1.0f, (size - kDeadZone) / (1.0f - kDeadZone)), raw);
    }

    Gamepads::Gamepads() : impl(std::make_unique<Impl>())
    {
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");   // SDL has no window here to be in front
        SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
        impl->ready = SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        if (impl->ready)
            startTimer(5);
        else
            juce::Logger::writeToLog("Controllers unavailable: " + juce::String(SDL_GetError()));
    }

    Gamepads::~Gamepads()
    {
        stopTimer();
        for (auto& [id, pad] : impl->pads)
            SDL_CloseGamepad(pad.handle);
        if (impl->ready)
            SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    }

    void Gamepads::poll()
    {
        if (!impl->ready)
            return;
        SDL_UpdateGamepads();

        bool changed = false;
        int count = 0;
        if (auto* ids = SDL_GetGamepads(&count))
        {
            for (int i = 0; i < count; ++i)
                if (!impl->pads.contains(ids[i]))
                    if (auto* handle = SDL_OpenGamepad(ids[i]))
                    {
                        impl->pads[ids[i]].handle = handle;
                        changed = true;
                    }
            SDL_free(ids);
        }

        std::vector<std::pair<Button, bool>> events;   // sent last: a handler may do anything
        for (auto it = impl->pads.begin(); it != impl->pads.end();)
        {
            auto& [id, pad] = *it;
            const bool connected = SDL_GamepadConnected(pad.handle);
            const auto set = [&, padId = id](Button b, bool down)
            {
                auto& was = pad.down[(size_t) b];
                if (was == down)
                    return;
                was = down;
                if (down)
                    impl->lastUsed = padId;
                events.emplace_back(b, down);
            };
            for (auto [sdl, button] : kMap)
                set(button, connected && SDL_GetGamepadButton(pad.handle, sdl));
            for (auto [axis, button] : { std::pair { SDL_GAMEPAD_AXIS_LEFT_TRIGGER, Button::LT }, { SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, Button::RT } })
                set(button, connected && Impl::axis(pad.handle, axis) > (pad.down[(size_t) button] ? kTriggerOff : kTriggerOn));
            if (connected)
            {
                ++it;
                continue;
            }
            SDL_CloseGamepad(pad.handle);
            it = impl->pads.erase(it);
            changed = true;
        }
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);   // polled above, so nothing reads the queue

        if (changed && onConnection)
            onConnection(getNames());
        for (auto [button, down] : events)
            if (onButton)
                onButton(button, down);
    }

    Sticks Gamepads::getSticks() const
    {
        Sticks s;
        const auto stronger = [](float& a, float b) { if (std::abs(b) > std::abs(a)) a = b; };
        for (auto& [id, pad] : impl->pads)
        {
            stronger(s.leftX, shape(Impl::axis(pad.handle, SDL_GAMEPAD_AXIS_LEFTX)));
            stronger(s.leftY, -shape(Impl::axis(pad.handle, SDL_GAMEPAD_AXIS_LEFTY)));
            stronger(s.rightX, shape(Impl::axis(pad.handle, SDL_GAMEPAD_AXIS_RIGHTX)));
            stronger(s.rightY, -shape(Impl::axis(pad.handle, SDL_GAMEPAD_AXIS_RIGHTY)));
        }
        return s;
    }

    juce::StringArray Gamepads::getNames() const
    {
        juce::StringArray names;
        for (auto& [id, pad] : impl->pads)
            names.add(juce::String::fromUTF8(SDL_GetGamepadName(pad.handle)));
        return names;
    }

    void Gamepads::rumble(float strength, int ms)
    {
        const auto power = (Uint16) juce::roundToInt(juce::jlimit(0.0f, 1.0f, strength) * 65535.0f);
        for (auto& [id, pad] : impl->pads)
            SDL_RumbleGamepad(pad.handle, power, (Uint16) (power / 2), (Uint32) ms);
    }

    juce::String Gamepads::label(Button b) const
    {
        static const char* names[kButtons] { "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Up", "Down", "Left", "Right", "Start", "Back", "L3", "R3" };
        auto it = impl->pads.find(impl->lastUsed);
        if (it == impl->pads.end())
            it = impl->pads.begin();
        if (it != impl->pads.end())
        {
            const auto type = SDL_GetGamepadType(it->second.handle);
            const bool sony = type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
            if (b <= Button::Y)
                switch (SDL_GetGamepadButtonLabel(it->second.handle, kMap[(size_t) b].first))
                {
                    case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
                    case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
                    case SDL_GAMEPAD_BUTTON_LABEL_X: return "X";
                    case SDL_GAMEPAD_BUTTON_LABEL_Y: return "Y";
                    case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return "Cross";
                    case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return "Circle";
                    case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return "Square";
                    case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return "Triangle";
                    default: break;
                }
            if (sony)
                switch (b)
                {
                    case Button::LB: return "L1";
                    case Button::RB: return "R1";
                    case Button::LT: return "L2";
                    case Button::RT: return "R2";
                    case Button::Start: return "Options";
                    case Button::Back: return "Share";
                    default: break;
                }
        }
        return names[(size_t) b];
    }
}
