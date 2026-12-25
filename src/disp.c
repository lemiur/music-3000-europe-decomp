// disp.c -- shows the decoded pictures of a film, after the example of Sony's MPEG library

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define GS_CSR     ((volatile u_long *) 0x12001000)
#define SCE_GS_PRIM         0x00
#define SCE_GS_UV           0x03
#define SCE_GS_XYZ2         0x05
#define SCE_GS_TEX0_1       0x06
#define SCE_GS_TEX1_1       0x14
#define SCE_GS_TEXFLUSH     0x3F
#define SCE_GS_BITBLTBUF    0x50
#define SCE_GS_TRXPOS       0x51
#define SCE_GS_TRXREG       0x52
#define SCE_GS_TRXDIR       0x53

int isCountVblank = 0;
int vblankCount = 0;
int isFrameEnd = 0;
int oddeven = 0;
int handler_error = 0;
int poly_x = 27648;
int poly_y = 30848;
int poly_w = 10240;
int poly_h = 3840;
sceGsDBuff mdb;

/*
================
setImageTag

Builds the chain that loads a picture into the GS memory in blocks of 16 by 16 pixels (index 0 only) and draws it on the
screen
================
*/
void setImageTag(u_int *tags, void *image, int index, int image_w, int image_h)
{
    u_int dbp;
    u_int dbw;
    u_int dpsm;
    u_int dir;
    u_int dsax;
    u_int dsay;
    u_int rrw;
    u_int rrh;
    u_int xdir;
    int mbx = image_w >> 4;
    int mby = image_h >> 4;
    int i;
    int j;
    sceGifPacket packet;
    u_long giftag[2] = { 0x1000000000000000L, 14 };
    u_long giftag_eop[2] = { 0x1000000000008000L, 14 };
    Rect tex;
    Rect poly;

    sceGifPkInit(&packet, UncAddr(tags));
    sceGifPkReset(&packet);

    if (index == 0) {
        dbp = 0x1400;
        dbw = 10;
        dpsm = 0;

        dir = 0;
        dsax = 0;
        dsay = 0;

        rrw = 16;
        rrh = 16;

        xdir = 0;

        sceGifPkCnt(&packet, 0, 0, 0);
        sceGifPkOpenGifTag(&packet, *(u_long128 *) giftag);
        sceGifPkAddGsAD(&packet, SCE_GS_BITBLTBUF, ((long) dbp << 32) | ((long) dbw << 48) | ((long) dpsm << 56));

        sceGifPkAddGsAD(&packet, SCE_GS_TRXREG, rrw | ((long) rrh << 32));
        sceGifPkCloseGifTag(&packet);

        for (i = 0; i < mbx; i++) {
            for (j = 0; j < mby; j++) {
                sceGifPkCnt(&packet, 0, 0, 0);
                sceGifPkOpenGifTag(&packet, *(u_long128 *) giftag);
                sceGifPkAddGsAD(&packet, SCE_GS_TRXPOS, ((long) (unsigned int) (i * 16 + dsax) << 32)
                        | ((long) (unsigned int) (j * 16 + dsay) << 48));

                sceGifPkAddGsAD(&packet, SCE_GS_TRXDIR, xdir);
                sceGifPkCloseGifTag(&packet);
                {
                    u_long *tag;

                    tag = (u_long *) sceGifPkReserve(&packet, 4);
                    *tag = 0x800000000000040L;
                    tag[1] = 0;
                }

                sceGifPkRef(&packet, DmaAddr(image), 64, 0, 0, 0);
                image = (void *) ((int) image + 1024);
            }
        }
    }

    tex.x = 8;
    tex.y = 8;
    tex.w = image_w << 4;
    tex.h = image_h << 4;

    poly.x = poly_x;
    poly.y = poly_y;
    poly.w = poly_w;
    poly.h = poly_h;

    sceGifPkEnd(&packet, 0, 0, 0);
    sceGifPkOpenGifTag(&packet, *(u_long128 *) giftag_eop);
    sceGifPkAddGsAD(&packet, SCE_GS_TEXFLUSH, 0);
    sceGifPkAddGsAD(&packet, SCE_GS_TEX1_1, 96);
    sceGifPkAddGsAD(&packet, SCE_GS_TEX0_1, 0xAA8029400L);
    sceGifPkAddGsAD(&packet, SCE_GS_PRIM, 278);
    sceGifPkAddGsAD(&packet, SCE_GS_UV, tex.x | ((long) tex.y << 16));
    sceGifPkAddGsAD(&packet, SCE_GS_XYZ2, poly.x | ((long) poly.y << 16));
    sceGifPkAddGsAD(&packet, SCE_GS_UV, (tex.x + tex.w) | ((long) (tex.y + tex.h) << 16));
    sceGifPkAddGsAD(&packet, SCE_GS_XYZ2, (poly.x + poly.w) | ((long) (poly.y + poly.h) << 16));
    sceGifPkCloseGifTag(&packet);
    sceGifPkTerminate(&packet);
}

/*
================
vblankHandler

Shows the next picture: the even field first, then the odd one. A late picture is counted in frd
================
*/
int vblankHandler(int val)
{
    oddeven = (*GS_CSR >> 13) & 1;

    dmaGIF = sceDmaGetChan(2);

    if (isCountVblank) {
        VoTag *tag;

        vblankCount++;

        handler_error = sceGsSyncPath(1, 0);
        if (handler_error == 0) {
            tag = voBufGetTag(&voBuf);
            if (!tag) {
                frd++;
                EI2();
                return 0;
            }

            sceGsSetHalfOffset(oddeven & 1 ? UncAddr(&mdb.draw1) : UncAddr(&mdb.draw0), 2048, 2048, oddeven ^ 1);

            if (oddeven == 0 && tag->status == 2) {
                sceGsSwapDBuff(&mdb, 0);

                SYNC_PATH("disp.c", 166);
                sceDmaSend(dmaGIF, &tag->v);
                tag->status = 1;
            } else if (oddeven == 1 && tag->status == 1) {
                sceGsSwapDBuff(&mdb, 1);

                SYNC_PATH("disp.c", 175);
                sceDmaSend(dmaGIF, &tag->v[1]);
                tag->status = 0;
                isFrameEnd = 1;
            }
        }
    }
    ExitHandler();
    return 0;
}

/*
================
handler_endimage
================
*/
int handler_endimage(int val)
{
    if (isFrameEnd) {
        voBufDecCount(&voBuf);
        isFrameEnd = 0;
    }
    ExitHandler();
    return 0;
}

/*
================
startDisplay

Waits for the right field and starts
================
*/
void startDisplay(int waitEven)
{
    while (sceGsSyncV(0) == waitEven) {
    }
    frd = 0;
    isCountVblank = 1;
    vblankCount = 0;
}

/*
================
endDisplay
================
*/
void endDisplay(void)
{
    isCountVblank = 0;
    frd = 0;
}
