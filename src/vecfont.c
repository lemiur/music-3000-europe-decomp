// vecfont.c -- the font made of triangles for the text of the videos, and the piano keys of the riff editor. The VU1
// program vf_micro draws both A letter is a list of vertices in the font file, which goes to the VU as it is. Below 17
// pixels the ordinary bitmap font looks better.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define D1_CHCR    ((volatile u_int *) 0x10009000)
#define D1_QWC     ((volatile u_int *) 0x10009020)
#define D1_TADR    ((volatile u_int *) 0x10009030)
#define D_STAT     ((volatile u_int *) 0x1000E010)

static vecpacket_t *g_pFile = NULL;
static vecpacket_t *g_pKFile = NULL;
static const float g_fWinVals[3][2] = {
    { 1728.0f, 1792.0f },
    { 1888.0f, 1928.0f },
    { 1888.0f, 1928.0f }
};
static u_long g_NewFrame[2][6][2] = {
    {
        { 0x1000000000008005L, 14 },
        { 328072, 77 },
        { 0x788000007600L, 25 },
        { 0xEF0000013F0000L, 65 },
        { 0x10A0001B0L, 79 },
        { 196637, 72 }
    },
    {
        { 0x1000000000008005L, 14 },
        { 328032, 77 },
        { 0x788000007600L, 25 },
        { 0xEF0000013F0000L, 65 },
        { 0x10A0001B0L, 79 },
        { 196637, 72 }
    }
};
static u_long g_Clear[5][2] = {
    { 0x1000000000008004L, 14 },
    { 518 },
    { 0x3F80000080000000L, 1 },
    { 0xFFFF78807600L, 5 },
    { 0xFFFF87808A00L, 5 }
};
static u_long g_ClearBmp[9][2] = {
    { 0x1000000000008008L, 14 },
    { 328072, 76 },
    { 0xEF0000013F0000L, 64 },
    { 0x10A0001B0L, 78 },
    { 196637, 71 },
    { 6 },
    { 0x3F80000080000000L, 1 },
    { 0xFFFF70006C00L, 5 },
    { 0xFFFF7F008000L, 5 }
};
static u_long g_RestoreBmp[5][2] = {
    { 0x1000000000008004L, 14 },
    { 0xA0000, 76 },
    { 0x1DF0000027F0000L, 64 },
    { 0xA0001B0, 78 },
    { 327709, 71 }
};
static u_long g_Reset[2][2] = {
    { 0x1000000000008001L, 14 },
    { 1, 63 }
};

/*
================
OpenFile

Loads a font. The offsets of the 223 letters in the file become addresses
================
*/
static void OpenFile(char *pName, vecpacket_t **ppPacket)
{
    int i;
    int nSize;

    nSize = WadPositionFile(0, pName);

    if (nSize == 0) {
        return;
    }
    *ppPacket = memalign(128, nSize);
    WadReadFile(0, (char *) *ppPacket, nSize);

    for (i = 0; i < 223; i++) {
        unsigned int nRealAddr = (int) (*ppPacket)->ppData[i] + (int) *ppPacket;

        (*ppPacket)->ppData[i] = (unsigned int *) nRealAddr;
        (*ppPacket)->ppData[i][1] = nRealAddr + 16;
        (*ppPacket)->ppData[i][2] = 0;
        (*ppPacket)->ppData[i][3] = 0;
    }
}

/*
================
VF_Init
================
*/
void VF_Init(void)
{
    VU1_AddCode((u_int *) &vf_micro, eVuFont);

    OpenFile("ee/Font/Font.mvf", &g_pFile);
    OpenFile("ee/Font/Keys.mvf", &g_pKFile);
}

/*
================
VF_Exit
================
*/
void VF_Exit(void)
{
    if (g_pFile) {
        free(g_pFile);
        g_pFile = NULL;
    }

    if (g_pKFile) {
        free(g_pKFile);
        g_pKFile = NULL;
    }
}

/*
================
VF_FntPrintLine

Adds one line of text to the packet. Returns its width. Without a packet it only measures
================
*/
static int VF_FntPrintLine(sceVif1Packet *pPacket, char *pString, int x, int y, unsigned int nColour, int nScale,
        unsigned int nZVal, float *pWin, int nContext)
{
    int nCount;
    int nTotLen;

    if (pPacket) {
        sceVif1PkOpenUpkCode(pPacket, 0, 108, 1, 1);

        sceVif1PkAddUpkData64(pPacket, nContext ? 0x1102400000008001L : 0x1002400000008001L);

        sceVif1PkAddUpkData64(pPacket, 1);

        sceVif1PkAddUpkData32(pPacket, nColour);
        sceVif1PkAddUpkData32(pPacket, nColour >> 8);
        sceVif1PkAddUpkData32(pPacket, nColour >> 16);
        sceVif1PkAddUpkData32(pPacket, nColour >> 24);

        sceVif1PkAddUpkData32(pPacket, (unsigned int) (x + nScale * 0.48f));
        sceVif1PkAddUpkData32(pPacket, (nScale >> 1) + y);
        sceVif1PkAddUpkData32(pPacket, nScale);
        sceVif1PkAddUpkData32(pPacket, nScale);

        sceVif1PkAddUpkData32N(pPacket, (unsigned int *) pWin, 2);
        sceVif1PkAddUpkData64(pPacket, nZVal);

        sceVif1PkCloseUpkCode(pPacket);
        sceVif1PkAddCode(pPacket, 0x1400000C);
        sceVif1PkAddCode(pPacket, 0x11000000);
    }

    for (nCount = nTotLen = 0; *pString; pString++, nCount++) {
        if (*pString == '\n') {
            break;
        } else {
            unsigned int *pSrc;
            int nCurLen;

            pSrc = g_pFile->ppData[(unsigned char) *pString - 32];
            nCurLen = ((pSrc[5] >> 16) * nScale) >> 12;
            nTotLen = (int) (nTotLen + nCurLen * 0.8f);

            if (pPacket) {
                sceVif1PkRef(pPacket, pSrc + 4, *pSrc & 0xFFFF, 0x60010000, nCount, 0);

                sceVif1PkCnt(pPacket, 0);
                sceVif1PkAddCode(pPacket, 0x13000000);
            }
        }
    }

    return nTotLen;
}

/*
================
VF_PrintAsBmp

Prints one or two lines, centred, with the bitmap font
================
*/
static void VF_PrintAsBmp(char *pString, int nScale, unsigned int nColour)
{
    int nCurY;

    if (strchr(pString, '\n')[1]) {
        nCurY = (int) (120.0f - nScale * 1.5f);
    } else {
        nCurY = 120 - nScale;
    }
    DBGsceDmaSendN2(dmaGIF, g_ClearBmp, 9, 237, "vecfont.c");
    SYNC_PATH("vecfont.c", 238);
    BF_SetCachedPrint();
    g_bIgnorneCR = 0;

    while (*pString) {
        int nWidth;
        int nX;

        nWidth = BF_FntWidth(pString, nScale, 1) - nScale;
        nX = (320 - nWidth) / 2;

        BF_FntPrint(pString, nX, nCurY, -1, nColour, nScale);

        while (1) {
            if (*pString == '\0') {
                break;
            } else if (*pString == '\n') {
                nCurY += (nScale >> 2) + nScale;
                pString++;
                break;
            }

            pString++;
        }
    }

    g_bIgnorneCR = 1;
    BF_PrintCached();
    SYNC_PATH("vecfont.c", 268);
    g_RestoreBmp[1][0] = ((int) db.draw01.frame1.PSM << 24) | 0xA0000;
    g_RestoreBmp[2][0] = g_nLastScissor[0] | ((long) g_nLastScissor[1] << 16) | ((long) g_nLastScissor[2] << 32)
            | ((long) g_nLastScissor[3] << 48);
    FlushCache(0);

    DBGsceDmaSendN2(dmaGIF, g_RestoreBmp, 5, 274, "vecfont.c");
    SYNC_PATH("vecfont.c", 275);
}

/*
================
VF_FntPrint

Prints one or two lines, centred in the picture of 320 by 240 pixels. nWhere is the buffer to draw into, which is
cleared first
================
*/
void VF_FntPrint(char *pString, unsigned int nColour, int nScale, int nWhere)
{
    int nCurY;
    sceVif1Packet VPacket;

    if (!g_pFile) {
        return;
    }
    if (nScale < 17) {
        VF_PrintAsBmp(pString, nScale < 15 ? 10 : 12, nColour);
    } else {
        ASSERT(nWhere);
        nColour = (nColour & 0xFFFFFF) | ((nColour & ~0xFFFFFF) > 0x80000000 ? 0x80000000 : nColour & ~0xFFFFFF);

        sceVif1PkInit(&VPacket, g_pGifPacket);
        sceVif1PkReset(&VPacket);
        sceVif1PkCnt(&VPacket, 0);

        if (nWhere) {
            sceVif1PkOpenDirectCode(&VPacket, 0);
            sceVif1PkAddDataN(&VPacket, (unsigned int *) g_NewFrame[nWhere - 1], 24);
            sceVif1PkAddDataN(&VPacket, (unsigned int *) g_Clear, 20);
            sceVif1PkCloseDirectCode(&VPacket);
        }

        sceVif1PkAddCode(&VPacket, 0x2000200);
        sceVif1PkAddCode(&VPacket, 0x3000000);

        if (strchr(pString, '\n')[1]) {
            nCurY = (int) (120.0f - nScale * 1.1f);
        } else {
            nCurY = 120 - (nScale >> 1);
        }
        while (*pString) {
            int nWidth;
            int nX;

            nWidth = VF_FntPrintLine(NULL, pString, 0, 0, nColour, nScale, 20000, g_fWinVals[nWhere], 0);
            nX = (320 - nWidth) / 2;

            VF_FntPrintLine(&VPacket, pString, nX, nCurY, nColour, nScale, 20000, g_fWinVals[nWhere], nWhere != 0);

            while (1) {
                if (*pString == '\0') {
                    break;
                } else if (*pString == '\n') {
                    nCurY += (nScale >> 2) + nScale;
                    pString++;
                    break;
                }

                pString++;
            }
        }

        if (nWhere) {
            sceVif1PkOpenDirectCode(&VPacket, 0);
            sceVif1PkAddDataN(&VPacket, (unsigned int *) g_Reset, 8);
            sceVif1PkCloseDirectCode(&VPacket);
        }

        sceVif1PkEnd(&VPacket, 0);
        sceVif1PkTerminate(&VPacket);

        FlushCache(0);

        *D_STAT = 2;
        *D1_QWC = 0;
        *D1_TADR = (int) VPacket.pBase & 0xFFFFFFF;
        SYNC_ALL();
        *D1_CHCR = 325;

        SYNC_ALL();

        WAIT_COP0();

        SYNC_PATH("vecfont.c", 368);
    }
}

static int g_nKeyOffX[18] = { 3, 4, 4, 5, 6, 6, 6, 7, 7, 7, 7, 7, 7, 8, 9, 9, 10, 10 };

static int g_nKeySclX[18] = { 10, 11, 13, 14, 16, 18, 20, 21, 23, 24, 25, 27, 28, 29, 30, 31, 32, 34 };

static int g_nKeyOffY[18] = { 3, 4, 4, 5, 6, 6, 6, 7, 7, 8, 8, 8, 8, 9, 10, 10, 10, 11 };

static int g_nKeySclY[18] = { 10, 12, 13, 15, 16, 18, 19, 21, 22, 24, 25, 27, 28, 30, 31, 33, 35, 35 };

/*
================
VF_PrintKeyboard

Draws the keys of the keyboard grid. The colours' alpha says what kind of key a sprite is
================
*/
void VF_PrintKeyboard(GRID *pGrid, int bNoteP)
{
    int nScl = bNoteP == 0 && pGrid != g_pKeyboard ? DEFAULT_NOTE_WIDTH - 7 : 7;
    int i;
    int nX;
    int nY;
    sceVif1Packet VPacket;
    PACKET_SPRITE *pSpr;

    if (!g_pKFile) {
        return;
    }

    SetScissor(MAX(pGrid->x, 0), MAX(pGrid->y, 0), MIN(pGrid->x + pGrid->w, 640), MIN(pGrid->y + pGrid->h, 480));

    pSpr = pGrid->sprite->sprite_set->sprite_list;

    sceVif1PkInit(&VPacket, g_pGifPacket);
    sceVif1PkReset(&VPacket);
    sceVif1PkCnt(&VPacket, 0);

    for (i = pGrid->sprite->nr_sprites - 1; i; i--, pSpr++) {
        unsigned char nChar;

        switch (pSpr->rgb.a) {
        case 127:
            nChar = 68;
            nX = 0;
            break;
        case 128:
            nChar = 66;
            nX = 0;
            break;
        case 129:
            nChar = 65;
            nX = 1;
            break;
        case 130:
            nChar = 67;
            nX = 0;
            break;
        default:
            ASSERT(0);
        }
        if (*pGrid->pVScroll) {
            nY = nX;
            nX = 0;
            nChar += 4;
        }

        sceVif1PkOpenUpkCode(&VPacket, 0, 108, 1, 1);

        sceVif1PkAddUpkData64(&VPacket, 0x1042400000008001L);
        sceVif1PkAddUpkData64(&VPacket, 1);

        sceVif1PkAddUpkData32(&VPacket, pSpr->rgb.r);
        sceVif1PkAddUpkData32(&VPacket, pSpr->rgb.g);
        sceVif1PkAddUpkData32(&VPacket, pSpr->rgb.b);
        sceVif1PkAddUpkData32(&VPacket, 128);

        if (*pGrid->pVScroll) {
            nX += 10 + ((pSpr->xyz1.x - 27648) >> 4);

            nY = g_nKeyOffY[nScl] + ((pSpr->xyz1.y - 28672) >> 4);

            sceVif1PkAddUpkData32(&VPacket, nX);
            sceVif1PkAddUpkData32(&VPacket, nY);
            sceVif1PkAddUpkData32(&VPacket, 22);
            sceVif1PkAddUpkData32(&VPacket, g_nKeySclY[nScl]);
        } else {
            nX += g_nKeyOffX[nScl] + ((pSpr->xyz1.x - 27648) >> 4);
            nY = ((pSpr->xyz1.y - 28672) >> 4) + (bNoteP ? 12 : 14);

            sceVif1PkAddUpkData32(&VPacket, nX);
            sceVif1PkAddUpkData32(&VPacket, nY);
            sceVif1PkAddUpkData32(&VPacket, g_nKeySclX[nScl]);
            sceVif1PkAddUpkData32(&VPacket, bNoteP ? 12 : 21);
        }

        sceVif1PkAddUpkData32N(&VPacket, (unsigned int *) g_fWinVals, 2);
        sceVif1PkAddUpkData64(&VPacket, pGrid->default_z_value);

        sceVif1PkCloseUpkCode(&VPacket);
        sceVif1PkAddCode(&VPacket, 0x1400000C);
        sceVif1PkAddCode(&VPacket, 0x11000000);

        sceVif1PkRef(&VPacket, g_pKFile->ppData[nChar - 32] + 4, *g_pKFile->ppData[nChar - 32] & 0xFFFF,
                0x60010000, 0, 0);

        sceVif1PkCnt(&VPacket, 0);
        sceVif1PkAddCode(&VPacket, 0x13000000);
    }

    sceVif1PkEnd(&VPacket, 0);
    sceVif1PkTerminate(&VPacket);

    FlushCache(0);

    *D_STAT = 2;
    *D1_QWC = 0;
    *D1_TADR = (int) VPacket.pBase & 0xFFFFFFF;
    SYNC_ALL();
    *D1_CHCR = 325;
    SYNC_ALL();
    WAIT_COP0();

    SYNC_PATH("vecfont.c", 490);
    SetScissor(0, 0, 640, 512);
}
