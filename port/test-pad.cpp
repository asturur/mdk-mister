// Exercise the production SDL2 poller and the game's binding logic.
#include "PinedraPad.h"
#include <cstdio>

using namespace Mdk::Engine::Platform;
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Failed: %s\n", #test); return 1; } } while (0)

static int testMiSTerPad() {
    // Mirror Pinedra's 12 button ordering, including digital buttons on SDL trigger axes.
    CHECK(SDL_Init(SDL_INIT_GAMECONTROLLER) == 0);
    CHECK(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 12, 1) == 0);
    CHECK(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 12, 1) == 1);
    char guid[33];
    SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(0), guid, sizeof guid);
    const auto mapping = std::string(guid) + ",MiSTer gamepad,a:b0,b:b1,x:b2,y:b3,"
        "leftshoulder:b4,rightshoulder:b5,back:b6,start:b7,lefttrigger:b8,righttrigger:b9,"
        "leftstick:b10,rightstick:b11,leftx:a0,lefty:a1,rightx:a2,righty:a3,";
    CHECK(SDL_GameControllerAddMapping(mapping.c_str()) >= 0);
    auto* first = SDL_JoystickOpen(0);
    auto* second = SDL_JoystickOpen(1);
    CHECK(first && second);
    {
        PinedraPad pad;
        Input input;
        pad.open(1);
        pad.open(0);
        const auto poll = [&] {
            input.BeginFrame();
            SDL_GameControllerUpdate();
            pad.update(input);
        };
        CHECK(SDL_JoystickSetVirtualButton(second, 7, SDL_PRESSED) == 0);
        poll();
        CHECK(!input.PausePressed());
        const PadButton buttons[] = {
            PadButton::South, PadButton::East, PadButton::West, PadButton::North,
            PadButton::LeftShoulder, PadButton::RightShoulder, PadButton::Back, PadButton::Start,
            PadButton::LeftTrigger, PadButton::RightTrigger, PadButton::LeftStick, PadButton::RightStick};
        for (int i = 0; i < int(std::size(buttons)); ++i) {
            const bool start = buttons[i] == PadButton::Start;
            if (!start) CHECK(input.BindPad(Key::Fire, GamepadMap::Name(buttons[i])));
            CHECK(SDL_JoystickSetVirtualButton(first, i, SDL_PRESSED) == 0);
            poll();
            CHECK(input.PausePressed() == start);
            CHECK(input.WasPressed(Key::Fire) == !start);
            poll();
            CHECK(!input.WasPressed(Key::Fire) && !input.PausePressed());
            CHECK(input.IsDown(Key::Fire) == !start);
            CHECK(SDL_JoystickSetVirtualButton(first, i, SDL_RELEASED) == 0);
            poll();
            CHECK(!input.IsDown(Key::Fire));
        }
    }
    SDL_JoystickClose(second);
    SDL_JoystickClose(first);
    SDL_Quit();
    std::puts("MiSTer SDL2 mapping, all 12 buttons and player isolation passed");
    return 0;
}

int main() {
    CHECK(testMiSTerPad() == 0);
    using enum Input::State;
    Input input;
    // MiSTer B is Cross on a DS4 with the standard MiSTer mapping.
    input.SetPadButton(PadButton::East, Down);
    CHECK(input.IsDown(Key::Turbo));
    CHECK(input.WasPressed(MenuKey::Back));
    CHECK(!input.PausePressed());
    input.SetPadButton(PadButton::East, Up);

    for (auto button : {PadButton::East, PadButton::South, PadButton::West, PadButton::North,
                        PadButton::LeftTrigger, PadButton::RightTrigger, PadButton::LeftStick, PadButton::RightStick}) {
        input.BeginFrame();
        input.CapturePadBinding(true);
        input.SetPadButton(button, Down);
        CHECK(!input.PausePressed());
        CHECK(!input.WasPressed(MenuKey::Back));
        CHECK(!input.WasPressed(MenuKey::Accept));
        CHECK(!input.WasPressed(Key::Fire));
        CHECK(input.LastPadControl() == GamepadMap::Name(button));
        input.CapturePadBinding(false);
        CHECK(input.BindPad(Key::Fire, input.LastPadControl()));
        input.SetPadButton(button, Up);
        input.BeginFrame();
        input.SetPadButton(button, Down);
        CHECK(input.WasPressed(Key::Fire) && input.IsDown(Key::Fire));
        CHECK(!input.PausePressed());
        input.BeginFrame();
        CHECK(!input.WasPressed(Key::Fire) && input.IsDown(Key::Fire));
        input.SetPadButton(button, Up);
        CHECK(!input.IsDown(Key::Fire));
        input.ResetPadBindings();
    }

    input.BeginFrame();
    input.SetPadButton(PadButton::East, Down);
    input.SetPadButton(PadButton::Start, Down);
    CHECK(input.PausePressed());
    input.SetPadButton(PadButton::Start, Up);
    input.SetPadButton(PadButton::East, Up);
    input.BeginFrame();
    input.CapturePadBinding(true);
    input.SetPadButton(PadButton::Start, Down);
    CHECK(input.PausePressed() && !input.WasPressed(MenuKey::Back));
    CHECK(!input.BindPad(Key::Fire, input.LastPadControl()));
    input.SetPadButton(PadButton::Start, Up);
    input.BeginFrame();
    input.SetKey(SDL_SCANCODE_ESCAPE, Down, Repeat::No);
    CHECK(input.PausePressed());
    input.SetKey(SDL_SCANCODE_ESCAPE, Up, Repeat::No);
    input.CapturePadBinding(false);
    input.BeginFrame();
    CHECK(!input.PausePressed());
    input.Press(MenuKey::Back);
    CHECK(input.PausePressed());
    std::puts("Face buttons, L2/R2, L3/R3, pause and binding capture passed");
}
