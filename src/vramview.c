// vramview.c -- for the developers: shows the video memory on the screen. Nothing starts it in the release

#include "common.h"

static int x = 0;
static int y = 0;
int pixel_storage = 0;
int scroll_speed = 1;
int frame_1 = 0;
sceGsDBuff vramdb;

/*
================
ControlInput

The pad moves the part that is shown, L1 to R2 choose its pixel format, triangle moves slowly
================
*/
void ControlInput(void)
{
    if (controller1.Left) {
        x -= scroll_speed;
        if (x <= 0) {
            x = 0;
        }
    }
    if (controller1.Right) {
        // nothing under this test in the release
    }

    if (controller1.Up) {
        y -= scroll_speed;
        if (y <= 0) {
            y = 0;
        }
    }

    if (controller1.Down) {
        y += scroll_speed;
        if (pixel_storage == 2 || pixel_storage == 10) {
            if (y >= 6560) {
                y = 6560;
            }
        } else if (y >= 1280) {
            y = 1280;
        }
    }

    if (controller1.L1) {
        pixel_storage = 0;
    }
    if (controller1.L2) {
        pixel_storage = 1;
    }
    if (controller1.R1) {
        pixel_storage = 2;
    }
    if (controller1.R2) {
        pixel_storage = 10;
    }
    if (controller1.Start) {
        if (pixel_storage == 2) {
            frame_1 = 0;
        }
        if (pixel_storage == 0) {
            frame_1 = 0;
            y = 0;
        }
    }

    if (controller1.Triangle) {
        scroll_speed = 1;
    } else {
        scroll_speed = 10;
    }
}

/*
================
vramview_loop

One frame: runs the game's as well
================
*/
void vramview_loop(void)
{
    void (*prevcall)();

    prevcall = get_prevmode();

    prevcall();

    ControlInput();

    vramdb.disp[0].dispfb.FBP = (unsigned int) y;
    vramdb.disp[0].dispfb.PSM = (unsigned int) pixel_storage;

    FlushCache(0);

    FlushCache(0);
    sceGsSwapDBuff(&vramdb, 0);

    frame_cnt++;
}

/*
================
vramview_init
================
*/
void vramview_init(void)
{
    ASSERT(0);
    set_gamemode(vramview_loop);
    pixel_storage = 0;

    sceGsSwapDBuff(&vramdb, 0);
}
