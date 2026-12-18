// Arm the emulated driver only for the exact frame chosen by MDK's
// --screenshot. The number of loading-screen swaps varies with host speed.
#include "gl_int.h"
// The capture runner owns the emulated GL context directly, without SDL.
void resize_capture(int width, int height)
{
    fb_resize(width, height);
}

void capture_current_frame(void)
{
    g->cfg.capture_frame = g->frame;
}
