// Arm the emulated driver only for the exact frame chosen by MDK's
// --screenshot. The number of loading-screen swaps varies with host speed.
#include "gl_int.h"
void capture_current_frame(void)
{
    g->cfg.capture_frame = g->frame;
}
