#include "Scene.h"
#include "pinedra_gl.h"
#include <SDL2/SDL.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>

static SDL_Window* window;
static void swap() { SDL_GL_SwapWindow(window); }

// Draw a green decal first, then its coplanar wall and a closer wall in
// the other arena. Neither wall should win any samples inside the decal.
static int checkDepth(Video::Renderer& renderer)
{
    using namespace Mdk;
    using namespace Mdk::Engine::Render;
    View view{};
    view.ViewProjection = Matrix4x4::CreatePerspectiveFieldOfView(MathF::PI/2, 4.f/3, .5f, 20000.f);
    auto decal = Material::Flat({0,.5f,0,1},Pass::DoubleSided);
    decal.DepthLayer = 1;
    const auto wall = Material::Flat({.5f,0,0,1},Pass::DoubleSided);
    const auto other = Material::Flat({0,0,.5f,1},Pass::DoubleSided);
    std::vector<byte> pixels(320*240*4);
    auto errors = [&]() {
        glReadPixels(160,120,320,240,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        int bad = 0;
        for (size_t i=0; i<pixels.size(); i+=4)
            bad += pixels[i]>8 || pixels[i+1]<110 || pixels[i+2]>8;
        return bad;
    };
    int total = 0;
    for (float distance : {10.f,100.f,500.f,1000.f,2000.f,5000.f,10000.f}) {
        int bad = 0;
        for (int step=0; step<8; ++step) {
            const float z = distance*(1.f + .003f*step);
            auto quad = [&](float l, float r, Material material) {
                Vertex a({-l,.8f*l,-l},{0,0}), b({r,.8f*r,-r},{1,0});
                Vertex c({r,-.8f*r,-r},{1,1}), d({-l,-.8f*l,-l},{0,1});
                const Vertex vertices[] = {a,b,c,a,c,d};
                int mesh, first;
                auto dest = renderer.Stream(6,mesh,first);
                std::copy_n(vertices,6,dest.begin());
                renderer.Draw(mesh,first,6,material);
            };
            quad(.75f*z,1.5f*z,decal);
            quad(.75f*z,1.5f*z,wall);
            renderer.Band = DepthBand::Back;
            quad(2,2,other);
            renderer.Present(view,Vector4::UnitW());
            bad += errors();
        }
        std::printf("Distance %.0f: %d incorrect pixels of 614400\n",distance,bad);
        total += bad;
    }
    renderer.Backdrop = Backdrop::Keep;
    renderer.Present(view,Vector4::UnitW());
    int lost = errors();
    std::printf("Keep: %d incorrect pixels of 76800\n",lost);
    return total || lost || glGetError()!=GL_NO_ERROR;
}

int main(int argc, char** argv)
{
    if (argc == 2 && !std::strcmp(argv[1],"--check")) {
        SDL_version v;
        SDL_GetVersion(&v);
        std::printf("ARM video test, SDL %u.%u.%u, 640x480, 60 Hz target\n", v.major,v.minor,v.patch);
        return v.major != 2;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) {
        std::fprintf(stderr,"SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    window = SDL_CreateWindow("Pinedra video test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              640,480,SDL_WINDOW_FULLSCREEN | SDL_WINDOW_OPENGL);
    auto context = window ? SDL_GL_CreateContext(window) : nullptr;
    if (!context || SDL_GL_SetSwapInterval(1) != 0) {
        std::fprintf(stderr,"GL setup failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    if (argc == 2 && !std::strcmp(argv[1],"--check-depth")) {
        int result;
        {
            Video::Renderer renderer(swap);
            result = checkDepth(renderer);
        }
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return result;
    }
    auto pad = SDL_NumJoysticks() ? SDL_GameControllerOpen(0) : nullptr;
    {
        Video::Renderer renderer(swap);
        Video::Scene scene(renderer);
        constexpr unsigned Warmup = 120, Samples = 600;
        std::array<double,Samples> times{};
        const double ms = 1000.0 / SDL_GetPerformanceFrequency();
        auto last = SDL_GetPerformanceCounter();
        for (unsigned frame=0; frame<Warmup+Samples; ++frame) {
            SDL_Event e;
            bool quit = false;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) ||
                    (e.type == SDL_CONTROLLERBUTTONDOWN && e.cbutton.button == SDL_CONTROLLER_BUTTON_START)) quit = true;
                if (!pad && e.type == SDL_CONTROLLERDEVICEADDED) pad = SDL_GameControllerOpen(e.cdevice.which);
            }
            if (quit) break;
            scene.frame(frame);
            const auto now = SDL_GetPerformanceCounter();
            if (frame >= Warmup) times[frame-Warmup] = (now-last)*ms;
            last = now;
            if (frame+1 == Warmup+Samples) {
                std::sort(times.begin(),times.end());
                double total = 0;
                unsigned late = 0;
                for (auto v : times) { total += v; late += v > 25.0; }
                std::printf("640x480 %d draws %d triangles, %u swaps, %.2f swaps/s, interval p50 %.2f ms p95 %.2f ms max %.2f ms, %u over 25 ms\n",
                    renderer.Stats().DrawCalls,renderer.Stats().Triangles,Samples,1000*Samples/total,
                    times[Samples/2-1],times[Samples*95/100-1],times.back(),late);
            }
        }
    }
    if (pad) SDL_GameControllerClose(pad);
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
