// Exercise the same button edges the Pinedra SDL2 poller sends to the game.
#include "engine/platform/GamepadMap.h"
#include "PadExtras.h"
#include <cstdio>

using namespace Mdk::Engine::Platform;
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Failed: %s\n", #test); return 1; } } while (0)

int main() {
    using enum Input::State;
    input_absinfo axis{};
    axis.maximum = 255;
    axis.value = 127;
    CHECK(!PadExtras::pulled(axis, false));
    axis.value = 128;
    CHECK(PadExtras::pulled(axis, false));
    axis.minimum = -32768;
    CHECK(!PadExtras::pulled(axis, false));
    CHECK(PadExtras::pulled(axis, true));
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
