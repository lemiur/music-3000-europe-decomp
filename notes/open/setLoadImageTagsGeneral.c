// setLoadImageTagsGeneral, video.c -- open
//
// 88 of 135 instructions differ. The calls and their arguments are the same; what differs is how p is counted up in the inner loop. The original
// keeps p + 4 in a register of its own ($s0), adds 96 to it on the ways back to the heads of both loops, and makes the other addresses out of it.
// Here the compiler turns p itself into that. Tried: every way to spread the six steps of p over the block (32 forms, 76 to 100 differ), steps in the
// head of the for, a second pointer (76 to 86), a step from a local (65), the condition as an if.

#include "common.h"

/*
================
setLoadImageTagsGeneral

The chain that loads a picture of 20 by 15 blocks into the GS, a block of 16 by 16 pixels at a time
================
*/
static void setLoadImageTagsGeneral(u_int *tags, void *image, int skip, int texbp)
{
    u_int *p;
    int i;
    int j;

    p = (u_int *) ((u_int) tags | 0x20000000);

    setDMAscTag(p, 0, 0, 0, 1, 0, 3);
    p += 4;
    setGIFtag(p, 14, 1, 0, 0, 0, 0, 2);
    p += 4;
    setBITBLTBUF(p, texbp, 5, 0);
    p += 4;
    setTRXREG(p, 16, 16);
    p += 4;

    for (j = 0; j < 15; j++) {
        for (i = 0; i < 20; i++, image += skip) {
            int eop = j == 14 && i == 19 ? 1 : 0;

            setDMAscTag(p, 0, 0, 0, 1, 0, 4);
            p += 4;
            setGIFtag(p, 14, 1, 0, 0, 0, 0, 2);
            p += 4;
            setTRXPOS(p, 0, i * 16, j * 16);
            p += 4;
            setTRXDIR(p, 0);
            p += 4;
            setGIFtag(p, 0, 0, 2, 0, 0, eop, 64);
            p += 4;
            setDMAscTag(p, 0, IPUDmaAddr(image), 0, 3, 0, 64);
            p += 4;
        }
    }
    setDMAscTag(p, 0, 0, 0, 7, 0, 0);
}
