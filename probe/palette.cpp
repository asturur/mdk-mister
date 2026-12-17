// Feed MDK's actual vertex layout and two representations of one texture
// through the ARM build of Pinedra's emulated device. No window or game files.
#include "engine/render/Renderer.h"
#include "engine/render/ColourMips.h"
#include "formats/Palette.h"
#include "pinedra_gl.h"
extern "C" {
#include "dev.h"
}
#include <cstdio>

using namespace Mdk;
using namespace Mdk::Engine::Render;

static void quad(float left, float right, DepthBand band, float z, uint colour)
{
    const auto range = DepthBands::Of(band);
    glDepthRangef(range.Min, range.Max);
    // MDK clip z is [0,w]. Here w=1.
    z = 2 * z - 1;
    const Vertex a{{left, 1, z}, {0, 0}, colour}, b{{right, 1, z}, {1, 0}, colour};
    const Vertex c{{right, -1, z}, {1, 1}, colour}, d{{left, -1, z}, {0, 1}, colour};
    const Vertex verts[] = {a, b, c, a, c, d};
    glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &verts[0].Position);
    glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex), &verts[0].Uv);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(Vertex), &verts[0].Colour);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    auto *dev = dev_open(1, 0); // Emulated only.
    if (!dev) return 3;
    pnd_gl_config cfg{};
    cfg.width = 128;
    cfg.height = 64;
    cfg.framebuffers = 2;
    cfg.discard_on_swap = 1;
    cfg.vp_scale[0] = cfg.vp_scale[1] = 1;
    cfg.capture_dir = argv[1];
    cfg.fast = 1;
    pnd_gl_create(dev, &cfg);
    glViewport(0, 0, 128, 64);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    const byte indices[] = {0, 1, 2, 255};
    std::array<byte, 256 * 3> rgb{};
    rgb[3 * 1] = rgb[3 * 2 + 1] = rgb[3 * 255 + 2] = 255;
    auto palette = Formats::Palette::FromRgb(rgb)->Rgba;
    const auto rgba = ColourMips::Expand(indices, palette);
    // palette.hlsl ignores stored alpha and discards only index zero.
    for (int i = 0; i < 256; ++i) palette[4 * i + 3] = i == 0 ? 0 : 255;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glEnable(GL_TEXTURE_2D);
    GLuint textures[2];
    glGenTextures(2, textures);
    for (int i = 0; i < 2; ++i) {
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        if (i == 0) {
            glColorTableEXT(GL_TEXTURE_2D, GL_RGBA, 256, GL_RGBA, GL_UNSIGNED_BYTE, palette.data());
            glTexImage2D(GL_TEXTURE_2D, 0, GL_COLOR_INDEX8_EXT, 2, 2, 0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE, indices);
        } else {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        }
        quad(i - 1, i, DepthBand::Front, 0.9f, Vertex::White);
    }
    // Draw the back arena last, nearer in local Z. It should only fill index 0.
    glDisable(GL_TEXTURE_2D);
    quad(-1, 1, DepthBand::Back, 0.1f, Vertex::Rgba(255, 255, 0, 255));
    pnd_gl_swap();
    const auto stats = *pnd_gl_get_stats();
    const auto error = glGetError();
    std::printf("vertex=%zu draws=%llu triangles=%llu unsupported=%llu GL error=%u\n",
        sizeof(Vertex), (unsigned long long)stats.draws, (unsigned long long)stats.triangles_out,
        (unsigned long long)stats.unsupported, error);
    pnd_gl_destroy();
    dev_close(dev);
    return error != GL_NO_ERROR || stats.unsupported || stats.vtx_dropped;
}
