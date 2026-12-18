#include "engine/platform/Window.h"
#include "PadExtras.h"
#include "engine/platform/GamepadMap.h"
#include "engine/platform/TouchControls.h"
#include "engine/render/Renderer.h"
#include "engine/render/Bmp.h"
#include "pinedra_gl.h"
#include <SDL2/SDL.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#ifdef MDK_CAPTURE
extern "C" {
#include "dev.h"
void capture_current_frame();
void resize_capture(int width, int height);
}
#endif

namespace Mdk::Engine::Platform {
struct Window::PinedraWindow {
    WindowSize size{640,480};
    std::optional<Resolution> pending;
    bool crt = false;
#ifdef MDK_CAPTURE
    pnd_dev* device = nullptr;
    ~PinedraWindow() {
        if (device) {
            pnd_gl_destroy();
            dev_close(device);
        }
    }
#else
    SDL_GLContext context = nullptr;
    SDL_GameController* pad = nullptr;
    PadExtras extras;
    bool misterPad = false;
    using Clock = std::chrono::steady_clock;
    Clock::time_point last = Clock::now();
    std::array<bool, PadButtonCount> held{};
    std::array<bool, 4> steered{};

    ~PinedraWindow() {
        if (pad) SDL_GameControllerClose(pad);
        if (context) SDL_GL_DeleteContext(context);
    }

    void open(int index) {
        if (pad || !SDL_IsGameController(index)) return;
        pad = SDL_GameControllerOpen(index);
        const char* name = pad ? SDL_GameControllerName(pad) : nullptr;
        misterPad = name && std::strcmp(name, "MiSTer gamepad") == 0;
    }

    void update(Input& input) {
        using enum Input::State;
        const auto now = Clock::now();
        const float dt = std::min(0.1f, std::chrono::duration<float>(now-last).count());
        last = now;
        if (!pad) return;
        const bool attached = SDL_GameControllerGetAttached(pad);
        const auto extra = attached && misterPad ? extras.sample() : PadExtras::State{};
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
            // Merge before edge detection so a mapped press is reported only once.
            if (b == PadButton::LeftStick) pressed |= extra.l3;
            if (b == PadButton::RightStick) pressed |= extra.r3;
            if (pressed != held[i]) input.SetPadButton(b,pressed ? Down : Up);
            held[i] = pressed;
        }
        for (auto b : {PadButton::LeftTrigger, PadButton::RightTrigger}) {
            const bool leftTrigger = b == PadButton::LeftTrigger;
            const bool pressed = axis(leftTrigger ? SDL_CONTROLLER_AXIS_TRIGGERLEFT : SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > .5f
                              || (leftTrigger ? extra.l2 : extra.r2);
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
#endif
};

Window::Window(const std::string& title, int width, int height, Platform::Visibility visibility)
    : _visibility(visibility), _platform(std::make_unique<PinedraWindow>())
{
#ifndef MDK_CPU_BENCH
    // PND_MODE supplies the default. Only the HDMI profile uses the saved
    // exclusive size, and an explicit launch override takes precedence.
    auto& size = _platform->size;
    _platform->crt = GetEnv("MDK_PROFILE") == "crt";
    const auto modes = ExclusiveModes();
    const auto fallback = GetEnv("PND_MODE").value_or("800x600");
    const bool useSaved = GetEnv("MDK_HDMI_MODE").value_or("").empty();
    for (auto mode : modes) {
        if (useSaved && mode.Size() == Resolution{width,height}) {
            size = {width,height};
            break;
        }
        if (mode.Size().ToString() == fallback) size = {mode.Width,mode.Height};
    }
#endif
#ifdef MDK_CPU_BENCH
    (void)title; (void)width; (void)height;
#elif defined(MDK_CAPTURE)
    (void)title;
    auto& device = _platform->device;
    device = dev_open(1,0);
    if (!device) throw std::runtime_error("Can't open emulated Pinedra");
    pnd_gl_config cfg{};
    cfg.width = size.Width;
    cfg.height = size.Height;
    cfg.framebuffers = 2;
    cfg.discard_on_swap = cfg.fast = 1;
    cfg.vp_scale[0] = cfg.vp_scale[1] = 1;
    cfg.capture_dir = std::getenv("MDK_CAPTURE_DIR");
    cfg.capture_frame = UINT32_MAX;
    pnd_gl_create(device,&cfg);
#else
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0)
        throw std::runtime_error(SDL_GetError());
    _handle = SDL_CreateWindow(title.c_str(),SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,
                               size.Width,size.Height,SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
    _platform->context = _handle ? SDL_GL_CreateContext(_handle) : nullptr;
    if (!_platform->context || SDL_GL_SetSwapInterval(1) != 0) {
        std::string reason = SDL_GetError();
        _platform.reset();
        if (_handle) SDL_DestroyWindow(_handle);
        SDL_Quit();
        throw std::runtime_error(reason);
    }
    SDL_GL_GetDrawableSize(_handle,&size.Width,&size.Height);
    for (int i=0; i<SDL_NumJoysticks(); ++i) _platform->open(i);
    SDL_StartTextInput();
#endif
}

Window::~Window() {
    _platform.reset();
    if (_cursor) SDL_FreeCursor(_cursor);
    if (_handle) SDL_DestroyWindow(_handle);
    SDL_Quit();
}

std::string Window::SdlVersion() {
    SDL_version v;
    SDL_GetVersion(&v);
    return std::format("{}.{}.{}", v.major,v.minor,v.patch);
}
WindowSize Window::Size() const { return _platform->size; }
ScreenMode Window::Desktop() const {
    const auto size = _platform->pending.value_or(Resolution{Size().Width,Size().Height});
    return {size.Width,size.Height,60.f};
}
std::vector<Resolution> Window::WindowedSizes() const { return {Desktop().Size()}; }
std::vector<ScreenMode> Window::ExclusiveModes() const {
    if (_platform->crt) return {{640,480,60.f}};
    // Group modes by aspect, then increase pixel count within each group.
    return {{640,480,60.f},{720,540,60.f},{800,600,60.f},{960,720,60.f},
            {640,360,60.f},{960,540,60.f},{1280,720,60.f}};
}
Platform::Fullscreen Window::Fullscreen() const { return Platform::Fullscreen::Exclusive; }
RectangleF Window::SafeArea() const { return {0,0,float(Size().Width),float(Size().Height)}; }
float Window::UnitsPerMm() const { return 0; }
TouchControls* Window::Touch() const { return nullptr; }
void Window::Apply(const DisplaySetup& setup) {
#ifdef MDK_CPU_BENCH
    (void)setup;
#else
    if (!setup.Exclusive || *setup.Exclusive == Desktop().Size()) return;
    const auto modes = ExclusiveModes();
    if (std::none_of(modes.begin(), modes.end(), [&](auto mode){ return mode.Size() == *setup.Exclusive; })) return;
    _platform->pending = setup.Exclusive;
#endif
}
void Window::ApplyPendingSize() {
#ifndef MDK_CPU_BENCH
    if (!_platform->pending) return;
    const auto [w,h] = *_platform->pending;
    _platform->pending.reset();
#ifdef MDK_CAPTURE
    resize_capture(w,h);
    _platform->size = {w,h};
#else
    SDL_SetWindowSize(_handle,w,h);
    // Pinedra synchronizes a fullscreen resize at event pump or swap. Do it
    // before drawing to avoid a frame with the new viewport on the old buffer.
    SDL_PumpEvents();
    SDL_GL_GetDrawableSize(_handle,&_platform->size.Width,&_platform->size.Height);
    if (Size().Width != w || Size().Height != h)
        std::fprintf(stderr,"Could not resize MDK to %dx%d: %s\n",w,h,SDL_GetError());
#endif
#endif
}
void Window::SetFrameLimit(int fps) {
#ifdef MDK_CAPTURE
    // The emulated driver advances on the test clock.
    (void)fps;
#else
    const int interval = fps == 30 ? 2 : 1;
    if (SDL_GL_GetSwapInterval() != interval && SDL_GL_SetSwapInterval(interval) != 0)
        std::fprintf(stderr,"Could not set %d fps: %s\n",fps,SDL_GetError());
#endif
}
void Window::TrackHead(HeadTracking) {}
void Window::ArrangeTouch(const std::map<TouchPart,TouchPlace>&,float) {}
void Window::SetTyping(Typing) {}
void Window::CaptureMouse(Capture mode) {
    if (_handle && mode != _capture) {
        SDL_SetRelativeMouseMode(mode == Capture::On ? SDL_TRUE : SDL_FALSE);
        _capture = mode;
    }
}
void Window::SetCursor(std::span<const byte> pixels,int w,int h,int x,int y) {
    if (!_handle || pixels.size()!=size_t(w)*h*4) return;
    auto* surface = SDL_CreateRGBSurfaceWithFormatFrom(const_cast<byte*>(pixels.data()),w,h,32,w*4,SDL_PIXELFORMAT_RGBA32);
    if (!surface) return;
    auto* cursor = SDL_CreateColorCursor(surface,x,y);
    SDL_FreeSurface(surface);
    if (!cursor) return;
    SDL_SetCursor(cursor);
    if (_cursor) SDL_FreeCursor(_cursor);
    _cursor = cursor;
}
bool Window::PumpEvents(Input& input) {
    input.BeginFrame();
#ifndef MDK_CAPTURE
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT: return false;
        case SDL_CONTROLLERDEVICEADDED: _platform->open(e.cdevice.which); break;
        case SDL_KEYDOWN: case SDL_KEYUP:
            if (e.key.keysym.scancode != SDL_SCANCODE_F12)
                input.SetKey(e.key.keysym.scancode,e.type == SDL_KEYDOWN ? Input::State::Down : Input::State::Up,
                             e.key.repeat ? Repeat::Yes : Repeat::No);
            break;
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP:
            input.SetButton(static_cast<MouseButton>(e.button.button),
                            e.type == SDL_MOUSEBUTTONDOWN ? Input::State::Down : Input::State::Up);
            break;
        case SDL_MOUSEMOTION:
            input.AddMouseMotion(e.motion.xrel,e.motion.yrel);
            input.SetPointer(e.motion.x,e.motion.y);
            break;
        case SDL_MOUSEWHEEL: input.AddWheel(e.wheel.y); break;
        case SDL_TEXTINPUT: input.AddText(e.text.text); break;
        }
    }
    _platform->update(input);
    input.LockCaps((SDL_GetModState() & KMOD_CAPS) ? Input::Lock::On : Input::Lock::Off);
#endif
    return true;
}
}

namespace Mdk::Engine::Render {
Renderer::Renderer(Platform::Window& window, GpuBackend backend) : Renderer(nullptr) {
    _requested = backend;
#ifndef MDK_CPU_BENCH
    ResizeTarget(window.Desktop().Size());
#endif
#ifdef MDK_CPU_BENCH
    (void)window;
    _gpu.Device = "ARM CPU benchmark";
    _gpu.DriverVersion = "offscreen software replay";
#elif defined(MDK_CAPTURE)
    _present = [this,prev=pnd_gl_stats{}](const auto& capture) mutable {
        if (capture) capture_current_frame();
        pnd_gl_swap();
        const auto s = *pnd_gl_get_stats();
        if (capture || s.frame % 60 == 0) {
            std::fprintf(stderr,"frame=%u draws=%d triangles=%d emitted=%llu uploads=%llu uploadBytes=%llu heap=%u snapshots=%u unsupported=%llu dropped=%llu overflow=%u\n",
               s.frame,Stats().DrawCalls,Stats().Triangles,(unsigned long long)(s.triangles_out-prev.triangles_out),
               (unsigned long long)(s.tex_uploads-prev.tex_uploads),(unsigned long long)(s.tex_upload_bytes-prev.tex_upload_bytes),
               s.tex_heap_top,s.snapshots,(unsigned long long)s.unsupported,(unsigned long long)s.vtx_dropped,s.bin_overflow);
        }
        prev = s;
    };
#else
    _present = [this,handle=window.Handle()](const auto& path) {
        SDL_GL_SwapWindow(handle);
        if (!path) return;
        // The driver can read the complete depth-tested image after the swap.
        const int w=_targetWidth, h=_targetHeight, stride=w*4;
        std::vector<byte> pixels(stride*h);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        for (int y=0; y<h/2; ++y)
            std::swap_ranges(pixels.begin()+y*stride,pixels.begin()+(y+1)*stride,pixels.begin()+(h-y-1)*stride);
        Bmp::Write(*path,w,h,pixels);
    };
#endif
}
}
