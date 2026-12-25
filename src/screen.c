// screen.c -- the frame buffers and the GS registers that hold for a whole frame The game draws into a buffer of 640 by
// 512 pixels in 32 bits. SetDrawEnv copies it, with a filter against flicker, to the one of 16 bits that is shown.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define T1_COUNT   ((volatile u_int *) 0x10000800)
#define T1_MODE    ((volatile u_int *) 0x10000810)
#define GS_CSR     ((volatile u_long *) 0x12001000)
#define SCE_GS_SCANMSK      0x22
#define SCE_GS_SCISSOR_1    0x40
#define SCE_GS_ALPHA_1      0x42
#define SCE_GS_DTHE         0x45
#define SCE_GS_TEST_1       0x47

static int GrabVRAM(char *pFileName);
static int GrabPreviewWindow(char *pFileName);
static int GrabZBUF(char *pFileName);

static int g_bViewDraw = 0;
static int g_nPrevMode = 0;
static int g_bDoBlt = 0;
int g_bShowFSIcon = 0;
int g_nTrackPos = 0;
void (*g_pFSInfo)() = NULL;
static SPRITE_LIST_TEX *g_pFSIcon = NULL;
int g_nDumpNum = 0;
int g_nDumpNumZ = 0;
int g_bGrabScreen = 0;
int g_bGrabZ = 0;
int g_bGrabPreview = 0;
static char *g_pScrBuf = NULL;
int frame_cnt;
sceDmaChan *dmaGIF;
sceGsDBuffDc db;
sceGsDBuff scrn2;
int g_nLastScissor[4];
int animw;
int animh;
int field;

/*
================
InitDrawImage
================
*/
void InitDrawImage(void)
{
    dmaGIF = sceDmaGetChan(2);

    FlushCache(0);

    *T1_MODE = 131;

    while (!sceGsSyncV(0)) {
    }
}

/*
================
ClearVRAM

Clears the GS memory in 16 pieces
================
*/
void ClearVRAM(void)
{
    int i;
    sceGsLoadImage Tex;
    u_long128 *pBlank;
    int nSize = 0x40000;

    pBlank = memalign(64, nSize);
    if (pBlank) {
        memset(pBlank, 0, nSize);

        for (i = 0; i < 16; i++) {
            sceGsSetDefLoadImage(&Tex, i * 1024, 8, 0, 0, 0, 512, 128);
            FlushCache(0);
            sceGsExecLoadImage(&Tex, pBlank);
            SYNC_PATH("screen.c", 86);
        }

        free(pBlank);
    }
}

/*
================
InitGraphics
================
*/
void InitGraphics(char mode)
{
    sceGsSyncV(0);

    sceGsResetGraph(0, 1, 3, 0);

    sceGsSyncV(0);

    sceGsSetDefDBuffDc(&db, 0, 640, 512, 3, 58, 1);
    ResetDisplayDelta();

    sceGsSyncV(0);

    db.clear0.rgbaq.R = 0;
    db.clear0.rgbaq.G = 0;
    db.clear0.rgbaq.B = 0;
    db.clear0.rgbaq.Q = 1.0f;
    db.clear1.rgbaq.R = 0;
    db.clear1.rgbaq.G = 0;
    db.clear1.rgbaq.B = 0;
    db.clear1.rgbaq.Q = 1.0f;

    sceGsSyncV(0);
    if (mode == 0) {
        ClearVRAM();
    }
    InitDrawImage();
}

/*
================
ResetDisplayDelta

Moves the picture to the place that is chosen in the options
================
*/
void ResetDisplayDelta(void)
{
    db.disp[0].display.DX = options.screen_x + 680;
    db.disp[0].display.DY = options.screen_y + 92;
    db.disp[1].display.DX = options.screen_x + 680;
    db.disp[1].display.DY = options.screen_y + 92;
}

int scan_a_1 = 0;

int scan_a_2 = 2;

int scan_a_3 = 2;

int scan_a_4 = 1;

static u_long g_PushReg[5][2] = {
    { 0x1000000000008004L, 14 },
    { 0xA0A0A000A0A0000L, 80 },
    { 0, 81 },
    { 0x20000000280L, 82 },
    { 2, 83 }
};

/*
================
SetAlphaBlend

Sets blending and tests to what most of the game needs
================
*/
void SetAlphaBlend(int pixel)
{
    sceGifPacket a_pkt;

    SYNC_PATH("screen.c", 148);
    sceGifPkInit(&a_pkt, g_pGifPacket);
    sceGifPkReset(&a_pkt);

    sceGifPkAddGsData(&a_pkt, 0x1000000000008005L);
    sceGifPkAddGsData(&a_pkt, 14);

    sceGifPkAddGsData(&a_pkt, 68);
    sceGifPkAddGsData(&a_pkt, 66);

    sceGifPkAddGsData(&a_pkt, 0);
    sceGifPkAddGsData(&a_pkt, 73);

    sceGifPkAddGsData(&a_pkt, 1);
    sceGifPkAddGsData(&a_pkt, 74);

    sceGifPkAddGsData(&a_pkt, 0x7F00008000L);
    sceGifPkAddGsData(&a_pkt, 59);

    sceGifPkAddGsData(&a_pkt, 327709);
    sceGifPkAddGsData(&a_pkt, 71);

    sceGifPkTerminate(&a_pkt);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) a_pkt.pBase & 0xFFFFFFF), sceGifPkSize(&a_pkt), 178, "screen.c");
}

/*
================
FeedBackRect

Draws a part of the screen's memory as a texture
================
*/
void FeedBackRect(int addr, int x0, int y0, int x1, int y1, unsigned char r, unsigned char g, unsigned char b, int u0,
        int v0, int u1, int v1, int Zval, int a0, int a1)
{
    sceGifPacket gif_pkt_spr;

    SYNC_PATH("screen.c", 190);
    sceGifPkInit(&gif_pkt_spr, g_pGifPacket);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x84E9800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE5353160);

    sceGifPkAddGsData(&gif_pkt_spr, 470);

    sceGifPkAddGsData(&gif_pkt_spr, addr | 0x28000 | ((long) g_nPrevMode << 20) | 0x2000000668000000L);

    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24) | 0x3F80000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 28672) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 28672) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 0xB0110C5);

    sceGifPkTerminate(&gif_pkt_spr);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0xFFFFFFF), sceGifPkSize(&gif_pkt_spr),
            230, "screen.c");
}

/*
================
SetGsRegister
================
*/
void SetGsRegister(u_long gsregister, u_long value)
{
    sceGifPacket a_pkt;

    SYNC_PATH("screen.c", 244);
    sceGifPkInit(&a_pkt, g_pGifPacket);
    sceGifPkReset(&a_pkt);

    sceGifPkAddGsData(&a_pkt, 0x1000000000008001L);
    sceGifPkAddGsData(&a_pkt, 14);

    sceGifPkAddGsData(&a_pkt, value);
    sceGifPkAddGsData(&a_pkt, gsregister);

    sceGifPkTerminate(&a_pkt);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) a_pkt.pBase & 0xFFFFFFF), sceGifPkSize(&a_pkt), 261, "screen.c");
}

/*
================
set_dither_matrix
================
*/
void set_dither_matrix(void)
{
    sceGifPacket a_pkt;

    SYNC_PATH("screen.c", 272);
    sceGifPkInit(&a_pkt, g_pGifPacket);
    sceGifPkReset(&a_pkt);

    sceGifPkAddGsData(&a_pkt, 0x1000000000008001L);
    sceGifPkAddGsData(&a_pkt, 14);

    sceGifPkAddGsData(&a_pkt, 0x6071716060717160L);

    sceGifPkAddGsData(&a_pkt, 68);

    sceGifPkTerminate(&a_pkt);
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) a_pkt.pBase & 0xFFFFFFF), sceGifPkSize(&a_pkt), 304, "screen.c");
}

/*
================
ClearHalfFrameForFX
================
*/
void ClearHalfFrameForFX(void)
{
    g_bDoBlt = 1;
}

/*
================
PushScreenForFX

Copies the picture so that the video effects can use it
================
*/
static void PushScreenForFX(void)
{
    DBGsceDmaSendN2(dmaGIF, g_PushReg, 5, 331, "screen.c");
    SYNC_PATH("screen.c", 332);
}

/*
================
PushVRAMForFMV

Saves the part of the GS memory that a film overwrites, in four pieces
================
*/
void PushVRAMForFMV(void)
{
    unsigned int i;
    unsigned int nAct;
    sceGsStoreImage Tex;

    g_pScrBuf = NMF_alloc(0x140080, 3, &g_pScrBuf);
    nAct = (int) (g_pScrBuf + 127) & ~0x7FU;

    for (i = 0; i < 4; i++) {
        sceGsSetDefStoreImage(&Tex, 0x1E00, 10, 0, 0, i * 128, 640, 128);
        FlushCache(0);
        sceGsExecStoreImage(&Tex, (u_long128 *) (i * 0x50000 + nAct));
        SYNC_PATH("screen.c", 352);
        FlushCache(0);
    }
}

/*
================
PopVRAMForFMV
================
*/
void PopVRAMForFMV(void)
{
    unsigned int i;
    unsigned int nAct = (int) (g_pScrBuf + 127) & ~0x7FU;
    sceGsLoadImage Tex;

    ASSERT(g_pScrBuf);
    for (i = 0; i < 4; i++) {
        sceGsSetDefLoadImage(&Tex, 0x1E00, 10, 0, 0, i * 128, 640, 128);
        FlushCache(0);
        sceGsExecLoadImage(&Tex, (u_long128 *) (i * 0x50000 + nAct));
        SYNC_PATH("screen.c", 372);
        FlushCache(0);
    }

    NMF_free(g_pScrBuf);
    g_pScrBuf = NULL;
}

/*
================
FullScreenDetails

The icon and the text over the full screen
================
*/
void FullScreenDetails(void)
{
    if (g_bShowFSIcon || g_pFSInfo) {
        if (!g_pFSIcon && g_bShowFSIcon) {
            int nX;
            int nY;

            BF_IconGetSize(ICON_FULLSCREEN_ICON, &nX, &nY);
            g_pFSIcon = BF_IconPrintUnManaged(ICON_FULLSCREEN_ICON, 630 - nX, 470 - nY, -1, 0x20FFFFFF, 0);
        }

        if (g_pFSIcon) {
            render_sprite_list_tex(g_pFSIcon);
        }
        BF_SetCachedPrint();
        if (g_pFSInfo) {
            g_pFSInfo(g_nTrackPos);
            g_pFSInfo = NULL;
        }
        BF_PrintCached();
    }
}

/*
================
SetDrawEnv

Copies the last picture to the buffer that is shown, three times with a small shift, and sets both buffers up for the
next one
================
*/
static void SetDrawEnv(void)
{
    static int bDone = 0;

    if (bDone == 0) {
        sceGsSetDefDBuff(&scrn2, 10, 640, 512, 0, 58, 1);
        bDone = 1;
    }

    if (g_bViewDraw) {
        db.disp[1].dispfb.FBP = 0;
        db.disp[0].dispfb.FBP = 0;
        db.disp[1].dispfb.PSM = 0;
        db.disp[0].dispfb.PSM = 0;
        scrn2.disp[1].dispfb.FBP = 0;
        scrn2.disp[0].dispfb.FBP = 0;
        scrn2.disp[1].dispfb.PSM = 0;
        scrn2.disp[0].dispfb.PSM = 0;
    } else {
        db.disp[0].dispfb.FBP = 160;
        db.disp[0].dispfb.PSM = 10;
        db.disp[1].dispfb.FBP = 160;
        db.disp[1].dispfb.PSM = 10;
        scrn2.disp[0].dispfb.FBP = 160;
        scrn2.disp[0].dispfb.PSM = 10;
        scrn2.disp[1].dispfb.FBP = 160;
        scrn2.disp[1].dispfb.PSM = 10;
    }

    db.draw01.frame1.FBP = 0;
    db.draw01.zbuf1.ZBP = 432;
    db.draw01.zbuf1.PSM = 10;
    db.draw01.zbuf1.ZMSK = 0;
    db.draw02.frame2.FBP = 0;
    db.draw02.zbuf2.ZBP = 432;
    db.draw02.zbuf2.PSM = 10;
    db.draw02.zbuf2.ZMSK = 0;

    db.draw11.frame1.FBP = 0;
    db.draw11.zbuf1.ZBP = 432;
    db.draw11.zbuf1.PSM = 10;
    db.draw11.zbuf1.ZMSK = 0;
    db.draw12.frame2.FBP = 0;
    db.draw12.zbuf2.ZBP = 432;
    db.draw12.zbuf2.PSM = 10;
    db.draw12.zbuf2.ZMSK = 0;

    scrn2.draw0.frame1.FBP = 160;
    scrn2.draw0.frame1.PSM = 10;
    scrn2.draw0.zbuf1.ZBP = 432;
    scrn2.draw0.zbuf1.PSM = 10;
    scrn2.draw0.zbuf1.ZMSK = 0;

    if (g_bPrevGlobalFX) {
        db.draw01.frame1.PSM = 10;
        db.draw02.frame2.PSM = 10;
        db.draw11.frame1.PSM = 10;
        db.draw12.frame2.PSM = 10;
    } else {
        db.draw01.frame1.PSM = 0;
        db.draw02.frame2.PSM = 0;
        db.draw11.frame1.PSM = 0;
        db.draw12.frame2.PSM = 0;
    }

    SYNC_PATH("screen.c", 481);
    FlushCache(0);
    sceGsSwapDBuff(&scrn2, 0);
    SYNC_PATH("screen.c", 484);
    set_dither_matrix();
    SetGsRegister(SCE_GS_TEST_1, 196637);
    SetGsRegister(SCE_GS_ALPHA_1, scan_a_1 | ((long) scan_a_2 << 2) | ((long) scan_a_3 << 4) | 0x8000000080L);
    SetGsRegister(SCE_GS_DTHE, 1);

    FeedBackRect(0, 0, 0, 10224, 7664, 64, 64, 64, 0, 0, 10224, 7664, 0, 128, 128);

    SetGsRegister(SCE_GS_ALPHA_1, scan_a_1 | ((long) scan_a_2 << 2) | ((long) scan_a_3 << 4) | ((long) scan_a_4 << 6)
            | 0x2000000000L);

    FeedBackRect(0, 0, 16, 10224, 0x1E00, 128, 128, 128, 0, 0, 10224, 7664, 0, 128, 128);

    FeedBackRect(0, 0, -16, 10224, 7648, 128, 128, 128, 0, 0, 10224, 7664, 0, 128, 128);

    SetGsRegister(SCE_GS_DTHE, 1);

    if ((int) db.draw01.frame1.PSM == 10 && db.draw01.frame1.PSM != g_nPrevMode) {
        ClearHalfFrameForFX();
    }
    g_nPrevMode = db.draw01.frame1.PSM;
}

/*
================
FrameBegin
================
*/
void FrameBegin(void)
{
    *T1_COUNT = 0;

    field = !(*GS_CSR & 0x2000);

    SYNC_PATH("screen.c", 567);
    FlushCache(0);

    SYNC_PATH("screen.c", 571);
    SetGsRegister(34, 0);
    SetDrawEnv();

    sceGsSwapDBuffDc(&db, frame_cnt);
    SetAlphaBlend(0);

    frame_cnt++;
}

/*
================
FrameEnd

Prepares the picture for the global video effects, and writes screenshots when a debugger asks for them
================
*/
void FrameEnd(void)
{
    char Buffer[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    SYNC_PATH("screen.c", 588);
    g_bPrevGlobalFX = g_bDoGlobalFX;

    if (g_bDoGlobalFX) {
        if ((int) db.draw01.frame1.PSM == 10) {
            if (g_bDoBlt) {
                PushScreenForFX();
                g_bDoBlt = 0;
            }

            FX_load_video_preview(1);
        }

        if ((int) db.draw01.frame1.PSM == 10) {
            PushScreenForFX();
        }
        g_bDoGlobalFX = 0;
    }

    FullScreenDetails();

    if (g_bGrabScreen) {
        sprintf(Buffer, "vram%03d.raw", g_nDumpNum++);

        if (GrabVRAM(Buffer) >= 0) {
            g_bGrabScreen = 0;
        }
    }
    if (g_bGrabPreview) {
        GrabPreviewWindow("preview.raw");
        g_bGrabPreview = 0;
    }

    if (g_bGrabZ) {
        sprintf(Buffer, "zbuf%03d.raw", g_nDumpNumZ++);

        if (GrabZBUF(Buffer) >= 0) {
            g_bGrabZ = 0;
        }
    }
}

/*
================
SetScissor
================
*/
void SetScissor(int x1, int y1, int x2, int y2)
{
    x1 = MAX(0, x1);
    y1 = MAX(0, y1);
    x2 = MIN(639, x2);
    y2 = MIN(511, y2);

    g_nLastScissor[0] = x1;
    g_nLastScissor[1] = x2;
    g_nLastScissor[2] = y1;
    g_nLastScissor[3] = y2;

    SetGsRegister(SCE_GS_SCISSOR_1, x1 | ((long) x2 << 16) | ((long) y1 << 32) | ((long) y2 << 48));
}

/*
================
GrabVRAM
================
*/
static int GrabVRAM(char *pFileName)
{
    return 1;
}

/*
================
GrabPreviewWindow

Writes the preview window to a file and paints it white
================
*/
static int GrabPreviewWindow(char *pFileName)
{
    sceGsLoadImage lTex;
    sceGsStoreImage pTex;
    int file;
    u_long128 *pic;

    pic = memalign(16, 28288);

    if (!pic) {
        scePrintf("Unable to alloc (for vram dump)\n");
        return 0;
    }

    file = FileOpenWrite(pFileName);
    if (file < 0) {
        scePrintf("Unable to open vram file : %s\n", pFileName);

        free(pic);
        return -1;
    }

    memset(pic, 0, 28288);
    SYNC_PATH("screen.c", 734);
    sceGsSetDefStoreImage(&pTex, 0, 10, 0, 203, 402, 104, 68);

    FlushCache(0);
    sceGsExecStoreImage(&pTex, pic);
    SYNC_PATH("screen.c", 750);
    FileWrite(file, (char *) pic, 28288);
    FlushCache(0);

    FileClose(file);

    scePrintf("Written to : %s\n", pFileName);
    {
        int i;
        int *p;

        p = (int *) pic;
        for (i = 0; i < 7072; i++) {
            p[i] = -1;
        }
    }

    sceGsSetDefLoadImage(&lTex, 0, 10, 0, 203, 402, 104, 68);

    FlushCache(0);
    sceGsExecLoadImage(&lTex, pic);
    SYNC_PATH("screen.c", 780);
    free(pic);

    return 1;
}

/*
================
GrabZBUF
================
*/
static int GrabZBUF(char *pFileName)
{
    return 1;
}
