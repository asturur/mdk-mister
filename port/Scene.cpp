#include "Scene.h"
#include <algorithm>
#include <cmath>

namespace Video {
using namespace Mdk;
using namespace Mdk::Engine::Render;

// Asset-free stress scene. A world-space sky plane, repeating indexed terrain,
// streamed transparent markers, then a canvas motion ruler.
Scene::Scene(Renderer& r) : renderer(r)
{
    view.ViewProjection = Matrix4x4::CreatePerspectiveFieldOfView(MathF::PI/2, r.AspectRatio(), .5f, 128.f);
    std::array<byte,1024> colours{};
    auto set = [&](int i, int red, int green, int blue) {
        colours[4*i] = red;
        colours[4*i+1] = green;
        colours[4*i+2] = blue;
        colours[4*i+3] = 255;
    };
    set(0,255,0,255); // deliberately opaque in the source palette
    set(1,255,255,255);
    set(2,168,180,224);
    set(3,255,244,178);
    set(4,93,255,231);
    for (int i=0; i<128; ++i) {
        float t = float(i)/127;
        set(i+16, 23+229*t*t, 24+107*t*t, 68+78*t);
    }
    palette = r.CreatePalette(colours);
    std::array<byte,256*256> pixels{};
    for (int y=0; y<256; ++y) {
        for (int x=0; x<256; ++x) {
            float dx = (x-163)*4.f/3, dy = y-98;
            int index = 16 + std::min(y,127);
            if (dx*dx + dy*dy < 27*27 && (y<99 || y%5 != 0)) index = 3;
            if (y<65 && (x*319+y*197)%439 == 0) index = 1;
            pixels[y*256+x] = index;
        }
    }
    skyImage = r.CreateIndexTexture(256,256,pixels);
    const Vertex plane[] = {{{-128,96,-96},{0,0}},{{128,96,-96},{1,0}},{{128,-96,-96},{1,1}},
                            {{-128,96,-96},{0,0}},{{128,-96,-96},{1,1}},{{-128,-96,-96},{0,1}}};
    sky = r.CreateMesh(plane);
    std::array<byte,32*32> tiles{};
    for (int y=0; y<32; ++y)
        for (int x=0; x<32; ++x)
            tiles[y*32+x] = (x == 0 || y == 0) ? 2 : 1;
    texture = r.CreateIndexTexture(32,32,tiles);
    std::array<byte,16*16> mask{};
    for (int y=0; y<16; ++y)
        for (int x=0; x<16; ++x) {
            const int d = std::abs(2*x-15)+std::abs(2*y-15);
            if (d>=10 && d<=16) mask[16*y+x] = 4;
        }
    marker = r.CreateIndexTexture(16,16,mask);
    std::vector<Vertex> ground;
    auto corner = [](int x, int row) {
        float z = 2.f + row*2;
        float u = x*3.f;
        float distance = std::abs(u - 3.f*std::sin(z*.15f));
        float bank = std::min(std::max(distance-3.f,0.f)*.6f,12.f);
        float h = bank*(.75f + .38f*std::sin(.56f*u+.22f*z) + .28f*std::cos(.42f*z-.38f*u));
        float haze = z/64;
        uint c = bank == 0 ? Vertex::Rgba(31,157,179,255) :
            Vertex::Rgba(byte(45+h*5+92*haze),byte(31+h*3+33*haze),byte(94+h*4+32*haze),255);
        return Vertex({u,h-3,-z}, {float(x),float(row)}, c);
    };
    for (int j=0; j<30; ++j) {
        for (int i=-20; i<20; ++i) {
            auto a=corner(i,j), b=corner(i,j+1), c=corner(i+1,j+1), d=corner(i+1,j);
            ground.insert(ground.end(), {a,b,c,a,c,d});
        }
    }
    vertices = int(ground.size());
    terrain = r.CreateMesh(ground);
}

void Scene::frame(unsigned number)
{
    auto& r = renderer;
    const auto white = Vector4::One();
    const float t = float(number%3600)/60;
    r.Band = DepthBand::Front;
    auto move = Matrix4x4::CreateTranslation(std::sin(t)*1.5f,0,0);
    r.Draw(terrain,0,vertices,{texture,palette,white,1,Pass::Solid},0,move);
    r.Band = DepthBand::Back;
    r.Draw(sky,0,6,{skyImage,palette,white,1,Pass::DoubleSided});
    r.Band = DepthBand::Front;
    int mesh, first;
    auto sprites = r.Stream(6*16,mesh,first);
    for (int i=0; i<16; ++i) {
        float z = 4.f + std::fmod(i*2.5f + 40.f - std::fmod(t*4,40.f),40.f);
        float x = 3*std::sin(z*.15f)+std::sin(t)*1.5f;
        const float y = -1.5f, s = .24f;
        auto a=Vertex({x-s,y+s,-z},{0,0}), b=Vertex({x+s,y+s,-z},{1,0});
        auto c=Vertex({x+s,y-s,-z},{1,1}), d=Vertex({x-s,y-s,-z},{0,1});
        const Vertex quad[] = {a,b,c,a,c,d};
        std::copy_n(quad,6,sprites.begin()+i*6);
    }
    r.Draw(mesh,first,int(sprites.size()),{marker,palette,white,1,Pass::DoubleSided});
    const Vector4 mint{.4f,1,.92f,1};
    r.FillRect({33,315,414,24},{.025f,.03f,.12f,.8f});
    for (int i=0; i<=60; ++i)
        r.FillRect({42+6.6f*i,324,1.5f,i%10 == 0 ? 9.f : 4.f},white);
    r.FillRect({41+6.6f*(number%60),319,4,15},mint);
    r.Present(view,{.02f,.01f,.08f,1});
}
}
