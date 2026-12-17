#include "Scene.h"
#include "pinedra_gl.h"
extern "C" {
#include "dev.h"
}
#include <cstdio>

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    auto* dev = dev_open(1,0);
    if (!dev) return 3;
    pnd_gl_config cfg{};
    cfg.width = 640;
    cfg.height = 480;
    cfg.framebuffers = 2;
    cfg.discard_on_swap = cfg.fast = 1;
    cfg.vp_scale[0] = cfg.vp_scale[1] = 1;
    cfg.capture_dir = argv[1];
    cfg.capture_frame = 1;
    pnd_gl_create(dev,&cfg);
    int status = 0;
    {
        Video::Renderer r(pnd_gl_swap);
        auto scope = r.Mark();
        Video::Scene scene(r);
        scene.frame(0);
        auto warm = *pnd_gl_get_stats();
        scene.frame(1);
        auto stats = *pnd_gl_get_stats();
        printf("640x480 draws=%d triangles=%d uploads after warmup=%llu unsupported=%llu dropped=%llu\n",
               r.Stats().DrawCalls, r.Stats().Triangles, (unsigned long long)(stats.tex_uploads - warm.tex_uploads),
               (unsigned long long)stats.unsupported, (unsigned long long)stats.vtx_dropped);
        if (stats.unsupported || stats.vtx_dropped || stats.tex_uploads != warm.tex_uploads ||
            r.Stats().Triangles < 1000 || stats.frame != 2) status = 1;
        r.Release(scope);
        if (r.Mark() != scope) status = 1;
    }
    pnd_gl_destroy();
    dev_close(dev);
    return status;
}
