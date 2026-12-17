#pragma once
#include "engine/render/Renderer.h"

namespace Video {
using Mdk::Engine::Render::Renderer;
class Scene {
    Renderer& renderer;
    int terrain, sky, skyImage, palette, texture, marker;
    int vertices;
    Mdk::Engine::Render::View view{};
public:
    explicit Scene(Renderer&);
    void frame(unsigned number);
};
}
