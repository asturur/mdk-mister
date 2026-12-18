#pragma once

#include "engine/platform/GamepadMap.h"
#include <SDL2/SDL.h>
#include <algorithm>
#include <array>
#include <chrono>

namespace Mdk::Engine::Platform {
class PinedraPad {
    SDL_GameController* pad = nullptr;
    using Clock = std::chrono::steady_clock;
    Clock::time_point last = Clock::now();
    std::array<bool, PadButtonCount> held{};
    std::array<bool, 4> steered{};

public:
    PinedraPad() = default;
    PinedraPad(const PinedraPad&) = delete;
    PinedraPad& operator=(const PinedraPad&) = delete;

    ~PinedraPad() {
        if (pad) SDL_GameControllerClose(pad);
    }

    void open(int index) {
        // Pinedra reserves controller 0 for MiSTer player one, even before first use.
        if (index == 0 && !pad && SDL_IsGameController(index))
            pad = SDL_GameControllerOpen(index);
    }

    void update(Input& input) {
        using enum Input::State;
        const auto now = Clock::now();
        const float dt = std::min(0.1f, std::chrono::duration<float>(now-last).count());
        last = now;
        if (!pad) return;
        const bool attached = SDL_GameControllerGetAttached(pad);
        const auto axis = [&](SDL_GameControllerAxis a) {
            return attached ? SDL_GameControllerGetAxis(pad, a) / 32767.f : 0.f;
        };
        Vector2 left(axis(SDL_CONTROLLER_AXIS_LEFTX),axis(SDL_CONTROLLER_AXIS_LEFTY));
        Vector2 right(axis(SDL_CONTROLLER_AXIS_RIGHTX),axis(SDL_CONTROLLER_AXIS_RIGHTY));
        for (auto k : {Key::Forward, Key::Back, Key::StrafeLeft, Key::StrafeRight})
            input.SetPad(k, GamepadMap::Walks(left,k) ? Down : Up);
        // Combine physical d-pad and stick menu state before reporting transitions.
        constexpr SDL_GameControllerButton buttons[] = {
            SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X,
            SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START,
            SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK,
            SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
            SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN,
            SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT};
        static_assert(std::size(buttons) == int(PadButton::LeftTrigger));
        for (int i=0; i<int(std::size(buttons)); ++i) {
            auto b = static_cast<PadButton>(i);
            bool pressed = attached && SDL_GameControllerGetButton(pad,buttons[i]);
            if (pressed != held[i]) input.SetPadButton(b,pressed ? Down : Up);
            held[i] = pressed;
        }
        for (auto b : {PadButton::LeftTrigger, PadButton::RightTrigger}) {
            // Pinedra exposes the two mapped digital buttons as SDL trigger axes.
            const auto trigger = b == PadButton::LeftTrigger ? SDL_CONTROLLER_AXIS_TRIGGERLEFT : SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
            const bool pressed = axis(trigger) > .5f;
            if (pressed != held[int(b)]) input.SetPadButton(b,pressed ? Down : Up);
            held[int(b)] = pressed;
        }
        for (int i=0; i<4; ++i) {
            const auto key = static_cast<MenuKey>(i);
            bool active = GamepadMap::Steers(left,key);
            if (active || steered[i])
                input.SetPadMenu(key,active || held[int(PadButton::DpadUp)+i] ? Down : Up);
            steered[i] = active;
        }
        input.AddPadLook(GamepadMap::Look(right,dt));
        if (!attached) {
            SDL_GameControllerClose(pad);
            pad = nullptr;
        }
    }
};
}
